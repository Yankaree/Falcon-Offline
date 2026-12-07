#include "falcon/world/structures.hpp"

#include "falcon/util/log.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <unordered_set>

namespace falcon {
namespace {

constexpr int kSeaLevel = 63;

std::uint64_t mix64(std::uint64_t z) {
    z += 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

int floorDiv(int a, int b) { return a >= 0 ? a / b : -(((-a) + b - 1) / b); }

std::optional<nlohmann::json> readJson(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    nlohmann::json doc = nlohmann::json::parse(in, nullptr, false, true);
    if (doc.is_discarded() || !doc.is_object()) return std::nullopt;
    return doc;
}

// The biomes behind a tag of biomes: "#minecraft:has_structure/igloo" is a file under tags/worldgen/biome, whose own values may
// name further tags (the villages are named by groups such as `#minecraft:is_taiga`).
void collectBiomes(const std::filesystem::path& tagRoot, const std::string& ref, std::vector<std::string>& out, int depth) {
    if (depth > 3) return;
    std::string name = ref;
    if (!name.empty() && name[0] == '#') name.erase(0, 1);
    if (name.rfind("minecraft:", 0) == 0) name = name.substr(10);
    const auto doc = readJson(tagRoot / (name + ".json"));
    if (!doc) return;
    const auto values = doc->find("values");
    if (values == doc->end() || !values->is_array()) return;
    for (const auto& value : *values) {
        if (!value.is_string()) continue;
        const std::string entry = value.get<std::string>();
        if (entry.empty()) continue;
        if (entry[0] == '#') {
            collectBiomes(tagRoot, entry, out, depth + 1);
            continue;
        }
        out.push_back(entry.rfind("minecraft:", 0) == 0 ? entry : "minecraft:" + entry);
    }
}

// The structures drawn here: the game's own id for the building and the structure_set the game places it by, with the anchor it is
// planted on (Structures::Anchor) and how far it reaches from its middle. Where a building may stand is not in this table: it is in
// the game's structure file, which names the biomes or the tag of biomes the structure may stand in.
struct Entry {
    const char* name;
    const char* set;
    int anchor;
    int radius;
};

constexpr int kSurface = 0, kSeaFloor = 1, kUnderground = 2, kBeach = 3;

// The game's eighteen abandoned camps share one little camp here (they differ only in the ground they are drawn on).
const char* const kCamps[] = {"abandoned_camp_bamboo_jungle", "abandoned_camp_birch_forest", "abandoned_camp_cherry_grove", "abandoned_camp_dappled_forest",
                              "abandoned_camp_flower_forest",    "abandoned_camp_forest",        "abandoned_camp_meadow",        "abandoned_camp_old_growth_birch_forest",
                              "abandoned_camp_old_growth_pine_taiga", "abandoned_camp_old_growth_spruce_taiga", "abandoned_camp_pale_garden", "abandoned_camp_savanna",
                              "abandoned_camp_snowy_taiga",      "abandoned_camp_sparse_jungle", "abandoned_camp_swamp",         "abandoned_camp_taiga",
                              "abandoned_camp_windswept_forest", "abandoned_camp_wooded_badlands"};

}  // namespace

Structures::Structures(std::filesystem::path dataRoot, const worldgen::OverworldGenerator& generator, const BlockRegistry& registry, std::int64_t seed)
    : root_(std::move(dataRoot)), generator_(generator), registry_(registry), seed_(seed) {
    const Entry table[] = {
        {"desert_pyramid", "desert_pyramids", kSurface, 11},
        {"igloo", "igloos", kSurface, 5},
        {"village_plains", "villages", kSurface, 24},
        {"village_desert", "villages", kSurface, 24},
        {"village_savanna", "villages", kSurface, 24},
        {"village_snowy", "villages", kSurface, 24},
        {"village_taiga", "villages", kSurface, 24},
        {"swamp_hut", "swamp_huts", kSurface, 7},
        {"pillager_outpost", "pillager_outposts", kSurface, 9},
        {"desert_well", "desert_wells", kSurface, 4},
        {"ruined_portal", "ruined_portals", kSurface, 7},
        {"ruined_portal_desert", "ruined_portals", kSurface, 7},
        {"ruined_portal_jungle", "ruined_portals", kSurface, 7},
        {"ruined_portal_swamp", "ruined_portals", kSurface, 7},
        {"ruined_portal_mountain", "ruined_portals", kSurface, 7},
        {"ruined_portal_ocean", "ruined_portals", kSeaFloor, 7},
        {"mansion", "woodland_mansions", kSurface, 15},
        {"jungle_pyramid", "jungle_temples", kSurface, 9},
        {"trail_ruins", "trail_ruins", kSurface, 12},
        {"mineshaft", "mineshafts", kUnderground, 10},
        {"monster_room", "monster_room", kUnderground, 6},
        {"shipwreck", "shipwrecks", kSeaFloor, 12},
        {"shipwreck_beached", "shipwrecks", kBeach, 12},
        {"monument", "ocean_monuments", kSeaFloor, 30},
        {"ocean_ruin_cold", "ocean_ruins", kSeaFloor, 10},
        {"ocean_ruin_warm", "ocean_ruins", kSeaFloor, 10},
        {"buried_treasure", "buried_treasures", kBeach, 4},
    };

    // What each kind is drawn as. The name is captured so one function can serve the kinds that differ only by biome.
    const auto buildFor = [](const std::string& name) {
        return std::function<void(const Structures&, Placer&)>([name](const Structures& self, Placer& at) {
            if (name == "desert_pyramid") return self.pyramid(at);
            if (name == "igloo") return self.igloo(at);
            if (name.rfind("village_", 0) == 0) return self.village(at, name);
            if (name == "swamp_hut") return self.swampHut(at);
            if (name == "pillager_outpost") return self.pillagerOutpost(at);
            if (name == "desert_well") return self.desertWell(at);
            if (name.rfind("ruined_portal", 0) == 0) return self.ruinedPortal(at, name);
            if (name == "mansion") return self.mansion(at);
            if (name == "jungle_pyramid") return self.junglePyramid(at);
            if (name == "trail_ruins") return self.trailRuins(at);
            if (name.rfind("abandoned_camp", 0) == 0) return self.abandonedCamp(at);
            if (name == "mineshaft") return self.mineshaft(at);
            if (name == "monster_room") return self.monsterRoom(at);
            if (name == "monument") return self.monument(at);
            if (name.rfind("shipwreck", 0) == 0) return self.shipwreck(at, name == "shipwreck_beached");
            if (name.rfind("ocean_ruin", 0) == 0) return self.oceanRuin(at, name == "ocean_ruin_warm");
            if (name == "buried_treasure") return self.buriedTreasure(at);
        });
    };

    const auto groupFor = [this](const std::string& set) -> Group& {
        for (Group& group : groups_) {
            if (group.set == set) return group;
        }
        groups_.push_back(Group{});
        groups_.back().set = set;
        return groups_.back();
    };

    // A kind joins the set it is placed by; every set is made before any kind is added to one, so no reference is left dangling.
    std::vector<std::pair<const char*, const char*>> order;
    for (const Entry& entry : table) order.emplace_back(entry.name, entry.set);
    for (const char* camp : kCamps) order.emplace_back(camp, "abandoned_camp");
    for (const auto& [name, set] : order) groupFor(set);

    const auto add = [&](const char* name, const char* set, int anchor, int radius) {
        Kind kind;
        kind.name = name;
        kind.anchor = static_cast<Anchor>(anchor);
        kind.radius = radius;
        kind.allowed.assign(generator_.biomes().size(), false);
        // Where it may stand: the game's own structure file names the biomes (or, more often, a tag of biomes).
        const std::filesystem::path biomeTags = root_ / "data" / "minecraft" / "tags" / "worldgen" / "biome";
        if (std::string(name) == "monster_room") {
            kind.allowed.assign(generator_.biomes().size(), true);  // (a dungeon is a feature of nearly every biome, and has no file of its own here)
        } else if (std::string(name) == "desert_well") {
            // A well is a feature of the deserts in 26.3, not a structure, so there is no file to name its biomes and the list of
            // the game's own desert biomes is spelled out here (the badlands tag holds the rest of them).
            kind.biomes.push_back("minecraft:desert");
            collectBiomes(biomeTags, "#minecraft:is_badlands", kind.biomes, 0);
        } else {
            kind.biomes = readBiomes(name);
        }
        for (const std::string& biome : kind.biomes) {
            const auto id = generator_.biomes().find(biome);
            if (id != worldgen::kNoBiome) kind.allowed[id] = true;
        }
        if (kind.biomes.empty() && std::string(name) != "monster_room") {
            falcon::log::line("the biomes of %s cannot be read; it will not be placed\n", name);
            return;
        }
        kind.build = buildFor(name);
        kindNames_.push_back(name);
        groupFor(set).kinds.push_back(std::move(kind));
    };
    for (const Entry& entry : table) add(entry.name, entry.set, entry.anchor, entry.radius);
    for (const char* camp : kCamps) add(camp, "abandoned_camp", kSurface, 8);

    // Each set's grid. Two of the things drawn here are features of the game rather than structures, so they have no file to read:
    // a dungeon (ten tries a chunk in the game, of which the feature itself takes a share) and a desert well (which the game used
    // to place as a structure on a 32-block grid in the deserts, and is placed that way here). Their rates are this client's own.
    for (auto it = groups_.begin(); it != groups_.end();) {
        if (it->set == "monster_room" || it->set == "desert_wells") {
            it->spacing = it->set == "monster_room" ? 1 : 32;
            it->separation = it->set == "monster_room" ? 0 : 8;
            it->frequency = it->set == "monster_room" ? 0.012f : 1.0f;
            ++it;
            continue;
        }
        if (readSet(*it)) {
            ++it;
            continue;
        }
        falcon::log::line("the placement of %s cannot be read; nothing on its grid will be placed\n", it->set.c_str());
        for (const Kind& kind : it->kinds) kindNames_.erase(std::remove(kindNames_.begin(), kindNames_.end(), kind.name), kindNames_.end());
        it = groups_.erase(it);
    }
    groups_.erase(std::remove_if(groups_.begin(), groups_.end(), [](const Group& g) { return g.kinds.empty(); }), groups_.end());
    // A test aid: FALCON_STRUCTURE_DENSE divides the spacing of every grid, so a run that wants to look at a village or a monument
    // finds one near the spawn instead of crossing a thousand chunks. It changes where buildings land, so it is for screenshots only.
    if (const char* dense = std::getenv("FALCON_STRUCTURE_DENSE"); dense != nullptr) {
        const int divisor = std::max(1, std::atoi(dense));
        for (Group& group : groups_) {
            group.spacing = std::max(1, group.spacing / divisor);
            group.separation = std::min(group.separation, group.spacing - 1);
        }
    }
    falcon::log::line("structures: %zu kinds on %zu grids read from %s\n", kindNames_.size(), groups_.size(), root_.string().c_str());
}

// Where a structure may stand: the game's own structure file names it, either as a biome or, more often, as a tag of biomes.
std::vector<std::string> Structures::readBiomes(const std::string& structure) const {
    std::vector<std::string> names;
    const auto doc = readJson(root_ / "data" / "minecraft" / "worldgen" / "structure" / (structure + ".json"));
    if (!doc) return names;
    const auto biomes = doc->find("biomes");
    if (biomes == doc->end()) return names;
    const std::filesystem::path tagRoot = root_ / "data" / "minecraft" / "tags" / "worldgen" / "biome";
    const auto one = [&](const std::string& ref) {
        if (!ref.empty() && ref[0] == '#') {
            collectBiomes(tagRoot, ref, names, 0);
            return;
        }
        names.push_back(ref.rfind("minecraft:", 0) == 0 ? ref : "minecraft:" + ref);
    };
    if (biomes->is_string()) one(biomes->get<std::string>());
    else if (biomes->is_array()) {
        for (const auto& value : *biomes) {
            if (value.is_string()) one(value.get<std::string>());
        }
    }
    return names;
}

bool Structures::readSet(Group& group) const {
    const auto doc = readJson(root_ / "data" / "minecraft" / "worldgen" / "structure_set" / (group.set + ".json"));
    if (!doc) return false;
    const auto placement = doc->find("placement");
    if (placement == doc->end() || !placement->is_object()) return false;
    if (placement->value("type", std::string()) != "minecraft:random_spread") return false;
    group.salt = placement->value("salt", std::uint64_t{0});
    group.spacing = std::max(1, placement->value("spacing", 32));
    group.separation = std::clamp(placement->value("separation", 8), 0, group.spacing - 1);
    group.frequency = std::clamp(placement->value("frequency", 1.0f), 0.0f, 1.0f);
    return true;
}

bool Structures::Placer::biomeIs(int lx, int lz, const std::string& name) const {
    const int wx = ox + lx, wz = oz + lz;
    const auto id = self.generator_.biomeAt(wx, self.generator_.surfaceHeightAt(wx, wz), wz);
    return self.generator_.biomes().name(id) == name;
}

void Structures::roofEdge(Placer& at, int x0, int z0, int x1, int z1, int y, const char* stairName, Block fill) const {
    const Block north = registry_.parse(std::string(stairName) + "[facing=north]").value_or(fill);
    const Block south = registry_.parse(std::string(stairName) + "[facing=south]").value_or(fill);
    const Block west = registry_.parse(std::string(stairName) + "[facing=west]").value_or(fill);
    const Block east = registry_.parse(std::string(stairName) + "[facing=east]").value_or(fill);
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            const bool edgeZ = z == z0 || z == z1, edgeX = x == x0 || x == x1;
            if (!edgeZ && !edgeX) {
                at.put(x, y, z, fill);
                continue;
            }
            // A stair on the corner turns with the longer side of the roof, so a corner never shows its back.
            if (edgeZ) at.put(x, y, z, z == z0 ? north : south);
            else at.put(x, y, z, x == x0 ? west : east);
        }
    }
}

