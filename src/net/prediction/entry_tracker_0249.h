// src/net/prediction/entry_tracker_0249.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <array>
#include <mutex>
#include <new>
#include <string>
#include <condition_variable>
#include <cstring>
#include <cstdlib>
#include <thread>
#include <cstdint>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_0249 = "41.30-beta";

// RegionTable: reflected CRC table for polynomial 0x1B5F4D7F.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x005BC3AFu, 0x00B7875Eu, 0x00EC44F1u, 0x016F0EBCu, 0x0134CD13u,
    0x01D889E2u, 0x01834A4Du, 0x02DE1D78u, 0x0285DED7u, 0x02699A26u, 0x02325989u,
    0x03B113C4u, 0x03EAD06Bu, 0x0306949Au, 0x035D5735u, 0x05BC3AF0u, 0x05E7F95Fu,
    0x050BBDAEu, 0x05507E01u, 0x04D3344Cu, 0x0488F7E3u, 0x0464B312u, 0x043F70BDu,
    0x07622788u, 0x0739E427u, 0x07D5A0D6u, 0x078E6379u, 0x060D2934u, 0x0656EA9Bu,
    0x06BAAE6Au, 0x06E16DC5u, 0x0B7875E0u, 0x0B23B64Fu, 0x0BCFF2BEu, 0x0B943111u,
    0x0A177B5Cu, 0x0A4CB8F3u, 0x0AA0FC02u, 0x0AFB3FADu, 0x09A66898u, 0x09FDAB37u,
    0x0911EFC6u, 0x094A2C69u, 0x08C96624u, 0x0892A58Bu, 0x087EE17Au, 0x082522D5u,
    0x0EC44F10u, 0x0E9F8CBFu, 0x0E73C84Eu, 0x0E280BE1u, 0x0FAB41ACu, 0x0FF08203u,
    0x0F1CC6F2u, 0x0F47055Du, 0x0C1A5268u, 0x0C4191C7u, 0x0CADD536u, 0x0CF61699u,
    0x0D755CD4u, 0x0D2E9F7Bu, 0x0DC2DB8Au, 0x0D991825u, 0x16F0EBC0u, 0x16AB286Fu,
    0x16476C9Eu, 0x161CAF31u, 0x179FE57Cu, 0x17C426D3u, 0x17286222u, 0x1773A18Du,
    0x142EF6B8u, 0x14753517u, 0x149971E6u, 0x14C2B249u, 0x1541F804u, 0x151A3BABu,
    0x15F67F5Au, 0x15ADBCF5u, 0x134CD130u, 0x1317129Fu, 0x13FB566Eu, 0x13A095C1u,
    0x1223DF8Cu, 0x12781C23u, 0x129458D2u, 0x12CF9B7Du, 0x1192CC48u, 0x11C90FE7u,
    0x11254B16u, 0x117E88B9u, 0x10FDC2F4u, 0x10A6015Bu, 0x104A45AAu, 0x10118605u,
    0x1D889E20u, 0x1DD35D8Fu, 0x1D3F197Eu, 0x1D64DAD1u, 0x1CE7909Cu, 0x1CBC5333u,
    0x1C5017C2u, 0x1C0BD46Du, 0x1F568358u, 0x1F0D40F7u, 0x1FE10406u, 0x1FBAC7A9u,
    0x1E398DE4u, 0x1E624E4Bu, 0x1E8E0ABAu, 0x1ED5C915u, 0x1834A4D0u, 0x186F677Fu,
    0x1883238Eu, 0x18D8E021u, 0x195BAA6Cu, 0x190069C3u, 0x19EC2D32u, 0x19B7EE9Du,
    0x1AEAB9A8u, 0x1AB17A07u, 0x1A5D3EF6u, 0x1A06FD59u, 0x1B85B714u, 0x1BDE74BBu,
    0x1B32304Au, 0x1B69F3E5u, 0x1B5F4D7Fu, 0x1B048ED0u, 0x1BE8CA21u, 0x1BB3098Eu,
    0x1A3043C3u, 0x1A6B806Cu, 0x1A87C49Du, 0x1ADC0732u, 0x19815007u, 0x19DA93A8u,
    0x1936D759u, 0x196D14F6u, 0x18EE5EBBu, 0x18B59D14u, 0x1859D9E5u, 0x18021A4Au,
    0x1EE3778Fu, 0x1EB8B420u, 0x1E54F0D1u, 0x1E0F337Eu, 0x1F8C7933u, 0x1FD7BA9Cu,
    0x1F3BFE6Du, 0x1F603DC2u, 0x1C3D6AF7u, 0x1C66A958u, 0x1C8AEDA9u, 0x1CD12E06u,
    0x1D52644Bu, 0x1D09A7E4u, 0x1DE5E315u, 0x1DBE20BAu, 0x1027389Fu, 0x107CFB30u,
    0x1090BFC1u, 0x10CB7C6Eu, 0x11483623u, 0x1113F58Cu, 0x11FFB17Du, 0x11A472D2u,
    0x12F925E7u, 0x12A2E648u, 0x124EA2B9u, 0x12156116u, 0x13962B5Bu, 0x13CDE8F4u,
    0x1321AC05u, 0x137A6FAAu, 0x159B026Fu, 0x15C0C1C0u, 0x152C8531u, 0x1577469Eu,
    0x14F40CD3u, 0x14AFCF7Cu, 0x14438B8Du, 0x14184822u, 0x17451F17u, 0x171EDCB8u,
    0x17F29849u, 0x17A95BE6u, 0x162A11ABu, 0x1671D204u, 0x169D96F5u, 0x16C6555Au,
    0x0DAFA6BFu, 0x0DF46510u, 0x0D1821E1u, 0x0D43E24Eu, 0x0CC0A803u, 0x0C9B6BACu,
    0x0C772F5Du, 0x0C2CECF2u, 0x0F71BBC7u, 0x0F2A7868u, 0x0FC63C99u, 0x0F9DFF36u,
    0x0E1EB57Bu, 0x0E4576D4u, 0x0EA93225u, 0x0EF2F18Au, 0x08139C4Fu, 0x08485FE0u,
    0x08A41B11u, 0x08FFD8BEu, 0x097C92F3u, 0x0927515Cu, 0x09CB15ADu, 0x0990D602u,
    0x0ACD8137u, 0x0A964298u, 0x0A7A0669u, 0x0A21C5C6u, 0x0BA28F8Bu, 0x0BF94C24u,
    0x0B1508D5u, 0x0B4ECB7Au, 0x06D7D35Fu, 0x068C10F0u, 0x06605401u, 0x063B97AEu,
    0x07B8DDE3u, 0x07E31E4Cu, 0x070F5ABDu, 0x07549912u, 0x0409CE27u, 0x04520D88u,
    0x04BE4979u, 0x04E58AD6u, 0x0566C09Bu, 0x053D0334u, 0x05D147C5u, 0x058A846Au,
    0x036BE9AFu, 0x03302A00u, 0x03DC6EF1u, 0x0387AD5Eu, 0x0204E713u, 0x025F24BCu,
    0x02B3604Du, 0x02E8A3E2u, 0x01B5F4D7u, 0x01EE3778u, 0x01027389u, 0x0159B026u,
    0x00DAFA6Bu, 0x008139C4u, 0x006D7D35u, 0x0036BE9Au,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneArenaFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class BoneArenaFast {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashCursorMixLite(const void* data, size_t n, uint32_t seed = 0xBA77CA61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF0EA0C65u; k = (k << 17) | (k >> 15); k *= 0x7A351C87u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC8C929CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF0EA0C65u; t = (t << 17) | (t >> 15); t *= 0x7A351C87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecSparse: 3-component vector helpers.
struct InputVecSparse { float x, y, z; };
inline InputVecSparse operator+(InputVecSparse a, InputVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecSparse operator-(InputVecSparse a, InputVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecSparse operator*(InputVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecSparse a, InputVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecSparse cross(InputVecSparse a, InputVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecSparse a) { return std::sqrt(dot(a, a)); }
inline InputVecSparse normalize(InputVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecSparse{0, 0, 0}; }
inline InputVecSparse lerp(InputVecSparse a, InputVecSparse b, float t) { return a + (b - a) * t; }

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// CellEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct CellEntity {
    uint8_t tick{};
    uint8_t ping{};
    uint8_t anim{};
};
class ShardBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntity(const CellEntity* base, const CellEntity* cur, size_t count, ShardBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
    }
    w.flush();
    return changed;
}

// RegionActor: snapshot delta against the last acknowledged baseline, 1 fields, per-entity change mask.
struct RegionActor {
    uint64_t stance{};
};
class BoneBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActor(const RegionActor* base, const RegionActor* cur, size_t count, BoneBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 1);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
}

// SlotCodecShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SlotCodecShared {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeVecEx: 3-component vector helpers.
struct ProbeVecEx { float x, y, z; };
inline ProbeVecEx operator+(ProbeVecEx a, ProbeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecEx operator-(ProbeVecEx a, ProbeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecEx operator*(ProbeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecEx a, ProbeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecEx cross(ProbeVecEx a, ProbeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecEx a) { return std::sqrt(dot(a, a)); }
inline ProbeVecEx normalize(ProbeVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecEx{0, 0, 0}; }
inline ProbeVecEx lerp(ProbeVecEx a, ProbeVecEx b, float t) { return a + (b - a) * t; }

// VoiceBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class VoiceBuffer {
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

// InputCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class InputCodec {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// RegionSamplerOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class RegionSamplerOrdered {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionSinkSparse: ring of formatted log records; oldest overwritten when full.
class RegionSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkSinkStable: ring of formatted log records; oldest overwritten when full.
class ChunkSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMixShared(const void* data, size_t n, uint32_t seed = 0xED9BC2FBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB4748D79u; k = (k << 12) | (k >> 20); k *= 0x68F98657u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD3B972FAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB4748D79u; t = (t << 12) | (t >> 20); t *= 0x68F98657u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketStateDense : uint16_t {
    Pending = 0,
    Lost = 2,
    Draining = 3,
    Awake = 4,
    Locked = 5,
    Ready = 10,
    Resident = 24,
    Ordered = 7,
    Sensor = 8,
    Unreliable = 18,
    Clean = 11,
    Dynamic = 12,
    Predicted = 48,
    Static = 13,
    Idle = 14,
    Sequenced = 60,
    Active = 64,
    Open = 17,
    Stalled = 19,
    Interpolated = 20,
    Faded = 40,
    Sleeping = 21,
    None = 22,
    Queued = 23,
    Kinematic = 25,
    Looping = 26,
    Late = 104,
    Resolved = 54,
    Dirty = 28,
    Evicted = 29,
    Culled = 30,
    Reliable = 62,
    Staged = 32,
    Streaming = 33,
    Trigger = 136,
    Duplicate = 35
};
inline const char* toString(SocketStateDense v) {
    switch (v) {
        case SocketStateDense::Pending: return "Pending";
        case SocketStateDense::Lost: return "Lost";
        case SocketStateDense::Draining: return "Draining";
        case SocketStateDense::Awake: return "Awake";
        case SocketStateDense::Locked: return "Locked";
        case SocketStateDense::Ready: return "Ready";
        case SocketStateDense::Resident: return "Resident";
        case SocketStateDense::Ordered: return "Ordered";
        case SocketStateDense::Sensor: return "Sensor";
        case SocketStateDense::Unreliable: return "Unreliable";
        case SocketStateDense::Clean: return "Clean";
        case SocketStateDense::Dynamic: return "Dynamic";
        case SocketStateDense::Predicted: return "Predicted";
        case SocketStateDense::Static: return "Static";
        case SocketStateDense::Idle: return "Idle";
        case SocketStateDense::Sequenced: return "Sequenced";
        case SocketStateDense::Active: return "Active";
        case SocketStateDense::Open: return "Open";
        case SocketStateDense::Stalled: return "Stalled";
        case SocketStateDense::Interpolated: return "Interpolated";
        case SocketStateDense::Faded: return "Faded";
        case SocketStateDense::Sleeping: return "Sleeping";
        case SocketStateDense::None: return "None";
        case SocketStateDense::Queued: return "Queued";
        case SocketStateDense::Kinematic: return "Kinematic";
        case SocketStateDense::Looping: return "Looping";
        case SocketStateDense::Late: return "Late";
        case SocketStateDense::Resolved: return "Resolved";
        case SocketStateDense::Dirty: return "Dirty";
        case SocketStateDense::Evicted: return "Evicted";
        case SocketStateDense::Culled: return "Culled";
        case SocketStateDense::Reliable: return "Reliable";
        case SocketStateDense::Staged: return "Staged";
        case SocketStateDense::Streaming: return "Streaming";
        case SocketStateDense::Trigger: return "Trigger";
        case SocketStateDense::Duplicate: return "Duplicate";
    }
    return "?";
}

// LaneFilter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class LaneFilter {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
