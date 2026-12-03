// src/net/prediction/replica_reader_00c2.cpp
// ath engine 41.30-beta -- net/prediction
#include <condition_variable>
#include <cmath>
#include <memory>
#include <mutex>
#include <cstdint>
#include <cstdlib>
#include <thread>
#include "ath/ui/tile_store_0c77.h"

namespace ath::net {

static constexpr const char* kBuild_00c2 = "41.30-beta";

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// CellSinkFast: ring of formatted log records; oldest overwritten when full.
class CellSinkFast {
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

// TileVecDense: 3-component vector helpers.
struct TileVecDense { float x, y, z; };
inline TileVecDense operator+(TileVecDense a, TileVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecDense operator-(TileVecDense a, TileVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecDense operator*(TileVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecDense a, TileVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecDense cross(TileVecDense a, TileVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecDense a) { return std::sqrt(dot(a, a)); }
inline TileVecDense normalize(TileVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVecDense{0, 0, 0}; }
inline TileVecDense lerp(TileVecDense a, TileVecDense b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// ContactTable: reflected CRC table for polynomial 0xBE933461.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x35EC6BC8u, 0x6BD8D790u, 0x5E34BC58u, 0xD7B1AF20u, 0xE25DC4E8u,
    0xBC6978B0u, 0x89851378u, 0xD2453683u, 0xE7A95D4Bu, 0xB99DE113u, 0x8C718ADBu,
    0x05F499A3u, 0x3018F26Bu, 0x6E2C4E33u, 0x5BC025FBu, 0xD9AC05C5u, 0xEC406E0Du,
    0xB274D255u, 0x8798B99Du, 0x0E1DAAE5u, 0x3BF1C12Du, 0x65C57D75u, 0x502916BDu,
    0x0BE93346u, 0x3E05588Eu, 0x6031E4D6u, 0x55DD8F1Eu, 0xDC589C66u, 0xE9B4F7AEu,
    0xB7804BF6u, 0x826C203Eu, 0xCE7E6349u, 0xFB920881u, 0xA5A6B4D9u, 0x904ADF11u,
    0x19CFCC69u, 0x2C23A7A1u, 0x72171BF9u, 0x47FB7031u, 0x1C3B55CAu, 0x29D73E02u,
    0x77E3825Au, 0x420FE992u, 0xCB8AFAEAu, 0xFE669122u, 0xA0522D7Au, 0x95BE46B2u,
    0x17D2668Cu, 0x223E0D44u, 0x7C0AB11Cu, 0x49E6DAD4u, 0xC063C9ACu, 0xF58FA264u,
    0xABBB1E3Cu, 0x9E5775F4u, 0xC597500Fu, 0xF07B3BC7u, 0xAE4F879Fu, 0x9BA3EC57u,
    0x1226FF2Fu, 0x27CA94E7u, 0x79FE28BFu, 0x4C124377u, 0xE1DAAE51u, 0xD436C599u,
    0x8A0279C1u, 0xBFEE1209u, 0x366B0171u, 0x03876AB9u, 0x5DB3D6E1u, 0x685FBD29u,
    0x339F98D2u, 0x0673F31Au, 0x58474F42u, 0x6DAB248Au, 0xE42E37F2u, 0xD1C25C3Au,
    0x8FF6E062u, 0xBA1A8BAAu, 0x3876AB94u, 0x0D9AC05Cu, 0x53AE7C04u, 0x664217CCu,
    0xEFC704B4u, 0xDA2B6F7Cu, 0x841FD324u, 0xB1F3B8ECu, 0xEA339D17u, 0xDFDFF6DFu,
    0x81EB4A87u, 0xB407214Fu, 0x3D823237u, 0x086E59FFu, 0x565AE5A7u, 0x63B68E6Fu,
    0x2FA4CD18u, 0x1A48A6D0u, 0x447C1A88u, 0x71907140u, 0xF8156238u, 0xCDF909F0u,
    0x93CDB5A8u, 0xA621DE60u, 0xFDE1FB9Bu, 0xC80D9053u, 0x96392C0Bu, 0xA3D547C3u,
    0x2A5054BBu, 0x1FBC3F73u, 0x4188832Bu, 0x7464E8E3u, 0xF608C8DDu, 0xC3E4A315u,
    0x9DD01F4Du, 0xA83C7485u, 0x21B967FDu, 0x14550C35u, 0x4A61B06Du, 0x7F8DDBA5u,
    0x244DFE5Eu, 0x11A19596u, 0x4F9529CEu, 0x7A794206u, 0xF3FC517Eu, 0xC6103AB6u,
    0x982486EEu, 0xADC8ED26u, 0xBE933461u, 0x8B7F5FA9u, 0xD54BE3F1u, 0xE0A78839u,
    0x69229B41u, 0x5CCEF089u, 0x02FA4CD1u, 0x37162719u, 0x6CD602E2u, 0x593A692Au,
    0x070ED572u, 0x32E2BEBAu, 0xBB67ADC2u, 0x8E8BC60Au, 0xD0BF7A52u, 0xE553119Au,
    0x673F31A4u, 0x52D35A6Cu, 0x0CE7E634u, 0x390B8DFCu, 0xB08E9E84u, 0x8562F54Cu,
    0xDB564914u, 0xEEBA22DCu, 0xB57A0727u, 0x80966CEFu, 0xDEA2D0B7u, 0xEB4EBB7Fu,
    0x62CBA807u, 0x5727C3CFu, 0x09137F97u, 0x3CFF145Fu, 0x70ED5728u, 0x45013CE0u,
    0x1B3580B8u, 0x2ED9EB70u, 0xA75CF808u, 0x92B093C0u, 0xCC842F98u, 0xF9684450u,
    0xA2A861ABu, 0x97440A63u, 0xC970B63Bu, 0xFC9CDDF3u, 0x7519CE8Bu, 0x40F5A543u,
    0x1EC1191Bu, 0x2B2D72D3u, 0xA94152EDu, 0x9CAD3925u, 0xC299857Du, 0xF775EEB5u,
    0x7EF0FDCDu, 0x4B1C9605u, 0x15282A5Du, 0x20C44195u, 0x7B04646Eu, 0x4EE80FA6u,
    0x10DCB3FEu, 0x2530D836u, 0xACB5CB4Eu, 0x9959A086u, 0xC76D1CDEu, 0xF2817716u,
    0x5F499A30u, 0x6AA5F1F8u, 0x34914DA0u, 0x017D2668u, 0x88F83510u, 0xBD145ED8u,
    0xE320E280u, 0xD6CC8948u, 0x8D0CACB3u, 0xB8E0C77Bu, 0xE6D47B23u, 0xD33810EBu,
    0x5ABD0393u, 0x6F51685Bu, 0x3165D403u, 0x0489BFCBu, 0x86E59FF5u, 0xB309F43Du,
    0xED3D4865u, 0xD8D123ADu, 0x515430D5u, 0x64B85B1Du, 0x3A8CE745u, 0x0F608C8Du,
    0x54A0A976u, 0x614CC2BEu, 0x3F787EE6u, 0x0A94152Eu, 0x83110656u, 0xB6FD6D9Eu,
    0xE8C9D1C6u, 0xDD25BA0Eu, 0x9137F979u, 0xA4DB92B1u, 0xFAEF2EE9u, 0xCF034521u,
    0x46865659u, 0x736A3D91u, 0x2D5E81C9u, 0x18B2EA01u, 0x4372CFFAu, 0x769EA432u,
    0x28AA186Au, 0x1D4673A2u, 0x94C360DAu, 0xA12F0B12u, 0xFF1BB74Au, 0xCAF7DC82u,
    0x489BFCBCu, 0x7D779774u, 0x23432B2Cu, 0x16AF40E4u, 0x9F2A539Cu, 0xAAC63854u,
    0xF4F2840Cu, 0xC11EEFC4u, 0x9ADECA3Fu, 0xAF32A1F7u, 0xF1061DAFu, 0xC4EA7667u,
    0x4D6F651Fu, 0x78830ED7u, 0x26B7B28Fu, 0x135BD947u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochCodec {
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

// SpanVecDense: 3-component vector helpers.
struct SpanVecDense { float x, y, z; };
inline SpanVecDense operator+(SpanVecDense a, SpanVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecDense operator-(SpanVecDense a, SpanVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecDense operator*(SpanVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecDense a, SpanVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecDense cross(SpanVecDense a, SpanVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecDense a) { return std::sqrt(dot(a, a)); }
inline SpanVecDense normalize(SpanVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecDense{0, 0, 0}; }
inline SpanVecDense lerp(SpanVecDense a, SpanVecDense b, float t) { return a + (b - a) * t; }

// ReplicaVecEx: 3-component vector helpers.
struct ReplicaVecEx { float x, y, z; };
inline ReplicaVecEx operator+(ReplicaVecEx a, ReplicaVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecEx operator-(ReplicaVecEx a, ReplicaVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecEx operator*(ReplicaVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecEx a, ReplicaVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecEx cross(ReplicaVecEx a, ReplicaVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecEx a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecEx normalize(ReplicaVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecEx{0, 0, 0}; }
inline ReplicaVecEx lerp(ReplicaVecEx a, ReplicaVecEx b, float t) { return a + (b - a) * t; }

// HandlePlannerLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class HandlePlannerLite {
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

// ProbeAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ProbeAllocator {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xB312DFCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x34EC8013u; k = (k << 14) | (k >> 18); k *= 0x5D59FE53u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA953A0F8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x34EC8013u; t = (t << 14) | (t >> 18); t *= 0x5D59FE53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVecFast: 3-component vector helpers.
struct CursorVecFast { float x, y, z; };
inline CursorVecFast operator+(CursorVecFast a, CursorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecFast operator-(CursorVecFast a, CursorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecFast operator*(CursorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecFast a, CursorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecFast cross(CursorVecFast a, CursorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecFast a) { return std::sqrt(dot(a, a)); }
inline CursorVecFast normalize(CursorVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecFast{0, 0, 0}; }
inline CursorVecFast lerp(CursorVecFast a, CursorVecFast b, float t) { return a + (b - a) * t; }

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// EntryEntityMt: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EntryEntityMt {
    int32_t lod{};
    uint32_t armor{};
    uint16_t team{};
    uint16_t flags{};
};
class ProbeBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryEntityMt(const EntryEntityMt* base, const EntryEntityMt* cur, size_t count, ProbeBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
