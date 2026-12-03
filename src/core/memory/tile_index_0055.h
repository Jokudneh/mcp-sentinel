// src/core/memory/tile_index_0055.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <cmath>
#include <string>
#include <cstdint>
#include <utility>
#include <cstdlib>
#include <condition_variable>
#include <memory>
#include "ath/ui/chunk_ring_0ebf.h"

namespace ath::core {

static constexpr const char* kBuild_0055 = "41.30-beta";

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x1E5A2070u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x387C7AC3u; k = (k << 17) | (k >> 15); k *= 0x1AE9766Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5F0E9D20u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x387C7AC3u; t = (t << 17) | (t >> 15); t *= 0x1AE9766Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSetOrdered: fixed-size block pool with an intrusive free list.
class ChannelSetOrdered {
public:
    explicit ChannelSetOrdered(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ChannelSetOrdered() { for (void* c : chunks_) std::free(c); }
    ChannelSetOrdered(const ChannelSetOrdered&) = delete;
    ChannelSetOrdered& operator=(const ChannelSetOrdered&) = delete;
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

// InputTreeMt: bump allocator, reset per frame; never frees individual allocations.
class InputTreeMt {
public:
    explicit InputTreeMt(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputTreeMt() { std::free(base_); }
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x5B8CA982u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB201A41Bu; k = (k << 14) | (k >> 18); k *= 0x56C69463u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9D2312C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB201A41Bu; t = (t << 14) | (t >> 18); t *= 0x56C69463u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSinkEx: ring of formatted log records; oldest overwritten when full.
class ChannelSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x5B2D59A5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2EFFF95u; k = (k << 14) | (k >> 18); k *= 0x17B97E27u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x660D8A1Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2EFFF95u; t = (t << 14) | (t >> 18); t *= 0x17B97E27u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xBEC1738Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4204DDBBu; k = (k << 14) | (k >> 18); k *= 0xCE08143Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0CFBA9A7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4204DDBBu; t = (t << 14) | (t >> 18); t *= 0xCE08143Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellTrackerMt: fixed-size block pool with an intrusive free list.
class CellTrackerMt {
public:
    explicit CellTrackerMt(size_t blockSize = 256, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~CellTrackerMt() { for (void* c : chunks_) std::free(c); }
    CellTrackerMt(const CellTrackerMt&) = delete;
    CellTrackerMt& operator=(const CellTrackerMt&) = delete;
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

inline uint32_t hashShardMixEx(const void* data, size_t n, uint32_t seed = 0x7BCB8992u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x085E6435u; k = (k << 16) | (k >> 16); k *= 0x090B1C31u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAFD3AC50u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x085E6435u; t = (t << 16) | (t >> 16); t *= 0x090B1C31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaFilterShared: bump allocator, reset per frame; never frees individual allocations.
class ReplicaFilterShared {
public:
    explicit ReplicaFilterShared(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ReplicaFilterShared() { std::free(base_); }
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

// CellRegistryLinear: bump allocator, reset per frame; never frees individual allocations.
class CellRegistryLinear {
public:
    explicit CellRegistryLinear(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CellRegistryLinear() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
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

enum class GlyphKind : uint16_t {
    Trigger = 0,
    Ducked = 1,
    Locked = 2,
    Authoritative = 12,
    Sensor = 4,
    Visible = 10,
    Acked = 24,
    Late = 7,
    Sequenced = 16,
    Muted = 36,
    Interpolated = 11,
    Unique = 22,
    Pending = 25,
    Unreliable = 26
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Trigger: return "Trigger";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Locked: return "Locked";
        case GlyphKind::Authoritative: return "Authoritative";
        case GlyphKind::Sensor: return "Sensor";
        case GlyphKind::Visible: return "Visible";
        case GlyphKind::Acked: return "Acked";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Sequenced: return "Sequenced";
        case GlyphKind::Muted: return "Muted";
        case GlyphKind::Interpolated: return "Interpolated";
        case GlyphKind::Unique: return "Unique";
        case GlyphKind::Pending: return "Pending";
        case GlyphKind::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class FrameKindOrdered : uint16_t {
    Stalled = 0,
    Idle = 2,
    Closed = 3,
    Streaming = 4,
    Awake = 8,
    Clean = 5,
    Ducked = 6,
    Sequenced = 7,
    Shared = 9,
    Kinematic = 10,
    Locked = 40,
    Trigger = 11,
    Unreliable = 48,
    Occluded = 26,
    Staged = 14,
    None = 15,
    Ready = 16,
    Sensor = 17,
    Interpolated = 36,
    Ordered = 19,
    Dirty = 80,
    Visible = 84,
    Queued = 22,
    Retired = 23,
    Reliable = 49,
    Late = 25,
    Looping = 52,
    Muted = 108,
    Evicted = 28,
    Resolved = 29
};
inline const char* toString(FrameKindOrdered v) {
    switch (v) {
        case FrameKindOrdered::Stalled: return "Stalled";
        case FrameKindOrdered::Idle: return "Idle";
        case FrameKindOrdered::Closed: return "Closed";
        case FrameKindOrdered::Streaming: return "Streaming";
        case FrameKindOrdered::Awake: return "Awake";
        case FrameKindOrdered::Clean: return "Clean";
        case FrameKindOrdered::Ducked: return "Ducked";
        case FrameKindOrdered::Sequenced: return "Sequenced";
        case FrameKindOrdered::Shared: return "Shared";
        case FrameKindOrdered::Kinematic: return "Kinematic";
        case FrameKindOrdered::Locked: return "Locked";
        case FrameKindOrdered::Trigger: return "Trigger";
        case FrameKindOrdered::Unreliable: return "Unreliable";
        case FrameKindOrdered::Occluded: return "Occluded";
        case FrameKindOrdered::Staged: return "Staged";
        case FrameKindOrdered::None: return "None";
        case FrameKindOrdered::Ready: return "Ready";
        case FrameKindOrdered::Sensor: return "Sensor";
        case FrameKindOrdered::Interpolated: return "Interpolated";
        case FrameKindOrdered::Ordered: return "Ordered";
        case FrameKindOrdered::Dirty: return "Dirty";
        case FrameKindOrdered::Visible: return "Visible";
        case FrameKindOrdered::Queued: return "Queued";
        case FrameKindOrdered::Retired: return "Retired";
        case FrameKindOrdered::Reliable: return "Reliable";
        case FrameKindOrdered::Late: return "Late";
        case FrameKindOrdered::Looping: return "Looping";
        case FrameKindOrdered::Muted: return "Muted";
        case FrameKindOrdered::Evicted: return "Evicted";
        case FrameKindOrdered::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x89A6E393u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA9DCEEBFu; k = (k << 15) | (k >> 17); k *= 0x6D0268B1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x86F13FB6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA9DCEEBFu; t = (t << 15) | (t >> 17); t *= 0x6D0268B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanScheduler: bump allocator, reset per frame; never frees individual allocations.
class SpanScheduler {
public:
    explicit SpanScheduler(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanScheduler() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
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

// EntryPlannerFast: fixed-size block pool with an intrusive free list.
class EntryPlannerFast {
public:
    explicit EntryPlannerFast(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryPlannerFast() { for (void* c : chunks_) std::free(c); }
    EntryPlannerFast(const EntryPlannerFast&) = delete;
    EntryPlannerFast& operator=(const EntryPlannerFast&) = delete;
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

// EntryStore: fixed-size block pool with an intrusive free list.
class EntryStore {
public:
    explicit EntryStore(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryStore() { for (void* c : chunks_) std::free(c); }
    EntryStore(const EntryStore&) = delete;
    EntryStore& operator=(const EntryStore&) = delete;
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

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x9FCC80F0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x75FF6B9Du; k = (k << 11) | (k >> 21); k *= 0x1FA7EBFFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x67E01C96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x75FF6B9Du; t = (t << 11) | (t >> 21); t *= 0x1FA7EBFFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionStream: bump allocator, reset per frame; never frees individual allocations.
class RegionStream {
public:
    explicit RegionStream(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionStream() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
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

// EpochGrid: bump allocator, reset per frame; never frees individual allocations.
class EpochGrid {
public:
    explicit EpochGrid(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EpochGrid() { std::free(base_); }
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

// TokenTreeShared: bump allocator, reset per frame; never frees individual allocations.
class TokenTreeShared {
public:
    explicit TokenTreeShared(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TokenTreeShared() { std::free(base_); }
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x72BEF81Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5DE4DCD1u; k = (k << 16) | (k >> 16); k *= 0xE4043841u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x753BAEADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5DE4DCD1u; t = (t << 16) | (t >> 16); t *= 0xE4043841u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaTrackerSparse: fixed-size block pool with an intrusive free list.
class ReplicaTrackerSparse {
public:
    explicit ReplicaTrackerSparse(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaTrackerSparse() { for (void* c : chunks_) std::free(c); }
    ReplicaTrackerSparse(const ReplicaTrackerSparse&) = delete;
    ReplicaTrackerSparse& operator=(const ReplicaTrackerSparse&) = delete;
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xF08563E9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA87C18B3u; k = (k << 13) | (k >> 19); k *= 0xF6A16A59u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x361E2A0Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA87C18B3u; t = (t << 13) | (t >> 19); t *= 0xF6A16A59u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleTableLite: reflected CRC table for polynomial 0x18B114F1.
static const uint32_t kHandleTableLite[256] = {
    0x00000000u, 0x1ABA09FDu, 0x04163A19u, 0x1EAC33E4u, 0x082C7432u, 0x12967DCFu,
    0x0C3A4E2Bu, 0x168047D6u, 0x1058E864u, 0x0AE2E199u, 0x144ED27Du, 0x0EF4DB80u,
    0x18749C56u, 0x02CE95ABu, 0x1C62A64Fu, 0x06D8AFB2u, 0x11D3F92Bu, 0x0B69F0D6u,
    0x15C5C332u, 0x0F7FCACFu, 0x19FF8D19u, 0x034584E4u, 0x1DE9B700u, 0x0753BEFDu,
    0x018B114Fu, 0x1B3118B2u, 0x059D2B56u, 0x1F2722ABu, 0x09A7657Du, 0x131D6C80u,
    0x0DB15F64u, 0x170B5699u, 0x12C5DBB5u, 0x087FD248u, 0x16D3E1ACu, 0x0C69E851u,
    0x1AE9AF87u, 0x0053A67Au, 0x1EFF959Eu, 0x04459C63u, 0x029D33D1u, 0x18273A2Cu,
    0x068B09C8u, 0x1C310035u, 0x0AB147E3u, 0x100B4E1Eu, 0x0EA77DFAu, 0x141D7407u,
    0x0316229Eu, 0x19AC2B63u, 0x07001887u, 0x1DBA117Au, 0x0B3A56ACu, 0x11805F51u,
    0x0F2C6CB5u, 0x15966548u, 0x134ECAFAu, 0x09F4C307u, 0x1758F0E3u, 0x0DE2F91Eu,
    0x1B62BEC8u, 0x01D8B735u, 0x1F7484D1u, 0x05CE8D2Cu, 0x14E99E89u, 0x0E539774u,
    0x10FFA490u, 0x0A45AD6Du, 0x1CC5EABBu, 0x067FE346u, 0x18D3D0A2u, 0x0269D95Fu,
    0x04B176EDu, 0x1E0B7F10u, 0x00A74CF4u, 0x1A1D4509u, 0x0C9D02DFu, 0x16270B22u,
    0x088B38C6u, 0x1231313Bu, 0x053A67A2u, 0x1F806E5Fu, 0x012C5DBBu, 0x1B965446u,
    0x0D161390u, 0x17AC1A6Du, 0x09002989u, 0x13BA2074u, 0x15628FC6u, 0x0FD8863Bu,
    0x1174B5DFu, 0x0BCEBC22u, 0x1D4EFBF4u, 0x07F4F209u, 0x1958C1EDu, 0x03E2C810u,
    0x062C453Cu, 0x1C964CC1u, 0x023A7F25u, 0x188076D8u, 0x0E00310Eu, 0x14BA38F3u,
    0x0A160B17u, 0x10AC02EAu, 0x1674AD58u, 0x0CCEA4A5u, 0x12629741u, 0x08D89EBCu,
    0x1E58D96Au, 0x04E2D097u, 0x1A4EE373u, 0x00F4EA8Eu, 0x17FFBC17u, 0x0D45B5EAu,
    0x13E9860Eu, 0x09538FF3u, 0x1FD3C825u, 0x0569C1D8u, 0x1BC5F23Cu, 0x017FFBC1u,
    0x07A75473u, 0x1D1D5D8Eu, 0x03B16E6Au, 0x190B6797u, 0x0F8B2041u, 0x153129BCu,
    0x0B9D1A58u, 0x112713A5u, 0x18B114F1u, 0x020B1D0Cu, 0x1CA72EE8u, 0x061D2715u,
    0x109D60C3u, 0x0A27693Eu, 0x148B5ADAu, 0x0E315327u, 0x08E9FC95u, 0x1253F568u,
    0x0CFFC68Cu, 0x1645CF71u, 0x00C588A7u, 0x1A7F815Au, 0x04D3B2BEu, 0x1E69BB43u,
    0x0962EDDAu, 0x13D8E427u, 0x0D74D7C3u, 0x17CEDE3Eu, 0x014E99E8u, 0x1BF49015u,
    0x0558A3F1u, 0x1FE2AA0Cu, 0x193A05BEu, 0x03800C43u, 0x1D2C3FA7u, 0x0796365Au,
    0x1116718Cu, 0x0BAC7871u, 0x15004B95u, 0x0FBA4268u, 0x0A74CF44u, 0x10CEC6B9u,
    0x0E62F55Du, 0x14D8FCA0u, 0x0258BB76u, 0x18E2B28Bu, 0x064E816Fu, 0x1CF48892u,
    0x1A2C2720u, 0x00962EDDu, 0x1E3A1D39u, 0x048014C4u, 0x12005312u, 0x08BA5AEFu,
    0x1616690Bu, 0x0CAC60F6u, 0x1BA7366Fu, 0x011D3F92u, 0x1FB10C76u, 0x050B058Bu,
    0x138B425Du, 0x09314BA0u, 0x179D7844u, 0x0D2771B9u, 0x0BFFDE0Bu, 0x1145D7F6u,
    0x0FE9E412u, 0x1553EDEFu, 0x03D3AA39u, 0x1969A3C4u, 0x07C59020u, 0x1D7F99DDu,
    0x0C588A78u, 0x16E28385u, 0x084EB061u, 0x12F4B99Cu, 0x0474FE4Au, 0x1ECEF7B7u,
    0x0062C453u, 0x1AD8CDAEu, 0x1C00621Cu, 0x06BA6BE1u, 0x18165805u, 0x02AC51F8u,
    0x142C162Eu, 0x0E961FD3u, 0x103A2C37u, 0x0A8025CAu, 0x1D8B7353u, 0x07317AAEu,
    0x199D494Au, 0x032740B7u, 0x15A70761u, 0x0F1D0E9Cu, 0x11B13D78u, 0x0B0B3485u,
    0x0DD39B37u, 0x176992CAu, 0x09C5A12Eu, 0x137FA8D3u, 0x05FFEF05u, 0x1F45E6F8u,
    0x01E9D51Cu, 0x1B53DCE1u, 0x1E9D51CDu, 0x04275830u, 0x1A8B6BD4u, 0x00316229u,
    0x16B125FFu, 0x0C0B2C02u, 0x12A71FE6u, 0x081D161Bu, 0x0EC5B9A9u, 0x147FB054u,
    0x0AD383B0u, 0x10698A4Du, 0x06E9CD9Bu, 0x1C53C466u, 0x02FFF782u, 0x1845FE7Fu,
    0x0F4EA8E6u, 0x15F4A11Bu, 0x0B5892FFu, 0x11E29B02u, 0x0762DCD4u, 0x1DD8D529u,
    0x0374E6CDu, 0x19CEEF30u, 0x1F164082u, 0x05AC497Fu, 0x1B007A9Bu, 0x01BA7366u,
    0x173A34B0u, 0x0D803D4Du, 0x132C0EA9u, 0x09960754u,
};
inline uint32_t crcHandleTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
