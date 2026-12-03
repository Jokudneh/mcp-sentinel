// src/render/backend/cell_resolver_02f4.cpp
// ath engine 41.30-beta -- render/backend
#include <cmath>
#include <atomic>
#include <functional>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <new>
#include "ath/core/lane_store_0a02.h"

namespace ath::render {

static constexpr const char* kBuild_02f4 = "41.30-beta";

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputTable: reflected CRC table for polynomial 0x3F6C255B.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x33C28687u, 0x195D47B9u, 0x2A9FC13Eu, 0x32BA8F72u, 0x017809F5u,
    0x2BE7C8CBu, 0x18254E4Cu, 0x1BAD5453u, 0x286FD2D4u, 0x02F013EAu, 0x3132956Du,
    0x2917DB21u, 0x1AD55DA6u, 0x304A9C98u, 0x03881A1Fu, 0x375AA8A6u, 0x04982E21u,
    0x2E07EF1Fu, 0x1DC56998u, 0x05E027D4u, 0x3622A153u, 0x1CBD606Du, 0x2F7FE6EAu,
    0x2CF7FCF5u, 0x1F357A72u, 0x35AABB4Cu, 0x06683DCBu, 0x1E4D7387u, 0x2D8FF500u,
    0x0710343Eu, 0x34D2B2B9u, 0x106D1BFBu, 0x23AF9D7Cu, 0x09305C42u, 0x3AF2DAC5u,
    0x22D79489u, 0x1115120Eu, 0x3B8AD330u, 0x084855B7u, 0x0BC04FA8u, 0x3802C92Fu,
    0x129D0811u, 0x215F8E96u, 0x397AC0DAu, 0x0AB8465Du, 0x20278763u, 0x13E501E4u,
    0x2737B35Du, 0x14F535DAu, 0x3E6AF4E4u, 0x0DA87263u, 0x158D3C2Fu, 0x264FBAA8u,
    0x0CD07B96u, 0x3F12FD11u, 0x3C9AE70Eu, 0x0F586189u, 0x25C7A0B7u, 0x16052630u,
    0x0E20687Cu, 0x3DE2EEFBu, 0x177D2FC5u, 0x24BFA942u, 0x20DA37F6u, 0x1318B171u,
    0x3987704Fu, 0x0A45F6C8u, 0x1260B884u, 0x21A23E03u, 0x0B3DFF3Du, 0x38FF79BAu,
    0x3B7763A5u, 0x08B5E522u, 0x222A241Cu, 0x11E8A29Bu, 0x09CDECD7u, 0x3A0F6A50u,
    0x1090AB6Eu, 0x23522DE9u, 0x17809F50u, 0x244219D7u, 0x0EDDD8E9u, 0x3D1F5E6Eu,
    0x253A1022u, 0x16F896A5u, 0x3C67579Bu, 0x0FA5D11Cu, 0x0C2DCB03u, 0x3FEF4D84u,
    0x15708CBAu, 0x26B20A3Du, 0x3E974471u, 0x0D55C2F6u, 0x27CA03C8u, 0x1408854Fu,
    0x30B72C0Du, 0x0375AA8Au, 0x29EA6BB4u, 0x1A28ED33u, 0x020DA37Fu, 0x31CF25F8u,
    0x1B50E4C6u, 0x28926241u, 0x2B1A785Eu, 0x18D8FED9u, 0x32473FE7u, 0x0185B960u,
    0x19A0F72Cu, 0x2A6271ABu, 0x00FDB095u, 0x333F3612u, 0x07ED84ABu, 0x342F022Cu,
    0x1EB0C312u, 0x2D724595u, 0x35570BD9u, 0x06958D5Eu, 0x2C0A4C60u, 0x1FC8CAE7u,
    0x1C40D0F8u, 0x2F82567Fu, 0x051D9741u, 0x36DF11C6u, 0x2EFA5F8Au, 0x1D38D90Du,
    0x37A71833u, 0x04659EB4u, 0x3F6C255Bu, 0x0CAEA3DCu, 0x263162E2u, 0x15F3E465u,
    0x0DD6AA29u, 0x3E142CAEu, 0x148BED90u, 0x27496B17u, 0x24C17108u, 0x1703F78Fu,
    0x3D9C36B1u, 0x0E5EB036u, 0x167BFE7Au, 0x25B978FDu, 0x0F26B9C3u, 0x3CE43F44u,
    0x08368DFDu, 0x3BF40B7Au, 0x116BCA44u, 0x22A94CC3u, 0x3A8C028Fu, 0x094E8408u,
    0x23D14536u, 0x1013C3B1u, 0x139BD9AEu, 0x20595F29u, 0x0AC69E17u, 0x39041890u,
    0x212156DCu, 0x12E3D05Bu, 0x387C1165u, 0x0BBE97E2u, 0x2F013EA0u, 0x1CC3B827u,
    0x365C7919u, 0x059EFF9Eu, 0x1DBBB1D2u, 0x2E793755u, 0x04E6F66Bu, 0x372470ECu,
    0x34AC6AF3u, 0x076EEC74u, 0x2DF12D4Au, 0x1E33ABCDu, 0x0616E581u, 0x35D46306u,
    0x1F4BA238u, 0x2C8924BFu, 0x185B9606u, 0x2B991081u, 0x0106D1BFu, 0x32C45738u,
    0x2AE11974u, 0x19239FF3u, 0x33BC5ECDu, 0x007ED84Au, 0x03F6C255u, 0x303444D2u,
    0x1AAB85ECu, 0x2969036Bu, 0x314C4D27u, 0x028ECBA0u, 0x28110A9Eu, 0x1BD38C19u,
    0x1FB612ADu, 0x2C74942Au, 0x06EB5514u, 0x3529D393u, 0x2D0C9DDFu, 0x1ECE1B58u,
    0x3451DA66u, 0x07935CE1u, 0x041B46FEu, 0x37D9C079u, 0x1D460147u, 0x2E8487C0u,
    0x36A1C98Cu, 0x05634F0Bu, 0x2FFC8E35u, 0x1C3E08B2u, 0x28ECBA0Bu, 0x1B2E3C8Cu,
    0x31B1FDB2u, 0x02737B35u, 0x1A563579u, 0x2994B3FEu, 0x030B72C0u, 0x30C9F447u,
    0x3341EE58u, 0x008368DFu, 0x2A1CA9E1u, 0x19DE2F66u, 0x01FB612Au, 0x3239E7ADu,
    0x18A62693u, 0x2B64A014u, 0x0FDB0956u, 0x3C198FD1u, 0x16864EEFu, 0x2544C868u,
    0x3D618624u, 0x0EA300A3u, 0x243CC19Du, 0x17FE471Au, 0x14765D05u, 0x27B4DB82u,
    0x0D2B1ABCu, 0x3EE99C3Bu, 0x26CCD277u, 0x150E54F0u, 0x3F9195CEu, 0x0C531349u,
    0x3881A1F0u, 0x0B432777u, 0x21DCE649u, 0x121E60CEu, 0x0A3B2E82u, 0x39F9A805u,
    0x1366693Bu, 0x20A4EFBCu, 0x232CF5A3u, 0x10EE7324u, 0x3A71B21Au, 0x09B3349Du,
    0x11967AD1u, 0x2254FC56u, 0x08CB3D68u, 0x3B09BBEFu,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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

inline uint32_t hashSpanMixDense(const void* data, size_t n, uint32_t seed = 0xF128627Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBA43CC17u; k = (k << 14) | (k >> 18); k *= 0x3181318Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD4A25FC0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBA43CC17u; t = (t << 14) | (t >> 18); t *= 0x3181318Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class LaneState : uint16_t {
    Authoritative = 0,
    Sequenced = 2,
    Locked = 4,
    Evicted = 3,
    Late = 5,
    Stalled = 10,
    Awake = 6,
    Queued = 7,
    Kinematic = 8,
    Resolved = 36,
    Lost = 20,
    Dynamic = 44,
    None = 12,
    Occluded = 13,
    OneShot = 14,
    Staged = 60,
    Trigger = 16,
    Muted = 17,
    Corrected = 72,
    Ordered = 19,
    Acked = 21,
    Looping = 84,
    Open = 45,
    Streaming = 23,
    Idle = 96,
    Shared = 100,
    Ready = 26,
    Static = 108,
    Interpolated = 28,
    Reliable = 116,
    Closed = 61,
    Ducked = 62,
    Sensor = 128,
    Unique = 33,
    Faded = 34,
    Culled = 70,
    Pending = 73,
    Unreliable = 37
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Authoritative: return "Authoritative";
        case LaneState::Sequenced: return "Sequenced";
        case LaneState::Locked: return "Locked";
        case LaneState::Evicted: return "Evicted";
        case LaneState::Late: return "Late";
        case LaneState::Stalled: return "Stalled";
        case LaneState::Awake: return "Awake";
        case LaneState::Queued: return "Queued";
        case LaneState::Kinematic: return "Kinematic";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Lost: return "Lost";
        case LaneState::Dynamic: return "Dynamic";
        case LaneState::None: return "None";
        case LaneState::Occluded: return "Occluded";
        case LaneState::OneShot: return "OneShot";
        case LaneState::Staged: return "Staged";
        case LaneState::Trigger: return "Trigger";
        case LaneState::Muted: return "Muted";
        case LaneState::Corrected: return "Corrected";
        case LaneState::Ordered: return "Ordered";
        case LaneState::Acked: return "Acked";
        case LaneState::Looping: return "Looping";
        case LaneState::Open: return "Open";
        case LaneState::Streaming: return "Streaming";
        case LaneState::Idle: return "Idle";
        case LaneState::Shared: return "Shared";
        case LaneState::Ready: return "Ready";
        case LaneState::Static: return "Static";
        case LaneState::Interpolated: return "Interpolated";
        case LaneState::Reliable: return "Reliable";
        case LaneState::Closed: return "Closed";
        case LaneState::Ducked: return "Ducked";
        case LaneState::Sensor: return "Sensor";
        case LaneState::Unique: return "Unique";
        case LaneState::Faded: return "Faded";
        case LaneState::Culled: return "Culled";
        case LaneState::Pending: return "Pending";
        case LaneState::Unreliable: return "Unreliable";
    }
    return "?";
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x61492D36u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90A6915Bu; k = (k << 15) | (k >> 17); k *= 0x4239C2E3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9E033541u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90A6915Bu; t = (t << 15) | (t >> 17); t *= 0x4239C2E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xB312155Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDDDB85A1u; k = (k << 16) | (k >> 16); k *= 0x992D2BCDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x47B6EDE1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDDDB85A1u; t = (t << 16) | (t >> 16); t *= 0x992D2BCDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xBA7597A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC718059Fu; k = (k << 15) | (k >> 17); k *= 0x92FEF9CDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x00F8ED22u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC718059Fu; t = (t << 15) | (t >> 17); t *= 0x92FEF9CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

enum class BatchMode : uint16_t {
    Shared = 0,
    Closed = 4,
    Resident = 8,
    Retired = 12,
    Resolved = 5,
    Pending = 6,
    Occluded = 24,
    Sensor = 14,
    Culled = 9,
    Static = 36,
    Active = 10,
    Dynamic = 11,
    Reliable = 13,
    Locked = 52,
    Open = 56,
    Dirty = 15,
    Sequenced = 64,
    Looping = 34,
    Unique = 18,
    Visible = 19,
    Acked = 20
};
inline const char* toString(BatchMode v) {
    switch (v) {
        case BatchMode::Shared: return "Shared";
        case BatchMode::Closed: return "Closed";
        case BatchMode::Resident: return "Resident";
        case BatchMode::Retired: return "Retired";
        case BatchMode::Resolved: return "Resolved";
        case BatchMode::Pending: return "Pending";
        case BatchMode::Occluded: return "Occluded";
        case BatchMode::Sensor: return "Sensor";
        case BatchMode::Culled: return "Culled";
        case BatchMode::Static: return "Static";
        case BatchMode::Active: return "Active";
        case BatchMode::Dynamic: return "Dynamic";
        case BatchMode::Reliable: return "Reliable";
        case BatchMode::Locked: return "Locked";
        case BatchMode::Open: return "Open";
        case BatchMode::Dirty: return "Dirty";
        case BatchMode::Sequenced: return "Sequenced";
        case BatchMode::Looping: return "Looping";
        case BatchMode::Unique: return "Unique";
        case BatchMode::Visible: return "Visible";
        case BatchMode::Acked: return "Acked";
    }
    return "?";
}

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class TicketRegistry {
public:
    HandleTicketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// ContactTableShared: reflected CRC table for polynomial 0xC9814453.
static const uint32_t kContactTableShared[256] = {
    0x00000000u, 0x883C8C38u, 0x837B90D7u, 0x0B471CEFu, 0x95F5A909u, 0x1DC92531u,
    0x168E39DEu, 0x9EB2B5E6u, 0xB8E9DAB5u, 0x30D5568Du, 0x3B924A62u, 0xB3AEC65Au,
    0x2D1C73BCu, 0xA520FF84u, 0xAE67E36Bu, 0x265B6F53u, 0xE2D13DCDu, 0x6AEDB1F5u,
    0x61AAAD1Au, 0xE9962122u, 0x772494C4u, 0xFF1818FCu, 0xF45F0413u, 0x7C63882Bu,
    0x5A38E778u, 0xD2046B40u, 0xD94377AFu, 0x517FFB97u, 0xCFCD4E71u, 0x47F1C249u,
    0x4CB6DEA6u, 0xC48A529Eu, 0x56A0F33Du, 0xDE9C7F05u, 0xD5DB63EAu, 0x5DE7EFD2u,
    0xC3555A34u, 0x4B69D60Cu, 0x402ECAE3u, 0xC81246DBu, 0xEE492988u, 0x6675A5B0u,
    0x6D32B95Fu, 0xE50E3567u, 0x7BBC8081u, 0xF3800CB9u, 0xF8C71056u, 0x70FB9C6Eu,
    0xB471CEF0u, 0x3C4D42C8u, 0x370A5E27u, 0xBF36D21Fu, 0x218467F9u, 0xA9B8EBC1u,
    0xA2FFF72Eu, 0x2AC37B16u, 0x0C981445u, 0x84A4987Du, 0x8FE38492u, 0x07DF08AAu,
    0x996DBD4Cu, 0x11513174u, 0x1A162D9Bu, 0x922AA1A3u, 0xAD41E67Au, 0x257D6A42u,
    0x2E3A76ADu, 0xA606FA95u, 0x38B44F73u, 0xB088C34Bu, 0xBBCFDFA4u, 0x33F3539Cu,
    0x15A83CCFu, 0x9D94B0F7u, 0x96D3AC18u, 0x1EEF2020u, 0x805D95C6u, 0x086119FEu,
    0x03260511u, 0x8B1A8929u, 0x4F90DBB7u, 0xC7AC578Fu, 0xCCEB4B60u, 0x44D7C758u,
    0xDA6572BEu, 0x5259FE86u, 0x591EE269u, 0xD1226E51u, 0xF7790102u, 0x7F458D3Au,
    0x740291D5u, 0xFC3E1DEDu, 0x628CA80Bu, 0xEAB02433u, 0xE1F738DCu, 0x69CBB4E4u,
    0xFBE11547u, 0x73DD997Fu, 0x789A8590u, 0xF0A609A8u, 0x6E14BC4Eu, 0xE6283076u,
    0xED6F2C99u, 0x6553A0A1u, 0x4308CFF2u, 0xCB3443CAu, 0xC0735F25u, 0x484FD31Du,
    0xD6FD66FBu, 0x5EC1EAC3u, 0x5586F62Cu, 0xDDBA7A14u, 0x1930288Au, 0x910CA4B2u,
    0x9A4BB85Du, 0x12773465u, 0x8CC58183u, 0x04F90DBBu, 0x0FBE1154u, 0x87829D6Cu,
    0xA1D9F23Fu, 0x29E57E07u, 0x22A262E8u, 0xAA9EEED0u, 0x342C5B36u, 0xBC10D70Eu,
    0xB757CBE1u, 0x3F6B47D9u, 0xC9814453u, 0x41BDC86Bu, 0x4AFAD484u, 0xC2C658BCu,
    0x5C74ED5Au, 0xD4486162u, 0xDF0F7D8Du, 0x5733F1B5u, 0x71689EE6u, 0xF95412DEu,
    0xF2130E31u, 0x7A2F8209u, 0xE49D37EFu, 0x6CA1BBD7u, 0x67E6A738u, 0xEFDA2B00u,
    0x2B50799Eu, 0xA36CF5A6u, 0xA82BE949u, 0x20176571u, 0xBEA5D097u, 0x36995CAFu,
    0x3DDE4040u, 0xB5E2CC78u, 0x93B9A32Bu, 0x1B852F13u, 0x10C233FCu, 0x98FEBFC4u,
    0x064C0A22u, 0x8E70861Au, 0x85379AF5u, 0x0D0B16CDu, 0x9F21B76Eu, 0x171D3B56u,
    0x1C5A27B9u, 0x9466AB81u, 0x0AD41E67u, 0x82E8925Fu, 0x89AF8EB0u, 0x01930288u,
    0x27C86DDBu, 0xAFF4E1E3u, 0xA4B3FD0Cu, 0x2C8F7134u, 0xB23DC4D2u, 0x3A0148EAu,
    0x31465405u, 0xB97AD83Du, 0x7DF08AA3u, 0xF5CC069Bu, 0xFE8B1A74u, 0x76B7964Cu,
    0xE80523AAu, 0x6039AF92u, 0x6B7EB37Du, 0xE3423F45u, 0xC5195016u, 0x4D25DC2Eu,
    0x4662C0C1u, 0xCE5E4CF9u, 0x50ECF91Fu, 0xD8D07527u, 0xD39769C8u, 0x5BABE5F0u,
    0x64C0A229u, 0xECFC2E11u, 0xE7BB32FEu, 0x6F87BEC6u, 0xF1350B20u, 0x79098718u,
    0x724E9BF7u, 0xFA7217CFu, 0xDC29789Cu, 0x5415F4A4u, 0x5F52E84Bu, 0xD76E6473u,
    0x49DCD195u, 0xC1E05DADu, 0xCAA74142u, 0x429BCD7Au, 0x86119FE4u, 0x0E2D13DCu,
    0x056A0F33u, 0x8D56830Bu, 0x13E436EDu, 0x9BD8BAD5u, 0x909FA63Au, 0x18A32A02u,
    0x3EF84551u, 0xB6C4C969u, 0xBD83D586u, 0x35BF59BEu, 0xAB0DEC58u, 0x23316060u,
    0x28767C8Fu, 0xA04AF0B7u, 0x32605114u, 0xBA5CDD2Cu, 0xB11BC1C3u, 0x39274DFBu,
    0xA795F81Du, 0x2FA97425u, 0x24EE68CAu, 0xACD2E4F2u, 0x8A898BA1u, 0x02B50799u,
    0x09F21B76u, 0x81CE974Eu, 0x1F7C22A8u, 0x9740AE90u, 0x9C07B27Fu, 0x143B3E47u,
    0xD0B16CD9u, 0x588DE0E1u, 0x53CAFC0Eu, 0xDBF67036u, 0x4544C5D0u, 0xCD7849E8u,
    0xC63F5507u, 0x4E03D93Fu, 0x6858B66Cu, 0xE0643A54u, 0xEB2326BBu, 0x631FAA83u,
    0xFDAD1F65u, 0x7591935Du, 0x7ED68FB2u, 0xF6EA038Au,
};
inline uint32_t crcContactTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
