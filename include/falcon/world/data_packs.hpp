#pragma once

#include "falcon/assets/image.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace falcon {

// Data packs: the game's own way of adding to or replacing its data (world generation, loot tables, recipes, advancements,
// tags, the definitions of structures). A pack is a folder or a .zip laid out like the game's own data folder - a `data`
// folder inside it - with a pack.mcmeta that says what it is called.
//
// Falcon reads them where the game reads them: <game dir>/datapacks and the world's own <world>/datapacks, and a world
// remembers which ones are on in its level.dat (Data.DataPacks, the game's own tag). What a pack can change here is the
// game's DATA. The item and block registries come from the tables that were exported from the game (registries.json and the
// rest) and are not rebuilt from a pack, so a pack that adds items or blocks has nothing to add them to.
struct DataPack {
    std::string id;          // "vanilla" for the game's own data, "file/<file name>" for a pack (the game's own naming)
    std::string name;        // what the pack calls itself, or its file name
    std::string description;
    std::filesystem::path path;  // the folder or the .zip (empty for the game's own data)
    bool builtin = false;
    bool valid = true;
    std::string error;       // why it cannot be used, when it cannot (a missing or unreadable pack.mcmeta, say)
    std::optional<Image> icon;  // its pack.png, when it has one
};

// Every pack that can be used with this world: the game's own data first (the pack every world has on), then the packs of
// the world's own datapacks folder and of the game folder's, each sorted by name. Folders and .zip files both count.
[[nodiscard]] std::vector<DataPack> findDataPacks(const std::filesystem::path& gameDir, const std::filesystem::path& worldDir);

// What a world's level.dat list means: those of `available`, in that order. An id that is not there any more (a pack that
// was deleted) is dropped; the game's own data is not a pack that changes anything and is left out of the result.
[[nodiscard]] std::vector<DataPack> enabledDataPacks(const std::vector<DataPack>& available, const std::vector<std::string>& enabledIds);

// The data root the game's own data and `packs` make together, laid over in the order given (a later pack wins). With no
// pack to lay over, `vanillaRoot` itself comes back and nothing is built.
//
// The merged tree is built once under `cacheDir` and kept: the game's files are hard links (copied when the file system
// refuses a link), a pack's files replace them, and tag files are merged the way the game merges them - a pack adds to a
// tag rather than replacing it, unless its own file says "replace": true. Building it again for a different set of packs is
// a separate folder; a set that cannot be built leaves the game's own data to be used instead.
[[nodiscard]] std::filesystem::path dataRootWithPacks(const std::filesystem::path& vanillaRoot, const std::vector<DataPack>& packs,
                                                      const std::filesystem::path& cacheDir);

}  // namespace falcon