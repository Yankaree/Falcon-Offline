#include "falcon/assets/asset_locator.hpp"

#include <algorithm>
#include <cstdlib>
#include <system_error>

namespace falcon {
namespace fs = std::filesystem;

namespace {

constexpr const char* kRequiredFiles[] = {
    "minecraft/textures/gui/title/minecraft.png",
    "minecraft/textures/gui/title/edition.png",
    "minecraft/textures/gui/title/background/panorama_0.png",
    "minecraft/textures/gui/sprites/widget/button.png",
    "minecraft/textures/font/ascii.png",
    "minecraft/font/default.json",
    "minecraft/lang/en_us.json",
    "minecraft/texts/splashes.txt",
};

// Accept both ".../assets" and ".../assets/minecraft".
fs::path normalizeRoot(fs::path p) {
    p = p.lexically_normal();
    if (!p.has_filename()) p = p.parent_path();
    if (p.filename() == "minecraft" && fs::exists(p / "textures")) p = p.parent_path();
    return p;
}

std::string describe(const fs::path& p) { return p.generic_string(); }

}  // namespace

bool isValidAssetRoot(const fs::path& root) {
    std::error_code ec;
    return std::ranges::all_of(kRequiredFiles, [&](const char* rel) {
        return fs::is_regular_file(root / rel, ec);
    });
}

AssetSearchResult locateAssets(const std::optional<fs::path>& explicitDir) {
    AssetSearchResult result;

    const auto tryAuthoritative = [&](const fs::path& dir, const std::string& source) {
        const fs::path root = normalizeRoot(dir);
        if (isValidAssetRoot(root)) {
            result.location = AssetLocation{root, source};
        } else {
            result.notes.push_back(source + ": " + describe(root) +
                                   " is missing required menu assets");
        }
    };

    if (explicitDir) {
        tryAuthoritative(*explicitDir, "--assets");
        return result;
    }
    if (const char* env = std::getenv("FALCON_ASSETS_DIR"); env != nullptr && *env != '\0') {
        tryAuthoritative(env, "FALCON_ASSETS_DIR");
        return result;
    }

#ifndef _WIN32
    result.notes.push_back("no assets folder was given (--assets <folder>, or FALCON_ASSETS_DIR; the Falcon launcher passes it)");
    return result;
#else
    // A launcher that unpacks a version keeps its files inside its own build folders, in a layout that is the same for all of them:
    // %APPDATA%\<launcher>\versions\<build>\.local\<client>\<version>\assets. The newest such tree on this PC is used as a development
    // fallback, so a copy of the game that some launcher already unpacked does not have to be pointed at by hand. No launcher is named:
    // whichever ones are installed are looked in.
    std::optional<fs::path> best;
    fs::file_time_type bestTime{};
    const auto consider = [&](const fs::path& candidate) {
        if (!isValidAssetRoot(candidate)) return;
        std::error_code timeEc;
        const auto t = fs::last_write_time(candidate, timeEc);
        if (!best || (!timeEc && t > bestTime)) {
            best = candidate;
            if (!timeEc) bestTime = t;
        }
    };
    if (const char* appdata = std::getenv("APPDATA"); appdata != nullptr) {
        std::error_code ec;
        for (fs::directory_iterator launcher(appdata, ec), launcherEnd; !ec && launcher != launcherEnd; launcher.increment(ec)) {
            std::error_code dirEc;
            if (!launcher->is_directory(dirEc)) continue;
            const fs::path versions = launcher->path() / "versions";
            std::error_code versionEc;
            for (fs::directory_iterator build(versions, versionEc), buildEnd; !versionEc && build != buildEnd; build.increment(versionEc)) {
                std::error_code buildEc;
                if (!build->is_directory(buildEc)) continue;
                const fs::path unpacked = build->path() / ".local";
                std::error_code localEc;
                for (fs::directory_iterator client(unpacked, localEc), clientEnd; !localEc && client != clientEnd; client.increment(localEc)) {
                    std::error_code clientEc;
                    if (!client->is_directory(clientEc)) continue;
                    consider(client->path() / "26.3" / "assets");
                }
            }
        }
        if (best) {
            result.location = AssetLocation{*best, "an unpacked copy of the 26.3 assets"};
            return result;
        }
        result.notes.push_back("no unpacked 26.3 asset tree was found under " + describe(appdata));
    } else {
        result.notes.push_back("%APPDATA% is not set");
    }
    return result;
#endif
}

}  // namespace falcon
