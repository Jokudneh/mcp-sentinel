// src/core/containers/slot_registry_02ed.h
// ath engine 41.30-beta -- core/containers
#pragma once
#include <atomic>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <utility>
#include "ath/net/token_reader_0d0a.h"

namespace ath::core {

static constexpr const char* kBuild_02ed = "41.30-beta";

enum class FrameModeStable : uint16_t {
    Draining = 0,
    Visible = 2,
    Sleeping = 3,
    Authoritative = 4,
    Ready = 16,
    Sequenced = 5,
    Resolved = 6,
    Occluded = 28,
    Dynamic = 17,
    Faded = 9,
    Unique = 10,
    OneShot = 22,
    Lost = 48,
    Locked = 13,
    Clean = 56,
    Awake = 30,
    Queued = 18,
    Ducked = 19,
    Trigger = 20,
    Staged = 38,
    Late = 40,
    Kinematic = 21,
    Pending = 23,
    Predicted = 24,
    Reliable = 96,
    Unreliable = 25,
    Muted = 26,
    Sensor = 108,
    Looping = 57,
    Ordered = 29,
    Corrected = 60,
    Interpolated = 31,
    Evicted = 32,
    Open = 132
};
inline const char* toString(FrameModeStable v) {
    switch (v) {
        case FrameModeStable::Draining: return "Draining";
        case FrameModeStable::Visible: return "Visible";
        case FrameModeStable::Sleeping: return "Sleeping";
        case FrameModeStable::Authoritative: return "Authoritative";
        case FrameModeStable::Ready: return "Ready";
        case FrameModeStable::Sequenced: return "Sequenced";
        case FrameModeStable::Resolved: return "Resolved";
        case FrameModeStable::Occluded: return "Occluded";
        case FrameModeStable::Dynamic: return "Dynamic";
        case FrameModeStable::Faded: return "Faded";
        case FrameModeStable::Unique: return "Unique";
        case FrameModeStable::OneShot: return "OneShot";
        case FrameModeStable::Lost: return "Lost";
        case FrameModeStable::Locked: return "Locked";
        case FrameModeStable::Clean: return "Clean";
        case FrameModeStable::Awake: return "Awake";
        case FrameModeStable::Queued: return "Queued";
        case FrameModeStable::Ducked: return "Ducked";
        case FrameModeStable::Trigger: return "Trigger";
        case FrameModeStable::Staged: return "Staged";
        case FrameModeStable::Late: return "Late";
        case FrameModeStable::Kinematic: return "Kinematic";
        case FrameModeStable::Pending: return "Pending";
        case FrameModeStable::Predicted: return "Predicted";
        case FrameModeStable::Reliable: return "Reliable";
        case FrameModeStable::Unreliable: return "Unreliable";
        case FrameModeStable::Muted: return "Muted";
        case FrameModeStable::Sensor: return "Sensor";
        case FrameModeStable::Looping: return "Looping";
        case FrameModeStable::Ordered: return "Ordered";
        case FrameModeStable::Corrected: return "Corrected";
        case FrameModeStable::Interpolated: return "Interpolated";
        case FrameModeStable::Evicted: return "Evicted";
        case FrameModeStable::Open: return "Open";
    }
    return "?";
}

// GlyphSamplerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphSamplerEx {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleRegistryPacked: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class HandleRegistryPacked {
public:
    explicit HandleRegistryPacked(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7071015035980487903ull) >> 27) & mask_; }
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

