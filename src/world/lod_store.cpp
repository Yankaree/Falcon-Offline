#include "falcon/world/lod_store.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <system_error>
#include <vector>

namespace falcon::world {
namespace {

void putU32(std::string& out, std::uint32_t v) {
    const char bytes[4] = {static_cast<char>(v & 0xFFu), static_cast<char>((v >> 8) & 0xFFu), static_cast<char>((v >> 16) & 0xFFu), static_cast<char>((v >> 24) & 0xFFu)};
    out.append(bytes, 4);
}

std::uint32_t getU32(const char* p) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(p[0])) | (static_cast<std::uint32_t>(static_cast<unsigned char>(p[1])) << 8) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(p[2])) << 16) | (static_cast<std::uint32_t>(static_cast<unsigned char>(p[3])) << 24);
}

// A chunk coordinate and the chunk's place in its region: arithmetic shifts, so a negative coordinate lands in the region
// before 0, as it must.
constexpr int regionOfCoord(int chunk) { return chunk >> 4; }
constexpr int localOfCoord(int chunk) { return chunk & 15; }

}  // namespace

LodStore::RegionKey LodStore::regionOf(ChunkPos pos) { return RegionKey{regionOfCoord(pos.x), regionOfCoord(pos.z)}; }
int LodStore::localOf(ChunkPos pos) { return localOfCoord(pos.x) + kRegionChunks * localOfCoord(pos.z); }

std::filesystem::path LodStore::pathOf(const RegionKey& region) const {
    return directory_ / ("r." + std::to_string(region.x) + "." + std::to_string(region.z) + ".lod");
}

bool LodStore::open(const std::filesystem::path& worldDirectory, bool writable, std::string& error) {
    std::error_code ec;
    directory_ = worldDirectory / "lod";
    std::filesystem::create_directories(directory_, ec);
    if (ec) {
        error = "cannot make " + directory_.string() + ": " + ec.message();
        directory_.clear();
        return false;
    }
    writable_ = writable;
    trimFolder();
    return true;
}

void LodStore::trimFolder() const {
    if (!writable_ || directory_.empty()) return;
    std::error_code ec;
    struct Entry {
        std::filesystem::path path;
        std::uintmax_t size = 0;
        std::filesystem::file_time_type when{};
    };
    std::vector<Entry> files;
    std::uintmax_t total = 0;
    for (const auto& entry : std::filesystem::directory_iterator(directory_, ec)) {
        if (!entry.is_regular_file(ec) || entry.path().extension() != ".lod") continue;
        Entry file{entry.path(), entry.file_size(ec), entry.last_write_time(ec)};
        total += file.size;
        files.push_back(std::move(file));
    }
    if (total <= kMaxBytes) return;
    std::sort(files.begin(), files.end(), [](const Entry& a, const Entry& b) { return a.when < b.when; });
    for (const Entry& file : files) {
        if (total <= kMaxBytes) break;
        std::filesystem::remove(file.path, ec);
        total -= file.size;
    }
}

void LodStore::close() {
    while (auto region = takeRegion()) writeRegionFile(*region);
    trimFolder();
    dirty_.clear();
    directory_.clear();
    writable_ = false;
}

std::size_t LodStore::pendingChunks() const {
    std::size_t n = 0;
    for (const auto& [key, pending] : dirty_) n += pending.chunks.size();
    return n;
}

std::shared_ptr<const worldgen::LodChunkSummary> LodStore::read(ChunkPos pos) const {
    // A summary still waiting to be written is the newest one there is.
    const RegionKey region = regionOf(pos);
    const int local = localOf(pos);
    if (const auto it = dirty_.find(region); it != dirty_.end()) {
        const auto chunk = it->second.chunks.find(local);
        if (chunk != it->second.chunks.end()) {
            ++stats_.hits;
            return chunk->second;
        }
    }
    auto summary = readFromFile(region, local);
    if (summary) ++stats_.hits;
    return summary;
}

