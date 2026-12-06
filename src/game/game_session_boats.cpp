#include "falcon/game/game_session.hpp"
#include "game_session_internal.hpp"
#include "falcon/util/log.hpp"

#include <algorithm>
#include <cmath>

// GameSession: boats put down in a world of this computer. BoatItem.use puts one on the water, ice or ground the player looks
// at; a right click on one boards it; the first rider (the player) steers it with AbstractBoat's own motion (src/world/boat.cpp),
// including the slide a boat keeps on ice; and it is saved with the dimension it is in.

namespace falcon {

using namespace session;

namespace {

bool isBoatItem(const std::string& name) {
    return name.size() > 5 && (name.compare(name.size() - 5, 5, "_boat") == 0 || name.compare(name.size() - 5, 5, "_raft") == 0);
}

bool isRaft(const std::string& name) { return name.size() >= 5 && name.compare(name.size() - 5, 5, "_raft") == 0; }

float wrapYaw(float degrees) {
    float d = std::fmod(degrees, 360.0f);
    if (d >= 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return d;
}

// Where the line from `origin` along `direction` first enters `box`, within `reach` (a slab test). False when it misses.
bool rayEntersAabb(const std::array<double, 3>& origin, const std::array<double, 3>& direction, const Aabb& box, double reach, double& distance) {
    double tMin = 0.0, tMax = reach;
    for (int a = 0; a < 3; ++a) {
        const double o = origin[static_cast<std::size_t>(a)], d = direction[static_cast<std::size_t>(a)];
        const double lo = box.min(a), hi = box.max(a);
        if (std::abs(d) < 1.0e-12) {
            if (o < lo || o > hi) return false;
            continue;
        }
        double t1 = (lo - o) / d, t2 = (hi - o) / d;
        if (t1 > t2) std::swap(t1, t2);
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        if (tMin > tMax) return false;
    }
    if (tMin < 0.0 || tMin > reach) return false;
    distance = tMin;
    return true;
}

}  // namespace

// BoatItem.use: the place the player looks at, on the surface of water (ClipContext.Fluid.ANY stops there) or the face of a block.
bool GameSession::placeBoat(ItemStack& stack) {
    if (remote_ || stack.isEmpty() || !isBoatItem(stack.type().name)) return false;
    const auto look = Look{player_.yaw, player_.pitch}.forward();
    const std::array<double, 3> eye = player_.eyePosition(partialTick_);
    const double reach = kReach;
    const double blockDistance = target_ ? target_->distance : 1.0e9;
    double hitX = 0.0, hitY = 0.0, hitZ = 0.0;
    bool found = false;
    // Water stops the ray too, at the fluid's surface. (The block ray ignores liquids, so this walks the same line up to the block.)
    const double to = std::min(reach, blockDistance);
    for (double t = 0.0; t <= to; t += 0.02) {
        const double px = eye[0] + look[0] * t, py = eye[1] + look[1] * t, pz = eye[2] + look[2] * t;
        const int bx = static_cast<int>(std::floor(px)), by = static_cast<int>(std::floor(py)), bz = static_cast<int>(std::floor(pz));
        double surface = 0.0;
        if (boatWaterSurfaceAt(renderer_.level(), bx, by, bz, surface)) {
            hitX = px;
            hitY = surface;
            hitZ = pz;
            found = true;
            break;
        }
    }
    if (!found) {
        if (!target_) return false;
        hitX = eye[0] + look[0] * target_->distance;
        hitY = eye[1] + look[1] * target_->distance;
        hitZ = eye[2] + look[2] * target_->distance;
        if (target_->face == kUp) hitY = static_cast<double>(target_->y) + 1.0;  // standing on the top of the block it was aimed at
    }
    BoatBody boat;
    boat.x = hitX;
    boat.y = hitY;
    boat.z = hitZ;
    boat.yaw = player_.yaw;
    if (boat.collides(renderer_.level())) return false;
    LocalBoat placed;
    placed.body = boat;
    placed.type = stack.type().name;
    placed.id = nextBoatId_++;
    placed.xo = boat.x;
    placed.yo = boat.y;
    placed.zo = boat.z;
    placed.yawo = boat.yaw;
    localBoats_.push_back(placed);
    if (!creative()) {
        stack.shrink(1);
        if (stack.isEmpty()) stack = ItemStack();
    }
    return true;
}

int GameSession::localBoatUnderCrosshair(const std::array<double, 3>& eye, const std::array<double, 3>& look, double maxDistance, double* distance) const {
    int best = -1;
    double bestDistance = maxDistance;
    for (const LocalBoat& boat : localBoats_) {
        double hit = 0.0;
        if (rayEntersAabb(eye, look, boat.body.boundingBox(), maxDistance, hit) && hit < bestDistance) {
            bestDistance = hit;
            best = boat.id;
        }
    }
    if (best >= 0 && distance != nullptr) *distance = bestDistance;
    return best;
}

GameSession::LocalBoat* GameSession::localBoat(int id) {
    for (LocalBoat& boat : localBoats_) {
        if (boat.id == id) return &boat;
    }
    return nullptr;
}

void GameSession::boardLocalBoat(int id) {
    LocalBoat* boat = localBoat(id);
    if (boat == nullptr) return;
    stopUsingItem();
    if (usingSpyglass_) stopUsingSpyglass();
    ridingBoatId_ = id;
    ridingEntity_ = -1;
    player_.yaw = player_.yawO = boat->body.yaw;
    const std::array<double, 3> seat = boat->body.seat(isRaft(boat->type), 0, 1);
    player_.setPosition(seat[0], seat[1], seat[2]);
    player_.xo = player_.x;
    player_.yo = player_.y;
    player_.zo = player_.z;
    player_.yawO = player_.yaw;
    player_.pitchO = player_.pitch;
    player_.vx = player_.vy = player_.vz = 0.0;
    player_.fallDistance = 0.0;
    if (physics_) physics_->reset();
}

void GameSession::dismountLocalBoat() {
    LocalBoat* boat = localBoat(ridingBoatId_);
    ridingBoatId_ = -1;
    if (boat != nullptr) {
        // Entity.stopRiding puts the rider out at the vehicle's own place (a little above the boat's floor).
        player_.setPosition(boat->body.x, boat->body.y + static_cast<double>(BoatBody::kHeight), boat->body.z);
        player_.xo = player_.x;
        player_.yo = player_.y;
        player_.zo = player_.z;
    }
    player_.vx = player_.vy = player_.vz = 0.0;
    player_.fallDistance = 0.0;
    if (physics_) physics_->reset();
}

// Player.attack on a boat: the blow's damage counts ten times (VehicleEntity.hurtServer); past 40 the boat breaks. A creative
// player's blow breaks it at once, and the broken boat puts itself down as an item (VehicleEntity.destroy).
void GameSession::attackLocalBoat(int id) {
    LocalBoat* boat = localBoat(id);
    if (boat == nullptr) return;
    const Blow blow = blowDamage();
    const bool strong = blow.strength > 0.9f;
    const std::string sound = blow.crit ? "entity.player.attack.crit" : strong ? (player_.sprinting ? "entity.player.attack.knockback" : "entity.player.attack.strong") : "entity.player.attack.weak";
    playWorldSound(sound, SoundSource::Players, 1.0f, 1.0f);
    causeExhaustion(0.1f);
    boat->body.hurt(blow.damage);
    if (creative()) {
        destroyLocalBoat(id, false);  // (an instabuild blow discards it: no drop)
    } else if (boat->body.damage > 40.0f) {
        destroyLocalBoat(id, true);
    }
}

void GameSession::destroyLocalBoat(int id, bool dropItem) {
    for (auto it = localBoats_.begin(); it != localBoats_.end(); ++it) {
        if (it->id != id) continue;
        if (ridingBoatId_ == id) dismountLocalBoat();
        if (dropItem && gameRuleOn("entity_drops")) {
            if (const auto item = itemRegistry().find(it->type); item && *item != Item::Air) {
                itemEntities_.spawn(ItemStack(*item, 1), it->body.x, it->body.y + static_cast<double>(BoatBody::kHeight) * 0.5, it->body.z, 0.0, 0.0, 0.0, 10,
                                    randomFloat() * 6.2831855f);
            }
        }
        localBoats_.erase(it);
        return;
    }
}

// FALCON_TEST_BOATS: a boat put down in front of the player, for a scripted look at it (a test aid, as FALCON_TEST_MOBS is).
bool GameSession::spawnTestBoat(const std::string& type) {
    if (remote_ || !isBoatItem(type)) return false;
    const auto look = Look{player_.yaw, 0.0f}.forward();
    LocalBoat placed;
    placed.type = type;
    placed.body.x = player_.x + look[0] * 2.5;
    placed.body.y = player_.y;
    placed.body.z = player_.z + look[2] * 2.5;
    placed.body.yaw = player_.yaw;
    placed.id = nextBoatId_++;
    placed.xo = placed.body.x;
    placed.yo = placed.body.y;
    placed.zo = placed.body.z;
    placed.yawo = placed.body.yaw;
    localBoats_.push_back(placed);
    falcon::log::line("FALCON_TEST_BOATS: %s at %.1f %.1f %.1f\n", type.c_str(), placed.body.x, placed.body.y, placed.body.z);  // (a test aid says where it put it)
    return true;
}

// Every boat in a loaded chunk ticks, as the game ticks the entities it has in them; the one the player steers takes their keys.
void GameSession::tickLocalBoats(const BoatInput& ridden, bool steering) {
    if (localBoats_.empty()) return;
    const Level& level = renderer_.level();
    for (LocalBoat& boat : localBoats_) {
        const ChunkPos pos{chunkOf(static_cast<int>(std::floor(boat.body.x))), chunkOf(static_cast<int>(std::floor(boat.body.z)))};
        if (level.chunk(pos) == nullptr) continue;  // out of range: a boat that is not loaded does not move
        boat.xo = boat.body.x;
        boat.yo = boat.body.y;
        boat.zo = boat.body.z;
        boat.yawo = boat.body.yaw;
        const bool driven = steering && boat.id == ridingBoatId_;
        boat.body.tick(level, driven ? ridden : BoatInput{});
        if (boat.body.paddleLeft || boat.body.paddleRight) {
            if (++boat.paddleSoundTicks >= 6) {
                boat.paddleSoundTicks = 0;
                const std::array<double, 3> at = {boat.body.x, boat.body.y, boat.body.z};
                const bool water = boat.body.status() == BoatStatus::InWater;
                playWorldSound(water ? "entity.boat.paddle_water" : "entity.boat.paddle_land", SoundSource::Neutral, 1.0f,
                               0.9f + randomFloat() * 0.2f, &at);
            }
        } else {
            boat.paddleSoundTicks = 0;
        }
    }
}

void GameSession::renderLocalBoats(const std::array<double, 3>& camPos) {
    if (remote_ || !mobs_ || localBoats_.empty()) return;
    const Matrix4f viewProj = renderer_.viewProjection();
    const float partial = static_cast<float>(partialTick_);
    const double maxDist = static_cast<double>(renderDistance()) * 16.0;
    const double maxDistSq = maxDist * maxDist;
    const float fogEnd = static_cast<float>(renderDistance()) * 16.0f;
    const std::array<float, 3> fogColor = renderer_.fogColor();
    const std::array<float, 2> fogRange = renderer_.fogRange(fogEnd);
    const auto envFog = renderer_.envFog();
    for (const LocalBoat& boat : localBoats_) {
        if (!MobRenderer::supports(boat.type)) continue;
        const int cx = chunkOf(static_cast<int>(std::floor(boat.body.x)));
        const int cz = chunkOf(static_cast<int>(std::floor(boat.body.z)));
        if (!renderer_.isChunkVisible(cx, cz)) continue;
        const double dx = boat.body.x - camPos[0], dz = boat.body.z - camPos[2];
        if (dx * dx + dz * dz > maxDistSq) continue;
        MobPose pose;
        pose.position = {boat.xo + (boat.body.x - boat.xo) * partialTick_, boat.yo + (boat.body.y - boat.yo) * partialTick_,
                         boat.zo + (boat.body.z - boat.zo) * partialTick_};
        pose.bodyYaw = boat.yawo + wrapYaw(boat.body.yaw - boat.yawo) * partial;
        pose.paddleRowing[0] = boat.body.rowingTime(0, partial);
        pose.paddleRowing[1] = boat.body.rowingTime(1, partial);
        // AbstractBoatRenderer: while a blow's shake lasts the boat rocks about its length, a little more the more damage it has taken.
        const float hurt = static_cast<float>(boat.body.hurtTime) - partial;
        const float damageTime = std::max(boat.body.damage - partial, 0.0f);
        pose.boatShake = hurt > 0.0f ? std::sin(hurt) * hurt * damageTime / 10.0f * static_cast<float>(boat.body.hurtDir) : 0.0f;
        int sky = 15, block = 0;
        renderer_.lightAtWithCarried(static_cast<int>(std::floor(pose.position[0])), static_cast<int>(std::floor(pose.position[1] + 0.5)),
                                     static_cast<int>(std::floor(pose.position[2])), sky, block);
        pose.light = entityLightColor(sky, block, static_cast<float>(services_.options.gamma));
        mobs_->render(viewProj, camPos, boat.type, pose, fogColor, fogRange, envFog);
    }
}

std::vector<SavedBoat> GameSession::savedBoats() const {
    std::vector<SavedBoat> out;
    out.reserve(localBoats_.size());
    for (const LocalBoat& boat : localBoats_) {
        SavedBoat b;
        b.type = boat.type;
        b.x = boat.body.x;
        b.y = boat.body.y;
        b.z = boat.body.z;
        b.yaw = boat.body.yaw;
        b.vx = boat.body.vx;
        b.vy = boat.body.vy;
        b.vz = boat.body.vz;
        b.deltaRotation = boat.body.deltaRotation;
        out.push_back(std::move(b));
    }
    return out;
}

void GameSession::loadBoats(const std::vector<SavedBoat>& boats) {
    localBoats_.clear();
    ridingBoatId_ = -1;
    nextBoatId_ = 1;
    for (const SavedBoat& saved : boats) {
        if (!isBoatItem(saved.type)) continue;
        LocalBoat boat;
        boat.body.x = saved.x;
        boat.body.y = saved.y;
        boat.body.z = saved.z;
        boat.body.yaw = saved.yaw;
        boat.body.vx = saved.vx;
        boat.body.vy = saved.vy;
        boat.body.vz = saved.vz;
        boat.body.deltaRotation = saved.deltaRotation;
        boat.type = saved.type;
        boat.id = nextBoatId_++;
        boat.xo = boat.body.x;
        boat.yo = boat.body.y;
        boat.zo = boat.body.z;
        boat.yawo = boat.body.yaw;
        localBoats_.push_back(std::move(boat));
    }
}

}  // namespace falcon