// TokenSchedulerOrdered: vector with 16 inline slots before it touches the heap.
template <typename T>
class TokenSchedulerOrdered {
public:
    TokenSchedulerOrdered() : data_(inline_()), size_(0), cap_(16) {}
    ~TokenSchedulerOrdered() { clear(); if (data_ != inline_()) std::free(data_); }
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

// TokenTableOrdered: reflected CRC table for polynomial 0x98B8D965.
static const uint32_t kTokenTableOrdered[256] = {
    0x00000000u, 0x58DD2382u, 0xB1BA4704u, 0xE9676486u, 0x52053CC3u, 0x0AD81F41u,
    0xE3BF7BC7u, 0xBB625845u, 0xA40A7986u, 0xFCD75A04u, 0x15B03E82u, 0x4D6D1D00u,
    0xF60F4545u, 0xAED266C7u, 0x47B50241u, 0x1F6821C3u, 0x796541C7u, 0x21B86245u,
    0xC8DF06C3u, 0x90022541u, 0x2B607D04u, 0x73BD5E86u, 0x9ADA3A00u, 0xC2071982u,
    0xDD6F3841u, 0x85B21BC3u, 0x6CD57F45u, 0x34085CC7u, 0x8F6A0482u, 0xD7B72700u,
    0x3ED04386u, 0x660D6004u, 0xF2CA838Eu, 0xAA17A00Cu, 0x4370C48Au, 0x1BADE708u,
    0xA0CFBF4Du, 0xF8129CCFu, 0x1175F849u, 0x49A8DBCBu, 0x56C0FA08u, 0x0E1DD98Au,
    0xE77ABD0Cu, 0xBFA79E8Eu, 0x04C5C6CBu, 0x5C18E549u, 0xB57F81CFu, 0xEDA2A24Du,
    0x8BAFC249u, 0xD372E1CBu, 0x3A15854Du, 0x62C8A6CFu, 0xD9AAFE8Au, 0x8177DD08u,
    0x6810B98Eu, 0x30CD9A0Cu, 0x2FA5BBCFu, 0x7778984Du, 0x9E1FFCCBu, 0xC6C2DF49u,
    0x7DA0870Cu, 0x257DA48Eu, 0xCC1AC008u, 0x94C7E38Au, 0xD4E4B5D7u, 0x8C399655u,
    0x655EF2D3u, 0x3D83D151u, 0x86E18914u, 0xDE3CAA96u, 0x375BCE10u, 0x6F86ED92u,
    0x70EECC51u, 0x2833EFD3u, 0xC1548B55u, 0x9989A8D7u, 0x22EBF092u, 0x7A36D310u,
    0x9351B796u, 0xCB8C9414u, 0xAD81F410u, 0xF55CD792u, 0x1C3BB314u, 0x44E69096u,
    0xFF84C8D3u, 0xA759EB51u, 0x4E3E8FD7u, 0x16E3AC55u, 0x098B8D96u, 0x5156AE14u,
    0xB831CA92u, 0xE0ECE910u, 0x5B8EB155u, 0x035392D7u, 0xEA34F651u, 0xB2E9D5D3u,
    0x262E3659u, 0x7EF315DBu, 0x9794715Du, 0xCF4952DFu, 0x742B0A9Au, 0x2CF62918u,
    0xC5914D9Eu, 0x9D4C6E1Cu, 0x82244FDFu, 0xDAF96C5Du, 0x339E08DBu, 0x6B432B59u,
    0xD021731Cu, 0x88FC509Eu, 0x619B3418u, 0x3946179Au, 0x5F4B779Eu, 0x0796541Cu,
    0xEEF1309Au, 0xB62C1318u, 0x0D4E4B5Du, 0x559368DFu, 0xBCF40C59u, 0xE4292FDBu,
    0xFB410E18u, 0xA39C2D9Au, 0x4AFB491Cu, 0x12266A9Eu, 0xA94432DBu, 0xF1991159u,
    0x18FE75DFu, 0x4023565Du, 0x98B8D965u, 0xC065FAE7u, 0x29029E61u, 0x71DFBDE3u,
    0xCABDE5A6u, 0x9260C624u, 0x7B07A2A2u, 0x23DA8120u, 0x3CB2A0E3u, 0x646F8361u,
    0x8D08E7E7u, 0xD5D5C465u, 0x6EB79C20u, 0x366ABFA2u, 0xDF0DDB24u, 0x87D0F8A6u,
    0xE1DD98A2u, 0xB900BB20u, 0x5067DFA6u, 0x08BAFC24u, 0xB3D8A461u, 0xEB0587E3u,
    0x0262E365u, 0x5ABFC0E7u, 0x45D7E124u, 0x1D0AC2A6u, 0xF46DA620u, 0xACB085A2u,
    0x17D2DDE7u, 0x4F0FFE65u, 0xA6689AE3u, 0xFEB5B961u, 0x6A725AEBu, 0x32AF7969u,
    0xDBC81DEFu, 0x83153E6Du, 0x38776628u, 0x60AA45AAu, 0x89CD212Cu, 0xD11002AEu,
    0xCE78236Du, 0x96A500EFu, 0x7FC26469u, 0x271F47EBu, 0x9C7D1FAEu, 0xC4A03C2Cu,
    0x2DC758AAu, 0x751A7B28u, 0x13171B2Cu, 0x4BCA38AEu, 0xA2AD5C28u, 0xFA707FAAu,
    0x411227EFu, 0x19CF046Du, 0xF0A860EBu, 0xA8754369u, 0xB71D62AAu, 0xEFC04128u,
    0x06A725AEu, 0x5E7A062Cu, 0xE5185E69u, 0xBDC57DEBu, 0x54A2196Du, 0x0C7F3AEFu,
    0x4C5C6CB2u, 0x14814F30u, 0xFDE62BB6u, 0xA53B0834u, 0x1E595071u, 0x468473F3u,
    0xAFE31775u, 0xF73E34F7u, 0xE8561534u, 0xB08B36B6u, 0x59EC5230u, 0x013171B2u,
    0xBA5329F7u, 0xE28E0A75u, 0x0BE96EF3u, 0x53344D71u, 0x35392D75u, 0x6DE40EF7u,
    0x84836A71u, 0xDC5E49F3u, 0x673C11B6u, 0x3FE13234u, 0xD68656B2u, 0x8E5B7530u,
    0x913354F3u, 0xC9EE7771u, 0x208913F7u, 0x78543075u, 0xC3366830u, 0x9BEB4BB2u,
    0x728C2F34u, 0x2A510CB6u, 0xBE96EF3Cu, 0xE64BCCBEu, 0x0F2CA838u, 0x57F18BBAu,
    0xEC93D3FFu, 0xB44EF07Du, 0x5D2994FBu, 0x05F4B779u, 0x1A9C96BAu, 0x4241B538u,
    0xAB26D1BEu, 0xF3FBF23Cu, 0x4899AA79u, 0x104489FBu, 0xF923ED7Du, 0xA1FECEFFu,
    0xC7F3AEFBu, 0x9F2E8D79u, 0x7649E9FFu, 0x2E94CA7Du, 0x95F69238u, 0xCD2BB1BAu,
    0x244CD53Cu, 0x7C91F6BEu, 0x63F9D77Du, 0x3B24F4FFu, 0xD2439079u, 0x8A9EB3FBu,
    0x31FCEBBEu, 0x6921C83Cu, 0x8046ACBAu, 0xD89B8F38u,
};
inline uint32_t crcTokenTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphStore {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FramePoolStable: vector with 32 inline slots before it touches the heap.
template <typename T>
class FramePoolStable {
public:
    FramePoolStable() : data_(inline_()), size_(0), cap_(32) {}
    ~FramePoolStable() { clear(); if (data_ != inline_()) std::free(data_); }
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

// EntryBufferFast: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class EntryBufferFast {
public:
    explicit EntryBufferFast(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4366528706445740749ull) >> 40) & mask_; }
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

// TokenCursor: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TokenCursor {
public:
    explicit TokenCursor(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4082252542285237693ull) >> 39) & mask_; }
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

// CursorCursor: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CursorCursor {
public:
    explicit CursorCursor(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 538556744291148689ull) >> 27) & mask_; }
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

// ReplicaTracker: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ReplicaTracker {
public:
    explicit ReplicaTracker(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3056614388522966863ull) >> 33) & mask_; }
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

inline uint32_t hashSocketMixMt(const void* data, size_t n, uint32_t seed = 0x038ACB6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFC409751u; k = (k << 16) | (k >> 16); k *= 0x83440767u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x195BB387u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFC409751u; t = (t << 16) | (t >> 16); t *= 0x83440767u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketCursorStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PacketCursorStable {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
