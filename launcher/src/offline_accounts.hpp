#pragma once

#include <filesystem>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace launcher {

// An offline profile: a name the player chose and a random UUID, kept locally so Falcon can start
// without a Microsoft account. Singleplayer works offline; multiplayer joins servers that run with
// online-mode=false, which see only the bare username.
struct OfflineAccount {
    std::string name;      // the player-chosen profile name
    std::string uuid;      // 32 hex digits, no dashes (random v4)
    std::int64_t createdAt = 0;  // seconds since the epoch when the profile was created
    std::int64_t lastUsed = 0;   // seconds since the epoch when it was last used to launch
};

// The offline accounts kept on disk (next to account.bin): a small JSON array, stored as a plaintext
// file with mode 0600 on POSIX (Linux and macOS) and default folder permissions on Windows. Offline
// profile data (name, UUID, timestamps) is not a credential — unlike the Microsoft refresh token in
// account.bin it does not need encryption, only filesystem-level protection from other users. A
// profile with an empty name or uuid is never stored.
std::vector<OfflineAccount> loadOfflineAccounts(const std::filesystem::path& file);
bool saveOfflineAccounts(const std::filesystem::path& file, const std::vector<OfflineAccount>& accounts);

// A freshly generated random UUID (32 hex digits, no dashes) for a new offline profile.
[[nodiscard]] std::string newOfflineUuid();

}  // namespace launcher
