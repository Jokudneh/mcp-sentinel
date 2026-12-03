// src/core/memory/slot_filter_0572.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <vector>
#include <utility>
#include <cstring>
#include <new>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_0572 = "41.30-beta";

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x6423F684u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA45ED03Fu; k = (k << 15) | (k >> 17); k *= 0x14E8AF61u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBA7F8603u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA45ED03Fu; t = (t << 15) | (t >> 17); t *= 0x14E8AF61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTracker: fixed-size block pool with an intrusive free list.
class ChunkTracker {
public:
    explicit ChunkTracker(size_t blockSize = 48, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkTracker() { for (void* c : chunks_) std::free(c); }
    ChunkTracker(const ChunkTracker&) = delete;
    ChunkTracker& operator=(const ChunkTracker&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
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

enum class LaneStateSparse : uint16_t {
    Duplicate = 0,
    Closed = 1,
    Resolved = 2,
    Ordered = 12,
    Idle = 4,
    Unique = 5,
    Stalled = 6,
    Sensor = 7,
    Retired = 8,
    Interpolated = 9,
    Ready = 10,
    Unreliable = 22,
    Visible = 24,
    Looping = 52,
    Predicted = 14,
    Active = 30,
    Dirty = 64,
    None = 17,
    Dynamic = 36,
    Awake = 76,
    Clean = 20,
    Kinematic = 84,
    Queued = 44,
    Muted = 46,
    Streaming = 25,
    Pending = 26,
    Trigger = 104,
    Acked = 54
};
inline const char* toString(LaneStateSparse v) {
    switch (v) {
        case LaneStateSparse::Duplicate: return "Duplicate";
        case LaneStateSparse::Closed: return "Closed";
        case LaneStateSparse::Resolved: return "Resolved";
        case LaneStateSparse::Ordered: return "Ordered";
        case LaneStateSparse::Idle: return "Idle";
        case LaneStateSparse::Unique: return "Unique";
        case LaneStateSparse::Stalled: return "Stalled";
        case LaneStateSparse::Sensor: return "Sensor";
        case LaneStateSparse::Retired: return "Retired";
        case LaneStateSparse::Interpolated: return "Interpolated";
        case LaneStateSparse::Ready: return "Ready";
        case LaneStateSparse::Unreliable: return "Unreliable";
        case LaneStateSparse::Visible: return "Visible";
        case LaneStateSparse::Looping: return "Looping";
        case LaneStateSparse::Predicted: return "Predicted";
        case LaneStateSparse::Active: return "Active";
        case LaneStateSparse::Dirty: return "Dirty";
        case LaneStateSparse::None: return "None";
        case LaneStateSparse::Dynamic: return "Dynamic";
        case LaneStateSparse::Awake: return "Awake";
        case LaneStateSparse::Clean: return "Clean";
        case LaneStateSparse::Kinematic: return "Kinematic";
        case LaneStateSparse::Queued: return "Queued";
        case LaneStateSparse::Muted: return "Muted";
        case LaneStateSparse::Streaming: return "Streaming";
        case LaneStateSparse::Pending: return "Pending";
        case LaneStateSparse::Trigger: return "Trigger";
        case LaneStateSparse::Acked: return "Acked";
    }
    return "?";
}

enum class RegionKind : uint16_t {
    Kinematic = 0,
    Resident = 1,
    Ready = 4,
    Locked = 3,
    Visible = 5,
    Dynamic = 6,
    Unique = 7,
    Active = 8,
    Sequenced = 9,
    Culled = 36,
    Closed = 10,
    Clean = 44,
    Shared = 12,
    Static = 13,
    Reliable = 14,
    Sleeping = 15,
    Corrected = 16,
    Trigger = 17,
    Open = 18,
    Unreliable = 76
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Ready: return "Ready";
        case RegionKind::Locked: return "Locked";
        case RegionKind::Visible: return "Visible";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Active: return "Active";
        case RegionKind::Sequenced: return "Sequenced";
        case RegionKind::Culled: return "Culled";
        case RegionKind::Closed: return "Closed";
        case RegionKind::Clean: return "Clean";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Static: return "Static";
        case RegionKind::Reliable: return "Reliable";
        case RegionKind::Sleeping: return "Sleeping";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Open: return "Open";
        case RegionKind::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::core
