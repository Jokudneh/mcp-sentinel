// include/ath/core/region_queue_0220.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstdlib>
#include <new>
#include <vector>
#include <memory>
#include <cstdint>
#include <functional>
#include <atomic>
#include <cstring>

namespace ath::core {

static constexpr const char* kBuild_0220 = "41.30-beta";

// BoneList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class BoneList {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryStore: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class EntryStore {
public:
    explicit EntryStore(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6552359919752461395ull) >> 27) & mask_; }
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

// ProbeIndexDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ProbeIndexDense {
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

enum class ShardModeEx : uint16_t {
    Sensor = 0,
    Draining = 4,
    Shared = 5,
    Occluded = 6,
    Trigger = 7,
    OneShot = 10,
    Unreliable = 24,
    Culled = 14,
    Sequenced = 8,
    Retired = 36,
    Ready = 40,
    Duplicate = 22,
    Interpolated = 12,
    Visible = 13,
    Dynamic = 56,
    Faded = 15,
    None = 64,
    Idle = 17,
    Reliable = 18,
    Resident = 38,
    Dirty = 80,
    Active = 84,
    Clean = 44,
    Kinematic = 92
};
inline const char* toString(ShardModeEx v) {
    switch (v) {
        case ShardModeEx::Sensor: return "Sensor";
        case ShardModeEx::Draining: return "Draining";
        case ShardModeEx::Shared: return "Shared";
        case ShardModeEx::Occluded: return "Occluded";
        case ShardModeEx::Trigger: return "Trigger";
        case ShardModeEx::OneShot: return "OneShot";
        case ShardModeEx::Unreliable: return "Unreliable";
        case ShardModeEx::Culled: return "Culled";
        case ShardModeEx::Sequenced: return "Sequenced";
        case ShardModeEx::Retired: return "Retired";
        case ShardModeEx::Ready: return "Ready";
        case ShardModeEx::Duplicate: return "Duplicate";
        case ShardModeEx::Interpolated: return "Interpolated";
        case ShardModeEx::Visible: return "Visible";
        case ShardModeEx::Dynamic: return "Dynamic";
        case ShardModeEx::Faded: return "Faded";
        case ShardModeEx::None: return "None";
        case ShardModeEx::Idle: return "Idle";
        case ShardModeEx::Reliable: return "Reliable";
        case ShardModeEx::Resident: return "Resident";
        case ShardModeEx::Dirty: return "Dirty";
        case ShardModeEx::Active: return "Active";
        case ShardModeEx::Clean: return "Clean";
        case ShardModeEx::Kinematic: return "Kinematic";
    }
    return "?";
}