void LodStore::write(ChunkPos pos, std::shared_ptr<const worldgen::LodChunkSummary> summary) {
    if (!writable_ || !summary) return;
    ++stats_.writes;
    const RegionKey region = regionOf(pos);
    Pending& pending = dirty_[region];
    if (!pending.seeded) {  // first touch of this region since it was last written: take its file's entries with it
        seedFromFile(region, pending);
        pending.seeded = true;
    }
    pending.chunks[localOf(pos)] = std::move(summary);
}

std::optional<LodStore::RegionWrite> LodStore::takeRegion() {
    if (dirty_.empty()) return std::nullopt;
    auto it = dirty_.begin();
    const RegionKey region = it->first;
    std::map<int, std::shared_ptr<const worldgen::LodChunkSummary>> chunks = std::move(it->second.chunks);
    dirty_.erase(it);

    RegionWrite out;
    out.path = pathOf(region);
    out.chunks = static_cast<int>(chunks.size());
    putU32(out.bytes, kMagic);
    putU32(out.bytes, kFormat);
    putU32(out.bytes, kSummaryBytes);
    putU32(out.bytes, static_cast<std::uint32_t>(chunks.size()));
    // (the whole file at once, so the index slots below cannot be invalidated by a reallocation as the blobs are added)
    out.bytes.reserve(16 + chunks.size() * 12 + chunks.size() * static_cast<std::size_t>(kSummaryBytes));
    const std::size_t indexAt = out.bytes.size();
    out.bytes.append(chunks.size() * 12, '\0');
    std::size_t entry = 0;
    for (const auto& [local, summary] : chunks) {
        char* slot = out.bytes.data() + indexAt + entry * 12;
        const int localCopy = local;
        const std::uint32_t offset = static_cast<std::uint32_t>(out.bytes.size());
        const std::uint32_t length = kSummaryBytes;
        std::memcpy(slot, &localCopy, 4);
        std::memcpy(slot + 4, &offset, 4);
        std::memcpy(slot + 8, &length, 4);
        out.bytes.append(reinterpret_cast<const char*>(summary.get()), kSummaryBytes);
        ++entry;
    }
    ++stats_.regions;
    return out;
}

std::shared_ptr<const worldgen::LodChunkSummary> LodStore::readFromFile(const RegionKey& region, int local) const {
    if (directory_.empty()) return nullptr;
    std::ifstream file(pathOf(region), std::ios::binary);
    if (!file) return nullptr;
    ++stats_.reads;
    char header[16];
    if (!file.read(header, 16)) return nullptr;
    if (getU32(header) != kMagic || getU32(header + 4) != kFormat || getU32(header + 8) != kSummaryBytes) return nullptr;  // another format: not ours
    const std::uint32_t count = getU32(header + 12);
    if (count == 0 || count > static_cast<std::uint32_t>(kRegionChunks * kRegionChunks)) return nullptr;
    std::vector<char> index(static_cast<std::size_t>(count) * 12);
    if (!file.read(index.data(), static_cast<std::streamsize>(index.size()))) return nullptr;
    for (std::uint32_t i = 0; i < count; ++i) {
        const char* entry = index.data() + static_cast<std::size_t>(i) * 12;
        if (static_cast<int>(getU32(entry)) != local) continue;
        const std::uint32_t offset = getU32(entry + 4), length = getU32(entry + 8);
        if (length != kSummaryBytes) return nullptr;
        auto summary = std::make_shared<worldgen::LodChunkSummary>();
        file.seekg(static_cast<std::streamoff>(offset));
        if (!file.read(reinterpret_cast<char*>(summary.get()), static_cast<std::streamsize>(length))) return nullptr;
        return summary;
    }
    return nullptr;
}

