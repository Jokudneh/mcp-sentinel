// src/net/prediction/pixel_queue_0500.cpp
// ath engine 41.30-beta -- net/prediction
#include <string>
#include <new>
#include <thread>
#include <utility>
#include <cstdint>
#include <mutex>
#include <memory>
#include <cstring>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_0500 = "41.30-beta";

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// TileTableFast: reflected CRC table for polynomial 0xCA5C9A05.
static const uint32_t kTileTableFast[256] = {
    0x00000000u, 0xD7F826C9u, 0x3B497999u, 0xECB15F50u, 0x7692F332u, 0xA16AD5FBu,
    0x4DDB8AABu, 0x9A23AC62u, 0xED25E664u, 0x3ADDC0ADu, 0xD66C9FFDu, 0x0194B934u,
    0x9BB71556u, 0x4C4F339Fu, 0xA0FE6CCFu, 0x77064A06u, 0x4EF2F8C3u, 0x990ADE0Au,
    0x75BB815Au, 0xA243A793u, 0x38600BF1u, 0xEF982D38u, 0x03297268u, 0xD4D154A1u,
    0xA3D71EA7u, 0x742F386Eu, 0x989E673Eu, 0x4F6641F7u, 0xD545ED95u, 0x02BDCB5Cu,
    0xEE0C940Cu, 0x39F4B2C5u, 0x9DE5F186u, 0x4A1DD74Fu, 0xA6AC881Fu, 0x7154AED6u,
    0xEB7702B4u, 0x3C8F247Du, 0xD03E7B2Du, 0x07C65DE4u, 0x70C017E2u, 0xA738312Bu,
    0x4B896E7Bu, 0x9C7148B2u, 0x0652E4D0u, 0xD1AAC219u, 0x3D1B9D49u, 0xEAE3BB80u,
    0xD3170945u, 0x04EF2F8Cu, 0xE85E70DCu, 0x3FA65615u, 0xA585FA77u, 0x727DDCBEu,
    0x9ECC83EEu, 0x4934A527u, 0x3E32EF21u, 0xE9CAC9E8u, 0x057B96B8u, 0xD283B071u,
    0x48A01C13u, 0x9F583ADAu, 0x73E9658Au, 0xA4114343u, 0xAF72D707u, 0x788AF1CEu,
    0x943BAE9Eu, 0x43C38857u, 0xD9E02435u, 0x0E1802FCu, 0xE2A95DACu, 0x35517B65u,
    0x42573163u, 0x95AF17AAu, 0x791E48FAu, 0xAEE66E33u, 0x34C5C251u, 0xE33DE498u,
    0x0F8CBBC8u, 0xD8749D01u, 0xE1802FC4u, 0x3678090Du, 0xDAC9565Du, 0x0D317094u,
    0x9712DCF6u, 0x40EAFA3Fu, 0xAC5BA56Fu, 0x7BA383A6u, 0x0CA5C9A0u, 0xDB5DEF69u,
    0x37ECB039u, 0xE01496F0u, 0x7A373A92u, 0xADCF1C5Bu, 0x417E430Bu, 0x968665C2u,
    0x32972681u, 0xE56F0048u, 0x09DE5F18u, 0xDE2679D1u, 0x4405D5B3u, 0x93FDF37Au,
    0x7F4CAC2Au, 0xA8B48AE3u, 0xDFB2C0E5u, 0x084AE62Cu, 0xE4FBB97Cu, 0x33039FB5u,
    0xA92033D7u, 0x7ED8151Eu, 0x92694A4Eu, 0x45916C87u, 0x7C65DE42u, 0xAB9DF88Bu,
    0x472CA7DBu, 0x90D48112u, 0x0AF72D70u, 0xDD0F0BB9u, 0x31BE54E9u, 0xE6467220u,
    0x91403826u, 0x46B81EEFu, 0xAA0941BFu, 0x7DF16776u, 0xE7D2CB14u, 0x302AEDDDu,
    0xDC9BB28Du, 0x0B639444u, 0xCA5C9A05u, 0x1DA4BCCCu, 0xF115E39Cu, 0x26EDC555u,
    0xBCCE6937u, 0x6B364FFEu, 0x878710AEu, 0x507F3667u, 0x27797C61u, 0xF0815AA8u,
    0x1C3005F8u, 0xCBC82331u, 0x51EB8F53u, 0x8613A99Au, 0x6AA2F6CAu, 0xBD5AD003u,
    0x84AE62C6u, 0x5356440Fu, 0xBFE71B5Fu, 0x681F3D96u, 0xF23C91F4u, 0x25C4B73Du,
    0xC975E86Du, 0x1E8DCEA4u, 0x698B84A2u, 0xBE73A26Bu, 0x52C2FD3Bu, 0x853ADBF2u,
    0x1F197790u, 0xC8E15159u, 0x24500E09u, 0xF3A828C0u, 0x57B96B83u, 0x80414D4Au,
    0x6CF0121Au, 0xBB0834D3u, 0x212B98B1u, 0xF6D3BE78u, 0x1A62E128u, 0xCD9AC7E1u,
    0xBA9C8DE7u, 0x6D64AB2Eu, 0x81D5F47Eu, 0x562DD2B7u, 0xCC0E7ED5u, 0x1BF6581Cu,
    0xF747074Cu, 0x20BF2185u, 0x194B9340u, 0xCEB3B589u, 0x2202EAD9u, 0xF5FACC10u,
    0x6FD96072u, 0xB82146BBu, 0x549019EBu, 0x83683F22u, 0xF46E7524u, 0x239653EDu,
    0xCF270CBDu, 0x18DF2A74u, 0x82FC8616u, 0x5504A0DFu, 0xB9B5FF8Fu, 0x6E4DD946u,
    0x652E4D02u, 0xB2D66BCBu, 0x5E67349Bu, 0x899F1252u, 0x13BCBE30u, 0xC44498F9u,
    0x28F5C7A9u, 0xFF0DE160u, 0x880BAB66u, 0x5FF38DAFu, 0xB342D2FFu, 0x64BAF436u,
    0xFE995854u, 0x29617E9Du, 0xC5D021CDu, 0x12280704u, 0x2BDCB5C1u, 0xFC249308u,
    0x1095CC58u, 0xC76DEA91u, 0x5D4E46F3u, 0x8AB6603Au, 0x66073F6Au, 0xB1FF19A3u,
    0xC6F953A5u, 0x1101756Cu, 0xFDB02A3Cu, 0x2A480CF5u, 0xB06BA097u, 0x6793865Eu,
    0x8B22D90Eu, 0x5CDAFFC7u, 0xF8CBBC84u, 0x2F339A4Du, 0xC382C51Du, 0x147AE3D4u,
    0x8E594FB6u, 0x59A1697Fu, 0xB510362Fu, 0x62E810E6u, 0x15EE5AE0u, 0xC2167C29u,
    0x2EA72379u, 0xF95F05B0u, 0x637CA9D2u, 0xB4848F1Bu, 0x5835D04Bu, 0x8FCDF682u,
    0xB6394447u, 0x61C1628Eu, 0x8D703DDEu, 0x5A881B17u, 0xC0ABB775u, 0x175391BCu,
    0xFBE2CEECu, 0x2C1AE825u, 0x5B1CA223u, 0x8CE484EAu, 0x6055DBBAu, 0xB7ADFD73u,
    0x2D8E5111u, 0xFA7677D8u, 0x16C72888u, 0xC13F0E41u,
};
inline uint32_t crcTileTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotReaderFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotReaderFast {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

enum class SocketKindShared : uint16_t {
    OneShot = 0,
    Predicted = 1,
    Culled = 2,
    Unique = 12,
    Retired = 16,
    Clean = 20,
    Sequenced = 24,
    Shared = 7,
    Pending = 17,
    Corrected = 18,
    Queued = 10,
    Late = 44,
    Visible = 48,
    Evicted = 52,
    Duplicate = 14,
    Static = 30,
    Ordered = 19,
    Unreliable = 68,
    Locked = 72,
    Lost = 76
};
inline const char* toString(SocketKindShared v) {
    switch (v) {
        case SocketKindShared::OneShot: return "OneShot";
        case SocketKindShared::Predicted: return "Predicted";
        case SocketKindShared::Culled: return "Culled";
        case SocketKindShared::Unique: return "Unique";
        case SocketKindShared::Retired: return "Retired";
        case SocketKindShared::Clean: return "Clean";
        case SocketKindShared::Sequenced: return "Sequenced";
        case SocketKindShared::Shared: return "Shared";
        case SocketKindShared::Pending: return "Pending";
        case SocketKindShared::Corrected: return "Corrected";
        case SocketKindShared::Queued: return "Queued";
        case SocketKindShared::Late: return "Late";
        case SocketKindShared::Visible: return "Visible";
        case SocketKindShared::Evicted: return "Evicted";
        case SocketKindShared::Duplicate: return "Duplicate";
        case SocketKindShared::Static: return "Static";
        case SocketKindShared::Ordered: return "Ordered";
        case SocketKindShared::Unreliable: return "Unreliable";
        case SocketKindShared::Locked: return "Locked";
        case SocketKindShared::Lost: return "Lost";
    }
    return "?";
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// CellTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class VoiceRing {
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

// SocketTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SocketTree {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xAEA94376u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1D5B88EFu; k = (k << 13) | (k >> 19); k *= 0x52C82195u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE03FA4EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1D5B88EFu; t = (t << 13) | (t >> 19); t *= 0x52C82195u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChannelMixer {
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

// ProbeSinkDense: ring of formatted log records; oldest overwritten when full.
class ProbeSinkDense {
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

enum class ReplicaMode : uint16_t {
    Faded = 0,
    Retired = 4,
    Stalled = 5,
    Sequenced = 6,
    Active = 7,
    Clean = 8,
    Draining = 9,
    Dirty = 28,
    None = 10,
    Authoritative = 11,
    Kinematic = 40,
    Evicted = 22,
    Unreliable = 24,
    Late = 26,
    Sensor = 56,
    Unique = 30,
    Staged = 32,
    Ducked = 34,
    Idle = 72,
    Streaming = 76,
    Pending = 80,
    Shared = 42,
    Awake = 23,
    Culled = 92,
    Resolved = 25,
    Resident = 27,
    Corrected = 104,
    Static = 29,
    Predicted = 112
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Faded: return "Faded";
        case ReplicaMode::Retired: return "Retired";
        case ReplicaMode::Stalled: return "Stalled";
        case ReplicaMode::Sequenced: return "Sequenced";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Clean: return "Clean";
        case ReplicaMode::Draining: return "Draining";
        case ReplicaMode::Dirty: return "Dirty";
        case ReplicaMode::None: return "None";
        case ReplicaMode::Authoritative: return "Authoritative";
        case ReplicaMode::Kinematic: return "Kinematic";
        case ReplicaMode::Evicted: return "Evicted";
        case ReplicaMode::Unreliable: return "Unreliable";
        case ReplicaMode::Late: return "Late";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Unique: return "Unique";
        case ReplicaMode::Staged: return "Staged";
        case ReplicaMode::Ducked: return "Ducked";
        case ReplicaMode::Idle: return "Idle";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Pending: return "Pending";
        case ReplicaMode::Shared: return "Shared";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Culled: return "Culled";
        case ReplicaMode::Resolved: return "Resolved";
        case ReplicaMode::Resident: return "Resident";
        case ReplicaMode::Corrected: return "Corrected";
        case ReplicaMode::Static: return "Static";
        case ReplicaMode::Predicted: return "Predicted";
    }
    return "?";
}

// SocketVecShared: 3-component vector helpers.
struct SocketVecShared { float x, y, z; };
inline SocketVecShared operator+(SocketVecShared a, SocketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecShared operator-(SocketVecShared a, SocketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecShared operator*(SocketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecShared a, SocketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecShared cross(SocketVecShared a, SocketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecShared a) { return std::sqrt(dot(a, a)); }
inline SocketVecShared normalize(SocketVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecShared{0, 0, 0}; }
inline SocketVecShared lerp(SocketVecShared a, SocketVecShared b, float t) { return a + (b - a) * t; }

// ProbeSinkStable: ring of formatted log records; oldest overwritten when full.
class ProbeSinkStable {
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

} // namespace ath::net
