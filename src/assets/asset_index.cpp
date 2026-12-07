#include "falcon/assets/asset_index.hpp"

#include "falcon/platform/dirs.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>

namespace falcon {
namespace fs = std::filesystem;

std::optional<AssetIndex> AssetIndex::open(const fs::path& assetsDir) {
    std::error_code ec;
    fs::path best;
    long bestNumber = -1;
    for (fs::directory_iterator it(assetsDir / "indexes", ec), end; !ec && it != end;
         it.increment(ec)) {
        if (it->path().extension() != ".json") continue;
        long number = 0;
        try {
            number = std::stol(it->path().stem().string());
        } catch (...) {
            number = 0;  // non-numeric index names still count, just with the lowest priority
        }
        if (number > bestNumber) {
            bestNumber = number;
            best = it->path();
        }
    }
    if (best.empty()) return std::nullopt;

    std::ifstream in(best, std::ios::binary);
    if (!in) return std::nullopt;
    const nlohmann::json json = nlohmann::json::parse(in, nullptr, /*allow_exceptions=*/false);
    if (!json.is_object() || !json.contains("objects") || !json["objects"].is_object()) {
        return std::nullopt;
    }

    AssetIndex index;
    index.dir_ = assetsDir;
    index.id_ = best.stem().string();
    for (const auto& [name, entry] : json["objects"].items()) {
        if (entry.is_object() && entry.contains("hash") && entry["hash"].is_string()) {
            index.hashes_.emplace(name, entry["hash"].get<std::string>());
        }
    }
    return index;
}

std::optional<std::vector<unsigned char>> AssetIndex::read(const std::string& name) const {
    const auto it = hashes_.find(name);
    if (it == hashes_.end() || it->second.size() < 2) return std::nullopt;
    const fs::path file = dir_ / "objects" / it->second.substr(0, 2) / it->second;
    std::ifstream in(file, std::ios::binary);
    if (!in) return std::nullopt;
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(in),
                                      std::istreambuf_iterator<char>());
}

std::vector<fs::path> candidateAssetIndexDirs() {
    std::vector<fs::path> dirs;
    if (const auto minecraft = minecraftDir()) dirs.push_back(*minecraft / "assets");
#ifdef _WIN32
    // A launcher that installs a copy of the game keeps it in a folder of its own under %APPDATA% (%APPDATA%\<launcher>\minecraft), each with
    // its own "assets" tree of indexes and objects: all of them are looked in. No launcher is named: whichever ones are installed are found.
    if (const char* appdata = std::getenv("APPDATA"); appdata != nullptr) {
        std::error_code ec;
        for (fs::directory_iterator launcher(appdata, ec), end; !ec && launcher != end; launcher.increment(ec)) {
            std::error_code dirEc;
            if (!launcher->is_directory(dirEc)) continue;
            const fs::path assets = launcher->path() / "minecraft" / "assets";
            std::error_code indexEc;
            if (fs::is_directory(assets / "indexes", indexEc)) dirs.push_back(assets);
        }
    }
#endif
    return dirs;
}

}  // namespace falcon
