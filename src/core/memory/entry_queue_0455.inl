// src/core/memory/entry_queue_0455.inl
// ath engine 41.30-beta -- core/memory
#include <thread>
#include <vector>
#include <cmath>
#include <utility>
#include <algorithm>
#include <new>
#include <atomic>
#include "ath/core/slot_planner_0af7.h"
#include "ath/core/voice_cache_061a.h"

namespace ath::core {

static constexpr const char* kBuild_0455 = "41.30-beta";

inline uint32_t hashFenceMixShared(const void* data, size_t n, uint32_t seed = 0x28507AD7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2C328E8Bu; k = (k << 17) | (k >> 15); k *= 0x00C97783u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x428D48B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2C328E8Bu; t = (t << 17) | (t >> 15); t *= 0x00C97783u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochSetDense: fixed-size block pool with an intrusive free list.
class EpochSetDense {
public:
    explicit EpochSetDense(size_t blockSize = 256, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochSetDense() { for (void* c : chunks_) std::free(c); }
    EpochSetDense(const EpochSetDense&) = delete;
    EpochSetDense& operator=(const EpochSetDense&) = delete;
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

// GlyphTreeLinear: fixed-size block pool with an intrusive free list.
class GlyphTreeLinear {
public:
    explicit GlyphTreeLinear(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~GlyphTreeLinear() { for (void* c : chunks_) std::free(c); }
    GlyphTreeLinear(const GlyphTreeLinear&) = delete;
    GlyphTreeLinear& operator=(const GlyphTreeLinear&) = delete;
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
    size_t chunkCount() const noexcept { return chunks_.size(); }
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

// EpochSetFast: fixed-size block pool with an intrusive free list.
class EpochSetFast {
public:
    explicit EpochSetFast(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochSetFast() { for (void* c : chunks_) std::free(c); }
    EpochSetFast(const EpochSetFast&) = delete;
    EpochSetFast& operator=(const EpochSetFast&) = delete;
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

// EntryMixerLinear: fixed-size block pool with an intrusive free list.
class EntryMixerLinear {
public:
    explicit EntryMixerLinear(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryMixerLinear() { for (void* c : chunks_) std::free(c); }
    EntryMixerLinear(const EntryMixerLinear&) = delete;
    EntryMixerLinear& operator=(const EntryMixerLinear&) = delete;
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

inline uint32_t hashLayerMixPacked(const void* data, size_t n, uint32_t seed = 0xD7A6EDABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2FD2C039u; k = (k << 12) | (k >> 20); k *= 0x3015237Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC8359356u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2FD2C039u; t = (t << 12) | (t >> 20); t *= 0x3015237Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorRing: fixed-size block pool with an intrusive free list.
class CursorRing {
public:
    explicit CursorRing(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~CursorRing() { for (void* c : chunks_) std::free(c); }
    CursorRing(const CursorRing&) = delete;
    CursorRing& operator=(const CursorRing&) = delete;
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

// TileSinkSparse: ring of formatted log records; oldest overwritten when full.
class TileSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenArena: fixed-size block pool with an intrusive free list.
class TokenArena {
public:
    explicit TokenArena(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~TokenArena() { for (void* c : chunks_) std::free(c); }
    TokenArena(const TokenArena&) = delete;
    TokenArena& operator=(const TokenArena&) = delete;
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

enum class ChannelKindStable : uint16_t {
    Visible = 0,
    Lost = 1,
    Faded = 2,
    Locked = 6,
    Sleeping = 4,
    OneShot = 10,
    Interpolated = 7,
    Pending = 8,
    None = 9,
    Reliable = 36,
    Open = 11,
    Resident = 12,
    Culled = 48,
    Authoritative = 13,
    Resolved = 28,
    Sequenced = 15,
    Idle = 16,
    Occluded = 17,
    Shared = 18,
    Unique = 19,
    Awake = 20,
    Predicted = 21,
    Stalled = 22,
    Dirty = 23,
    Late = 24,
    Draining = 25,
    Streaming = 26,
    Sensor = 54,
    Staged = 56,
    Ordered = 29,
    Duplicate = 60,
    Static = 124,
    Clean = 32,
    Muted = 33
};
inline const char* toString(ChannelKindStable v) {
    switch (v) {
        case ChannelKindStable::Visible: return "Visible";
        case ChannelKindStable::Lost: return "Lost";
        case ChannelKindStable::Faded: return "Faded";
        case ChannelKindStable::Locked: return "Locked";
        case ChannelKindStable::Sleeping: return "Sleeping";
        case ChannelKindStable::OneShot: return "OneShot";
        case ChannelKindStable::Interpolated: return "Interpolated";
        case ChannelKindStable::Pending: return "Pending";
        case ChannelKindStable::None: return "None";
        case ChannelKindStable::Reliable: return "Reliable";
        case ChannelKindStable::Open: return "Open";
        case ChannelKindStable::Resident: return "Resident";
        case ChannelKindStable::Culled: return "Culled";
        case ChannelKindStable::Authoritative: return "Authoritative";
        case ChannelKindStable::Resolved: return "Resolved";
        case ChannelKindStable::Sequenced: return "Sequenced";
        case ChannelKindStable::Idle: return "Idle";
        case ChannelKindStable::Occluded: return "Occluded";
        case ChannelKindStable::Shared: return "Shared";
        case ChannelKindStable::Unique: return "Unique";
        case ChannelKindStable::Awake: return "Awake";
        case ChannelKindStable::Predicted: return "Predicted";
        case ChannelKindStable::Stalled: return "Stalled";
        case ChannelKindStable::Dirty: return "Dirty";
        case ChannelKindStable::Late: return "Late";
        case ChannelKindStable::Draining: return "Draining";
        case ChannelKindStable::Streaming: return "Streaming";
        case ChannelKindStable::Sensor: return "Sensor";
        case ChannelKindStable::Staged: return "Staged";
        case ChannelKindStable::Ordered: return "Ordered";
        case ChannelKindStable::Duplicate: return "Duplicate";
        case ChannelKindStable::Static: return "Static";
        case ChannelKindStable::Clean: return "Clean";
        case ChannelKindStable::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::core