void Structures::Placer::put(int lx, int ly, int lz, Block block) const {
    const int x = ox + lx - chunkX * 16, z = oz + lz - chunkZ * 16;
    if (x < 0 || x > 15 || z < 0 || z > 15 || ly < kMinY || ly >= kMaxY) return;
    const_cast<Placer*>(this)->edits.push_back({static_cast<std::uint8_t>(x), static_cast<std::uint8_t>(z), static_cast<std::int16_t>(ly), block, false});
}

void Structures::Placer::clear(int lx, int ly, int lz) const {
    const int x = ox + lx - chunkX * 16, z = oz + lz - chunkZ * 16;
    if (x < 0 || x > 15 || z < 0 || z > 15 || ly < kMinY || ly >= kMaxY) return;
    const_cast<Placer*>(this)->edits.push_back({static_cast<std::uint8_t>(x), static_cast<std::uint8_t>(z), static_cast<std::int16_t>(ly), Block::Air, true});
}

void Structures::Placer::box(int x0, int y0, int z0, int x1, int y1, int z1, Block block) const {
    for (int y = std::min(y0, y1); y <= std::max(y0, y1); ++y) {
        for (int z = std::min(z0, z1); z <= std::max(z0, z1); ++z) {
            for (int x = std::min(x0, x1); x <= std::max(x0, x1); ++x) put(x, y, z, block);
        }
    }
}

