// src/core/containers/cursor_mixer_0660.cpp
// ath engine 41.30-beta -- core/containers
#include <utility>
#include <memory>
#include <atomic>
#include <new>
#include <mutex>
#include <algorithm>
#include <functional>
#include <cstring>
#include <cmath>
#include <array>

namespace ath::core {

static constexpr const char* kBuild_0660 = "41.30-beta";

// EntryTable: reflected CRC table for polynomial 0x1AD93D09.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x1D4AFEFDu, 0x0F2787E9u, 0x126D7914u, 0x1E4F0FD2u, 0x0305F12Fu,
    0x1168883Bu, 0x0C2276C6u, 0x092C65B7u, 0x14669B4Au, 0x060BE25Eu, 0x1B411CA3u,
    0x17636A65u, 0x0A299498u, 0x1844ED8Cu, 0x050E1371u, 0x1258CB6Eu, 0x0F123593u,
    0x1D7F4C87u, 0x0035B27Au, 0x0C17C4BCu, 0x115D3A41u, 0x03304355u, 0x1E7ABDA8u,
    0x1B74AED9u, 0x063E5024u, 0x14532930u, 0x0919D7CDu, 0x053BA10Bu, 0x18715FF6u,
    0x0A1C26E2u, 0x1756D81Fu, 0x1103ECCFu, 0x0C491232u, 0x1E246B26u, 0x036E95DBu,
    0x0F4CE31Du, 0x12061DE0u, 0x006B64F4u, 0x1D219A09u, 0x182F8978u, 0x05657785u,
    0x17080E91u, 0x0A42F06Cu, 0x066086AAu, 0x1B2A7857u, 0x09470143u, 0x140DFFBEu,
    0x035B27A1u, 0x1E11D95Cu, 0x0C7CA048u, 0x11365EB5u, 0x1D142873u, 0x005ED68Eu,
    0x1233AF9Au, 0x0F795167u, 0x0A774216u, 0x173DBCEBu, 0x0550C5FFu, 0x181A3B02u,
    0x14384DC4u, 0x0972B339u, 0x1B1FCA2Du, 0x065534D0u, 0x17B5A38Du, 0x0AFF5D70u,
    0x18922464u, 0x05D8DA99u, 0x09FAAC5Fu, 0x14B052A2u, 0x06DD2BB6u, 0x1B97D54Bu,
    0x1E99C63Au, 0x03D338C7u, 0x11BE41D3u, 0x0CF4BF2Eu, 0x00D6C9E8u, 0x1D9C3715u,
    0x0FF14E01u, 0x12BBB0FCu, 0x05ED68E3u, 0x18A7961Eu, 0x0ACAEF0Au, 0x178011F7u,
    0x1BA26731u, 0x06E899CCu, 0x1485E0D8u, 0x09CF1E25u, 0x0CC10D54u, 0x118BF3A9u,
    0x03E68ABDu, 0x1EAC7440u, 0x128E0286u, 0x0FC4FC7Bu, 0x1DA9856Fu, 0x00E37B92u,
    0x06B64F42u, 0x1BFCB1BFu, 0x0991C8ABu, 0x14DB3656u, 0x18F94090u, 0x05B3BE6Du,
    0x17DEC779u, 0x0A943984u, 0x0F9A2AF5u, 0x12D0D408u, 0x00BDAD1Cu, 0x1DF753E1u,
    0x11D52527u, 0x0C9FDBDAu, 0x1EF2A2CEu, 0x03B85C33u, 0x14EE842Cu, 0x09A47AD1u,
    0x1BC903C5u, 0x0683FD38u, 0x0AA18BFEu, 0x17EB7503u, 0x05860C17u, 0x18CCF2EAu,
    0x1DC2E19Bu, 0x00881F66u, 0x12E56672u, 0x0FAF988Fu, 0x038DEE49u, 0x1EC710B4u,
    0x0CAA69A0u, 0x11E0975Du, 0x1AD93D09u, 0x0793C3F4u, 0x15FEBAE0u, 0x08B4441Du,
    0x049632DBu, 0x19DCCC26u, 0x0BB1B532u, 0x16FB4BCFu, 0x13F558BEu, 0x0EBFA643u,
    0x1CD2DF57u, 0x019821AAu, 0x0DBA576Cu, 0x10F0A991u, 0x029DD085u, 0x1FD72E78u,
    0x0881F667u, 0x15CB089Au, 0x07A6718Eu, 0x1AEC8F73u, 0x16CEF9B5u, 0x0B840748u,
    0x19E97E5Cu, 0x04A380A1u, 0x01AD93D0u, 0x1CE76D2Du, 0x0E8A1439u, 0x13C0EAC4u,
    0x1FE29C02u, 0x02A862FFu, 0x10C51BEBu, 0x0D8FE516u, 0x0BDAD1C6u, 0x16902F3Bu,
    0x04FD562Fu, 0x19B7A8D2u, 0x1595DE14u, 0x08DF20E9u, 0x1AB259FDu, 0x07F8A700u,
    0x02F6B471u, 0x1FBC4A8Cu, 0x0DD13398u, 0x109BCD65u, 0x1CB9BBA3u, 0x01F3455Eu,
    0x139E3C4Au, 0x0ED4C2B7u, 0x19821AA8u, 0x04C8E455u, 0x16A59D41u, 0x0BEF63BCu,
    0x07CD157Au, 0x1A87EB87u, 0x08EA9293u, 0x15A06C6Eu, 0x10AE7F1Fu, 0x0DE481E2u,
    0x1F89F8F6u, 0x02C3060Bu, 0x0EE170CDu, 0x13AB8E30u, 0x01C6F724u, 0x1C8C09D9u,
    0x0D6C9E84u, 0x10266079u, 0x024B196Du, 0x1F01E790u, 0x13239156u, 0x0E696FABu,
    0x1C0416BFu, 0x014EE842u, 0x0440FB33u, 0x190A05CEu, 0x0B677CDAu, 0x162D8227u,
    0x1A0FF4E1u, 0x07450A1Cu, 0x15287308u, 0x08628DF5u, 0x1F3455EAu, 0x027EAB17u,
    0x1013D203u, 0x0D592CFEu, 0x017B5A38u, 0x1C31A4C5u, 0x0E5CDDD1u, 0x1316232Cu,
    0x1618305Du, 0x0B52CEA0u, 0x193FB7B4u, 0x04754949u, 0x08573F8Fu, 0x151DC172u,
    0x0770B866u, 0x1A3A469Bu, 0x1C6F724Bu, 0x01258CB6u, 0x1348F5A2u, 0x0E020B5Fu,
    0x02207D99u, 0x1F6A8364u, 0x0D07FA70u, 0x104D048Du, 0x154317FCu, 0x0809E901u,
    0x1A649015u, 0x072E6EE8u, 0x0B0C182Eu, 0x1646E6D3u, 0x042B9FC7u, 0x1961613Au,
    0x0E37B925u, 0x137D47D8u, 0x01103ECCu, 0x1C5AC031u, 0x1078B6F7u, 0x0D32480Au,
    0x1F5F311Eu, 0x0215CFE3u, 0x071BDC92u, 0x1A51226Fu, 0x083C5B7Bu, 0x1576A586u,
    0x1954D340u, 0x041E2DBDu, 0x167354A9u, 0x0B39AA54u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkList {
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

// ProbeSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeSet {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerAllocator: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class LayerAllocator {
public:
    explicit LayerAllocator(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6946013166968751737ull) >> 36) & mask_; }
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

// RegionWriterOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class RegionWriterOrdered {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketCodecEx: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class PacketCodecEx {
public:
    explicit PacketCodecEx(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3433400125920145805ull) >> 28) & mask_; }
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

// ChannelWindowMt: vector with 8 inline slots before it touches the heap.
template <typename T>
class ChannelWindowMt {
public:
    ChannelWindowMt() : data_(inline_()), size_(0), cap_(8) {}
    ~ChannelWindowMt() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[8 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// FenceCodecFast: fixed-size block pool with an intrusive free list.
class FenceCodecFast {
public:
    explicit FenceCodecFast(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceCodecFast() { for (void* c : chunks_) std::free(c); }
    FenceCodecFast(const FenceCodecFast&) = delete;
    FenceCodecFast& operator=(const FenceCodecFast&) = delete;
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

// ContactQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ContactQueue {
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

// AnchorSampler: fixed-size block pool with an intrusive free list.
class AnchorSampler {
public:
    explicit AnchorSampler(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorSampler() { for (void* c : chunks_) std::free(c); }
    AnchorSampler(const AnchorSampler&) = delete;
    AnchorSampler& operator=(const AnchorSampler&) = delete;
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

// VoiceSampler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class VoiceSampler {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChannelMap {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotFilter: fixed-size block pool with an intrusive free list.
class SlotFilter {
public:
    explicit SlotFilter(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SlotFilter() { for (void* c : chunks_) std::free(c); }
    SlotFilter(const SlotFilter&) = delete;
    SlotFilter& operator=(const SlotFilter&) = delete;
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

enum class RegionModeFast : uint16_t {
    Lost = 0,
    Kinematic = 1,
    Trigger = 2,
    Streaming = 3,
    Static = 16,
    Dirty = 10,
    Staged = 24,
    Resident = 7,
    Stalled = 8,
    Ducked = 9,
    Late = 40,
    Idle = 11,
    Awake = 12,
    Resolved = 26,
    Locked = 14,
    Draining = 15,
    Duplicate = 17,
    Unique = 68,
    Open = 18,
    Evicted = 38,
    Sensor = 41
};
inline const char* toString(RegionModeFast v) {
    switch (v) {
        case RegionModeFast::Lost: return "Lost";
        case RegionModeFast::Kinematic: return "Kinematic";
        case RegionModeFast::Trigger: return "Trigger";
        case RegionModeFast::Streaming: return "Streaming";
        case RegionModeFast::Static: return "Static";
        case RegionModeFast::Dirty: return "Dirty";
        case RegionModeFast::Staged: return "Staged";
        case RegionModeFast::Resident: return "Resident";
        case RegionModeFast::Stalled: return "Stalled";
        case RegionModeFast::Ducked: return "Ducked";
        case RegionModeFast::Late: return "Late";
        case RegionModeFast::Idle: return "Idle";
        case RegionModeFast::Awake: return "Awake";
        case RegionModeFast::Resolved: return "Resolved";
        case RegionModeFast::Locked: return "Locked";
        case RegionModeFast::Draining: return "Draining";
        case RegionModeFast::Duplicate: return "Duplicate";
        case RegionModeFast::Unique: return "Unique";
        case RegionModeFast::Open: return "Open";
        case RegionModeFast::Evicted: return "Evicted";
        case RegionModeFast::Sensor: return "Sensor";
    }
    return "?";
}

// EntryCacheLite: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class EntryCacheLite {
public:
    explicit EntryCacheLite(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8515097128787650469ull) >> 37) & mask_; }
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

// EpochResolver: fixed-size block pool with an intrusive free list.
class EpochResolver {
public:
    explicit EpochResolver(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochResolver() { for (void* c : chunks_) std::free(c); }
    EpochResolver(const EpochResolver&) = delete;
    EpochResolver& operator=(const EpochResolver&) = delete;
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

// FencePlannerFast: vector with 4 inline slots before it touches the heap.
template <typename T>
class FencePlannerFast {
public:
    FencePlannerFast() : data_(inline_()), size_(0), cap_(4) {}
    ~FencePlannerFast() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// ShardTableLocal: reflected CRC table for polynomial 0xB3E29859.
static const uint32_t kShardTableLocal[256] = {
    0x00000000u, 0xBEEBEA4Fu, 0x1A12E42Du, 0xA4F90E62u, 0x3425C85Au, 0x8ACE2215u,
    0x2E372C77u, 0x90DCC638u, 0x684B90B4u, 0xD6A07AFBu, 0x72597499u, 0xCCB29ED6u,
    0x5C6E58EEu, 0xE285B2A1u, 0x467CBCC3u, 0xF897568Cu, 0xD0972168u, 0x6E7CCB27u,
    0xCA85C545u, 0x746E2F0Au, 0xE4B2E932u, 0x5A59037Du, 0xFEA00D1Fu, 0x404BE750u,
    0xB8DCB1DCu, 0x06375B93u, 0xA2CE55F1u, 0x1C25BFBEu, 0x8CF97986u, 0x321293C9u,
    0x96EB9DABu, 0x280077E4u, 0xC6EB7263u, 0x7800982Cu, 0xDCF9964Eu, 0x62127C01u,
    0xF2CEBA39u, 0x4C255076u, 0xE8DC5E14u, 0x5637B45Bu, 0xAEA0E2D7u, 0x104B0898u,
    0xB4B206FAu, 0x0A59ECB5u, 0x9A852A8Du, 0x246EC0C2u, 0x8097CEA0u, 0x3E7C24EFu,
    0x167C530Bu, 0xA897B944u, 0x0C6EB726u, 0xB2855D69u, 0x22599B51u, 0x9CB2711Eu,
    0x384B7F7Cu, 0x86A09533u, 0x7E37C3BFu, 0xC0DC29F0u, 0x64252792u, 0xDACECDDDu,
    0x4A120BE5u, 0xF4F9E1AAu, 0x5000EFC8u, 0xEEEB0587u, 0xEA13D475u, 0x54F83E3Au,
    0xF0013058u, 0x4EEADA17u, 0xDE361C2Fu, 0x60DDF660u, 0xC424F802u, 0x7ACF124Du,
    0x825844C1u, 0x3CB3AE8Eu, 0x984AA0ECu, 0x26A14AA3u, 0xB67D8C9Bu, 0x089666D4u,
    0xAC6F68B6u, 0x128482F9u, 0x3A84F51Du, 0x846F1F52u, 0x20961130u, 0x9E7DFB7Fu,
    0x0EA13D47u, 0xB04AD708u, 0x14B3D96Au, 0xAA583325u, 0x52CF65A9u, 0xEC248FE6u,
    0x48DD8184u, 0xF6366BCBu, 0x66EAADF3u, 0xD80147BCu, 0x7CF849DEu, 0xC213A391u,
    0x2CF8A616u, 0x92134C59u, 0x36EA423Bu, 0x8801A874u, 0x18DD6E4Cu, 0xA6368403u,
    0x02CF8A61u, 0xBC24602Eu, 0x44B336A2u, 0xFA58DCEDu, 0x5EA1D28Fu, 0xE04A38C0u,
    0x7096FEF8u, 0xCE7D14B7u, 0x6A841AD5u, 0xD46FF09Au, 0xFC6F877Eu, 0x42846D31u,
    0xE67D6353u, 0x5896891Cu, 0xC84A4F24u, 0x76A1A56Bu, 0xD258AB09u, 0x6CB34146u,
    0x942417CAu, 0x2ACFFD85u, 0x8E36F3E7u, 0x30DD19A8u, 0xA001DF90u, 0x1EEA35DFu,
    0xBA133BBDu, 0x04F8D1F2u, 0xB3E29859u, 0x0D097216u, 0xA9F07C74u, 0x171B963Bu,
    0x87C75003u, 0x392CBA4Cu, 0x9DD5B42Eu, 0x233E5E61u, 0xDBA908EDu, 0x6542E2A2u,
    0xC1BBECC0u, 0x7F50068Fu, 0xEF8CC0B7u, 0x51672AF8u, 0xF59E249Au, 0x4B75CED5u,
    0x6375B931u, 0xDD9E537Eu, 0x79675D1Cu, 0xC78CB753u, 0x5750716Bu, 0xE9BB9B24u,
    0x4D429546u, 0xF3A97F09u, 0x0B3E2985u, 0xB5D5C3CAu, 0x112CCDA8u, 0xAFC727E7u,
    0x3F1BE1DFu, 0x81F00B90u, 0x250905F2u, 0x9BE2EFBDu, 0x7509EA3Au, 0xCBE20075u,
    0x6F1B0E17u, 0xD1F0E458u, 0x412C2260u, 0xFFC7C82Fu, 0x5B3EC64Du, 0xE5D52C02u,
    0x1D427A8Eu, 0xA3A990C1u, 0x07509EA3u, 0xB9BB74ECu, 0x2967B2D4u, 0x978C589Bu,
    0x337556F9u, 0x8D9EBCB6u, 0xA59ECB52u, 0x1B75211Du, 0xBF8C2F7Fu, 0x0167C530u,
    0x91BB0308u, 0x2F50E947u, 0x8BA9E725u, 0x35420D6Au, 0xCDD55BE6u, 0x733EB1A9u,
    0xD7C7BFCBu, 0x692C5584u, 0xF9F093BCu, 0x471B79F3u, 0xE3E27791u, 0x5D099DDEu,
    0x59F14C2Cu, 0xE71AA663u, 0x43E3A801u, 0xFD08424Eu, 0x6DD48476u, 0xD33F6E39u,
    0x77C6605Bu, 0xC92D8A14u, 0x31BADC98u, 0x8F5136D7u, 0x2BA838B5u, 0x9543D2FAu,
    0x059F14C2u, 0xBB74FE8Du, 0x1F8DF0EFu, 0xA1661AA0u, 0x89666D44u, 0x378D870Bu,
    0x93748969u, 0x2D9F6326u, 0xBD43A51Eu, 0x03A84F51u, 0xA7514133u, 0x19BAAB7Cu,
    0xE12DFDF0u, 0x5FC617BFu, 0xFB3F19DDu, 0x45D4F392u, 0xD50835AAu, 0x6BE3DFE5u,
    0xCF1AD187u, 0x71F13BC8u, 0x9F1A3E4Fu, 0x21F1D400u, 0x8508DA62u, 0x3BE3302Du,
    0xAB3FF615u, 0x15D41C5Au, 0xB12D1238u, 0x0FC6F877u, 0xF751AEFBu, 0x49BA44B4u,
    0xED434AD6u, 0x53A8A099u, 0xC37466A1u, 0x7D9F8CEEu, 0xD966828Cu, 0x678D68C3u,
    0x4F8D1F27u, 0xF166F568u, 0x559FFB0Au, 0xEB741145u, 0x7BA8D77Du, 0xC5433D32u,
    0x61BA3350u, 0xDF51D91Fu, 0x27C68F93u, 0x992D65DCu, 0x3DD46BBEu, 0x833F81F1u,
    0x13E347C9u, 0xAD08AD86u, 0x09F1A3E4u, 0xB71A49ABu,
};
inline uint32_t crcShardTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorReaderLite: fixed-size block pool with an intrusive free list.
class CursorReaderLite {
public:
    explicit CursorReaderLite(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~CursorReaderLite() { for (void* c : chunks_) std::free(c); }
    CursorReaderLite(const CursorReaderLite&) = delete;
    CursorReaderLite& operator=(const CursorReaderLite&) = delete;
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

// AnchorRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphCodecFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphCodecFast {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerSampler: fixed-size block pool with an intrusive free list.
class LayerSampler {
public:
    explicit LayerSampler(size_t blockSize = 48, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~LayerSampler() { for (void* c : chunks_) std::free(c); }
    LayerSampler(const LayerSampler&) = delete;
    LayerSampler& operator=(const LayerSampler&) = delete;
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

// FrameHeapFast: vector with 8 inline slots before it touches the heap.
template <typename T>
class FrameHeapFast {
public:
    FrameHeapFast() : data_(inline_()), size_(0), cap_(8) {}
    ~FrameHeapFast() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[8 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
