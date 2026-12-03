// src/core/log/glyph_arena_0022.cpp
// ath engine 41.30-beta -- core/log
#include <vector>
#include <new>
#include <functional>
#include <cmath>
#include <utility>
#include <cstdint>
#include <string>
#include <algorithm>
#include "ath/core/region_table_001e.h"

namespace ath::core {

static constexpr const char* kBuild_0022 = "41.30-beta";

enum class GlyphMode : uint16_t {
    Active = 0,
    Resident = 1,
    Authoritative = 2,
    Looping = 12,
    Stalled = 4,
    Closed = 20,
    Queued = 6,
    Predicted = 7,
    Late = 32,
    Trigger = 18,
    Reliable = 10,
    Streaming = 22,
    None = 13,
    Locked = 14,
    Lost = 15,
    Idle = 60,
    Shared = 16,
    Staged = 17,
    Sensor = 19,
    Resolved = 38,
    Pending = 40,
    Ducked = 84,
    Culled = 23,
    Draining = 92,
    Sequenced = 24,
    Muted = 25,
    Kinematic = 52,
    Duplicate = 27
};
inline const char* toString(GlyphMode v) {
    switch (v) {
        case GlyphMode::Active: return "Active";
        case GlyphMode::Resident: return "Resident";
        case GlyphMode::Authoritative: return "Authoritative";
        case GlyphMode::Looping: return "Looping";
        case GlyphMode::Stalled: return "Stalled";
        case GlyphMode::Closed: return "Closed";
        case GlyphMode::Queued: return "Queued";
        case GlyphMode::Predicted: return "Predicted";
        case GlyphMode::Late: return "Late";
        case GlyphMode::Trigger: return "Trigger";
        case GlyphMode::Reliable: return "Reliable";
        case GlyphMode::Streaming: return "Streaming";
        case GlyphMode::None: return "None";
        case GlyphMode::Locked: return "Locked";
        case GlyphMode::Lost: return "Lost";
        case GlyphMode::Idle: return "Idle";
        case GlyphMode::Shared: return "Shared";
        case GlyphMode::Staged: return "Staged";
        case GlyphMode::Sensor: return "Sensor";
        case GlyphMode::Resolved: return "Resolved";
        case GlyphMode::Pending: return "Pending";
        case GlyphMode::Ducked: return "Ducked";
        case GlyphMode::Culled: return "Culled";
        case GlyphMode::Draining: return "Draining";
        case GlyphMode::Sequenced: return "Sequenced";
        case GlyphMode::Muted: return "Muted";
        case GlyphMode::Kinematic: return "Kinematic";
        case GlyphMode::Duplicate: return "Duplicate";
    }
    return "?";
}

// GlyphSinkLocal: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketPoolSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketPoolSparse {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphVecLite: 3-component vector helpers.
struct GlyphVecLite { float x, y, z; };
inline GlyphVecLite operator+(GlyphVecLite a, GlyphVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLite operator-(GlyphVecLite a, GlyphVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLite operator*(GlyphVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLite a, GlyphVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLite cross(GlyphVecLite a, GlyphVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLite a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLite normalize(GlyphVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecLite{0, 0, 0}; }
inline GlyphVecLite lerp(GlyphVecLite a, GlyphVecLite b, float t) { return a + (b - a) * t; }

// BoneCache: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BoneCache {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class HandleRing {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileArenaFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TileArenaFast {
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

// ChunkPlannerOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChunkPlannerOrdered {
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

// LayerTable: reflected CRC table for polynomial 0xACFDFE33.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x378513ADu, 0x6F0A275Au, 0x588F34F7u, 0xDE144EB4u, 0xE9915D19u,
    0xB11E69EEu, 0x869B7A43u, 0xE5D3610Fu, 0xD25672A2u, 0x8AD94655u, 0xBD5C55F8u,
    0x3BC72FBBu, 0x0C423C16u, 0x54CD08E1u, 0x63481B4Cu, 0x925D3E79u, 0xA5D82DD4u,
    0xFD571923u, 0xCAD20A8Eu, 0x4C4970CDu, 0x7BCC6360u, 0x23435797u, 0x14C6443Au,
    0x778E5F76u, 0x400B4CDBu, 0x1884782Cu, 0x2F016B81u, 0xA99A11C2u, 0x9E1F026Fu,
    0xC6903698u, 0xF1152535u, 0x7D418095u, 0x4AC49338u, 0x124BA7CFu, 0x25CEB462u,
    0xA355CE21u, 0x94D0DD8Cu, 0xCC5FE97Bu, 0xFBDAFAD6u, 0x9892E19Au, 0xAF17F237u,
    0xF798C6C0u, 0xC01DD56Du, 0x4686AF2Eu, 0x7103BC83u, 0x298C8874u, 0x1E099BD9u,
    0xEF1CBEECu, 0xD899AD41u, 0x801699B6u, 0xB7938A1Bu, 0x3108F058u, 0x068DE3F5u,
    0x5E02D702u, 0x6987C4AFu, 0x0ACFDFE3u, 0x3D4ACC4Eu, 0x65C5F8B9u, 0x5240EB14u,
    0xD4DB9157u, 0xE35E82FAu, 0xBBD1B60Du, 0x8C54A5A0u, 0xFA83012Au, 0xCD061287u,
    0x95892670u, 0xA20C35DDu, 0x24974F9Eu, 0x13125C33u, 0x4B9D68C4u, 0x7C187B69u,
    0x1F506025u, 0x28D57388u, 0x705A477Fu, 0x47DF54D2u, 0xC1442E91u, 0xF6C13D3Cu,
    0xAE4E09CBu, 0x99CB1A66u, 0x68DE3F53u, 0x5F5B2CFEu, 0x07D41809u, 0x30510BA4u,
    0xB6CA71E7u, 0x814F624Au, 0xD9C056BDu, 0xEE454510u, 0x8D0D5E5Cu, 0xBA884DF1u,
    0xE2077906u, 0xD5826AABu, 0x531910E8u, 0x649C0345u, 0x3C1337B2u, 0x0B96241Fu,
    0x87C281BFu, 0xB0479212u, 0xE8C8A6E5u, 0xDF4DB548u, 0x59D6CF0Bu, 0x6E53DCA6u,
    0x36DCE851u, 0x0159FBFCu, 0x6211E0B0u, 0x5594F31Du, 0x0D1BC7EAu, 0x3A9ED447u,
    0xBC05AE04u, 0x8B80BDA9u, 0xD30F895Eu, 0xE48A9AF3u, 0x159FBFC6u, 0x221AAC6Bu,
    0x7A95989Cu, 0x4D108B31u, 0xCB8BF172u, 0xFC0EE2DFu, 0xA481D628u, 0x9304C585u,
    0xF04CDEC9u, 0xC7C9CD64u, 0x9F46F993u, 0xA8C3EA3Eu, 0x2E58907Du, 0x19DD83D0u,
    0x4152B727u, 0x76D7A48Au, 0xACFDFE33u, 0x9B78ED9Eu, 0xC3F7D969u, 0xF472CAC4u,
    0x72E9B087u, 0x456CA32Au, 0x1DE397DDu, 0x2A668470u, 0x492E9F3Cu, 0x7EAB8C91u,
    0x2624B866u, 0x11A1ABCBu, 0x973AD188u, 0xA0BFC225u, 0xF830F6D2u, 0xCFB5E57Fu,
    0x3EA0C04Au, 0x0925D3E7u, 0x51AAE710u, 0x662FF4BDu, 0xE0B48EFEu, 0xD7319D53u,
    0x8FBEA9A4u, 0xB83BBA09u, 0xDB73A145u, 0xECF6B2E8u, 0xB479861Fu, 0x83FC95B2u,
    0x0567EFF1u, 0x32E2FC5Cu, 0x6A6DC8ABu, 0x5DE8DB06u, 0xD1BC7EA6u, 0xE6396D0Bu,
    0xBEB659FCu, 0x89334A51u, 0x0FA83012u, 0x382D23BFu, 0x60A21748u, 0x572704E5u,
    0x346F1FA9u, 0x03EA0C04u, 0x5B6538F3u, 0x6CE02B5Eu, 0xEA7B511Du, 0xDDFE42B0u,
    0x85717647u, 0xB2F465EAu, 0x43E140DFu, 0x74645372u, 0x2CEB6785u, 0x1B6E7428u,
    0x9DF50E6Bu, 0xAA701DC6u, 0xF2FF2931u, 0xC57A3A9Cu, 0xA63221D0u, 0x91B7327Du,
    0xC938068Au, 0xFEBD1527u, 0x78266F64u, 0x4FA37CC9u, 0x172C483Eu, 0x20A95B93u,
    0x567EFF19u, 0x61FBECB4u, 0x3974D843u, 0x0EF1CBEEu, 0x886AB1ADu, 0xBFEFA200u,
    0xE76096F7u, 0xD0E5855Au, 0xB3AD9E16u, 0x84288DBBu, 0xDCA7B94Cu, 0xEB22AAE1u,
    0x6DB9D0A2u, 0x5A3CC30Fu, 0x02B3F7F8u, 0x3536E455u, 0xC423C160u, 0xF3A6D2CDu,
    0xAB29E63Au, 0x9CACF597u, 0x1A378FD4u, 0x2DB29C79u, 0x753DA88Eu, 0x42B8BB23u,
    0x21F0A06Fu, 0x1675B3C2u, 0x4EFA8735u, 0x797F9498u, 0xFFE4EEDBu, 0xC861FD76u,
    0x90EEC981u, 0xA76BDA2Cu, 0x2B3F7F8Cu, 0x1CBA6C21u, 0x443558D6u, 0x73B04B7Bu,
    0xF52B3138u, 0xC2AE2295u, 0x9A211662u, 0xADA405CFu, 0xCEEC1E83u, 0xF9690D2Eu,
    0xA1E639D9u, 0x96632A74u, 0x10F85037u, 0x277D439Au, 0x7FF2776Du, 0x487764C0u,
    0xB96241F5u, 0x8EE75258u, 0xD66866AFu, 0xE1ED7502u, 0x67760F41u, 0x50F31CECu,
    0x087C281Bu, 0x3FF93BB6u, 0x5CB120FAu, 0x6B343357u, 0x33BB07A0u, 0x043E140Du,
    0x82A56E4Eu, 0xB5207DE3u, 0xEDAF4914u, 0xDA2A5AB9u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMapStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputMapStable {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