std::vector<std::shared_ptr<const worldgen::LodChunkSummary>> LodStore::readRegionOf(ChunkPos pos, bool& hadFile) const {
    hadFile = false;
    std::vector<std::shared_ptr<const worldgen::LodChunkSummary>> out;
    const RegionKey region = regionOf(pos);
    if (directory_.empty()) return out;
    std::ifstream file(pathOf(region), std::ios::binary);
    if (!file) return out;
    ++stats_.reads;
    hadFile = true;
    char header[16];
    if (!file.read(header, 16)) return out;
    if (getU32(header) != kMagic || getU32(header + 4) != kFormat || getU32(header + 8) != kSummaryBytes) return out;
    const std::uint32_t count = std::min<std::uint32_t>(getU32(header + 12), kRegionChunks * kRegionChunks);
    if (count == 0) return out;
    std::vector<char> index(static_cast<std::size_t>(count) * 12);
    if (!file.read(index.data(), static_cast<std::streamsize>(index.size()))) return out;
    // The blobs in file order: one sequential read of the rest of the file, cut up in memory.
    const std::streamoff start = file.tellg();
    std::vector<char> blobs;
    {
        file.seekg(0, std::ios::end);
        const std::streamoff end = file.tellg();
        if (end <= start) return out;
        blobs.resize(static_cast<std::size_t>(end - start));
        file.seekg(start);
        if (!file.read(blobs.data(), static_cast<std::streamsize>(blobs.size()))) return out;
    }
    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const char* entry = index.data() + static_cast<std::size_t>(i) * 12;
        const std::uint32_t offset = getU32(entry + 4), length = getU32(entry + 8);
        const std::streamoff within = static_cast<std::streamoff>(offset) - start;  // (the offsets are file offsets; blobs holds the file from `start`)
        if (length != kSummaryBytes || within < 0 || within + kSummaryBytes > static_cast<std::streamoff>(blobs.size())) continue;
        auto summary = std::make_shared<worldgen::LodChunkSummary>();
        std::memcpy(summary.get(), blobs.data() + within, kSummaryBytes);
        out.push_back(std::move(summary));
        ++stats_.hits;
    }
    return out;
}

void LodStore::seedFromFile(const RegionKey& region, Pending& pending) const {
    if (directory_.empty()) return;
    std::ifstream file(pathOf(region), std::ios::binary);
    if (!file) return;
    ++stats_.reads;
    char header[16];
    if (!file.read(header, 16)) return;
    if (getU32(header) != kMagic || getU32(header + 4) != kFormat || getU32(header + 8) != kSummaryBytes) return;
    const std::uint32_t count = std::min<std::uint32_t>(getU32(header + 12), kRegionChunks * kRegionChunks);
    if (count == 0) return;
    std::vector<char> index(static_cast<std::size_t>(count) * 12);
    if (!file.read(index.data(), static_cast<std::streamsize>(index.size()))) return;
    for (std::uint32_t i = 0; i < count; ++i) {
        const char* entry = index.data() + static_cast<std::size_t>(i) * 12;
        const int local = static_cast<int>(getU32(entry));
        const std::uint32_t offset = getU32(entry + 4), length = getU32(entry + 8);
        if (length != kSummaryBytes) continue;
        auto summary = std::make_shared<worldgen::LodChunkSummary>();
        file.seekg(static_cast<std::streamoff>(offset));
        if (!file.read(reinterpret_cast<char*>(summary.get()), static_cast<std::streamsize>(length))) continue;
        pending.chunks[local] = std::move(summary);
    }
}

bool LodStore::writeRegionFile(const RegionWrite& region) {
    std::error_code ec;
    std::filesystem::path temporary = region.path;
    temporary += ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file) return false;
        file.write(region.bytes.data(), static_cast<std::streamsize>(region.bytes.size()));
        if (!file) return false;
    }
    std::filesystem::remove(region.path, ec);  // (a cache: a crash between the two costs this region's generation, nothing else)
    std::filesystem::rename(temporary, region.path, ec);
    if (ec) {
        std::filesystem::remove(temporary, ec);
        return false;
    }
    return true;
}

}  // namespace falcon::world
