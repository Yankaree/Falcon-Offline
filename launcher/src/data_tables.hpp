#pragma once

// Where the launcher downloads Falcon's data tables from, and the SHA-256 the zip must have. Written by tools/make_data_tables.ps1 when a release is made (it zips the tables, takes their
// hash and puts it here); the launcher refuses a zip that does not match. Alongside the zip goes a detached Ed25519 signature (.sig), which the launcher verifies with the public key
// below: a ZIP whose checksum matches but whose signature does not is rejected as tampered, even if an attacker can serve a ZIP with a matching hash.
// The public key is base64-encoded (32 raw bytes = 44 base64 chars with padding). Replace it with the real release key before signing any release.
namespace launcher {

inline constexpr const char* kDataTablesUrl = "https://github.com/itarqos5/Falcon/releases/download/v1.2.0/falcon-data-26.3.zip";
inline constexpr const char* kDataTablesSha256 = "e32757140d4974aa622a0505c5db377d2244685cc202f3fe1de5cad5e9e91309";
inline constexpr unsigned long long kDataTablesSize = 2438730;
// Detached Ed25519 signature of the zip, downloaded next to it.
inline constexpr const char* kDataTablesSigUrl = "https://github.com/itarqos5/Falcon/releases/download/v1.2.0/falcon-data-26.3.zip.sig";
// Placeholder Ed25519 public key (base64). Not a real key: releases must generate a key pair and put the public key here, then sign the zip with the private key.
inline constexpr const char* kDataTablesPublicKeyBase64 = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=";  // 32 zero bytes, base64

}  // namespace launcher