void Structures::Placer::hollow(int x0, int y0, int z0, int x1, int y1, int z1) const {
    for (int y = std::min(y0, y1); y <= std::max(y0, y1); ++y) {
        for (int z = std::min(z0, z1); z <= std::max(z0, z1); ++z) {
            for (int x = std::min(x0, x1); x <= std::max(x0, x1); ++x) clear(x, y, z);
        }
    }
}

void Structures::Placer::post(int lx, int ly, int lz, Block block, int stopAboveGround) const {
    const int ground = groundAt(lx, lz) + stopAboveGround;
    for (int y = ly; y >= ground; --y) put(lx, y, lz, block);
}

// One rebuilt section for every section the building touched, lowest first.
void Structures::Placer::apply() {
    if (edits.empty()) return;
    std::sort(edits.begin(), edits.end(), [](const Edit& a, const Edit& b) { return sectionOf(a.y) < sectionOf(b.y); });
    std::size_t i = 0;
    while (i < edits.size()) {
        const int sy = sectionOf(edits[i].y);
        SectionBuilder builder;
        builder.load(chunk.sections[static_cast<std::size_t>(sy)]);
        for (; i < edits.size() && sectionOf(edits[i].y) == sy; ++i) {
            const Edit& e = edits[i];
            const int ly = (e.y - kMinY) & 15;
            if (e.air && self.registry_.isAir(builder.get(e.x, ly, e.z))) continue;
            builder.set(e.x, ly, e.z, e.block);
        }
        chunk.sections[static_cast<std::size_t>(sy)] = builder.build();
    }
}

