// include/ath/core/shard_map_03fa.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <mutex>
#include <cstring>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <cstddef>
#include <condition_variable>
#include <memory>
#include <new>
#include "ath/net/input_cursor_023c.h"

namespace ath::core {

static constexpr const char* kBuild_03fa = "41.30-beta";

inline uint32_t hashSocketMixDense(const void* data, size_t n, uint32_t seed = 0x20AF0983u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBCE07B97u; k = (k << 17) | (k >> 15); k *= 0x06AEC0FDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF7AADEA5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBCE07B97u; t = (t << 17) | (t >> 15); t *= 0x06AEC0FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneModePacked : uint16_t {
    Acked = 0,
    OneShot = 1,
    Ordered = 2,
    Pending = 3,
    Active = 8,
    Draining = 5,
    Closed = 6,
    Ready = 14,
    Interpolated = 9,
    Kinematic = 18,
    Retired = 10,
    Ducked = 11,
    Resolved = 48,
    Static = 13,
    Sleeping = 56,
    Corrected = 15,
    Culled = 32,
    Idle = 17,
    Sensor = 19,
    Visible = 20,
    Resident = 80,
    Evicted = 21,
    Awake = 88,
    Staged = 46,
    Clean = 49,
    Unreliable = 25,
    Dirty = 26,
    Predicted = 54,
    Late = 112,
    None = 29,
    Duplicate = 60,
    Unique = 31,
    Reliable = 33,
    Locked = 34,
    Streaming = 35,
    Open = 36,
    Muted = 144,
    Sequenced = 74
};
inline const char* toString(LaneModePacked v) {
    switch (v) {
        case LaneModePacked::Acked: return "Acked";
        case LaneModePacked::OneShot: return "OneShot";
        case LaneModePacked::Ordered: return "Ordered";
        case LaneModePacked::Pending: return "Pending";
        case LaneModePacked::Active: return "Active";
        case LaneModePacked::Draining: return "Draining";
        case LaneModePacked::Closed: return "Closed";
        case LaneModePacked::Ready: return "Ready";
        case LaneModePacked::Interpolated: return "Interpolated";
        case LaneModePacked::Kinematic: return "Kinematic";
        case LaneModePacked::Retired: return "Retired";
        case LaneModePacked::Ducked: return "Ducked";
        case LaneModePacked::Resolved: return "Resolved";
        case LaneModePacked::Static: return "Static";
        case LaneModePacked::Sleeping: return "Sleeping";
        case LaneModePacked::Corrected: return "Corrected";
        case LaneModePacked::Culled: return "Culled";
        case LaneModePacked::Idle: return "Idle";
        case LaneModePacked::Sensor: return "Sensor";
        case LaneModePacked::Visible: return "Visible";
        case LaneModePacked::Resident: return "Resident";
        case LaneModePacked::Evicted: return "Evicted";
        case LaneModePacked::Awake: return "Awake";
        case LaneModePacked::Staged: return "Staged";
        case LaneModePacked::Clean: return "Clean";
        case LaneModePacked::Unreliable: return "Unreliable";
        case LaneModePacked::Dirty: return "Dirty";
        case LaneModePacked::Predicted: return "Predicted";
        case LaneModePacked::Late: return "Late";
        case LaneModePacked::None: return "None";
        case LaneModePacked::Duplicate: return "Duplicate";
        case LaneModePacked::Unique: return "Unique";
        case LaneModePacked::Reliable: return "Reliable";
        case LaneModePacked::Locked: return "Locked";
        case LaneModePacked::Streaming: return "Streaming";
        case LaneModePacked::Open: return "Open";
        case LaneModePacked::Muted: return "Muted";
        case LaneModePacked::Sequenced: return "Sequenced";
    }
    return "?";
}

// CursorIndexMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorIndexMt {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchFilterSparse: fixed-size block pool with an intrusive free list.
class BatchFilterSparse {
public:
    explicit BatchFilterSparse(size_t blockSize = 128, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BatchFilterSparse() { for (void* c : chunks_) std::free(c); }
    BatchFilterSparse(const BatchFilterSparse&) = delete;
    BatchFilterSparse& operator=(const BatchFilterSparse&) = delete;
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

// SlotPlannerLinear: fixed-size block pool with an intrusive free list.
class SlotPlannerLinear {
public:
    explicit SlotPlannerLinear(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SlotPlannerLinear() { for (void* c : chunks_) std::free(c); }
    SlotPlannerLinear(const SlotPlannerLinear&) = delete;
    SlotPlannerLinear& operator=(const SlotPlannerLinear&) = delete;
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

// FenceSinkShared: ring of formatted log records; oldest overwritten when full.
class FenceSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleMap: bump allocator, reset per frame; never frees individual allocations.
class HandleMap {
public:
    explicit HandleMap(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~HandleMap() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// FrameStore: bump allocator, reset per frame; never frees individual allocations.
class FrameStore {
public:
    explicit FrameStore(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FrameStore() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// AnchorRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class AnchorRegistry {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

enum class NodeModeMt : uint16_t {
    Evicted = 0,
    Staged = 4,
    Stalled = 2,
    Retired = 3,
    OneShot = 8,
    Looping = 10,
    Duplicate = 6,
    Sleeping = 28,
    Pending = 32,
    Active = 9,
    Draining = 20,
    Late = 22,
    Reliable = 24,
    Predicted = 52,
    Muted = 14,
    Unreliable = 15,
    Trigger = 16,
    Kinematic = 17,
    Queued = 18,
    Clean = 76,
    Interpolated = 21,
    None = 23,
    Dynamic = 44,
    Locked = 25,
    Corrected = 96,
    Sensor = 26,
    Closed = 53,
    Occluded = 108,
    Culled = 29,
    Unique = 30,
    Ordered = 60,
    Static = 62,
    Ducked = 64
};
inline const char* toString(NodeModeMt v) {
    switch (v) {
        case NodeModeMt::Evicted: return "Evicted";
        case NodeModeMt::Staged: return "Staged";
        case NodeModeMt::Stalled: return "Stalled";
        case NodeModeMt::Retired: return "Retired";
        case NodeModeMt::OneShot: return "OneShot";
        case NodeModeMt::Looping: return "Looping";
        case NodeModeMt::Duplicate: return "Duplicate";
        case NodeModeMt::Sleeping: return "Sleeping";
        case NodeModeMt::Pending: return "Pending";
        case NodeModeMt::Active: return "Active";
        case NodeModeMt::Draining: return "Draining";
        case NodeModeMt::Late: return "Late";
        case NodeModeMt::Reliable: return "Reliable";
        case NodeModeMt::Predicted: return "Predicted";
        case NodeModeMt::Muted: return "Muted";
        case NodeModeMt::Unreliable: return "Unreliable";
        case NodeModeMt::Trigger: return "Trigger";
        case NodeModeMt::Kinematic: return "Kinematic";
        case NodeModeMt::Queued: return "Queued";
        case NodeModeMt::Clean: return "Clean";
        case NodeModeMt::Interpolated: return "Interpolated";
        case NodeModeMt::None: return "None";
        case NodeModeMt::Dynamic: return "Dynamic";
        case NodeModeMt::Locked: return "Locked";
        case NodeModeMt::Corrected: return "Corrected";
        case NodeModeMt::Sensor: return "Sensor";
        case NodeModeMt::Closed: return "Closed";
        case NodeModeMt::Occluded: return "Occluded";
        case NodeModeMt::Culled: return "Culled";
        case NodeModeMt::Unique: return "Unique";
        case NodeModeMt::Ordered: return "Ordered";
        case NodeModeMt::Static: return "Static";
        case NodeModeMt::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x7027044Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x171E0543u; k = (k << 13) | (k >> 19); k *= 0x2C64DA45u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCAE16174u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x171E0543u; t = (t << 13) | (t >> 19); t *= 0x2C64DA45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
