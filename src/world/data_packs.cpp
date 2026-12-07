#include "falcon/world/data_packs.hpp"

#include "falcon/assets/zip_archive.hpp"
#include "falcon/util/log.hpp"
#include "falcon/util/text_util.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <system_error>

namespace falcon {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kVanillaId = "vanilla";
// The shape of the merged tree. A change to how it is built bumps this, so an old one in the cache is not used.
constexpr std::uint64_t kMergeLayout = 2;

std::string lowerCase(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string readFileText(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

bool writeBytes(const fs::path& file, const std::string& bytes) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return out.good();
}

// A file of the game's own data in the merged tree: a hard link, which costs nothing; a copy when the file system will not
// link it (a different volume, a file system without links).
void linkOrCopy(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::remove(to, ec);
    fs::create_hard_link(from, to, ec);
    if (ec) fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
}

// The name a pack is known by: "file/<its file name>", as the game names the packs it finds in a folder.
std::string packIdFor(const fs::path& path) { return "file/" + utf8FromPath(path.filename()); }

// A pack.mcmeta's description: a literal, or a translation key this client has no text for (the key is not shown then).
std::string descriptionOf(const nlohmann::json& pack) {
    const auto it = pack.find("description");
    if (it == pack.end()) return {};
    if (it->is_string()) return it->get<std::string>();
    if (it->is_object()) {
        const auto text = it->find("text");
        if (text != it->end() && text->is_string()) return text->get<std::string>();
    }
    return {};
}

// Reads a pack's own file: "pack.mcmeta", "pack.png", "data/minecraft/loot_table/blocks/stone.json".
std::optional<std::string> packFile(const DataPack& pack, const std::string& relative, const ZipArchive* zip) {
    if (zip != nullptr) {
        if (const auto bytes = zip->read(relative)) return std::string(bytes->begin(), bytes->end());
        return std::nullopt;
    }
    std::ifstream in(pack.path / pathFromUtf8(relative), std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Whether a file of a pack is a tag, which the game merges with the one it finds under it instead of replacing it.
bool isTagFile(const std::string& relative) {
    if (relative.rfind("data/", 0) != 0 || relative.size() < 11) return false;
    const std::size_t slash = relative.find('/', 5);
    if (slash == std::string::npos) return false;
    if (relative.compare(slash, 6, "/tags/") != 0) return false;
    return relative.size() > 5 && relative.compare(relative.size() - 5, 5, ".json") == 0;
}

// The game's tag merge (TagLoader): the pack's values are added to the ones already there, in order and once each, unless the
// pack's own file says "replace": true. Anything that cannot be read is taken as the pack means to replace the file.
std::string mergeTag(const std::string& under, const std::string& over) {
    nlohmann::json base = nlohmann::json::parse(under, nullptr, false, true);
    nlohmann::json pack = nlohmann::json::parse(over, nullptr, false, true);
    if (base.is_discarded() || pack.is_discarded() || !base.is_object() || !pack.is_object()) return over;
    if (pack.value("replace", false)) return over;
    const auto packValues = pack.find("values");
    if (packValues == pack.end() || !packValues->is_array()) return over;

    nlohmann::json values = nlohmann::json::array();
    std::vector<std::string> seen;
    const auto add = [&](const nlohmann::json& list) {
        if (!list.is_array()) return;
        for (const nlohmann::json& value : list) {
            const std::string key = value.is_string() ? value.get<std::string>() : value.dump();
            if (std::find(seen.begin(), seen.end(), key) != seen.end()) continue;
            seen.push_back(key);
            values.push_back(value);
        }
    };
    if (const auto baseValues = base.find("values"); baseValues != base.end()) add(*baseValues);
    add(*packValues);
    base["values"] = std::move(values);
    return base.dump();
}

// Lays one pack's files over the merged tree. Only its `data` folder is laid over: that is what a pack carries.
bool layOverPack(const DataPack& pack, const fs::path& root, std::string& error) {
    const auto place = [&](const std::string& relative, const std::string& bytes, const fs::path* linkFrom) {
        const fs::path target = root / pathFromUtf8(relative);
        if (isTagFile(relative)) {
            std::error_code ec;
            if (fs::exists(target, ec)) return writeBytes(target, mergeTag(readFileText(target), bytes));
        }
        if (linkFrom != nullptr && !isTagFile(relative)) {
            linkOrCopy(*linkFrom, target);
            return true;
        }
        return writeBytes(target, bytes);
    };

    if (lowerCase(utf8FromPath(pack.path.extension())) == ".zip") {
        const auto zip = ZipArchive::open(pack.path);
        if (!zip) {
            error = "the pack's .zip cannot be read";
            return false;
        }
        for (const std::string& entry : zip->entryNames()) {
            if (entry.rfind("data/", 0) != 0 || entry.back() == '/') continue;
            const auto bytes = zip->read(entry);
            if (!bytes) continue;
            place(entry, std::string(bytes->begin(), bytes->end()), nullptr);
        }
        return true;
    }

    std::error_code ec;
    for (fs::recursive_directory_iterator it(pack.path, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
        if (ec) break;
        if (!it->is_regular_file(ec)) continue;
        std::string relative = utf8FromPath(fs::relative(it->path(), pack.path, ec));
        std::replace(relative.begin(), relative.end(), '\\', '/');  // (Windows hands the relative path back with backslashes)
        if (ec || relative.rfind("data/", 0) != 0) continue;  // (pack.mcmeta and pack.png belong to the pack, not to the data)
        const std::string bytes = isTagFile(relative) ? readFileText(it->path()) : std::string();
        place(relative, bytes, &it->path());
    }
    return true;
}

// The stamp of a set of packs: what the merged tree was built from. A pack that changed (its size or its time) or another
// set of packs makes another stamp, and another tree.
std::uint64_t stampOf(const std::vector<DataPack>& packs, const fs::path& vanillaRoot) {
    std::uint64_t hash = 1469598103934665603ull;
    const auto mix = [&hash](std::uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            hash ^= (value >> (i * 8)) & 0xFFu;
            hash *= 1099511628211ull;
        }
    };
    const auto mixText = [&mix](const std::string& text) {
        for (const char c : text) mix(static_cast<std::uint64_t>(static_cast<unsigned char>(c)));
    };
    mix(kMergeLayout);
    mixText(utf8FromPath(vanillaRoot));
    for (const DataPack& pack : packs) {
        mixText(pack.id);
        std::error_code ec;
        const auto size = fs::is_directory(pack.path, ec) ? 0 : static_cast<std::uint64_t>(fs::file_size(pack.path, ec));
        const auto time = static_cast<std::uint64_t>(fs::last_write_time(pack.path, ec).time_since_epoch().count());
        mix(size);
        mix(time);
    }
    return hash;
}

// A pack of a folder or a .zip: its name, what it says about itself, and its picture. `error` is set when it cannot be used.
DataPack readPack(const fs::path& path) {
    DataPack pack;
    pack.id = packIdFor(path);
    pack.name = utf8FromPath(path.stem());
    pack.path = path;
    std::error_code ec;
    const bool zip = lowerCase(utf8FromPath(path.extension())) == ".zip";
    if (!zip && !fs::is_directory(path, ec)) {
        pack.valid = false;
        pack.error = "not a folder and not a .zip";
        return pack;
    }
    std::optional<ZipArchive> archive;
    if (zip) {
        archive = ZipArchive::open(path);
        if (!archive) {
            pack.valid = false;
            pack.error = "the .zip cannot be read";
            return pack;
        }
    }
    const auto meta = packFile(pack, "pack.mcmeta", archive ? &*archive : nullptr);
    if (!meta) {
        pack.valid = false;
        pack.error = "no pack.mcmeta";
        return pack;
    }
    const nlohmann::json doc = nlohmann::json::parse(*meta, nullptr, false, true);
    if (doc.is_discarded() || !doc.is_object() || doc.find("pack") == doc.end() || !doc["pack"].is_object()) {
        pack.valid = false;
        pack.error = "pack.mcmeta cannot be read";
        return pack;
    }
    const nlohmann::json& about = doc["pack"];
    if (const auto title = about.find("name"); title != about.end() && title->is_string()) pack.name = title->get<std::string>();
    pack.description = descriptionOf(about);
    if (const auto png = packFile(pack, "pack.png", archive ? &*archive : nullptr)) {
        const std::vector<unsigned char> bytes(png->begin(), png->end());
        if (const auto image = decodePng(bytes); image && !image->empty()) pack.icon = *image;
    }
    return pack;
}

void collectPacks(const fs::path& folder, std::vector<DataPack>& out) {
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return;
    std::vector<fs::path> entries;
    for (fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
        if (ec) break;
        if (it->is_directory(ec) || lowerCase(utf8FromPath(it->path().extension())) == ".zip") entries.push_back(it->path());
    }
    std::sort(entries.begin(), entries.end(), [](const fs::path& a, const fs::path& b) {
        return utf8FromPath(a.filename()) < utf8FromPath(b.filename());
    });
    for (const fs::path& entry : entries) out.push_back(readPack(entry));
}

}  // namespace

std::vector<DataPack> findDataPacks(const fs::path& gameDir, const fs::path& worldDir) {
    DataPack vanilla;
    vanilla.id = std::string(kVanillaId);
    vanilla.name = "Minecraft";
    vanilla.description = "The default data for Minecraft";
    vanilla.builtin = true;

    std::vector<DataPack> packs{vanilla};
    collectPacks(worldDir / "datapacks", packs);   // (the game puts a world's own packs here, and they come first)
    collectPacks(gameDir / "datapacks", packs);
    return packs;
}

std::vector<DataPack> enabledDataPacks(const std::vector<DataPack>& available, const std::vector<std::string>& enabledIds) {
    std::vector<DataPack> out;
    for (const std::string& id : enabledIds) {
        if (id == kVanillaId) continue;
        const auto it = std::find_if(available.begin(), available.end(), [&id](const DataPack& pack) { return pack.id == id; });
        if (it != available.end() && it->valid) out.push_back(*it);
    }
    return out;
}

fs::path dataRootWithPacks(const fs::path& vanillaRoot, const std::vector<DataPack>& packs, const fs::path& cacheDir) {
    std::vector<const DataPack*> used;
    for (const DataPack& pack : packs) {
        if (!pack.builtin && pack.valid) used.push_back(&pack);
    }
    if (used.empty()) return vanillaRoot;

    char name[24];
    std::snprintf(name, sizeof name, "%016llx", static_cast<unsigned long long>(stampOf(packs, vanillaRoot)));
    const fs::path cacheRoot = cacheDir / "datapacks";
    const fs::path dir = cacheRoot / name;
    std::error_code ec;
    if (fs::exists(dir / ".built", ec)) return dir;

    const fs::path temp = cacheRoot / (std::string(name) + ".part");
    fs::remove_all(temp, ec);
    // The game's own data first, as links.
    // (the cache may sit inside the data root: it must not be copied into itself)
    const fs::path cacheInside = [&] {
        std::error_code rel;
        const fs::path relative = fs::relative(cacheDir, vanillaRoot, rel);
        if (rel) return fs::path();
        const auto first = relative.begin();
        if (first == relative.end() || *first == fs::path("..")) return fs::path();
        return relative;
    }();
    for (fs::recursive_directory_iterator it(vanillaRoot, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
        if (ec) break;
        const fs::path relative = fs::relative(it->path(), vanillaRoot, ec);
        if (ec) continue;
        if (!cacheInside.empty() && relative == cacheInside) {
            it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(ec)) continue;
        linkOrCopy(it->path(), temp / relative);
    }
    // Then each pack over it, in the order the world has them.
    for (const DataPack* pack : used) {
        std::string error;
        if (!layOverPack(*pack, temp, error)) {
            falcon::log::line("data pack %s was not laid over the game's data: %s\n", pack->name.c_str(), error.c_str());
            fs::remove_all(temp, ec);
            return vanillaRoot;  // (a world still opens: it is played without that pack)
        }
    }
    if (!writeBytes(temp / ".built", std::string(name))) {
        fs::remove_all(temp, ec);
        return vanillaRoot;
    }
    fs::rename(temp, dir, ec);
    if (ec) {
        fs::remove_all(temp, ec);
        if (fs::exists(dir / ".built")) return dir;  // (another world built the same set first)
        falcon::log::line("the data packs' folder could not be made ready: %s\n", ec.message().c_str());
        return vanillaRoot;
    }
    falcon::log::line("data packs: %zu laid over the game's data in %s\n", used.size(), utf8FromPath(dir).c_str());
    return dir;
}

}  // namespace falcon