// TokenTableLinear: reflected CRC table for polynomial 0x3B7301A1.
static const uint32_t kTokenTableLinear[256] = {
    0x00000000u, 0x303623EFu, 0x168A449Du, 0x26BC6772u, 0x2D14893Au, 0x1D22AAD5u,
    0x3B9ECDA7u, 0x0BA8EE48u, 0x2CCF1137u, 0x1CF932D8u, 0x3A4555AAu, 0x0A737645u,
    0x01DB980Du, 0x31EDBBE2u, 0x1751DC90u, 0x2767FF7Fu, 0x2F78212Du, 0x1F4E02C2u,
    0x39F265B0u, 0x09C4465Fu, 0x026CA817u, 0x325A8BF8u, 0x14E6EC8Au, 0x24D0CF65u,
    0x03B7301Au, 0x338113F5u, 0x153D7487u, 0x250B5768u, 0x2EA3B920u, 0x1E959ACFu,
    0x3829FDBDu, 0x081FDE52u, 0x28164119u, 0x182062F6u, 0x3E9C0584u, 0x0EAA266Bu,
    0x0502C823u, 0x3534EBCCu, 0x13888CBEu, 0x23BEAF51u, 0x04D9502Eu, 0x34EF73C1u,
    0x125314B3u, 0x2265375Cu, 0x29CDD914u, 0x19FBFAFBu, 0x3F479D89u, 0x0F71BE66u,
    0x076E6034u, 0x375843DBu, 0x11E424A9u, 0x21D20746u, 0x2A7AE90Eu, 0x1A4CCAE1u,
    0x3CF0AD93u, 0x0CC68E7Cu, 0x2BA17103u, 0x1B9752ECu, 0x3D2B359Eu, 0x0D1D1671u,
    0x06B5F839u, 0x3683DBD6u, 0x103FBCA4u, 0x20099F4Bu, 0x26CA8171u, 0x16FCA29Eu,
    0x3040C5ECu, 0x0076E603u, 0x0BDE084Bu, 0x3BE82BA4u, 0x1D544CD6u, 0x2D626F39u,
    0x0A059046u, 0x3A33B3A9u, 0x1C8FD4DBu, 0x2CB9F734u, 0x2711197Cu, 0x17273A93u,
    0x319B5DE1u, 0x01AD7E0Eu, 0x09B2A05Cu, 0x398483B3u, 0x1F38E4C1u, 0x2F0EC72Eu,
    0x24A62966u, 0x14900A89u, 0x322C6DFBu, 0x021A4E14u, 0x257DB16Bu, 0x154B9284u,
    0x33F7F5F6u, 0x03C1D619u, 0x08693851u, 0x385F1BBEu, 0x1EE37CCCu, 0x2ED55F23u,
    0x0EDCC068u, 0x3EEAE387u, 0x185684F5u, 0x2860A71Au, 0x23C84952u, 0x13FE6ABDu,
    0x35420DCFu, 0x05742E20u, 0x2213D15Fu, 0x1225F2B0u, 0x349995C2u, 0x04AFB62Du,
    0x0F075865u, 0x3F317B8Au, 0x198D1CF8u, 0x29BB3F17u, 0x21A4E145u, 0x1192C2AAu,
    0x372EA5D8u, 0x07188637u, 0x0CB0687Fu, 0x3C864B90u, 0x1A3A2CE2u, 0x2A0C0F0Du,
    0x0D6BF072u, 0x3D5DD39Du, 0x1BE1B4EFu, 0x2BD79700u, 0x207F7948u, 0x10495AA7u,
    0x36F53DD5u, 0x06C31E3Au, 0x3B7301A1u, 0x0B45224Eu, 0x2DF9453Cu, 0x1DCF66D3u,
    0x1667889Bu, 0x2651AB74u, 0x00EDCC06u, 0x30DBEFE9u, 0x17BC1096u, 0x278A3379u,
    0x0136540Bu, 0x310077E4u, 0x3AA899ACu, 0x0A9EBA43u, 0x2C22DD31u, 0x1C14FEDEu,
    0x140B208Cu, 0x243D0363u, 0x02816411u, 0x32B747FEu, 0x391FA9B6u, 0x09298A59u,
    0x2F95ED2Bu, 0x1FA3CEC4u, 0x38C431BBu, 0x08F21254u, 0x2E4E7526u, 0x1E7856C9u,
    0x15D0B881u, 0x25E69B6Eu, 0x035AFC1Cu, 0x336CDFF3u, 0x136540B8u, 0x23536357u,
    0x05EF0425u, 0x35D927CAu, 0x3E71C982u, 0x0E47EA6Du, 0x28FB8D1Fu, 0x18CDAEF0u,
    0x3FAA518Fu, 0x0F9C7260u, 0x29201512u, 0x191636FDu, 0x12BED8B5u, 0x2288FB5Au,
    0x04349C28u, 0x3402BFC7u, 0x3C1D6195u, 0x0C2B427Au, 0x2A972508u, 0x1AA106E7u,
    0x1109E8AFu, 0x213FCB40u, 0x0783AC32u, 0x37B58FDDu, 0x10D270A2u, 0x20E4534Du,
    0x0658343Fu, 0x366E17D0u, 0x3DC6F998u, 0x0DF0DA77u, 0x2B4CBD05u, 0x1B7A9EEAu,
    0x1DB980D0u, 0x2D8FA33Fu, 0x0B33C44Du, 0x3B05E7A2u, 0x30AD09EAu, 0x009B2A05u,
    0x26274D77u, 0x16116E98u, 0x317691E7u, 0x0140B208u, 0x27FCD57Au, 0x17CAF695u,
    0x1C6218DDu, 0x2C543B32u, 0x0AE85C40u, 0x3ADE7FAFu, 0x32C1A1FDu, 0x02F78212u,
    0x244BE560u, 0x147DC68Fu, 0x1FD528C7u, 0x2FE30B28u, 0x095F6C5Au, 0x39694FB5u,
    0x1E0EB0CAu, 0x2E389325u, 0x0884F457u, 0x38B2D7B8u, 0x331A39F0u, 0x032C1A1Fu,
    0x25907D6Du, 0x15A65E82u, 0x35AFC1C9u, 0x0599E226u, 0x23258554u, 0x1313A6BBu,
    0x18BB48F3u, 0x288D6B1Cu, 0x0E310C6Eu, 0x3E072F81u, 0x1960D0FEu, 0x2956F311u,
    0x0FEA9463u, 0x3FDCB78Cu, 0x347459C4u, 0x04427A2Bu, 0x22FE1D59u, 0x12C83EB6u,
    0x1AD7E0E4u, 0x2AE1C30Bu, 0x0C5DA479u, 0x3C6B8796u, 0x37C369DEu, 0x07F54A31u,
    0x21492D43u, 0x117F0EACu, 0x3618F1D3u, 0x062ED23Cu, 0x2092B54Eu, 0x10A496A1u,
    0x1B0C78E9u, 0x2B3A5B06u, 0x0D863C74u, 0x3DB01F9Bu,
};
inline uint32_t crcTokenTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochSinkShared: ring of formatted log records; oldest overwritten when full.
class EpochSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaMap: vector with 12 inline slots before it touches the heap.
template <typename T>
class ReplicaMap {
public:
    ReplicaMap() : data_(inline_()), size_(0), cap_(12) {}
    ~ReplicaMap() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[12 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
