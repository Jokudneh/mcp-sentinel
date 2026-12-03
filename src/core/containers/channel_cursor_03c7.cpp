// src/core/containers/channel_cursor_03c7.cpp
// ath engine 41.30-beta -- core/containers
#include <cstddef>
#include <condition_variable>
#include <string>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <functional>
#include <algorithm>
#include <vector>
#include <atomic>
#include "ath/ui/entry_ring_0b56.h"

namespace ath::core {

static constexpr const char* kBuild_03c7 = "41.30-beta";

// NodeTableShared: reflected CRC table for polynomial 0x3F702ADF.
static const uint32_t kNodeTableShared[256] = {
    0x00000000u, 0x1F3B3591u, 0x3E766B22u, 0x214D5EB3u, 0x020C83FBu, 0x1D37B66Au,
    0x3C7AE8D9u, 0x2341DD48u, 0x041907F6u, 0x1B223267u, 0x3A6F6CD4u, 0x25545945u,
    0x0615840Du, 0x192EB19Cu, 0x3863EF2Fu, 0x2758DABEu, 0x08320FECu, 0x17093A7Du,
    0x364464CEu, 0x297F515Fu, 0x0A3E8C17u, 0x1505B986u, 0x3448E735u, 0x2B73D2A4u,
    0x0C2B081Au, 0x13103D8Bu, 0x325D6338u, 0x2D6656A9u, 0x0E278BE1u, 0x111CBE70u,
    0x3051E0C3u, 0x2F6AD552u, 0x10641FD8u, 0x0F5F2A49u, 0x2E1274FAu, 0x3129416Bu,
    0x12689C23u, 0x0D53A9B2u, 0x2C1EF701u, 0x3325C290u, 0x147D182Eu, 0x0B462DBFu,
    0x2A0B730Cu, 0x3530469Du, 0x16719BD5u, 0x094AAE44u, 0x2807F0F7u, 0x373CC566u,
    0x18561034u, 0x076D25A5u, 0x26207B16u, 0x391B4E87u, 0x1A5A93CFu, 0x0561A65Eu,
    0x242CF8EDu, 0x3B17CD7Cu, 0x1C4F17C2u, 0x03742253u, 0x22397CE0u, 0x3D024971u,
    0x1E439439u, 0x0178A1A8u, 0x2035FF1Bu, 0x3F0ECA8Au, 0x20C83FB0u, 0x3FF30A21u,
    0x1EBE5492u, 0x01856103u, 0x22C4BC4Bu, 0x3DFF89DAu, 0x1CB2D769u, 0x0389E2F8u,
    0x24D13846u, 0x3BEA0DD7u, 0x1AA75364u, 0x059C66F5u, 0x26DDBBBDu, 0x39E68E2Cu,
    0x18ABD09Fu, 0x0790E50Eu, 0x28FA305Cu, 0x37C105CDu, 0x168C5B7Eu, 0x09B76EEFu,
    0x2AF6B3A7u, 0x35CD8636u, 0x1480D885u, 0x0BBBED14u, 0x2CE337AAu, 0x33D8023Bu,
    0x12955C88u, 0x0DAE6919u, 0x2EEFB451u, 0x31D481C0u, 0x1099DF73u, 0x0FA2EAE2u,
    0x30AC2068u, 0x2F9715F9u, 0x0EDA4B4Au, 0x11E17EDBu, 0x32A0A393u, 0x2D9B9602u,
    0x0CD6C8B1u, 0x13EDFD20u, 0x34B5279Eu, 0x2B8E120Fu, 0x0AC34CBCu, 0x15F8792Du,
    0x36B9A465u, 0x298291F4u, 0x08CFCF47u, 0x17F4FAD6u, 0x389E2F84u, 0x27A51A15u,
    0x06E844A6u, 0x19D37137u, 0x3A92AC7Fu, 0x25A999EEu, 0x04E4C75Du, 0x1BDFF2CCu,
    0x3C872872u, 0x23BC1DE3u, 0x02F14350u, 0x1DCA76C1u, 0x3E8BAB89u, 0x21B09E18u,
    0x00FDC0ABu, 0x1FC6F53Au, 0x3F702ADFu, 0x204B1F4Eu, 0x010641FDu, 0x1E3D746Cu,
    0x3D7CA924u, 0x22479CB5u, 0x030AC206u, 0x1C31F797u, 0x3B692D29u, 0x245218B8u,
    0x051F460Bu, 0x1A24739Au, 0x3965AED2u, 0x265E9B43u, 0x0713C5F0u, 0x1828F061u,
    0x37422533u, 0x287910A2u, 0x09344E11u, 0x160F7B80u, 0x354EA6C8u, 0x2A759359u,
    0x0B38CDEAu, 0x1403F87Bu, 0x335B22C5u, 0x2C601754u, 0x0D2D49E7u, 0x12167C76u,
    0x3157A13Eu, 0x2E6C94AFu, 0x0F21CA1Cu, 0x101AFF8Du, 0x2F143507u, 0x302F0096u,
    0x11625E25u, 0x0E596BB4u, 0x2D18B6FCu, 0x3223836Du, 0x136EDDDEu, 0x0C55E84Fu,
    0x2B0D32F1u, 0x34360760u, 0x157B59D3u, 0x0A406C42u, 0x2901B10Au, 0x363A849Bu,
    0x1777DA28u, 0x084CEFB9u, 0x27263AEBu, 0x381D0F7Au, 0x195051C9u, 0x066B6458u,
    0x252AB910u, 0x3A118C81u, 0x1B5CD232u, 0x0467E7A3u, 0x233F3D1Du, 0x3C04088Cu,
    0x1D49563Fu, 0x027263AEu, 0x2133BEE6u, 0x3E088B77u, 0x1F45D5C4u, 0x007EE055u,
    0x1FB8156Fu, 0x008320FEu, 0x21CE7E4Du, 0x3EF54BDCu, 0x1DB49694u, 0x028FA305u,
    0x23C2FDB6u, 0x3CF9C827u, 0x1BA11299u, 0x049A2708u, 0x25D779BBu, 0x3AEC4C2Au,
    0x19AD9162u, 0x0696A4F3u, 0x27DBFA40u, 0x38E0CFD1u, 0x178A1A83u, 0x08B12F12u,
    0x29FC71A1u, 0x36C74430u, 0x15869978u, 0x0ABDACE9u, 0x2BF0F25Au, 0x34CBC7CBu,
    0x13931D75u, 0x0CA828E4u, 0x2DE57657u, 0x32DE43C6u, 0x119F9E8Eu, 0x0EA4AB1Fu,
    0x2FE9F5ACu, 0x30D2C03Du, 0x0FDC0AB7u, 0x10E73F26u, 0x31AA6195u, 0x2E915404u,
    0x0DD0894Cu, 0x12EBBCDDu, 0x33A6E26Eu, 0x2C9DD7FFu, 0x0BC50D41u, 0x14FE38D0u,
    0x35B36663u, 0x2A8853F2u, 0x09C98EBAu, 0x16F2BB2Bu, 0x37BFE598u, 0x2884D009u,
    0x07EE055Bu, 0x18D530CAu, 0x39986E79u, 0x26A35BE8u, 0x05E286A0u, 0x1AD9B331u,
    0x3B94ED82u, 0x24AFD813u, 0x03F702ADu, 0x1CCC373Cu, 0x3D81698Fu, 0x22BA5C1Eu,
    0x01FB8156u, 0x1EC0B4C7u, 0x3F8DEA74u, 0x20B6DFE5u,
};
inline uint32_t crcNodeTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkWindowLinear: fixed-size block pool with an intrusive free list.
class ChunkWindowLinear {
public:
    explicit ChunkWindowLinear(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkWindowLinear() { for (void* c : chunks_) std::free(c); }
    ChunkWindowLinear(const ChunkWindowLinear&) = delete;
    ChunkWindowLinear& operator=(const ChunkWindowLinear&) = delete;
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

// GlyphSinkEx: ring of formatted log records; oldest overwritten when full.
class GlyphSinkEx {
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xE526E294u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x853C1835u; k = (k << 14) | (k >> 18); k *= 0xEA7E8361u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x67D8769Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x853C1835u; t = (t << 14) | (t >> 18); t *= 0xEA7E8361u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistry: vector with 32 inline slots before it touches the heap.
template <typename T>
class TicketRegistry {
public:
    TicketRegistry() : data_(inline_()), size_(0), cap_(32) {}
    ~TicketRegistry() { clear(); if (data_ != inline_()) std::free(data_); }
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

// ChannelWindow: fixed-size block pool with an intrusive free list.
class ChannelWindow {
public:
    explicit ChannelWindow(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ChannelWindow() { for (void* c : chunks_) std::free(c); }
    ChannelWindow(const ChannelWindow&) = delete;
    ChannelWindow& operator=(const ChannelWindow&) = delete;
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

enum class ReplicaState : uint16_t {
    Queued = 0,
    OneShot = 1,
    Resolved = 2,
    Reliable = 3,
    Locked = 4,
    Duplicate = 5,
    Clean = 12,
    Looping = 7,
    Draining = 16,
    Sensor = 9,
    Staged = 40,
    Idle = 44,
    Predicted = 24
};
inline const char* toString(ReplicaState v) {
    switch (v) {
        case ReplicaState::Queued: return "Queued";
        case ReplicaState::OneShot: return "OneShot";
        case ReplicaState::Resolved: return "Resolved";
        case ReplicaState::Reliable: return "Reliable";
        case ReplicaState::Locked: return "Locked";
        case ReplicaState::Duplicate: return "Duplicate";
        case ReplicaState::Clean: return "Clean";
        case ReplicaState::Looping: return "Looping";
        case ReplicaState::Draining: return "Draining";
        case ReplicaState::Sensor: return "Sensor";
        case ReplicaState::Staged: return "Staged";
        case ReplicaState::Idle: return "Idle";
        case ReplicaState::Predicted: return "Predicted";
    }
    return "?";
}

// EntryTrackerLite: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class EntryTrackerLite {
public:
    explicit EntryTrackerLite(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3720324334259702177ull) >> 34) & mask_; }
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

// LayerTracker: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class LayerTracker {
public:
    explicit LayerTracker(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 943669556076260431ull) >> 39) & mask_; }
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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x4EB9C69Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFDF637F7u; k = (k << 12) | (k >> 20); k *= 0xCBDA938Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEF820CCFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFDF637F7u; t = (t << 12) | (t >> 20); t *= 0xCBDA938Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphTable: vector with 4 inline slots before it touches the heap.
template <typename T>
class GlyphTable {
public:
    GlyphTable() : data_(inline_()), size_(0), cap_(4) {}
    ~GlyphTable() { clear(); if (data_ != inline_()) std::free(data_); }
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

// TicketSchedulerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class TicketSchedulerEx {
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

// TokenTable: reflected CRC table for polynomial 0xF0B52DCB.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x0D28EC30u, 0x1A51D860u, 0x17793450u, 0x34A3B0C0u, 0x398B5CF0u,
    0x2EF268A0u, 0x23DA8490u, 0x69476180u, 0x646F8DB0u, 0x7316B9E0u, 0x7E3E55D0u,
    0x5DE4D140u, 0x50CC3D70u, 0x47B50920u, 0x4A9DE510u, 0xD28EC300u, 0xDFA62F30u,
    0xC8DF1B60u, 0xC5F7F750u, 0xE62D73C0u, 0xEB059FF0u, 0xFC7CABA0u, 0xF1544790u,
    0xBBC9A280u, 0xB6E14EB0u, 0xA1987AE0u, 0xACB096D0u, 0x8F6A1240u, 0x8242FE70u,
    0x953BCA20u, 0x98132610u, 0x4477DD97u, 0x495F31A7u, 0x5E2605F7u, 0x530EE9C7u,
    0x70D46D57u, 0x7DFC8167u, 0x6A85B537u, 0x67AD5907u, 0x2D30BC17u, 0x20185027u,
    0x37616477u, 0x3A498847u, 0x19930CD7u, 0x14BBE0E7u, 0x03C2D4B7u, 0x0EEA3887u,
    0x96F91E97u, 0x9BD1F2A7u, 0x8CA8C6F7u, 0x81802AC7u, 0xA25AAE57u, 0xAF724267u,
    0xB80B7637u, 0xB5239A07u, 0xFFBE7F17u, 0xF2969327u, 0xE5EFA777u, 0xE8C74B47u,
    0xCB1DCFD7u, 0xC63523E7u, 0xD14C17B7u, 0xDC64FB87u, 0x88EFBB2Eu, 0x85C7571Eu,
    0x92BE634Eu, 0x9F968F7Eu, 0xBC4C0BEEu, 0xB164E7DEu, 0xA61DD38Eu, 0xAB353FBEu,
    0xE1A8DAAEu, 0xEC80369Eu, 0xFBF902CEu, 0xF6D1EEFEu, 0xD50B6A6Eu, 0xD823865Eu,
    0xCF5AB20Eu, 0xC2725E3Eu, 0x5A61782Eu, 0x5749941Eu, 0x4030A04Eu, 0x4D184C7Eu,
    0x6EC2C8EEu, 0x63EA24DEu, 0x7493108Eu, 0x79BBFCBEu, 0x332619AEu, 0x3E0EF59Eu,
    0x2977C1CEu, 0x245F2DFEu, 0x0785A96Eu, 0x0AAD455Eu, 0x1DD4710Eu, 0x10FC9D3Eu,
    0xCC9866B9u, 0xC1B08A89u, 0xD6C9BED9u, 0xDBE152E9u, 0xF83BD679u, 0xF5133A49u,
    0xE26A0E19u, 0xEF42E229u, 0xA5DF0739u, 0xA8F7EB09u, 0xBF8EDF59u, 0xB2A63369u,
    0x917CB7F9u, 0x9C545BC9u, 0x8B2D6F99u, 0x860583A9u, 0x1E16A5B9u, 0x133E4989u,
    0x04477DD9u, 0x096F91E9u, 0x2AB51579u, 0x279DF949u, 0x30E4CD19u, 0x3DCC2129u,
    0x7751C439u, 0x7A792809u, 0x6D001C59u, 0x6028F069u, 0x43F274F9u, 0x4EDA98C9u,
    0x59A3AC99u, 0x548B40A9u, 0xF0B52DCBu, 0xFD9DC1FBu, 0xEAE4F5ABu, 0xE7CC199Bu,
    0xC4169D0Bu, 0xC93E713Bu, 0xDE47456Bu, 0xD36FA95Bu, 0x99F24C4Bu, 0x94DAA07Bu,
    0x83A3942Bu, 0x8E8B781Bu, 0xAD51FC8Bu, 0xA07910BBu, 0xB70024EBu, 0xBA28C8DBu,
    0x223BEECBu, 0x2F1302FBu, 0x386A36ABu, 0x3542DA9Bu, 0x16985E0Bu, 0x1BB0B23Bu,
    0x0CC9866Bu, 0x01E16A5Bu, 0x4B7C8F4Bu, 0x4654637Bu, 0x512D572Bu, 0x5C05BB1Bu,
    0x7FDF3F8Bu, 0x72F7D3BBu, 0x658EE7EBu, 0x68A60BDBu, 0xB4C2F05Cu, 0xB9EA1C6Cu,
    0xAE93283Cu, 0xA3BBC40Cu, 0x8061409Cu, 0x8D49ACACu, 0x9A3098FCu, 0x971874CCu,
    0xDD8591DCu, 0xD0AD7DECu, 0xC7D449BCu, 0xCAFCA58Cu, 0xE926211Cu, 0xE40ECD2Cu,
    0xF377F97Cu, 0xFE5F154Cu, 0x664C335Cu, 0x6B64DF6Cu, 0x7C1DEB3Cu, 0x7135070Cu,
    0x52EF839Cu, 0x5FC76FACu, 0x48BE5BFCu, 0x4596B7CCu, 0x0F0B52DCu, 0x0223BEECu,
    0x155A8ABCu, 0x1872668Cu, 0x3BA8E21Cu, 0x36800E2Cu, 0x21F93A7Cu, 0x2CD1D64Cu,
    0x785A96E5u, 0x75727AD5u, 0x620B4E85u, 0x6F23A2B5u, 0x4CF92625u, 0x41D1CA15u,
    0x56A8FE45u, 0x5B801275u, 0x111DF765u, 0x1C351B55u, 0x0B4C2F05u, 0x0664C335u,
    0x25BE47A5u, 0x2896AB95u, 0x3FEF9FC5u, 0x32C773F5u, 0xAAD455E5u, 0xA7FCB9D5u,
    0xB0858D85u, 0xBDAD61B5u, 0x9E77E525u, 0x935F0915u, 0x84263D45u, 0x890ED175u,
    0xC3933465u, 0xCEBBD855u, 0xD9C2EC05u, 0xD4EA0035u, 0xF73084A5u, 0xFA186895u,
    0xED615CC5u, 0xE049B0F5u, 0x3C2D4B72u, 0x3105A742u, 0x267C9312u, 0x2B547F22u,
    0x088EFBB2u, 0x05A61782u, 0x12DF23D2u, 0x1FF7CFE2u, 0x556A2AF2u, 0x5842C6C2u,
    0x4F3BF292u, 0x42131EA2u, 0x61C99A32u, 0x6CE17602u, 0x7B984252u, 0x76B0AE62u,
    0xEEA38872u, 0xE38B6442u, 0xF4F25012u, 0xF9DABC22u, 0xDA0038B2u, 0xD728D482u,
    0xC051E0D2u, 0xCD790CE2u, 0x87E4E9F2u, 0x8ACC05C2u, 0x9DB53192u, 0x909DDDA2u,
    0xB3475932u, 0xBE6FB502u, 0xA9168152u, 0xA43E6D62u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