int Structures::Placer::nextInt(int bound) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return bound > 0 ? static_cast<int>((rng >> 33) % static_cast<std::uint64_t>(bound)) : 0;
}

float Structures::Placer::nextFloat() {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return static_cast<float>((rng >> 40) & 0xFFFFFFu) / static_cast<float>(0x1000000);
}

void Structures::decorate(Chunk& chunk, int chunkX, int chunkZ) const {
    for (const Group& group : groups_) {
        int margin = 1;
        for (const Kind& kind : group.kinds) margin = std::max(margin, kind.radius / 16 + 1);
        const int range = std::max(1, group.spacing - group.separation);
        for (int cellX = floorDiv(chunkX - margin, group.spacing); cellX <= floorDiv(chunkX + margin, group.spacing); ++cellX) {
            for (int cellZ = floorDiv(chunkZ - margin, group.spacing); cellZ <= floorDiv(chunkZ + margin, group.spacing); ++cellZ) {
                const std::uint64_t h = mix64(static_cast<std::uint64_t>(seed_) ^ group.salt ^
                                              (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cellX)) * 341873128712ULL) ^
                                              (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cellZ)) * 132897987541ULL));
                const int sx = cellX * group.spacing + static_cast<int>(h % static_cast<std::uint64_t>(range));
                const int sz = cellZ * group.spacing + static_cast<int>((h >> 32) % static_cast<std::uint64_t>(range));
                if (std::abs(sx - chunkX) > margin || std::abs(sz - chunkZ) > margin) continue;
                // Whether this place holds anything at all: the game rolls the set's frequency before it builds.
                if (group.frequency < 1.0f) {
                    const float roll = static_cast<float>((mix64(h) >> 40) & 0xFFFFFFu) / static_cast<float>(0x1000000);
                    if (roll >= group.frequency) continue;
                }
                const int ox = sx * 16 + 8;
                const int oz = sz * 16 + 8;
                for (const Kind& kind : group.kinds) {
                    // What it stands on: dry land, the floor of the sea, a shore, or a depth in the stone.
                    int oy = 0;
                    if (kind.anchor == Anchor::Underground) {
                        oy = -30 + static_cast<int>(mix64(h ^ 0x51ED2701ULL) % 71);  // (anywhere of the stone the game's mines run through)
                    } else {
                        oy = generator_.surfaceHeightAt(ox, oz);
                        if (kind.anchor == Anchor::Surface && (oy < kSeaLevel - 2 || oy >= 200)) continue;
                        if (kind.anchor == Anchor::SeaFloor && (oy > kSeaLevel - 2 || oy <= kMinY + 8)) continue;
                        if (kind.anchor == Anchor::Beach && (oy < kSeaLevel - 4 || oy > kSeaLevel + 4)) continue;
                    }
                    // Every corner of the footprint has to be one of its biomes, so a village never straddles a border into the sea.
                    std::size_t inside = 0;
                    const int r = kind.radius;
                    for (const auto& [dx, dz] : {std::pair{-r, -r}, std::pair{r, -r}, std::pair{-r, r}, std::pair{r, r}, std::pair{0, 0}}) {
                        const auto id = generator_.biomeAt(ox + dx, generator_.surfaceHeightAt(ox + dx, oz + dz), oz + dz);
                        if (id < kind.allowed.size() && kind.allowed[id]) ++inside;
                    }
                    if (inside < 5) continue;
                    Placer at{*this, chunk, chunkX, chunkZ, ox, oy, oz, {}, mix64(h ^ (static_cast<std::uint64_t>(static_cast<std::uint32_t>(ox)) << 32) ^
                                                                                static_cast<std::uint64_t>(static_cast<std::uint32_t>(oz)))};
                    kind.build(*this, at);
                    if (at.edits.empty()) continue;  // (a building that found the site unfitting writes nothing)
                    at.apply();
                    if (std::getenv("FALCON_STRUCTURE_LOG") != nullptr) falcon::log::line("[structure] %s at %d %d %d\n", kind.name.c_str(), ox, oy, oz);
                    break;  // one building to a place: this is the structure whose biome this is, and the others keep off it
                }
            }
        }
    }
}

}  // namespace falcon
