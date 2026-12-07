#pragma once

#include <map>
#include <string>

namespace falcon {

// The game's game rules, each with the value a new world starts with (the game's own defaults; the numbers are
// the ones the game's GameRules class declares). Read by /gamerule, by the two Edit Game Rules screens (the one
// over a running world and the one of Create New World) and by the level.dat a new world is written with.
[[nodiscard]] const std::map<std::string, std::string>& defaultGameRules();

}  // namespace falcon