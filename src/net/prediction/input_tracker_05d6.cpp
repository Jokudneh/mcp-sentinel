// src/net/prediction/input_tracker_05d6.cpp
// ath engine 41.30-beta -- net/prediction
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <cstring>
#include <cstddef>
#include "ath/net/cursor_map_0c39.h"
#include "ath/net/voice_allocator_0cb4.h"

namespace ath::net {

static constexpr const char* kBuild_05d6 = "41.30-beta";

// IslandEntitySparse: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct IslandEntitySparse {
    int32_t flags{};
    uint8_t team{};
};
class IslandBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandEntitySparse(const IslandEntitySparse* base, const IslandEntitySparse* cur, size_t count, IslandBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
    }
    w.flush();
    return changed;
}

// FenceEntityEx: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct FenceEntityEx {
    uint64_t mask{};
    uint8_t anim{};
};
class EntryBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceEntityEx(const FenceEntityEx* base, const FenceEntityEx* cur, size_t count, EntryBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
    }
    w.flush();
    return changed;
}

// GlyphStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelVecFast: 3-component vector helpers.
struct PixelVecFast { float x, y, z; };
inline PixelVecFast operator+(PixelVecFast a, PixelVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecFast operator-(PixelVecFast a, PixelVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecFast operator*(PixelVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecFast a, PixelVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecFast cross(PixelVecFast a, PixelVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecFast a) { return std::sqrt(dot(a, a)); }
inline PixelVecFast normalize(PixelVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecFast{0, 0, 0}; }
inline PixelVecFast lerp(PixelVecFast a, PixelVecFast b, float t) { return a + (b - a) * t; }

enum class PacketMode : uint16_t {
    Unique = 0,
    Open = 1,
    Sensor = 2,
    Kinematic = 12,
    Queued = 4,
    Corrected = 10,
    Staged = 6,
    Sequenced = 14,
    Ready = 16,
    Lost = 9,
    Muted = 11,
    Dirty = 22,
    Draining = 13,
    None = 15,
    Ordered = 56,
    OneShot = 17,
    Culled = 18,
    Duplicate = 19,
    Active = 20,
    Locked = 38,
    Clean = 80,
    Pending = 84,
    Unreliable = 23,
    Shared = 46
};
inline const char* toString(PacketMode v) {
    switch (v) {
        case PacketMode::Unique: return "Unique";
        case PacketMode::Open: return "Open";
        case PacketMode::Sensor: return "Sensor";
        case PacketMode::Kinematic: return "Kinematic";
        case PacketMode::Queued: return "Queued";
        case PacketMode::Corrected: return "Corrected";
        case PacketMode::Staged: return "Staged";
        case PacketMode::Sequenced: return "Sequenced";
        case PacketMode::Ready: return "Ready";
        case PacketMode::Lost: return "Lost";
        case PacketMode::Muted: return "Muted";
        case PacketMode::Dirty: return "Dirty";
        case PacketMode::Draining: return "Draining";
        case PacketMode::None: return "None";
        case PacketMode::Ordered: return "Ordered";
        case PacketMode::OneShot: return "OneShot";
        case PacketMode::Culled: return "Culled";
        case PacketMode::Duplicate: return "Duplicate";
        case PacketMode::Active: return "Active";
        case PacketMode::Locked: return "Locked";
        case PacketMode::Clean: return "Clean";
        case PacketMode::Pending: return "Pending";
        case PacketMode::Unreliable: return "Unreliable";
        case PacketMode::Shared: return "Shared";
    }
    return "?";
}

// CellTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CellTree {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// GlyphRegistryStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class GlyphRegistryStable {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceBufferLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class VoiceBufferLite {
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

// AnchorTableLite: reflected CRC table for polynomial 0xDF868FB7.
static const uint32_t kAnchorTableLite[256] = {
    0x00000000u, 0xA9740EBBu, 0xEDE50219u, 0x44910CA2u, 0x64C71B5Du, 0xCDB315E6u,
    0x89221944u, 0x205617FFu, 0xC98E36BAu, 0x60FA3801u, 0x246B34A3u, 0x8D1F3A18u,
    0xAD492DE7u, 0x043D235Cu, 0x40AC2FFEu, 0xE9D82145u, 0x2C11721Bu, 0x85657CA0u,
    0xC1F47002u, 0x68807EB9u, 0x48D66946u, 0xE1A267FDu, 0xA5336B5Fu, 0x0C4765E4u,
    0xE59F44A1u, 0x4CEB4A1Au, 0x087A46B8u, 0xA10E4803u, 0x81585FFCu, 0x282C5147u,
    0x6CBD5DE5u, 0xC5C9535Eu, 0x5822E436u, 0xF156EA8Du, 0xB5C7E62Fu, 0x1CB3E894u,
    0x3CE5FF6Bu, 0x9591F1D0u, 0xD100FD72u, 0x7874F3C9u, 0x91ACD28Cu, 0x38D8DC37u,
    0x7C49D095u, 0xD53DDE2Eu, 0xF56BC9D1u, 0x5C1FC76Au, 0x188ECBC8u, 0xB1FAC573u,
    0x7433962Du, 0xDD479896u, 0x99D69434u, 0x30A29A8Fu, 0x10F48D70u, 0xB98083CBu,
    0xFD118F69u, 0x546581D2u, 0xBDBDA097u, 0x14C9AE2Cu, 0x5058A28Eu, 0xF92CAC35u,
    0xD97ABBCAu, 0x700EB571u, 0x349FB9D3u, 0x9DEBB768u, 0xB045C86Cu, 0x1931C6D7u,
    0x5DA0CA75u, 0xF4D4C4CEu, 0xD482D331u, 0x7DF6DD8Au, 0x3967D128u, 0x9013DF93u,
    0x79CBFED6u, 0xD0BFF06Du, 0x942EFCCFu, 0x3D5AF274u, 0x1D0CE58Bu, 0xB478EB30u,
    0xF0E9E792u, 0x599DE929u, 0x9C54BA77u, 0x3520B4CCu, 0x71B1B86Eu, 0xD8C5B6D5u,
    0xF893A12Au, 0x51E7AF91u, 0x1576A333u, 0xBC02AD88u, 0x55DA8CCDu, 0xFCAE8276u,
    0xB83F8ED4u, 0x114B806Fu, 0x311D9790u, 0x9869992Bu, 0xDCF89589u, 0x758C9B32u,
    0xE8672C5Au, 0x411322E1u, 0x05822E43u, 0xACF620F8u, 0x8CA03707u, 0x25D439BCu,
    0x6145351Eu, 0xC8313BA5u, 0x21E91AE0u, 0x889D145Bu, 0xCC0C18F9u, 0x65781642u,
    0x452E01BDu, 0xEC5A0F06u, 0xA8CB03A4u, 0x01BF0D1Fu, 0xC4765E41u, 0x6D0250FAu,
    0x29935C58u, 0x80E752E3u, 0xA0B1451Cu, 0x09C54BA7u, 0x4D544705u, 0xE42049BEu,
    0x0DF868FBu, 0xA48C6640u, 0xE01D6AE2u, 0x49696459u, 0x693F73A6u, 0xC04B7D1Du,
    0x84DA71BFu, 0x2DAE7F04u, 0xDF868FB7u, 0x76F2810Cu, 0x32638DAEu, 0x9B178315u,
    0xBB4194EAu, 0x12359A51u, 0x56A496F3u, 0xFFD09848u, 0x1608B90Du, 0xBF7CB7B6u,
    0xFBEDBB14u, 0x5299B5AFu, 0x72CFA250u, 0xDBBBACEBu, 0x9F2AA049u, 0x365EAEF2u,
    0xF397FDACu, 0x5AE3F317u, 0x1E72FFB5u, 0xB706F10Eu, 0x9750E6F1u, 0x3E24E84Au,
    0x7AB5E4E8u, 0xD3C1EA53u, 0x3A19CB16u, 0x936DC5ADu, 0xD7FCC90Fu, 0x7E88C7B4u,
    0x5EDED04Bu, 0xF7AADEF0u, 0xB33BD252u, 0x1A4FDCE9u, 0x87A46B81u, 0x2ED0653Au,
    0x6A416998u, 0xC3356723u, 0xE36370DCu, 0x4A177E67u, 0x0E8672C5u, 0xA7F27C7Eu,
    0x4E2A5D3Bu, 0xE75E5380u, 0xA3CF5F22u, 0x0ABB5199u, 0x2AED4666u, 0x839948DDu,
    0xC708447Fu, 0x6E7C4AC4u, 0xABB5199Au, 0x02C11721u, 0x46501B83u, 0xEF241538u,
    0xCF7202C7u, 0x66060C7Cu, 0x229700DEu, 0x8BE30E65u, 0x623B2F20u, 0xCB4F219Bu,
    0x8FDE2D39u, 0x26AA2382u, 0x06FC347Du, 0xAF883AC6u, 0xEB193664u, 0x426D38DFu,
    0x6FC347DBu, 0xC6B74960u, 0x822645C2u, 0x2B524B79u, 0x0B045C86u, 0xA270523Du,
    0xE6E15E9Fu, 0x4F955024u, 0xA64D7161u, 0x0F397FDAu, 0x4BA87378u, 0xE2DC7DC3u,
    0xC28A6A3Cu, 0x6BFE6487u, 0x2F6F6825u, 0x861B669Eu, 0x43D235C0u, 0xEAA63B7Bu,
    0xAE3737D9u, 0x07433962u, 0x27152E9Du, 0x8E612026u, 0xCAF02C84u, 0x6384223Fu,
    0x8A5C037Au, 0x23280DC1u, 0x67B90163u, 0xCECD0FD8u, 0xEE9B1827u, 0x47EF169Cu,
    0x037E1A3Eu, 0xAA0A1485u, 0x37E1A3EDu, 0x9E95AD56u, 0xDA04A1F4u, 0x7370AF4Fu,
    0x5326B8B0u, 0xFA52B60Bu, 0xBEC3BAA9u, 0x17B7B412u, 0xFE6F9557u, 0x571B9BECu,
    0x138A974Eu, 0xBAFE99F5u, 0x9AA88E0Au, 0x33DC80B1u, 0x774D8C13u, 0xDE3982A8u,
    0x1BF0D1F6u, 0xB284DF4Du, 0xF615D3EFu, 0x5F61DD54u, 0x7F37CAABu, 0xD643C410u,
    0x92D2C8B2u, 0x3BA6C609u, 0xD27EE74Cu, 0x7B0AE9F7u, 0x3F9BE555u, 0x96EFEBEEu,
    0xB6B9FC11u, 0x1FCDF2AAu, 0x5B5CFE08u, 0xF228F0B3u,
};
inline uint32_t crcAnchorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeActorPacked: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ProbeActorPacked {
    uint32_t armor{};
    uint64_t score{};
    int32_t lod{};
    uint8_t health{};
    int32_t ping{};
};
class LaneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeActorPacked(const ProbeActorPacked* base, const ProbeActorPacked* cur, size_t count, LaneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
    }
    w.flush();
    return changed;
}

// LaneVecSparse: 3-component vector helpers.
struct LaneVecSparse { float x, y, z; };
inline LaneVecSparse operator+(LaneVecSparse a, LaneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecSparse operator-(LaneVecSparse a, LaneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecSparse operator*(LaneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecSparse a, LaneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecSparse cross(LaneVecSparse a, LaneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecSparse a) { return std::sqrt(dot(a, a)); }
inline LaneVecSparse normalize(LaneVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecSparse{0, 0, 0}; }
inline LaneVecSparse lerp(LaneVecSparse a, LaneVecSparse b, float t) { return a + (b - a) * t; }

// VoiceTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class VoiceTable {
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
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

// SocketTableDense: reflected CRC table for polynomial 0x800BE841.
static const uint32_t kSocketTableDense[256] = {
    0x00000000u, 0x7F06AA8Fu, 0xFE0D551Eu, 0x810BFF91u, 0xFC0D7ABFu, 0x830BD030u,
    0x02002FA1u, 0x7D06852Eu, 0xF80D25FDu, 0x870B8F72u, 0x060070E3u, 0x7906DA6Cu,
    0x04005F42u, 0x7B06F5CDu, 0xFA0D0A5Cu, 0x850BA0D3u, 0xF00D9B79u, 0x8F0B31F6u,
    0x0E00CE67u, 0x710664E8u, 0x0C00E1C6u, 0x73064B49u, 0xF20DB4D8u, 0x8D0B1E57u,
    0x0800BE84u, 0x7706140Bu, 0xF60DEB9Au, 0x890B4115u, 0xF40DC43Bu, 0x8B0B6EB4u,
    0x0A009125u, 0x75063BAAu, 0xE00CE671u, 0x9F0A4CFEu, 0x1E01B36Fu, 0x610719E0u,
    0x1C019CCEu, 0x63073641u, 0xE20CC9D0u, 0x9D0A635Fu, 0x1801C38Cu, 0x67076903u,
    0xE60C9692u, 0x990A3C1Du, 0xE40CB933u, 0x9B0A13BCu, 0x1A01EC2Du, 0x650746A2u,
    0x10017D08u, 0x6F07D787u, 0xEE0C2816u, 0x910A8299u, 0xEC0C07B7u, 0x930AAD38u,
    0x120152A9u, 0x6D07F826u, 0xE80C58F5u, 0x970AF27Au, 0x16010DEBu, 0x6907A764u,
    0x1401224Au, 0x6B0788C5u, 0xEA0C7754u, 0x950ADDDBu, 0xC00E1C61u, 0xBF08B6EEu,
    0x3E03497Fu, 0x4105E3F0u, 0x3C0366DEu, 0x4305CC51u, 0xC20E33C0u, 0xBD08994Fu,
    0x3803399Cu, 0x47059313u, 0xC60E6C82u, 0xB908C60Du, 0xC40E4323u, 0xBB08E9ACu,
    0x3A03163Du, 0x4505BCB2u, 0x30038718u, 0x4F052D97u, 0xCE0ED206u, 0xB1087889u,
    0xCC0EFDA7u, 0xB3085728u, 0x3203A8B9u, 0x4D050236u, 0xC80EA2E5u, 0xB708086Au,
    0x3603F7FBu, 0x49055D74u, 0x3403D85Au, 0x4B0572D5u, 0xCA0E8D44u, 0xB50827CBu,
    0x2002FA10u, 0x5F04509Fu, 0xDE0FAF0Eu, 0xA1090581u, 0xDC0F80AFu, 0xA3092A20u,
    0x2202D5B1u, 0x5D047F3Eu, 0xD80FDFEDu, 0xA7097562u, 0x26028AF3u, 0x5904207Cu,
    0x2402A552u, 0x5B040FDDu, 0xDA0FF04Cu, 0xA5095AC3u, 0xD00F6169u, 0xAF09CBE6u,
    0x2E023477u, 0x51049EF8u, 0x2C021BD6u, 0x5304B159u, 0xD20F4EC8u, 0xAD09E447u,
    0x28024494u, 0x5704EE1Bu, 0xD60F118Au, 0xA909BB05u, 0xD40F3E2Bu, 0xAB0994A4u,
    0x2A026B35u, 0x5504C1BAu, 0x800BE841u, 0xFF0D42CEu, 0x7E06BD5Fu, 0x010017D0u,
    0x7C0692FEu, 0x03003871u, 0x820BC7E0u, 0xFD0D6D6Fu, 0x7806CDBCu, 0x07006733u,
    0x860B98A2u, 0xF90D322Du, 0x840BB703u, 0xFB0D1D8Cu, 0x7A06E21Du, 0x05004892u,
    0x70067338u, 0x0F00D9B7u, 0x8E0B2626u, 0xF10D8CA9u, 0x8C0B0987u, 0xF30DA308u,
    0x72065C99u, 0x0D00F616u, 0x880B56C5u, 0xF70DFC4Au, 0x760603DBu, 0x0900A954u,
    0x74062C7Au, 0x0B0086F5u, 0x8A0B7964u, 0xF50DD3EBu, 0x60070E30u, 0x1F01A4BFu,
    0x9E0A5B2Eu, 0xE10CF1A1u, 0x9C0A748Fu, 0xE30CDE00u, 0x62072191u, 0x1D018B1Eu,
    0x980A2BCDu, 0xE70C8142u, 0x66077ED3u, 0x1901D45Cu, 0x64075172u, 0x1B01FBFDu,
    0x9A0A046Cu, 0xE50CAEE3u, 0x900A9549u, 0xEF0C3FC6u, 0x6E07C057u, 0x11016AD8u,
    0x6C07EFF6u, 0x13014579u, 0x920ABAE8u, 0xED0C1067u, 0x6807B0B4u, 0x17011A3Bu,
    0x960AE5AAu, 0xE90C4F25u, 0x940ACA0Bu, 0xEB0C6084u, 0x6A079F15u, 0x1501359Au,
    0x4005F420u, 0x3F035EAFu, 0xBE08A13Eu, 0xC10E0BB1u, 0xBC088E9Fu, 0xC30E2410u,
    0x4205DB81u, 0x3D03710Eu, 0xB808D1DDu, 0xC70E7B52u, 0x460584C3u, 0x39032E4Cu,
    0x4405AB62u, 0x3B0301EDu, 0xBA08FE7Cu, 0xC50E54F3u, 0xB0086F59u, 0xCF0EC5D6u,
    0x4E053A47u, 0x310390C8u, 0x4C0515E6u, 0x3303BF69u, 0xB20840F8u, 0xCD0EEA77u,
    0x48054AA4u, 0x3703E02Bu, 0xB6081FBAu, 0xC90EB535u, 0xB408301Bu, 0xCB0E9A94u,
    0x4A056505u, 0x3503CF8Au, 0xA0091251u, 0xDF0FB8DEu, 0x5E04474Fu, 0x2102EDC0u,
    0x5C0468EEu, 0x2302C261u, 0xA2093DF0u, 0xDD0F977Fu, 0x580437ACu, 0x27029D23u,
    0xA60962B2u, 0xD90FC83Du, 0xA4094D13u, 0xDB0FE79Cu, 0x5A04180Du, 0x2502B282u,
    0x50048928u, 0x2F0223A7u, 0xAE09DC36u, 0xD10F76B9u, 0xAC09F397u, 0xD30F5918u,
    0x5204A689u, 0x2D020C06u, 0xA809ACD5u, 0xD70F065Au, 0x5604F9CBu, 0x29025344u,
    0x5404D66Au, 0x2B027CE5u, 0xAA098374u, 0xD50F29FBu,
};
inline uint32_t crcSocketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashProbeMixSparse(const void* data, size_t n, uint32_t seed = 0x3DB8EB5Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1343BE0Fu; k = (k << 13) | (k >> 19); k *= 0x2FCF0855u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC223A23Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1343BE0Fu; t = (t << 13) | (t >> 19); t *= 0x2FCF0855u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecFast: 3-component vector helpers.
struct EpochVecFast { float x, y, z; };
inline EpochVecFast operator+(EpochVecFast a, EpochVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecFast operator-(EpochVecFast a, EpochVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecFast operator*(EpochVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecFast a, EpochVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecFast cross(EpochVecFast a, EpochVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecFast a) { return std::sqrt(dot(a, a)); }
inline EpochVecFast normalize(EpochVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVecFast{0, 0, 0}; }
inline EpochVecFast lerp(EpochVecFast a, EpochVecFast b, float t) { return a + (b - a) * t; }

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelVecLocal: 3-component vector helpers.
struct ChannelVecLocal { float x, y, z; };
inline ChannelVecLocal operator+(ChannelVecLocal a, ChannelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLocal operator-(ChannelVecLocal a, ChannelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLocal operator*(ChannelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLocal a, ChannelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLocal cross(ChannelVecLocal a, ChannelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLocal a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLocal normalize(ChannelVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecLocal{0, 0, 0}; }
inline ChannelVecLocal lerp(ChannelVecLocal a, ChannelVecLocal b, float t) { return a + (b - a) * t; }

// PacketEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct PacketEntity {
    uint64_t weapon{};
    uint8_t score{};
    uint64_t health{};
    int32_t armor{};
};
class LaneBitSinkShared {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketEntity(const PacketEntity* base, const PacketEntity* cur, size_t count, LaneBitSinkShared& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

// AnchorResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class AnchorResolver {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
