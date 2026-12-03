// src/core/containers/layer_buffer_015d.h
// ath engine 41.30-beta -- core/containers
#pragma once
#include <cstdint>
#include <vector>
#include <utility>
#include <cstring>
#include <algorithm>
#include <string>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <cstddef>
#include "ath/audio/cursor_window_0185.h"
#include "ath/render/layer_table_0687.h"

namespace ath::core {

static constexpr const char* kBuild_015d = "41.30-beta";

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// TileWindow: fixed-size block pool with an intrusive free list.
class TileWindow {
public:
    explicit TileWindow(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~TileWindow() { for (void* c : chunks_) std::free(c); }
    TileWindow(const TileWindow&) = delete;
    TileWindow& operator=(const TileWindow&) = delete;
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

// VoiceTrackerPacked: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class VoiceTrackerPacked {
public:
    explicit VoiceTrackerPacked(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5206047719760507875ull) >> 22) & mask_; }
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

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class LayerResolver {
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

// GlyphResolverLite: vector with 8 inline slots before it touches the heap.
template <typename T>
class GlyphResolverLite {
public:
    GlyphResolverLite() : data_(inline_()), size_(0), cap_(8) {}
    ~GlyphResolverLite() { clear(); if (data_ != inline_()) std::free(data_); }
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

// BucketFilter: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class BucketFilter {
public:
    explicit BucketFilter(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6902241950876215003ull) >> 24) & mask_; }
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

// LaneWindowLite: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class LaneWindowLite {
public:
    explicit LaneWindowLite(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5130474997624859999ull) >> 27) & mask_; }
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

// IslandRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class IslandRing {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenList: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TokenList {
public:
    explicit TokenList(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 551294591607566881ull) >> 36) & mask_; }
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

// SlotTrackerLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotTrackerLinear {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketTable: reflected CRC table for polynomial 0xAFAC97F9.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0xF41C9AB5u, 0xB7601A99u, 0x437C802Cu, 0x31991AC1u, 0xC5858074u,
    0x86F90058u, 0x72E59AEDu, 0x63323582u, 0x972EAF37u, 0xD4522F1Bu, 0x204EB5AEu,
    0x52AB2F43u, 0xA6B7B5F6u, 0xE5CB35DAu, 0x11D7AF6Fu, 0xC6646B04u, 0x3278F1B1u,
    0x7104719Du, 0x8518EB28u, 0xF7FD71C5u, 0x03E1EB70u, 0x409D6B5Cu, 0xB481F1E9u,
    0xA5565E86u, 0x514AC433u, 0x1236441Fu, 0xE62ADEAAu, 0x94CF4447u, 0x60D3DEF2u,
    0x23AF5EDEu, 0xD7B3C46Bu, 0xD391F9FBu, 0x278D634Eu, 0x64F1E362u, 0x90ED79D7u,
    0xE208E33Au, 0x1614798Fu, 0x5568F9A3u, 0xA1746316u, 0xB0A3CC79u, 0x44BF56CCu,
    0x07C3D6E0u, 0xF3DF4C55u, 0x813AD6B8u, 0x75264C0Du, 0x365ACC21u, 0xC2465694u,
    0x15F592FFu, 0xE1E9084Au, 0xA2958866u, 0x568912D3u, 0x246C883Eu, 0xD070128Bu,
    0x930C92A7u, 0x67100812u, 0x76C7A77Du, 0x82DB3DC8u, 0xC1A7BDE4u, 0x35BB2751u,
    0x475EBDBCu, 0xB3422709u, 0xF03EA725u, 0x04223D90u, 0xF87ADC05u, 0x0C6646B0u,
    0x4F1AC69Cu, 0xBB065C29u, 0xC9E3C6C4u, 0x3DFF5C71u, 0x7E83DC5Du, 0x8A9F46E8u,
    0x9B48E987u, 0x6F547332u, 0x2C28F31Eu, 0xD83469ABu, 0xAAD1F346u, 0x5ECD69F3u,
    0x1DB1E9DFu, 0xE9AD736Au, 0x3E1EB701u, 0xCA022DB4u, 0x897EAD98u, 0x7D62372Du,
    0x0F87ADC0u, 0xFB9B3775u, 0xB8E7B759u, 0x4CFB2DECu, 0x5D2C8283u, 0xA9301836u,
    0xEA4C981Au, 0x1E5002AFu, 0x6CB59842u, 0x98A902F7u, 0xDBD582DBu, 0x2FC9186Eu,
    0x2BEB25FEu, 0xDFF7BF4Bu, 0x9C8B3F67u, 0x6897A5D2u, 0x1A723F3Fu, 0xEE6EA58Au,
    0xAD1225A6u, 0x590EBF13u, 0x48D9107Cu, 0xBCC58AC9u, 0xFFB90AE5u, 0x0BA59050u,
    0x79400ABDu, 0x8D5C9008u, 0xCE201024u, 0x3A3C8A91u, 0xED8F4EFAu, 0x1993D44Fu,
    0x5AEF5463u, 0xAEF3CED6u, 0xDC16543Bu, 0x280ACE8Eu, 0x6B764EA2u, 0x9F6AD417u,
    0x8EBD7B78u, 0x7AA1E1CDu, 0x39DD61E1u, 0xCDC1FB54u, 0xBF2461B9u, 0x4B38FB0Cu,
    0x08447B20u, 0xFC58E195u, 0xAFAC97F9u, 0x5BB00D4Cu, 0x18CC8D60u, 0xECD017D5u,
    0x9E358D38u, 0x6A29178Du, 0x295597A1u, 0xDD490D14u, 0xCC9EA27Bu, 0x388238CEu,
    0x7BFEB8E2u, 0x8FE22257u, 0xFD07B8BAu, 0x091B220Fu, 0x4A67A223u, 0xBE7B3896u,
    0x69C8FCFDu, 0x9DD46648u, 0xDEA8E664u, 0x2AB47CD1u, 0x5851E63Cu, 0xAC4D7C89u,
    0xEF31FCA5u, 0x1B2D6610u, 0x0AFAC97Fu, 0xFEE653CAu, 0xBD9AD3E6u, 0x49864953u,
    0x3B63D3BEu, 0xCF7F490Bu, 0x8C03C927u, 0x781F5392u, 0x7C3D6E02u, 0x8821F4B7u,
    0xCB5D749Bu, 0x3F41EE2Eu, 0x4DA474C3u, 0xB9B8EE76u, 0xFAC46E5Au, 0x0ED8F4EFu,
    0x1F0F5B80u, 0xEB13C135u, 0xA86F4119u, 0x5C73DBACu, 0x2E964141u, 0xDA8ADBF4u,
    0x99F65BD8u, 0x6DEAC16Du, 0xBA590506u, 0x4E459FB3u, 0x0D391F9Fu, 0xF925852Au,
    0x8BC01FC7u, 0x7FDC8572u, 0x3CA0055Eu, 0xC8BC9FEBu, 0xD96B3084u, 0x2D77AA31u,
    0x6E0B2A1Du, 0x9A17B0A8u, 0xE8F22A45u, 0x1CEEB0F0u, 0x5F9230DCu, 0xAB8EAA69u,
    0x57D64BFCu, 0xA3CAD149u, 0xE0B65165u, 0x14AACBD0u, 0x664F513Du, 0x9253CB88u,
    0xD12F4BA4u, 0x2533D111u, 0x34E47E7Eu, 0xC0F8E4CBu, 0x838464E7u, 0x7798FE52u,
    0x057D64BFu, 0xF161FE0Au, 0xB21D7E26u, 0x4601E493u, 0x91B220F8u, 0x65AEBA4Du,
    0x26D23A61u, 0xD2CEA0D4u, 0xA02B3A39u, 0x5437A08Cu, 0x174B20A0u, 0xE357BA15u,
    0xF280157Au, 0x069C8FCFu, 0x45E00FE3u, 0xB1FC9556u, 0xC3190FBBu, 0x3705950Eu,
    0x74791522u, 0x80658F97u, 0x8447B207u, 0x705B28B2u, 0x3327A89Eu, 0xC73B322Bu,
    0xB5DEA8C6u, 0x41C23273u, 0x02BEB25Fu, 0xF6A228EAu, 0xE7758785u, 0x13691D30u,
    0x50159D1Cu, 0xA40907A9u, 0xD6EC9D44u, 0x22F007F1u, 0x618C87DDu, 0x95901D68u,
    0x4223D903u, 0xB63F43B6u, 0xF543C39Au, 0x015F592Fu, 0x73BAC3C2u, 0x87A65977u,
    0xC4DAD95Bu, 0x30C643EEu, 0x2111EC81u, 0xD50D7634u, 0x9671F618u, 0x626D6CADu,
    0x1088F640u, 0xE4946CF5u, 0xA7E8ECD9u, 0x53F4766Cu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenRingSparse: vector with 8 inline slots before it touches the heap.
template <typename T>
class TokenRingSparse {
public:
    TokenRingSparse() : data_(inline_()), size_(0), cap_(8) {}
    ~TokenRingSparse() { clear(); if (data_ != inline_()) std::free(data_); }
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

// PixelIndexSparse: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class PixelIndexSparse {
public:
    explicit PixelIndexSparse(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3687519006330590007ull) >> 35) & mask_; }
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
