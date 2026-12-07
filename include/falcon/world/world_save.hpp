#pragma once

#include "falcon/assets/nbt.hpp"
#include "falcon/world/block_registry.hpp"
#include "falcon/world/chunk.hpp"
#include "falcon/world/item_entity.hpp"
#include "falcon/world/item_stack.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace falcon {

// Every block of the world that is not what the generator makes: the player's changes, and where water has flowed. The terrain itself is not stored, only
// this difference: a world is its seed plus its edits, and a chunk that is made again (after it was out of range for long, or after the game was
// closed) gets its edits put back at once, from any thread.
//
// The edits live in region files beside the save (editsDirectory), 32 x 32 chunks each, and only the regions holding a chunk changed since the last save
// are written: an autosave costs what the player did since the last one, not the age of the world. A save from before those files (version 1, which kept
// every edit inside falcon_save.dat) is read by fromNbt and written again in the new form when the world is loaded.
class WorldEdits {
public:
    void set(int x, int y, int z, Block block);
    // Puts the edits of the chunk into it (the chunk is not shared with anyone yet, or its owner is the caller).
    void applyTo(ChunkPos pos, Chunk& chunk) const;
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::size_t chunkCount() const;
    // Changed since the last toNbt() or fromNbt().
    [[nodiscard]] bool changed() const;

    // The version 1 form: every edit in one compound, a palette of block names ("oak_log[axis=y]") and, per chunk, an int array of (position, palette
    // index) pairs. Kept to read old saves (and to make one in a test); the game writes the region files now.
    [[nodiscard]] NbtTag toNbt(const BlockRegistry& registry);
    // Replaces the edits with what `tag` holds; false if it is not what toNbt() writes (a block name this game does not know is skipped). Every chunk
    // is then marked as needing a save, so a world ported from version 1 gets its region files written at once.
    bool fromNbt(const NbtTag& tag, const BlockRegistry& registry);

    // Writes the region files of the regions that hold a chunk changed since the last save (or load); "" or what went wrong. Everything else is left
    // on disk as it is, so writing a world costs what changed, not what the world holds.
    [[nodiscard]] std::string saveRegions(const std::filesystem::path& directory, const BlockRegistry& registry);
    // Replaces the edits with the region files of `directory` (none: there are no edits). A file that cannot be read is logged and skipped.
    bool loadRegions(const std::filesystem::path& directory, const BlockRegistry& registry, std::string& error);

private:
    // Reads one region file into chunks_ (the mutex is held).
    bool loadRegionFile(const std::filesystem::path& file, const BlockRegistry& registry);

    mutable std::mutex mutex_;
    // chunk -> (local position: x | z << 4 | (y - kMinY) << 8) -> the block's state
    std::unordered_map<ChunkPos, std::unordered_map<std::uint32_t, std::uint16_t>, ChunkPosHash> chunks_;
    // The chunks changed since they were last written to a region file (and all of them after a load from version 1).
    std::unordered_set<ChunkPos, ChunkPosHash> dirty_;
    bool changed_ = false;
};

// A status effect on the player as it is saved: the game's id without its namespace, the ticks it had left, its level and the HUD's two flags.
struct SavedEffect {
    std::string id;
    int duration = 0;
    int amplifier = 0;
    bool showIcon = true;
    bool ambient = false;
};

// What of the player is kept.
struct SavedPlayer {
    double x = 0.0, y = 0.0, z = 0.0;
    float yaw = 0.0f, pitch = 0.0f;
    bool flying = false;
    float health = 20.0f;
    int food = 20;
    float saturation = 5.0f;
    int level = 0;
    float progress = 0.0f;
    int selectedSlot = 0;
    int gameType = -1;  // -1: not stored
    std::vector<std::pair<int, ItemStack>> inventory;  // (slot, stack) of the non-empty slots
    std::vector<SavedEffect> effects;                 // the effects that were running (a save from before effects has none)
};

// A boat that was put down in a dimension: what it is (its item/entity name, "oak_boat"), where, which way it points and how it was moving.
struct SavedBoat {
    std::string type;
    double x = 0.0, y = 0.0, z = 0.0;
    float yaw = 0.0f;
    double vx = 0.0, vy = 0.0, vz = 0.0;
    float deltaRotation = 0.0f;
};

// One world's own save, <world folder>/falcon_save.dat: the player, the items lying about and the rest of it as NBT, and the block edits in the region
// files of editsDirectory. Version 1 kept everything in this one file; such a save is ported to the new form as it is loaded.
struct WorldSave {
    static constexpr int kVersion = 2;
    bool hasPlayer = false;
    SavedPlayer player;
    std::vector<ItemEntity> items;
    std::vector<SavedBoat> boats;  // the boats the player put down in this dimension
    std::map<std::string, std::string> gameRules;  // the game rules that differ from their defaults (/gamerule)
    int difficulty = -1;                           // -1: not stored
    std::map<std::string, std::int64_t> stats;     // the statistics ("custom/jump", "mined/stone", ...)
    std::vector<std::string> advancements;         // the advancements that are done ("story/mine_stone")
    NbtTag mobs;                                   // the mobs and the chunks that had their animals (Mobs::toNbt); type End: none stored
    int dragonState = 0;                           // 0 the Ender Dragon has not been met, 1 it is in the End, 2 it was killed
    int dimension = 0;                             // the dimension the player is in: 0 Overworld, 1 Nether, 2 End
    long long dayTime = -1;                        // the time of day in ticks (world/day_cycle.hpp); -1: not stored (a world from before there was a clock)
    long long gameTime = 0;                        // the ticks the world has run
    NbtTag containers;                             // what the chests, furnaces ... hold (BlockStorages::toNbt); type End: none stored
    std::vector<std::pair<int, ItemStack>> enderChest;  // (slot, stack) of the player's ender chest
};

// An item stack as NBT ({id, count, damage, name, components}) and back (an item this game does not know gives an empty stack).
[[nodiscard]] NbtTag stackToNbt(const ItemStack& stack);
[[nodiscard]] ItemStack stackFromNbt(const NbtTag& tag);

// Where the block edits of the save `file` are kept: <world folder>/edits, edits_nether or edits_end (one directory for each dimension's save).
[[nodiscard]] std::filesystem::path editsDirectory(const std::filesystem::path& saveFile);

// Writes the save: the file (the NBT part) is written whole beside the old one and then swapped in, the previous copy kept as falcon_save.dat_old, and
// the region files of the changed chunks are written too. Returns "" or what went wrong.
[[nodiscard]] std::string writeWorldSave(const std::filesystem::path& file, const WorldSave& save, WorldEdits& edits, const BlockRegistry& registry);
// Reads it (falling back to the _old copy if the file is damaged). False, with `error` empty, when there is no save yet; false with a message when it
// is unreadable. A save of the older form (version 1) is ported to the new one here, as it is loaded.
[[nodiscard]] bool readWorldSave(const std::filesystem::path& file, WorldSave& save, WorldEdits& edits, const BlockRegistry& registry, std::string& error);

}  // namespace falcon
