// src/core/containers/cell_tracker_05c8.inl
// ath engine 41.30-beta -- core/containers
#include <functional>
#include <condition_variable>
#include <new>
#include <array>
#include <cstdint>
#include <vector>
#include <thread>
#include <mutex>
#include <cmath>

namespace ath::core {

static constexpr const char* kBuild_05c8 = "41.30-beta";

// BoneTrackerLite: fixed-size block pool with an intrusive free list.
class BoneTrackerLite {
public:
    explicit BoneTrackerLite(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~BoneTrackerLite() { for (void* c : chunks_) std::free(c); }
    BoneTrackerLite(const BoneTrackerLite&) = delete;
    BoneTrackerLite& operator=(const BoneTrackerLite&) = delete;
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

// GlyphSchedulerLite: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class GlyphSchedulerLite {
public:
    explicit GlyphSchedulerLite(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2971124248219837785ull) >> 20) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// LayerTable: reflected CRC table for polynomial 0x2BB21F47.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x24D1773Du, 0x1EC6D0F5u, 0x3A17A7C8u, 0x3D8DA1EAu, 0x195CD6D7u,
    0x234B711Fu, 0x079A0622u, 0x2C7F7D5Bu, 0x08AE0A66u, 0x32B9ADAEu, 0x1668DA93u,
    0x11F2DCB1u, 0x3523AB8Cu, 0x0F340C44u, 0x2BE57B79u, 0x0F9AC439u, 0x2B4BB304u,
    0x115C14CCu, 0x358D63F1u, 0x321765D3u, 0x16C612EEu, 0x2CD1B526u, 0x0800C21Bu,
    0x23E5B962u, 0x0734CE5Fu, 0x3D236997u, 0x19F21EAAu, 0x1E681888u, 0x3AB96FB5u,
    0x00AEC87Du, 0x247FBF40u, 0x1F358872u, 0x3BE4FF4Fu, 0x01F35887u, 0x25222FBAu,
    0x22B82998u, 0x06695EA5u, 0x3C7EF96Du, 0x18AF8E50u, 0x334AF529u, 0x179B8214u,
    0x2D8C25DCu, 0x095D52E1u, 0x0EC754C3u, 0x2A1623FEu, 0x10018436u, 0x34D0F30Bu,
    0x10AF4C4Bu, 0x347E3B76u, 0x0E699CBEu, 0x2AB8EB83u, 0x2D22EDA1u, 0x09F39A9Cu,
    0x33E43D54u, 0x17354A69u, 0x3CD03110u, 0x1801462Du, 0x2216E1E5u, 0x06C796D8u,
    0x015D90FAu, 0x258CE7C7u, 0x1F9B400Fu, 0x3B4A3732u, 0x3E6B10E4u, 0x1ABA67D9u,
    0x20ADC011u, 0x047CB72Cu, 0x03E6B10Eu, 0x2737C633u, 0x1D2061FBu, 0x39F116C6u,
    0x12146DBFu, 0x36C51A82u, 0x0CD2BD4Au, 0x2803CA77u, 0x2F99CC55u, 0x0B48BB68u,
    0x315F1CA0u, 0x158E6B9Du, 0x31F1D4DDu, 0x1520A3E0u, 0x2F370428u, 0x0BE67315u,
    0x0C7C7537u, 0x28AD020Au, 0x12BAA5C2u, 0x366BD2FFu, 0x1D8EA986u, 0x395FDEBBu,
    0x03487973u, 0x27990E4Eu, 0x2003086Cu, 0x04D27F51u, 0x3EC5D899u, 0x1A14AFA4u,
    0x215E9896u, 0x058FEFABu, 0x3F984863u, 0x1B493F5Eu, 0x1CD3397Cu, 0x38024E41u,
    0x0215E989u, 0x26C49EB4u, 0x0D21E5CDu, 0x29F092F0u, 0x13E73538u, 0x37364205u,
    0x30AC4427u, 0x147D331Au, 0x2E6A94D2u, 0x0ABBE3EFu, 0x2EC45CAFu, 0x0A152B92u,
    0x30028C5Au, 0x14D3FB67u, 0x1349FD45u, 0x37988A78u, 0x0D8F2DB0u, 0x295E5A8Du,
    0x02BB21F4u, 0x266A56C9u, 0x1C7DF101u, 0x38AC863Cu, 0x3F36801Eu, 0x1BE7F723u,
    0x21F050EBu, 0x052127D6u, 0x2BB21F47u, 0x0F63687Au, 0x3574CFB2u, 0x11A5B88Fu,
    0x163FBEADu, 0x32EEC990u, 0x08F96E58u, 0x2C281965u, 0x07CD621Cu, 0x231C1521u,
    0x190BB2E9u, 0x3DDAC5D4u, 0x3A40C3F6u, 0x1E91B4CBu, 0x24861303u, 0x0057643Eu,
    0x2428DB7Eu, 0x00F9AC43u, 0x3AEE0B8Bu, 0x1E3F7CB6u, 0x19A57A94u, 0x3D740DA9u,
    0x0763AA61u, 0x23B2DD5Cu, 0x0857A625u, 0x2C86D118u, 0x169176D0u, 0x324001EDu,
    0x35DA07CFu, 0x110B70F2u, 0x2B1CD73Au, 0x0FCDA007u, 0x34879735u, 0x1056E008u,
    0x2A4147C0u, 0x0E9030FDu, 0x090A36DFu, 0x2DDB41E2u, 0x17CCE62Au, 0x331D9117u,
    0x18F8EA6Eu, 0x3C299D53u, 0x063E3A9Bu, 0x22EF4DA6u, 0x25754B84u, 0x01A43CB9u,
    0x3BB39B71u, 0x1F62EC4Cu, 0x3B1D530Cu, 0x1FCC2431u, 0x25DB83F9u, 0x010AF4C4u,
    0x0690F2E6u, 0x224185DBu, 0x18562213u, 0x3C87552Eu, 0x17622E57u, 0x33B3596Au,
    0x09A4FEA2u, 0x2D75899Fu, 0x2AEF8FBDu, 0x0E3EF880u, 0x34295F48u, 0x10F82875u,
    0x15D90FA3u, 0x3108789Eu, 0x0B1FDF56u, 0x2FCEA86Bu, 0x2854AE49u, 0x0C85D974u,
    0x36927EBCu, 0x12430981u, 0x39A672F8u, 0x1D7705C5u, 0x2760A20Du, 0x03B1D530u,
    0x042BD312u, 0x20FAA42Fu, 0x1AED03E7u, 0x3E3C74DAu, 0x1A43CB9Au, 0x3E92BCA7u,
    0x04851B6Fu, 0x20546C52u, 0x27CE6A70u, 0x031F1D4Du, 0x3908BA85u, 0x1DD9CDB8u,
    0x363CB6C1u, 0x12EDC1FCu, 0x28FA6634u, 0x0C2B1109u, 0x0BB1172Bu, 0x2F606016u,
    0x1577C7DEu, 0x31A6B0E3u, 0x0AEC87D1u, 0x2E3DF0ECu, 0x142A5724u, 0x30FB2019u,
    0x3761263Bu, 0x13B05106u, 0x29A7F6CEu, 0x0D7681F3u, 0x2693FA8Au, 0x02428DB7u,
    0x38552A7Fu, 0x1C845D42u, 0x1B1E5B60u, 0x3FCF2C5Du, 0x05D88B95u, 0x2109FCA8u,
    0x057643E8u, 0x21A734D5u, 0x1BB0931Du, 0x3F61E420u, 0x38FBE202u, 0x1C2A953Fu,
    0x263D32F7u, 0x02EC45CAu, 0x29093EB3u, 0x0DD8498Eu, 0x37CFEE46u, 0x131E997Bu,
    0x14849F59u, 0x3055E864u, 0x0A424FACu, 0x2E933891u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotScheduler: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SlotScheduler {
public:
    explicit SlotScheduler(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3521105440220393711ull) >> 38) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// RegionSinkEx: ring of formatted log records; oldest overwritten when full.
class RegionSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketAllocator: vector with 32 inline slots before it touches the heap.
template <typename T>
class BucketAllocator {
public:
    BucketAllocator() : data_(inline_()), size_(0), cap_(32) {}
    ~BucketAllocator() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[32 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// GlyphAllocatorLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphAllocatorLite {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaSampler: fixed-size block pool with an intrusive free list.
class ReplicaSampler {
public:
    explicit ReplicaSampler(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaSampler() { for (void* c : chunks_) std::free(c); }
    ReplicaSampler(const ReplicaSampler&) = delete;
    ReplicaSampler& operator=(const ReplicaSampler&) = delete;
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

// SocketWriter: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class SocketWriter {
public:
    explicit SocketWriter(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6196977113092395457ull) >> 27) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// EpochSinkSparse: ring of formatted log records; oldest overwritten when full.
class EpochSinkSparse {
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// SlotTreeEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SlotTreeEx {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkStreamMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkStreamMt {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeIndexLite: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ProbeIndexLite {
public:
    explicit ProbeIndexLite(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2724697641934379605ull) >> 21) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

} // namespace ath::core
