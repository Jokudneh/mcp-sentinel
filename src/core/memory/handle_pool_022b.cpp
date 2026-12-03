// src/core/memory/handle_pool_022b.cpp
// ath engine 41.30-beta -- core/memory
#include <cstdlib>
#include <condition_variable>
#include <thread>
#include <functional>
#include <cmath>
#include <new>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_022b = "41.30-beta";

// InputCodecLite: fixed-size block pool with an intrusive free list.
class InputCodecLite {
public:
    explicit InputCodecLite(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~InputCodecLite() { for (void* c : chunks_) std::free(c); }
    InputCodecLite(const InputCodecLite&) = delete;
    InputCodecLite& operator=(const InputCodecLite&) = delete;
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

// PixelTree: fixed-size block pool with an intrusive free list.
class PixelTree {
public:
    explicit PixelTree(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelTree() { for (void* c : chunks_) std::free(c); }
    PixelTree(const PixelTree&) = delete;
    PixelTree& operator=(const PixelTree&) = delete;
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

inline uint32_t hashEpochMixShared(const void* data, size_t n, uint32_t seed = 0xC0ECA992u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x041555E3u; k = (k << 11) | (k >> 21); k *= 0xB42C3FE7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x789D5B96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x041555E3u; t = (t << 11) | (t >> 21); t *= 0xB42C3FE7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardHeap: fixed-size block pool with an intrusive free list.
class ShardHeap {
public:
    explicit ShardHeap(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardHeap() { for (void* c : chunks_) std::free(c); }
    ShardHeap(const ShardHeap&) = delete;
    ShardHeap& operator=(const ShardHeap&) = delete;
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

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// RegionRegistry: fixed-size block pool with an intrusive free list.
class RegionRegistry {
public:
    explicit RegionRegistry(size_t blockSize = 256, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionRegistry() { for (void* c : chunks_) std::free(c); }
    RegionRegistry(const RegionRegistry&) = delete;
    RegionRegistry& operator=(const RegionRegistry&) = delete;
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

// ReplicaReader: bump allocator, reset per frame; never frees individual allocations.
class ReplicaReader {
public:
    explicit ReplicaReader(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ReplicaReader() { std::free(base_); }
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

// NodeWindow: fixed-size block pool with an intrusive free list.
class NodeWindow {
public:
    explicit NodeWindow(size_t blockSize = 256, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~NodeWindow() { for (void* c : chunks_) std::free(c); }
    NodeWindow(const NodeWindow&) = delete;
    NodeWindow& operator=(const NodeWindow&) = delete;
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

// SpanResolver: fixed-size block pool with an intrusive free list.
class SpanResolver {
public:
    explicit SpanResolver(size_t blockSize = 32, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanResolver() { for (void* c : chunks_) std::free(c); }
    SpanResolver(const SpanResolver&) = delete;
    SpanResolver& operator=(const SpanResolver&) = delete;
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xBFCAE6F7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF99B5251u; k = (k << 15) | (k >> 17); k *= 0x0F41E091u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1EA22AB6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF99B5251u; t = (t << 15) | (t >> 17); t *= 0x0F41E091u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceMixerEx: fixed-size block pool with an intrusive free list.
class FenceMixerEx {
public:
    explicit FenceMixerEx(size_t blockSize = 32, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceMixerEx() { for (void* c : chunks_) std::free(c); }
    FenceMixerEx(const FenceMixerEx&) = delete;
    FenceMixerEx& operator=(const FenceMixerEx&) = delete;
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

enum class SpanStateLocal : uint16_t {
    Sensor = 0,
    Faded = 1,
    Idle = 4,
    Static = 6,
    Acked = 8,
    Closed = 5,
    Occluded = 7,
    Stalled = 28,
    Streaming = 32,
    Sequenced = 9,
    Resident = 10,
    Lost = 11,
    Evicted = 48,
    Sleeping = 13,
    Muted = 56,
    Dynamic = 15,
    Shared = 64,
    Open = 68,
    Kinematic = 72,
    None = 76,
    Predicted = 20,
    Pending = 21,
    Queued = 88,
    Unique = 46,
    Trigger = 24,
    OneShot = 25,
    Reliable = 52,
    Ready = 27,
    Clean = 29,
    Locked = 30,
    Duplicate = 31,
    Late = 33,
    Draining = 65,
    Looping = 34
};
inline const char* toString(SpanStateLocal v) {
    switch (v) {
        case SpanStateLocal::Sensor: return "Sensor";
        case SpanStateLocal::Faded: return "Faded";
        case SpanStateLocal::Idle: return "Idle";
        case SpanStateLocal::Static: return "Static";
        case SpanStateLocal::Acked: return "Acked";
        case SpanStateLocal::Closed: return "Closed";
        case SpanStateLocal::Occluded: return "Occluded";
        case SpanStateLocal::Stalled: return "Stalled";
        case SpanStateLocal::Streaming: return "Streaming";
        case SpanStateLocal::Sequenced: return "Sequenced";
        case SpanStateLocal::Resident: return "Resident";
        case SpanStateLocal::Lost: return "Lost";
        case SpanStateLocal::Evicted: return "Evicted";
        case SpanStateLocal::Sleeping: return "Sleeping";
        case SpanStateLocal::Muted: return "Muted";
        case SpanStateLocal::Dynamic: return "Dynamic";
        case SpanStateLocal::Shared: return "Shared";
        case SpanStateLocal::Open: return "Open";
        case SpanStateLocal::Kinematic: return "Kinematic";
        case SpanStateLocal::None: return "None";
        case SpanStateLocal::Predicted: return "Predicted";
        case SpanStateLocal::Pending: return "Pending";
        case SpanStateLocal::Queued: return "Queued";
        case SpanStateLocal::Unique: return "Unique";
        case SpanStateLocal::Trigger: return "Trigger";
        case SpanStateLocal::OneShot: return "OneShot";
        case SpanStateLocal::Reliable: return "Reliable";
        case SpanStateLocal::Ready: return "Ready";
        case SpanStateLocal::Clean: return "Clean";
        case SpanStateLocal::Locked: return "Locked";
        case SpanStateLocal::Duplicate: return "Duplicate";
        case SpanStateLocal::Late: return "Late";
        case SpanStateLocal::Draining: return "Draining";
        case SpanStateLocal::Looping: return "Looping";
    }
    return "?";
}

// EpochTrackerDense: fixed-size block pool with an intrusive free list.
class EpochTrackerDense {
public:
    explicit EpochTrackerDense(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochTrackerDense() { for (void* c : chunks_) std::free(c); }
    EpochTrackerDense(const EpochTrackerDense&) = delete;
    EpochTrackerDense& operator=(const EpochTrackerDense&) = delete;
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

// BucketQueueLite: bump allocator, reset per frame; never frees individual allocations.
class BucketQueueLite {
public:
    explicit BucketQueueLite(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BucketQueueLite() { std::free(base_); }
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

// HandleTrackerLite: fixed-size block pool with an intrusive free list.
class HandleTrackerLite {
public:
    explicit HandleTrackerLite(size_t blockSize = 32, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleTrackerLite() { for (void* c : chunks_) std::free(c); }
    HandleTrackerLite(const HandleTrackerLite&) = delete;
    HandleTrackerLite& operator=(const HandleTrackerLite&) = delete;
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

// TicketTable: reflected CRC table for polynomial 0x1623FD65.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x091056FAu, 0x1220ADF4u, 0x1B30FB0Eu, 0x0806A123u, 0x0116F7D9u,
    0x1A260CD7u, 0x13365A2Du, 0x100D4246u, 0x191D14BCu, 0x022DEFB2u, 0x0B3DB948u,
    0x180BE365u, 0x111BB59Fu, 0x0A2B4E91u, 0x033B186Bu, 0x0C5D7E47u, 0x054D28BDu,
    0x1E7DD3B3u, 0x176D8549u, 0x045BDF64u, 0x0D4B899Eu, 0x167B7290u, 0x1F6B246Au,
    0x1C503C01u, 0x15406AFBu, 0x0E7091F5u, 0x0760C70Fu, 0x14569D22u, 0x1D46CBD8u,
    0x067630D6u, 0x0F66662Cu, 0x18BAFC8Eu, 0x11AAAA74u, 0x0A9A517Au, 0x038A0780u,
    0x10BC5DADu, 0x19AC0B57u, 0x029CF059u, 0x0B8CA6A3u, 0x08B7BEC8u, 0x01A7E832u,
    0x1A97133Cu, 0x138745C6u, 0x00B11FEBu, 0x09A14911u, 0x1291B21Fu, 0x1B81E4E5u,
    0x14E782C9u, 0x1DF7D433u, 0x06C72F3Du, 0x0FD779C7u, 0x1CE123EAu, 0x15F17510u,
    0x0EC18E1Eu, 0x07D1D8E4u, 0x04EAC08Fu, 0x0DFA9675u, 0x16CA6D7Bu, 0x1FDA3B81u,
    0x0CEC61ACu, 0x05FC3756u, 0x1ECCCC58u, 0x17DC9AA2u, 0x1D3203D7u, 0x1422552Du,
    0x0F12AE23u, 0x0602F8D9u, 0x1534A2F4u, 0x1C24F40Eu, 0x07140F00u, 0x0E0459FAu,
    0x0D3F4191u, 0x042F176Bu, 0x1F1FEC65u, 0x160FBA9Fu, 0x0539E0B2u, 0x0C29B648u,
    0x17194D46u, 0x1E091BBCu, 0x116F7D90u, 0x187F2B6Au, 0x034FD064u, 0x0A5F869Eu,
    0x1969DCB3u, 0x10798A49u, 0x0B497147u, 0x025927BDu, 0x01623FD6u, 0x0872692Cu,
    0x13429222u, 0x1A52C4D8u, 0x09649EF5u, 0x0074C80Fu, 0x1B443301u, 0x125465FBu,
    0x0588FF59u, 0x0C98A9A3u, 0x17A852ADu, 0x1EB80457u, 0x0D8E5E7Au, 0x049E0880u,
    0x1FAEF38Eu, 0x16BEA574u, 0x1585BD1Fu, 0x1C95EBE5u, 0x07A510EBu, 0x0EB54611u,
    0x1D831C3Cu, 0x14934AC6u, 0x0FA3B1C8u, 0x06B3E732u, 0x09D5811Eu, 0x00C5D7E4u,
    0x1BF52CEAu, 0x12E57A10u, 0x01D3203Du, 0x08C376C7u, 0x13F38DC9u, 0x1AE3DB33u,
    0x19D8C358u, 0x10C895A2u, 0x0BF86EACu, 0x02E83856u, 0x11DE627Bu, 0x18CE3481u,
    0x03FECF8Fu, 0x0AEE9975u, 0x1623FD65u, 0x1F33AB9Fu, 0x04035091u, 0x0D13066Bu,
    0x1E255C46u, 0x17350ABCu, 0x0C05F1B2u, 0x0515A748u, 0x062EBF23u, 0x0F3EE9D9u,
    0x140E12D7u, 0x1D1E442Du, 0x0E281E00u, 0x073848FAu, 0x1C08B3F4u, 0x1518E50Eu,
    0x1A7E8322u, 0x136ED5D8u, 0x085E2ED6u, 0x014E782Cu, 0x12782201u, 0x1B6874FBu,
    0x00588FF5u, 0x0948D90Fu, 0x0A73C164u, 0x0363979Eu, 0x18536C90u, 0x11433A6Au,
    0x02756047u, 0x0B6536BDu, 0x1055CDB3u, 0x19459B49u, 0x0E9901EBu, 0x07895711u,
    0x1CB9AC1Fu, 0x15A9FAE5u, 0x069FA0C8u, 0x0F8FF632u, 0x14BF0D3Cu, 0x1DAF5BC6u,
    0x1E9443ADu, 0x17841557u, 0x0CB4EE59u, 0x05A4B8A3u, 0x1692E28Eu, 0x1F82B474u,
    0x04B24F7Au, 0x0DA21980u, 0x02C47FACu, 0x0BD42956u, 0x10E4D258u, 0x19F484A2u,
    0x0AC2DE8Fu, 0x03D28875u, 0x18E2737Bu, 0x11F22581u, 0x12C93DEAu, 0x1BD96B10u,
    0x00E9901Eu, 0x09F9C6E4u, 0x1ACF9CC9u, 0x13DFCA33u, 0x08EF313Du, 0x01FF67C7u,
    0x0B11FEB2u, 0x0201A848u, 0x19315346u, 0x102105BCu, 0x03175F91u, 0x0A07096Bu,
    0x1137F265u, 0x1827A49Fu, 0x1B1CBCF4u, 0x120CEA0Eu, 0x093C1100u, 0x002C47FAu,
    0x131A1DD7u, 0x1A0A4B2Du, 0x013AB023u, 0x082AE6D9u, 0x074C80F5u, 0x0E5CD60Fu,
    0x156C2D01u, 0x1C7C7BFBu, 0x0F4A21D6u, 0x065A772Cu, 0x1D6A8C22u, 0x147ADAD8u,
    0x1741C2B3u, 0x1E519449u, 0x05616F47u, 0x0C7139BDu, 0x1F476390u, 0x1657356Au,
    0x0D67CE64u, 0x0477989Eu, 0x13AB023Cu, 0x1ABB54C6u, 0x018BAFC8u, 0x089BF932u,
    0x1BADA31Fu, 0x12BDF5E5u, 0x098D0EEBu, 0x009D5811u, 0x03A6407Au, 0x0AB61680u,
    0x1186ED8Eu, 0x1896BB74u, 0x0BA0E159u, 0x02B0B7A3u, 0x19804CADu, 0x10901A57u,
    0x1FF67C7Bu, 0x16E62A81u, 0x0DD6D18Fu, 0x04C68775u, 0x17F0DD58u, 0x1EE08BA2u,
    0x05D070ACu, 0x0CC02656u, 0x0FFB3E3Du, 0x06EB68C7u, 0x1DDB93C9u, 0x14CBC533u,
    0x07FD9F1Eu, 0x0EEDC9E4u, 0x15DD32EAu, 0x1CCD6410u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketQueueMt: bump allocator, reset per frame; never frees individual allocations.
class BucketQueueMt {
public:
    explicit BucketQueueMt(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BucketQueueMt() { std::free(base_); }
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

// PixelListDense: fixed-size block pool with an intrusive free list.
class PixelListDense {
public:
    explicit PixelListDense(size_t blockSize = 256, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelListDense() { for (void* c : chunks_) std::free(c); }
    PixelListDense(const PixelListDense&) = delete;
    PixelListDense& operator=(const PixelListDense&) = delete;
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

// ChunkCacheFast: fixed-size block pool with an intrusive free list.
class ChunkCacheFast {
public:
    explicit ChunkCacheFast(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkCacheFast() { for (void* c : chunks_) std::free(c); }
    ChunkCacheFast(const ChunkCacheFast&) = delete;
    ChunkCacheFast& operator=(const ChunkCacheFast&) = delete;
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

// FenceStream: fixed-size block pool with an intrusive free list.
class FenceStream {
public:
    explicit FenceStream(size_t blockSize = 32, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceStream() { for (void* c : chunks_) std::free(c); }
    FenceStream(const FenceStream&) = delete;
    FenceStream& operator=(const FenceStream&) = delete;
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

// ContactMapLocal: bump allocator, reset per frame; never frees individual allocations.
class ContactMapLocal {
public:
    explicit ContactMapLocal(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ContactMapLocal() { std::free(base_); }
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

// CursorFilter: bump allocator, reset per frame; never frees individual allocations.
class CursorFilter {
public:
    explicit CursorFilter(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CursorFilter() { std::free(base_); }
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

} // namespace ath::core
