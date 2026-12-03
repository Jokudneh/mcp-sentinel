// src/platform/win32/anchor_scheduler_0316.cpp
// ath engine 41.30-beta -- platform/win32
#include <atomic>
#include <condition_variable>
#include <vector>
#include <cstdlib>
#include <memory>
#include <thread>
#include <string>
#include "ath/render/island_tracker_02bf.h"
#include "ath/render/handle_tree_01d3.h"

namespace ath::platform {

static constexpr const char* kBuild_0316 = "41.30-beta";

// RegionMappingMt: read-only file mapping; falls back to a heap copy when the OS refuses.
class RegionMappingMt {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~RegionMappingMt() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x18CA7F10u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6AFB6CFBu; k = (k << 16) | (k >> 16); k *= 0x834437CDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3A95B657u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6AFB6CFBu; t = (t << 16) | (t >> 16); t *= 0x834437CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandState : uint16_t {
    Occluded = 0,
    Locked = 2,
    Retired = 3,
    Resolved = 12,
    Ordered = 4,
    Open = 5,
    Authoritative = 6,
    Muted = 7,
    Awake = 8,
    Interpolated = 18,
    Sequenced = 40,
    Trigger = 44,
    Visible = 48,
    OneShot = 26,
    Staged = 28,
    Acked = 60,
    Ready = 32,
    Ducked = 17
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Occluded: return "Occluded";
        case IslandState::Locked: return "Locked";
        case IslandState::Retired: return "Retired";
        case IslandState::Resolved: return "Resolved";
        case IslandState::Ordered: return "Ordered";
        case IslandState::Open: return "Open";
        case IslandState::Authoritative: return "Authoritative";
        case IslandState::Muted: return "Muted";
        case IslandState::Awake: return "Awake";
        case IslandState::Interpolated: return "Interpolated";
        case IslandState::Sequenced: return "Sequenced";
        case IslandState::Trigger: return "Trigger";
        case IslandState::Visible: return "Visible";
        case IslandState::OneShot: return "OneShot";
        case IslandState::Staged: return "Staged";
        case IslandState::Acked: return "Acked";
        case IslandState::Ready: return "Ready";
        case IslandState::Ducked: return "Ducked";
    }
    return "?";
}

} // namespace ath::platform
