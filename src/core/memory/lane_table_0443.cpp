// src/core/memory/lane_table_0443.cpp
// ath engine 41.30-beta -- core/memory
#include <thread>
#include <algorithm>
#include <memory>
#include <mutex>
#include <cstdint>
#include <vector>
#include <utility>
#include <condition_variable>
#include <atomic>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_0443 = "41.30-beta";

// VoiceMixer: fixed-size block pool with an intrusive free list.
class VoiceMixer {
public:
    explicit VoiceMixer(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceMixer() { for (void* c : chunks_) std::free(c); }
    VoiceMixer(const VoiceMixer&) = delete;
    VoiceMixer& operator=(const VoiceMixer&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

inline uint32_t hashPixelMixStable(const void* data, size_t n, uint32_t seed = 0xCD33C041u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE343F595u; k = (k << 13) | (k >> 19); k *= 0xF0ABF1C5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x582425DEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE343F595u; t = (t << 13) | (t >> 19); t *= 0xF0ABF1C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellModeLinear : uint16_t {
    Corrected = 0,
    Muted = 2,
    Staged = 3,
    None = 6,
    Kinematic = 4,
    Visible = 5,
    Stalled = 12,
    Ducked = 28,
    Awake = 8,
    Static = 9,
    Interpolated = 20,
    Predicted = 11,
    Queued = 13,
    Looping = 14,
    Locked = 15,
    Shared = 16,
    Resolved = 64
};
inline const char* toString(CellModeLinear v) {
    switch (v) {
        case CellModeLinear::Corrected: return "Corrected";
        case CellModeLinear::Muted: return "Muted";
        case CellModeLinear::Staged: return "Staged";
        case CellModeLinear::None: return "None";
        case CellModeLinear::Kinematic: return "Kinematic";
        case CellModeLinear::Visible: return "Visible";
        case CellModeLinear::Stalled: return "Stalled";
        case CellModeLinear::Ducked: return "Ducked";
        case CellModeLinear::Awake: return "Awake";
        case CellModeLinear::Static: return "Static";
        case CellModeLinear::Interpolated: return "Interpolated";
        case CellModeLinear::Predicted: return "Predicted";
        case CellModeLinear::Queued: return "Queued";
        case CellModeLinear::Looping: return "Looping";
        case CellModeLinear::Locked: return "Locked";
        case CellModeLinear::Shared: return "Shared";
        case CellModeLinear::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xFC3825FEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x82E1F3C9u; k = (k << 17) | (k >> 15); k *= 0x9D5F176Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0A92A1ECu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x82E1F3C9u; t = (t << 17) | (t >> 15); t *= 0x9D5F176Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMixMt(const void* data, size_t n, uint32_t seed = 0x12A23389u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1A3946Bu; k = (k << 12) | (k >> 20); k *= 0x70387FF5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB301F47Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1A3946Bu; t = (t << 12) | (t >> 20); t *= 0x70387FF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
