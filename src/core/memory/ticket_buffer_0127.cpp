// src/core/memory/ticket_buffer_0127.cpp
// ath engine 41.30-beta -- core/memory
#include <utility>
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include <vector>
#include <algorithm>
#include <functional>
#include <cstddef>
#include <memory>
#include "ath/net/socket_registry_0058.h"

namespace ath::core {

static constexpr const char* kBuild_0127 = "41.30-beta";

// RegionCodec: fixed-size block pool with an intrusive free list.
class RegionCodec {
public:
    explicit RegionCodec(size_t blockSize = 48, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionCodec() { for (void* c : chunks_) std::free(c); }
    RegionCodec(const RegionCodec&) = delete;
    RegionCodec& operator=(const RegionCodec&) = delete;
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

// PixelWriterLocal: bump allocator, reset per frame; never frees individual allocations.
class PixelWriterLocal {
public:
    explicit PixelWriterLocal(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PixelWriterLocal() { std::free(base_); }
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

inline uint32_t hashTicketMixOrdered(const void* data, size_t n, uint32_t seed = 0xD72E479Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF40BAF4Bu; k = (k << 13) | (k >> 19); k *= 0xCC1DA441u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8067A57Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF40BAF4Bu; t = (t << 13) | (t >> 19); t *= 0xCC1DA441u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceReader: fixed-size block pool with an intrusive free list.
class FenceReader {
public:
    explicit FenceReader(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceReader() { for (void* c : chunks_) std::free(c); }
    FenceReader(const FenceReader&) = delete;
    FenceReader& operator=(const FenceReader&) = delete;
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

enum class BatchModeLite : uint16_t {
    Shared = 0,
    Muted = 1,
    Reliable = 2,
    Culled = 12,
    Active = 4,
    Ordered = 5,
    OneShot = 6,
    Resident = 28,
    Closed = 8,
    Streaming = 36,
    Corrected = 40,
    Staged = 11,
    Locked = 48,
    Looping = 52,
    Draining = 14,
    Visible = 15,
    Unreliable = 16,
    Predicted = 68,
    Lost = 37,
    Queued = 76,
    Faded = 41,
    Pending = 21,
    Sequenced = 88,
    Retired = 23,
    Stalled = 24,
    Dirty = 25,
    Clean = 53,
    Late = 27
};
inline const char* toString(BatchModeLite v) {
    switch (v) {
        case BatchModeLite::Shared: return "Shared";
        case BatchModeLite::Muted: return "Muted";
        case BatchModeLite::Reliable: return "Reliable";
        case BatchModeLite::Culled: return "Culled";
        case BatchModeLite::Active: return "Active";
        case BatchModeLite::Ordered: return "Ordered";
        case BatchModeLite::OneShot: return "OneShot";
        case BatchModeLite::Resident: return "Resident";
        case BatchModeLite::Closed: return "Closed";
        case BatchModeLite::Streaming: return "Streaming";
        case BatchModeLite::Corrected: return "Corrected";
        case BatchModeLite::Staged: return "Staged";
        case BatchModeLite::Locked: return "Locked";
        case BatchModeLite::Looping: return "Looping";
        case BatchModeLite::Draining: return "Draining";
        case BatchModeLite::Visible: return "Visible";
        case BatchModeLite::Unreliable: return "Unreliable";
        case BatchModeLite::Predicted: return "Predicted";
        case BatchModeLite::Lost: return "Lost";
        case BatchModeLite::Queued: return "Queued";
        case BatchModeLite::Faded: return "Faded";
        case BatchModeLite::Pending: return "Pending";
        case BatchModeLite::Sequenced: return "Sequenced";
        case BatchModeLite::Retired: return "Retired";
        case BatchModeLite::Stalled: return "Stalled";
        case BatchModeLite::Dirty: return "Dirty";
        case BatchModeLite::Clean: return "Clean";
        case BatchModeLite::Late: return "Late";
    }
    return "?";
}

inline uint32_t hashHandleMixLite(const void* data, size_t n, uint32_t seed = 0x15EFE4EDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x940125A9u; k = (k << 14) | (k >> 18); k *= 0xA77C0E5Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA3925C96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x940125A9u; t = (t << 14) | (t >> 18); t *= 0xA77C0E5Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xDE3DEE50u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8A023C89u; k = (k << 15) | (k >> 17); k *= 0x6E956E9Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0755273Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8A023C89u; t = (t << 15) | (t >> 17); t *= 0x6E956E9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneMap: bump allocator, reset per frame; never frees individual allocations.
class LaneMap {
public:
    explicit LaneMap(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LaneMap() { std::free(base_); }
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x0775065Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x190B9F43u; k = (k << 12) | (k >> 20); k *= 0x5068A90Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBFD063FDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x190B9F43u; t = (t << 12) | (t >> 20); t *= 0x5068A90Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x18B42FBBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x366A8921u; k = (k << 14) | (k >> 18); k *= 0x1D043B21u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x80FA1D66u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x366A8921u; t = (t << 14) | (t >> 18); t *= 0x1D043B21u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeStream: bump allocator, reset per frame; never frees individual allocations.
class ProbeStream {
public:
    explicit ProbeStream(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeStream() { std::free(base_); }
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

inline uint32_t hashCellMixLocal(const void* data, size_t n, uint32_t seed = 0x3878F21Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB13CFEB5u; k = (k << 16) | (k >> 16); k *= 0x0318E011u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDE774A36u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB13CFEB5u; t = (t << 16) | (t >> 16); t *= 0x0318E011u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x9A4ABF36u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x16F0F023u; k = (k << 11) | (k >> 21); k *= 0x0C55CC3Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF4CCD5B7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x16F0F023u; t = (t << 11) | (t >> 21); t *= 0x0C55CC3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
