#pragma once

// Falcon's data tables are downloaded from the release and checked against a SHA-256
// digest compiled into the launcher. The digest is the trust anchor: the launcher does
// not fetch a checksum or signature from the same server as the ZIP.
namespace launcher {

inline constexpr const char* kDataTablesUrl = "https://github.com/itarqos5/Falcon/releases/download/v1.2.0/falcon-data-26.3.zip";
inline constexpr const char* kDataTablesSha256 = "e32757140d4974aa622a0505c5db377d2244685cc202f3fe1de5cad5e9e91309";
inline constexpr unsigned long long kDataTablesSize = 2438730;

// No detached signature is published with this release. Keep both values empty so
// installTables relies on the pinned SHA-256 above instead of requesting a nonexistent .sig.
inline constexpr const char* kDataTablesSigUrl = "";
inline constexpr const char* kDataTablesPublicKeyBase64 = "";

}  // namespace launcher
