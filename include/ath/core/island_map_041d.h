// include/ath/core/island_map_041d.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <mutex>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <memory>
#include <new>
#include <vector>
#include <cstring>
#include <condition_variable>
#include <string>
#include "ath/ui/node_arena_0e0d.h"

namespace ath::core {

static constexpr const char* kBuild_041d = "41.30-beta";

// RegionCacheDense: vector with 16 inline slots before it touches the heap.
template <typename T>
class RegionCacheDense {
public:
    RegionCacheDense() : data_(inline_()), size_(0), cap_(16) {}
    ~RegionCacheDense() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[16 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

inline uint32_t hashPacketMixShared(const void* data, size_t n, uint32_t seed = 0x182680EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9DA8173Fu; k = (k << 12) | (k >> 20); k *= 0x67FCF519u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFD08D7C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9DA8173Fu; t = (t << 12) | (t >> 20); t *= 0x67FCF519u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerModeLite : uint16_t {
    None = 0,
    Retired = 1,
    Streaming = 8,
    Shared = 12,
    Authoritative = 9,
    Pending = 10,
    Unreliable = 6,
    Sequenced = 28,
    Queued = 11,
    Sleeping = 13,
    Muted = 20,
    Clean = 44,
    Evicted = 14,
    Closed = 26,
    Occluded = 29,
    Ducked = 15,
    Awake = 16,
    Predicted = 17,
    Unique = 72,
    Visible = 38,
    Interpolated = 21,
    Idle = 22
};
inline const char* toString(LayerModeLite v) {
    switch (v) {
        case LayerModeLite::None: return "None";
        case LayerModeLite::Retired: return "Retired";
        case LayerModeLite::Streaming: return "Streaming";
        case LayerModeLite::Shared: return "Shared";
        case LayerModeLite::Authoritative: return "Authoritative";
        case LayerModeLite::Pending: return "Pending";
        case LayerModeLite::Unreliable: return "Unreliable";
        case LayerModeLite::Sequenced: return "Sequenced";
        case LayerModeLite::Queued: return "Queued";
        case LayerModeLite::Sleeping: return "Sleeping";
        case LayerModeLite::Muted: return "Muted";
        case LayerModeLite::Clean: return "Clean";
        case LayerModeLite::Evicted: return "Evicted";
        case LayerModeLite::Closed: return "Closed";
        case LayerModeLite::Occluded: return "Occluded";
        case LayerModeLite::Ducked: return "Ducked";
        case LayerModeLite::Awake: return "Awake";
        case LayerModeLite::Predicted: return "Predicted";
        case LayerModeLite::Unique: return "Unique";
        case LayerModeLite::Visible: return "Visible";
        case LayerModeLite::Interpolated: return "Interpolated";
        case LayerModeLite::Idle: return "Idle";
    }
    return "?";
}

// SlotStore: bump allocator, reset per frame; never frees individual allocations.
class SlotStore {
public:
    explicit SlotStore(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotStore() { std::free(base_); }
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

// SpanTableLite: reflected CRC table for polynomial 0x5B50CA03.
static const uint32_t kSpanTableLite[256] = {
    0x00000000u, 0x79FC585Eu, 0x455924BBu, 0x3CA57CE5u, 0x3C13DD71u, 0x45EF852Fu,
    0x794AF9CAu, 0x00B6A194u, 0x7827BAE2u, 0x01DBE2BCu, 0x3D7E9E59u, 0x4482C607u,
    0x44346793u, 0x3DC83FCDu, 0x016D4328u, 0x78911B76u, 0x46EEE1C3u, 0x3F12B99Du,
    0x03B7C578u, 0x7A4B9D26u, 0x7AFD3CB2u, 0x030164ECu, 0x3FA41809u, 0x46584057u,
    0x3EC95B21u, 0x4735037Fu, 0x7B907F9Au, 0x026C27C4u, 0x02DA8650u, 0x7B26DE0Eu,
    0x4783A2EBu, 0x3E7FFAB5u, 0x3B7C5781u, 0x42800FDFu, 0x7E25733Au, 0x07D92B64u,
    0x076F8AF0u, 0x7E93D2AEu, 0x4236AE4Bu, 0x3BCAF615u, 0x435BED63u, 0x3AA7B53Du,
    0x0602C9D8u, 0x7FFE9186u, 0x7F483012u, 0x06B4684Cu, 0x3A1114A9u, 0x43ED4CF7u,
    0x7D92B642u, 0x046EEE1Cu, 0x38CB92F9u, 0x4137CAA7u, 0x41816B33u, 0x387D336Du,
    0x04D84F88u, 0x7D2417D6u, 0x05B50CA0u, 0x7C4954FEu, 0x40EC281Bu, 0x39107045u,
    0x39A6D1D1u, 0x405A898Fu, 0x7CFFF56Au, 0x0503AD34u, 0x76F8AF02u, 0x0F04F75Cu,
    0x33A18BB9u, 0x4A5DD3E7u, 0x4AEB7273u, 0x33172A2Du, 0x0FB256C8u, 0x764E0E96u,
    0x0EDF15E0u, 0x77234DBEu, 0x4B86315Bu, 0x327A6905u, 0x32CCC891u, 0x4B3090CFu,
    0x7795EC2Au, 0x0E69B474u, 0x30164EC1u, 0x49EA169Fu, 0x754F6A7Au, 0x0CB33224u,
    0x0C0593B0u, 0x75F9CBEEu, 0x495CB70Bu, 0x30A0EF55u, 0x4831F423u, 0x31CDAC7Du,
    0x0D68D098u, 0x749488C6u, 0x74222952u, 0x0DDE710Cu, 0x317B0DE9u, 0x488755B7u,
    0x4D84F883u, 0x3478A0DDu, 0x08DDDC38u, 0x71218466u, 0x719725F2u, 0x086B7DACu,
    0x34CE0149u, 0x4D325917u, 0x35A34261u, 0x4C5F1A3Fu, 0x70FA66DAu, 0x09063E84u,
    0x09B09F10u, 0x704CC74Eu, 0x4CE9BBABu, 0x3515E3F5u, 0x0B6A1940u, 0x7296411Eu,
    0x4E333DFBu, 0x37CF65A5u, 0x3779C431u, 0x4E859C6Fu, 0x7220E08Au, 0x0BDCB8D4u,
    0x734DA3A2u, 0x0AB1FBFCu, 0x36148719u, 0x4FE8DF47u, 0x4F5E7ED3u, 0x36A2268Du,
    0x0A075A68u, 0x73FB0236u, 0x5B50CA03u, 0x22AC925Du, 0x1E09EEB8u, 0x67F5B6E6u,
    0x67431772u, 0x1EBF4F2Cu, 0x221A33C9u, 0x5BE66B97u, 0x237770E1u, 0x5A8B28BFu,
    0x662E545Au, 0x1FD20C04u, 0x1F64AD90u, 0x6698F5CEu, 0x5A3D892Bu, 0x23C1D175u,
    0x1DBE2BC0u, 0x6442739Eu, 0x58E70F7Bu, 0x211B5725u, 0x21ADF6B1u, 0x5851AEEFu,
    0x64F4D20Au, 0x1D088A54u, 0x65999122u, 0x1C65C97Cu, 0x20C0B599u, 0x593CEDC7u,
    0x598A4C53u, 0x2076140Du, 0x1CD368E8u, 0x652F30B6u, 0x602C9D82u, 0x19D0C5DCu,
    0x2575B939u, 0x5C89E167u, 0x5C3F40F3u, 0x25C318ADu, 0x19666448u, 0x609A3C16u,
    0x180B2760u, 0x61F77F3Eu, 0x5D5203DBu, 0x24AE5B85u, 0x2418FA11u, 0x5DE4A24Fu,
    0x6141DEAAu, 0x18BD86F4u, 0x26C27C41u, 0x5F3E241Fu, 0x639B58FAu, 0x1A6700A4u,
    0x1AD1A130u, 0x632DF96Eu, 0x5F88858Bu, 0x2674DDD5u, 0x5EE5C6A3u, 0x27199EFDu,
    0x1BBCE218u, 0x6240BA46u, 0x62F61BD2u, 0x1B0A438Cu, 0x27AF3F69u, 0x5E536737u,
    0x2DA86501u, 0x54543D5Fu, 0x68F141BAu, 0x110D19E4u, 0x11BBB870u, 0x6847E02Eu,
    0x54E29CCBu, 0x2D1EC495u, 0x558FDFE3u, 0x2C7387BDu, 0x10D6FB58u, 0x692AA306u,
    0x699C0292u, 0x10605ACCu, 0x2CC52629u, 0x55397E77u, 0x6B4684C2u, 0x12BADC9Cu,
    0x2E1FA079u, 0x57E3F827u, 0x575559B3u, 0x2EA901EDu, 0x120C7D08u, 0x6BF02556u,
    0x13613E20u, 0x6A9D667Eu, 0x56381A9Bu, 0x2FC442C5u, 0x2F72E351u, 0x568EBB0Fu,
    0x6A2BC7EAu, 0x13D79FB4u, 0x16D43280u, 0x6F286ADEu, 0x538D163Bu, 0x2A714E65u,
    0x2AC7EFF1u, 0x533BB7AFu, 0x6F9ECB4Au, 0x16629314u, 0x6EF38862u, 0x170FD03Cu,
    0x2BAAACD9u, 0x5256F487u, 0x52E05513u, 0x2B1C0D4Du, 0x17B971A8u, 0x6E4529F6u,
    0x503AD343u, 0x29C68B1Du, 0x1563F7F8u, 0x6C9FAFA6u, 0x6C290E32u, 0x15D5566Cu,
    0x29702A89u, 0x508C72D7u, 0x281D69A1u, 0x51E131FFu, 0x6D444D1Au, 0x14B81544u,
    0x140EB4D0u, 0x6DF2EC8Eu, 0x5157906Bu, 0x28ABC835u,
};
inline uint32_t crcSpanTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x1B8D9CAFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB0824E9u; k = (k << 16) | (k >> 16); k *= 0xA5EC9BD9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x829DB547u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB0824E9u; t = (t << 16) | (t >> 16); t *= 0xA5EC9BD9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanTree {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputCursor: bump allocator, reset per frame; never frees individual allocations.
class InputCursor {
public:
    explicit InputCursor(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputCursor() { std::free(base_); }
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

// BoneSchedulerPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BoneSchedulerPacked {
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

// RegionVecLinear: 3-component vector helpers.
struct RegionVecLinear { float x, y, z; };
inline RegionVecLinear operator+(RegionVecLinear a, RegionVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLinear operator-(RegionVecLinear a, RegionVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLinear operator*(RegionVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLinear a, RegionVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLinear cross(RegionVecLinear a, RegionVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLinear a) { return std::sqrt(dot(a, a)); }
inline RegionVecLinear normalize(RegionVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecLinear{0, 0, 0}; }
inline RegionVecLinear lerp(RegionVecLinear a, RegionVecLinear b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandGridMt: vector with 32 inline slots before it touches the heap.
template <typename T>
class IslandGridMt {
public:
    IslandGridMt() : data_(inline_()), size_(0), cap_(32) {}
    ~IslandGridMt() { clear(); if (data_ != inline_()) std::free(data_); }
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

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// ReplicaList: vector with 8 inline slots before it touches the heap.
template <typename T>
class ReplicaList {
public:
    ReplicaList() : data_(inline_()), size_(0), cap_(8) {}
    ~ReplicaList() { clear(); if (data_ != inline_()) std::free(data_); }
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

// AnchorQueue: fixed-size block pool with an intrusive free list.
class AnchorQueue {
public:
    explicit AnchorQueue(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorQueue() { for (void* c : chunks_) std::free(c); }
    AnchorQueue(const AnchorQueue&) = delete;
    AnchorQueue& operator=(const AnchorQueue&) = delete;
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

// BatchTableOrdered: reflected CRC table for polynomial 0xE32911FD.
static const uint32_t kBatchTableOrdered[256] = {
    0x00000000u, 0xDEB0EB69u, 0x7B33F529u, 0xA5831E40u, 0xF667EA52u, 0x28D7013Bu,
    0x8D541F7Bu, 0x53E4F412u, 0x2A9DF75Fu, 0xF42D1C36u, 0x51AE0276u, 0x8F1EE91Fu,
    0xDCFA1D0Du, 0x024AF664u, 0xA7C9E824u, 0x7979034Du, 0x553BEEBEu, 0x8B8B05D7u,
    0x2E081B97u, 0xF0B8F0FEu, 0xA35C04ECu, 0x7DECEF85u, 0xD86FF1C5u, 0x06DF1AACu,
    0x7FA619E1u, 0xA116F288u, 0x0495ECC8u, 0xDA2507A1u, 0x89C1F3B3u, 0x577118DAu,
    0xF2F2069Au, 0x2C42EDF3u, 0xAA77DD7Cu, 0x74C73615u, 0xD1442855u, 0x0FF4C33Cu,
    0x5C10372Eu, 0x82A0DC47u, 0x2723C207u, 0xF993296Eu, 0x80EA2A23u, 0x5E5AC14Au,
    0xFBD9DF0Au, 0x25693463u, 0x768DC071u, 0xA83D2B18u, 0x0DBE3558u, 0xD30EDE31u,
    0xFF4C33C2u, 0x21FCD8ABu, 0x847FC6EBu, 0x5ACF2D82u, 0x092BD990u, 0xD79B32F9u,
    0x72182CB9u, 0xACA8C7D0u, 0xD5D1C49Du, 0x0B612FF4u, 0xAEE231B4u, 0x7052DADDu,
    0x23B62ECFu, 0xFD06C5A6u, 0x5885DBE6u, 0x8635308Fu, 0x92BD9903u, 0x4C0D726Au,
    0xE98E6C2Au, 0x373E8743u, 0x64DA7351u, 0xBA6A9838u, 0x1FE98678u, 0xC1596D11u,
    0xB8206E5Cu, 0x66908535u, 0xC3139B75u, 0x1DA3701Cu, 0x4E47840Eu, 0x90F76F67u,
    0x35747127u, 0xEBC49A4Eu, 0xC78677BDu, 0x19369CD4u, 0xBCB58294u, 0x620569FDu,
    0x31E19DEFu, 0xEF517686u, 0x4AD268C6u, 0x946283AFu, 0xED1B80E2u, 0x33AB6B8Bu,
    0x962875CBu, 0x48989EA2u, 0x1B7C6AB0u, 0xC5CC81D9u, 0x604F9F99u, 0xBEFF74F0u,
    0x38CA447Fu, 0xE67AAF16u, 0x43F9B156u, 0x9D495A3Fu, 0xCEADAE2Du, 0x101D4544u,
    0xB59E5B04u, 0x6B2EB06Du, 0x1257B320u, 0xCCE75849u, 0x69644609u, 0xB7D4AD60u,
    0xE4305972u, 0x3A80B21Bu, 0x9F03AC5Bu, 0x41B34732u, 0x6DF1AAC1u, 0xB34141A8u,
    0x16C25FE8u, 0xC872B481u, 0x9B964093u, 0x4526ABFAu, 0xE0A5B5BAu, 0x3E155ED3u,
    0x476C5D9Eu, 0x99DCB6F7u, 0x3C5FA8B7u, 0xE2EF43DEu, 0xB10BB7CCu, 0x6FBB5CA5u,
    0xCA3842E5u, 0x1488A98Cu, 0xE32911FDu, 0x3D99FA94u, 0x981AE4D4u, 0x46AA0FBDu,
    0x154EFBAFu, 0xCBFE10C6u, 0x6E7D0E86u, 0xB0CDE5EFu, 0xC9B4E6A2u, 0x17040DCBu,
    0xB287138Bu, 0x6C37F8E2u, 0x3FD30CF0u, 0xE163E799u, 0x44E0F9D9u, 0x9A5012B0u,
    0xB612FF43u, 0x68A2142Au, 0xCD210A6Au, 0x1391E103u, 0x40751511u, 0x9EC5FE78u,
    0x3B46E038u, 0xE5F60B51u, 0x9C8F081Cu, 0x423FE375u, 0xE7BCFD35u, 0x390C165Cu,
    0x6AE8E24Eu, 0xB4580927u, 0x11DB1767u, 0xCF6BFC0Eu, 0x495ECC81u, 0x97EE27E8u,
    0x326D39A8u, 0xECDDD2C1u, 0xBF3926D3u, 0x6189CDBAu, 0xC40AD3FAu, 0x1ABA3893u,
    0x63C33BDEu, 0xBD73D0B7u, 0x18F0CEF7u, 0xC640259Eu, 0x95A4D18Cu, 0x4B143AE5u,
    0xEE9724A5u, 0x3027CFCCu, 0x1C65223Fu, 0xC2D5C956u, 0x6756D716u, 0xB9E63C7Fu,
    0xEA02C86Du, 0x34B22304u, 0x91313D44u, 0x4F81D62Du, 0x36F8D560u, 0xE8483E09u,
    0x4DCB2049u, 0x937BCB20u, 0xC09F3F32u, 0x1E2FD45Bu, 0xBBACCA1Bu, 0x651C2172u,
    0x719488FEu, 0xAF246397u, 0x0AA77DD7u, 0xD41796BEu, 0x87F362ACu, 0x594389C5u,
    0xFCC09785u, 0x22707CECu, 0x5B097FA1u, 0x85B994C8u, 0x203A8A88u, 0xFE8A61E1u,
    0xAD6E95F3u, 0x73DE7E9Au, 0xD65D60DAu, 0x08ED8BB3u, 0x24AF6640u, 0xFA1F8D29u,
    0x5F9C9369u, 0x812C7800u, 0xD2C88C12u, 0x0C78677Bu, 0xA9FB793Bu, 0x774B9252u,
    0x0E32911Fu, 0xD0827A76u, 0x75016436u, 0xABB18F5Fu, 0xF8557B4Du, 0x26E59024u,
    0x83668E64u, 0x5DD6650Du, 0xDBE35582u, 0x0553BEEBu, 0xA0D0A0ABu, 0x7E604BC2u,
    0x2D84BFD0u, 0xF33454B9u, 0x56B74AF9u, 0x8807A190u, 0xF17EA2DDu, 0x2FCE49B4u,
    0x8A4D57F4u, 0x54FDBC9Du, 0x0719488Fu, 0xD9A9A3E6u, 0x7C2ABDA6u, 0xA29A56CFu,
    0x8ED8BB3Cu, 0x50685055u, 0xF5EB4E15u, 0x2B5BA57Cu, 0x78BF516Eu, 0xA60FBA07u,
    0x038CA447u, 0xDD3C4F2Eu, 0xA4454C63u, 0x7AF5A70Au, 0xDF76B94Au, 0x01C65223u,
    0x5222A631u, 0x8C924D58u, 0x29115318u, 0xF7A1B871u,
};
inline uint32_t crcBatchTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class HandleQueue {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputTableLocal: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class InputTableLocal {
public:
    explicit InputTableLocal(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4078048422418711633ull) >> 35) & mask_; }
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

// IslandVecOrdered: 3-component vector helpers.
struct IslandVecOrdered { float x, y, z; };
inline IslandVecOrdered operator+(IslandVecOrdered a, IslandVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecOrdered operator-(IslandVecOrdered a, IslandVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecOrdered operator*(IslandVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecOrdered a, IslandVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecOrdered cross(IslandVecOrdered a, IslandVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecOrdered a) { return std::sqrt(dot(a, a)); }
inline IslandVecOrdered normalize(IslandVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecOrdered{0, 0, 0}; }
inline IslandVecOrdered lerp(IslandVecOrdered a, IslandVecOrdered b, float t) { return a + (b - a) * t; }

// ChunkPlannerEx: bump allocator, reset per frame; never frees individual allocations.
class ChunkPlannerEx {
public:
    explicit ChunkPlannerEx(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkPlannerEx() { std::free(base_); }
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

// VoiceSetLocal: fixed-size block pool with an intrusive free list.
class VoiceSetLocal {
public:
    explicit VoiceSetLocal(size_t blockSize = 128, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceSetLocal() { for (void* c : chunks_) std::free(c); }
    VoiceSetLocal(const VoiceSetLocal&) = delete;
    VoiceSetLocal& operator=(const VoiceSetLocal&) = delete;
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

enum class SlotKind : uint16_t {
    Duplicate = 0,
    None = 1,
    Trigger = 2,
    Active = 12,
    Streaming = 16,
    Draining = 20,
    Idle = 13,
    Resolved = 28,
    Evicted = 8,
    Visible = 18,
    Unique = 40,
    Predicted = 22,
    Acked = 14,
    Awake = 15,
    Ready = 17,
    Static = 19,
    Culled = 21,
    Retired = 34
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::None: return "None";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Active: return "Active";
        case SlotKind::Streaming: return "Streaming";
        case SlotKind::Draining: return "Draining";
        case SlotKind::Idle: return "Idle";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Evicted: return "Evicted";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Static: return "Static";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Retired: return "Retired";
    }
    return "?";
}

// FenceReader: fixed-size block pool with an intrusive free list.
class FenceReader {
public:
    explicit FenceReader(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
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

// RegionHeap: vector with 32 inline slots before it touches the heap.
template <typename T>
class RegionHeap {
public:
    RegionHeap() : data_(inline_()), size_(0), cap_(32) {}
    ~RegionHeap() { clear(); if (data_ != inline_()) std::free(data_); }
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

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// ShardResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ShardResolver {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanIndex {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
