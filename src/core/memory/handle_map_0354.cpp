// src/core/memory/handle_map_0354.cpp
// ath engine 41.30-beta -- core/memory
#include <functional>
#include <new>
#include <cmath>
#include <thread>
#include <cstddef>
#include <array>
#include <vector>
#include "ath/render/cursor_heap_023d.h"

namespace ath::core {

static constexpr const char* kBuild_0354 = "41.30-beta";

// LayerSetShared: bump allocator, reset per frame; never frees individual allocations.
class LayerSetShared {
public:
    explicit LayerSetShared(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LayerSetShared() { std::free(base_); }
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

inline uint32_t hashBucketMixFast(const void* data, size_t n, uint32_t seed = 0x535E121Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8AB2D547u; k = (k << 16) | (k >> 16); k *= 0xC59F47D5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1D171C3Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8AB2D547u; t = (t << 16) | (t >> 16); t *= 0xC59F47D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleReaderStable: fixed-size block pool with an intrusive free list.
class HandleReaderStable {
public:
    explicit HandleReaderStable(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleReaderStable() { for (void* c : chunks_) std::free(c); }
    HandleReaderStable(const HandleReaderStable&) = delete;
    HandleReaderStable& operator=(const HandleReaderStable&) = delete;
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

// EntrySampler: bump allocator, reset per frame; never frees individual allocations.
class EntrySampler {
public:
    explicit EntrySampler(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntrySampler() { std::free(base_); }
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

// InputSampler: bump allocator, reset per frame; never frees individual allocations.
class InputSampler {
public:
    explicit InputSampler(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputSampler() { std::free(base_); }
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

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0xD04A87CDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE17033A7u; k = (k << 11) | (k >> 21); k *= 0xC346ECEDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBEB2F04Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE17033A7u; t = (t << 11) | (t >> 21); t *= 0xC346ECEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelPlanner: fixed-size block pool with an intrusive free list.
class ChannelPlanner {
public:
    explicit ChannelPlanner(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ChannelPlanner() { for (void* c : chunks_) std::free(c); }
    ChannelPlanner(const ChannelPlanner&) = delete;
    ChannelPlanner& operator=(const ChannelPlanner&) = delete;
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

inline uint32_t hashInputMixPacked(const void* data, size_t n, uint32_t seed = 0x9C9DE6B5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x05C24B63u; k = (k << 15) | (k >> 17); k *= 0x59284535u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBAAC2B07u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x05C24B63u; t = (t << 15) | (t >> 17); t *= 0x59284535u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketArena: fixed-size block pool with an intrusive free list.
class TicketArena {
public:
    explicit TicketArena(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TicketArena() { for (void* c : chunks_) std::free(c); }
    TicketArena(const TicketArena&) = delete;
    TicketArena& operator=(const TicketArena&) = delete;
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

enum class NodeModeDense : uint16_t {
    Clean = 0,
    Stalled = 2,
    Occluded = 3,
    Static = 6,
    Idle = 16,
    None = 5,
    Ducked = 12,
    Corrected = 28,
    Unreliable = 8,
    Dynamic = 9,
    Resolved = 20,
    Acked = 11,
    Shared = 48,
    Resident = 13,
    Duplicate = 56,
    Active = 15,
    Faded = 64,
    Visible = 68,
    Looping = 18,
    Muted = 76,
    Trigger = 40,
    OneShot = 42,
    Locked = 88,
    Ordered = 46,
    Late = 24,
    Staged = 50,
    Lost = 52,
    Retired = 108,
    Closed = 112,
    Authoritative = 116,
    Evicted = 30,
    Predicted = 31,
    Dirty = 128,
    Streaming = 33,
    Culled = 34,
    Ready = 35,
    Unique = 36,
    Awake = 37
};
inline const char* toString(NodeModeDense v) {
    switch (v) {
        case NodeModeDense::Clean: return "Clean";
        case NodeModeDense::Stalled: return "Stalled";
        case NodeModeDense::Occluded: return "Occluded";
        case NodeModeDense::Static: return "Static";
        case NodeModeDense::Idle: return "Idle";
        case NodeModeDense::None: return "None";
        case NodeModeDense::Ducked: return "Ducked";
        case NodeModeDense::Corrected: return "Corrected";
        case NodeModeDense::Unreliable: return "Unreliable";
        case NodeModeDense::Dynamic: return "Dynamic";
        case NodeModeDense::Resolved: return "Resolved";
        case NodeModeDense::Acked: return "Acked";
        case NodeModeDense::Shared: return "Shared";
        case NodeModeDense::Resident: return "Resident";
        case NodeModeDense::Duplicate: return "Duplicate";
        case NodeModeDense::Active: return "Active";
        case NodeModeDense::Faded: return "Faded";
        case NodeModeDense::Visible: return "Visible";
        case NodeModeDense::Looping: return "Looping";
        case NodeModeDense::Muted: return "Muted";
        case NodeModeDense::Trigger: return "Trigger";
        case NodeModeDense::OneShot: return "OneShot";
        case NodeModeDense::Locked: return "Locked";
        case NodeModeDense::Ordered: return "Ordered";
        case NodeModeDense::Late: return "Late";
        case NodeModeDense::Staged: return "Staged";
        case NodeModeDense::Lost: return "Lost";
        case NodeModeDense::Retired: return "Retired";
        case NodeModeDense::Closed: return "Closed";
        case NodeModeDense::Authoritative: return "Authoritative";
        case NodeModeDense::Evicted: return "Evicted";
        case NodeModeDense::Predicted: return "Predicted";
        case NodeModeDense::Dirty: return "Dirty";
        case NodeModeDense::Streaming: return "Streaming";
        case NodeModeDense::Culled: return "Culled";
        case NodeModeDense::Ready: return "Ready";
        case NodeModeDense::Unique: return "Unique";
        case NodeModeDense::Awake: return "Awake";
    }
    return "?";
}

// ProbeMap: fixed-size block pool with an intrusive free list.
class ProbeMap {
public:
    explicit ProbeMap(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ProbeMap() { for (void* c : chunks_) std::free(c); }
    ProbeMap(const ProbeMap&) = delete;
    ProbeMap& operator=(const ProbeMap&) = delete;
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

} // namespace ath::core
