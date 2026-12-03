// src/render/passes/probe_arena_067b.inl
// ath engine 41.30-beta -- render/passes
#include <new>
#include <array>
#include <cstring>
#include <condition_variable>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_067b = "41.30-beta";

enum class LaneKind : uint16_t {
    Staged = 0,
    None = 1,
    Duplicate = 2,
    Retired = 3,
    Kinematic = 4,
    Trigger = 5,
    Ordered = 24,
    Visible = 14,
    Acked = 32,
    Streaming = 9,
    Closed = 20,
    Muted = 22,
    Dirty = 12,
    OneShot = 13,
    Draining = 15,
    Unique = 16,
    Locked = 17,
    Lost = 34,
    Active = 18,
    Sequenced = 19,
    Occluded = 21,
    Idle = 23,
    Faded = 44,
    Authoritative = 92,
    Static = 25,
    Stalled = 50
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Staged: return "Staged";
        case LaneKind::None: return "None";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Retired: return "Retired";
        case LaneKind::Kinematic: return "Kinematic";
        case LaneKind::Trigger: return "Trigger";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Visible: return "Visible";
        case LaneKind::Acked: return "Acked";
        case LaneKind::Streaming: return "Streaming";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Muted: return "Muted";
        case LaneKind::Dirty: return "Dirty";
        case LaneKind::OneShot: return "OneShot";
        case LaneKind::Draining: return "Draining";
        case LaneKind::Unique: return "Unique";
        case LaneKind::Locked: return "Locked";
        case LaneKind::Lost: return "Lost";
        case LaneKind::Active: return "Active";
        case LaneKind::Sequenced: return "Sequenced";
        case LaneKind::Occluded: return "Occluded";
        case LaneKind::Idle: return "Idle";
        case LaneKind::Faded: return "Faded";
        case LaneKind::Authoritative: return "Authoritative";
        case LaneKind::Static: return "Static";
        case LaneKind::Stalled: return "Stalled";
    }
    return "?";
}

enum class BatchModeShared : uint16_t {
    Resolved = 0,
    Interpolated = 4,
    Authoritative = 2,
    Static = 3,
    Unreliable = 16,
    Culled = 20,
    Trigger = 12,
    Muted = 7,
    Resident = 8,
    Open = 9,
    Shared = 10,
    Sleeping = 11,
    Corrected = 13,
    Visible = 14,
    Locked = 28,
    Dynamic = 15,
    Awake = 64,
    Stalled = 17,
    Lost = 18,
    Ducked = 19,
    Faded = 40
};
inline const char* toString(BatchModeShared v) {
    switch (v) {
        case BatchModeShared::Resolved: return "Resolved";
        case BatchModeShared::Interpolated: return "Interpolated";
        case BatchModeShared::Authoritative: return "Authoritative";
        case BatchModeShared::Static: return "Static";
        case BatchModeShared::Unreliable: return "Unreliable";
        case BatchModeShared::Culled: return "Culled";
        case BatchModeShared::Trigger: return "Trigger";
        case BatchModeShared::Muted: return "Muted";
        case BatchModeShared::Resident: return "Resident";
        case BatchModeShared::Open: return "Open";
        case BatchModeShared::Shared: return "Shared";
        case BatchModeShared::Sleeping: return "Sleeping";
        case BatchModeShared::Corrected: return "Corrected";
        case BatchModeShared::Visible: return "Visible";
        case BatchModeShared::Locked: return "Locked";
        case BatchModeShared::Dynamic: return "Dynamic";
        case BatchModeShared::Awake: return "Awake";
        case BatchModeShared::Stalled: return "Stalled";
        case BatchModeShared::Lost: return "Lost";
        case BatchModeShared::Ducked: return "Ducked";
        case BatchModeShared::Faded: return "Faded";
    }
    return "?";
}

enum class SpanState : uint16_t {
    Dirty = 0,
    Muted = 2,
    Ordered = 3,
    Ducked = 4,
    Occluded = 8,
    Unreliable = 20,
    Draining = 24,
    Idle = 28,
    Trigger = 16,
    Predicted = 9,
    Visible = 21,
    Queued = 44,
    Pending = 12,
    Corrected = 13
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Dirty: return "Dirty";
        case SpanState::Muted: return "Muted";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Ducked: return "Ducked";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Draining: return "Draining";
        case SpanState::Idle: return "Idle";
        case SpanState::Trigger: return "Trigger";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Visible: return "Visible";
        case SpanState::Queued: return "Queued";
        case SpanState::Pending: return "Pending";
        case SpanState::Corrected: return "Corrected";
    }
    return "?";
}

// BatchTableShared: reflected CRC table for polynomial 0x42CE02B7.
static const uint32_t kBatchTableShared[256] = {
    0x00000000u, 0x6A7E67B5u, 0x5160CA05u, 0x3B1EADB0u, 0x275D9165u, 0x4D23F6D0u,
    0x763D5B60u, 0x1C433CD5u, 0x4EBB22CAu, 0x24C5457Fu, 0x1FDBE8CFu, 0x75A58F7Au,
    0x69E6B3AFu, 0x0398D41Au, 0x388679AAu, 0x52F81E1Fu, 0x18EA40FBu, 0x7294274Eu,
    0x498A8AFEu, 0x23F4ED4Bu, 0x3FB7D19Eu, 0x55C9B62Bu, 0x6ED71B9Bu, 0x04A97C2Eu,
    0x56516231u, 0x3C2F0584u, 0x0731A834u, 0x6D4FCF81u, 0x710CF354u, 0x1B7294E1u,
    0x206C3951u, 0x4A125EE4u, 0x31D481F6u, 0x5BAAE643u, 0x60B44BF3u, 0x0ACA2C46u,
    0x16891093u, 0x7CF77726u, 0x47E9DA96u, 0x2D97BD23u, 0x7F6FA33Cu, 0x1511C489u,
    0x2E0F6939u, 0x44710E8Cu, 0x58323259u, 0x324C55ECu, 0x0952F85Cu, 0x632C9FE9u,
    0x293EC10Du, 0x4340A6B8u, 0x785E0B08u, 0x12206CBDu, 0x0E635068u, 0x641D37DDu,
    0x5F039A6Du, 0x357DFDD8u, 0x6785E3C7u, 0x0DFB8472u, 0x36E529C2u, 0x5C9B4E77u,
    0x40D872A2u, 0x2AA61517u, 0x11B8B8A7u, 0x7BC6DF12u, 0x63A903ECu, 0x09D76459u,
    0x32C9C9E9u, 0x58B7AE5Cu, 0x44F49289u, 0x2E8AF53Cu, 0x1594588Cu, 0x7FEA3F39u,
    0x2D122126u, 0x476C4693u, 0x7C72EB23u, 0x160C8C96u, 0x0A4FB043u, 0x6031D7F6u,
    0x5B2F7A46u, 0x31511DF3u, 0x7B434317u, 0x113D24A2u, 0x2A238912u, 0x405DEEA7u,
    0x5C1ED272u, 0x3660B5C7u, 0x0D7E1877u, 0x67007FC2u, 0x35F861DDu, 0x5F860668u,
    0x6498ABD8u, 0x0EE6CC6Du, 0x12A5F0B8u, 0x78DB970Du, 0x43C53ABDu, 0x29BB5D08u,
    0x527D821Au, 0x3803E5AFu, 0x031D481Fu, 0x69632FAAu, 0x7520137Fu, 0x1F5E74CAu,
    0x2440D97Au, 0x4E3EBECFu, 0x1CC6A0D0u, 0x76B8C765u, 0x4DA66AD5u, 0x27D80D60u,
    0x3B9B31B5u, 0x51E55600u, 0x6AFBFBB0u, 0x00859C05u, 0x4A97C2E1u, 0x20E9A554u,
    0x1BF708E4u, 0x71896F51u, 0x6DCA5384u, 0x07B43431u, 0x3CAA9981u, 0x56D4FE34u,
    0x042CE02Bu, 0x6E52879Eu, 0x554C2A2Eu, 0x3F324D9Bu, 0x2371714Eu, 0x490F16FBu,
    0x7211BB4Bu, 0x186FDCFEu, 0x42CE02B7u, 0x28B06502u, 0x13AEC8B2u, 0x79D0AF07u,
    0x659393D2u, 0x0FEDF467u, 0x34F359D7u, 0x5E8D3E62u, 0x0C75207Du, 0x660B47C8u,
    0x5D15EA78u, 0x376B8DCDu, 0x2B28B118u, 0x4156D6ADu, 0x7A487B1Du, 0x10361CA8u,
    0x5A24424Cu, 0x305A25F9u, 0x0B448849u, 0x613AEFFCu, 0x7D79D329u, 0x1707B49Cu,
    0x2C19192Cu, 0x46677E99u, 0x149F6086u, 0x7EE10733u, 0x45FFAA83u, 0x2F81CD36u,
    0x33C2F1E3u, 0x59BC9656u, 0x62A23BE6u, 0x08DC5C53u, 0x731A8341u, 0x1964E4F4u,
    0x227A4944u, 0x48042EF1u, 0x54471224u, 0x3E397591u, 0x0527D821u, 0x6F59BF94u,
    0x3DA1A18Bu, 0x57DFC63Eu, 0x6CC16B8Eu, 0x06BF0C3Bu, 0x1AFC30EEu, 0x7082575Bu,
    0x4B9CFAEBu, 0x21E29D5Eu, 0x6BF0C3BAu, 0x018EA40Fu, 0x3A9009BFu, 0x50EE6E0Au,
    0x4CAD52DFu, 0x26D3356Au, 0x1DCD98DAu, 0x77B3FF6Fu, 0x254BE170u, 0x4F3586C5u,
    0x742B2B75u, 0x1E554CC0u, 0x02167015u, 0x686817A0u, 0x5376BA10u, 0x3908DDA5u,
    0x2167015Bu, 0x4B1966EEu, 0x7007CB5Eu, 0x1A79ACEBu, 0x063A903Eu, 0x6C44F78Bu,
    0x575A5A3Bu, 0x3D243D8Eu, 0x6FDC2391u, 0x05A24424u, 0x3EBCE994u, 0x54C28E21u,
    0x4881B2F4u, 0x22FFD541u, 0x19E178F1u, 0x739F1F44u, 0x398D41A0u, 0x53F32615u,
    0x68ED8BA5u, 0x0293EC10u, 0x1ED0D0C5u, 0x74AEB770u, 0x4FB01AC0u, 0x25CE7D75u,
    0x7736636Au, 0x1D4804DFu, 0x2656A96Fu, 0x4C28CEDAu, 0x506BF20Fu, 0x3A1595BAu,
    0x010B380Au, 0x6B755FBFu, 0x10B380ADu, 0x7ACDE718u, 0x41D34AA8u, 0x2BAD2D1Du,
    0x37EE11C8u, 0x5D90767Du, 0x668EDBCDu, 0x0CF0BC78u, 0x5E08A267u, 0x3476C5D2u,
    0x0F686862u, 0x65160FD7u, 0x79553302u, 0x132B54B7u, 0x2835F907u, 0x424B9EB2u,
    0x0859C056u, 0x6227A7E3u, 0x59390A53u, 0x33476DE6u, 0x2F045133u, 0x457A3686u,
    0x7E649B36u, 0x141AFC83u, 0x46E2E29Cu, 0x2C9C8529u, 0x17822899u, 0x7DFC4F2Cu,
    0x61BF73F9u, 0x0BC1144Cu, 0x30DFB9FCu, 0x5AA1DE49u,
};
inline uint32_t crcBatchTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMixOrdered(const void* data, size_t n, uint32_t seed = 0x9EF981B8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x730CB66Du; k = (k << 15) | (k >> 17); k *= 0x4042544Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3050BBE3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x730CB66Du; t = (t << 15) | (t >> 17); t *= 0x4042544Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaSinkDense: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkDense {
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x56040216u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE2AC1A7Fu; k = (k << 13) | (k >> 19); k *= 0x73A29BC3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x591EF139u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE2AC1A7Fu; t = (t << 13) | (t >> 19); t *= 0x73A29BC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMixLinear(const void* data, size_t n, uint32_t seed = 0xF2C99630u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC81473C7u; k = (k << 15) | (k >> 17); k *= 0x949C7D43u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2CAA90B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC81473C7u; t = (t << 15) | (t >> 17); t *= 0x949C7D43u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionState : uint16_t {
    Stalled = 0,
    Evicted = 1,
    Duplicate = 4,
    Closed = 12,
    Locked = 8,
    Resident = 5,
    Acked = 13,
    Kinematic = 14,
    Pending = 9,
    Open = 18,
    Ordered = 20,
    Muted = 11,
    Corrected = 48,
    Idle = 15,
    Sensor = 16,
    Dirty = 60,
    Queued = 64,
    Late = 68
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Stalled: return "Stalled";
        case RegionState::Evicted: return "Evicted";
        case RegionState::Duplicate: return "Duplicate";
        case RegionState::Closed: return "Closed";
        case RegionState::Locked: return "Locked";
        case RegionState::Resident: return "Resident";
        case RegionState::Acked: return "Acked";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Pending: return "Pending";
        case RegionState::Open: return "Open";
        case RegionState::Ordered: return "Ordered";
        case RegionState::Muted: return "Muted";
        case RegionState::Corrected: return "Corrected";
        case RegionState::Idle: return "Idle";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Queued: return "Queued";
        case RegionState::Late: return "Late";
    }
    return "?";
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x0D7908B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x520B5601u; k = (k << 14) | (k >> 18); k *= 0x7F5F8087u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0A48F691u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x520B5601u; t = (t << 14) | (t >> 18); t *= 0x7F5F8087u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

enum class BatchModeStable : uint16_t {
    Locked = 0,
    Staged = 1,
    Culled = 4,
    Looping = 6,
    Open = 8,
    Predicted = 10,
    Sensor = 24,
    Closed = 28,
    Evicted = 9,
    Awake = 11,
    Ducked = 20,
    Kinematic = 12,
    Active = 13,
    Queued = 14,
    Visible = 29,
    Unique = 15,
    Ready = 32,
    Streaming = 34,
    Unreliable = 18,
    Occluded = 19,
    Resident = 21,
    None = 42,
    Retired = 22,
    Muted = 92,
    OneShot = 96,
    Idle = 25,
    Duplicate = 26
};
inline const char* toString(BatchModeStable v) {
    switch (v) {
        case BatchModeStable::Locked: return "Locked";
        case BatchModeStable::Staged: return "Staged";
        case BatchModeStable::Culled: return "Culled";
        case BatchModeStable::Looping: return "Looping";
        case BatchModeStable::Open: return "Open";
        case BatchModeStable::Predicted: return "Predicted";
        case BatchModeStable::Sensor: return "Sensor";
        case BatchModeStable::Closed: return "Closed";
        case BatchModeStable::Evicted: return "Evicted";
        case BatchModeStable::Awake: return "Awake";
        case BatchModeStable::Ducked: return "Ducked";
        case BatchModeStable::Kinematic: return "Kinematic";
        case BatchModeStable::Active: return "Active";
        case BatchModeStable::Queued: return "Queued";
        case BatchModeStable::Visible: return "Visible";
        case BatchModeStable::Unique: return "Unique";
        case BatchModeStable::Ready: return "Ready";
        case BatchModeStable::Streaming: return "Streaming";
        case BatchModeStable::Unreliable: return "Unreliable";
        case BatchModeStable::Occluded: return "Occluded";
        case BatchModeStable::Resident: return "Resident";
        case BatchModeStable::None: return "None";
        case BatchModeStable::Retired: return "Retired";
        case BatchModeStable::Muted: return "Muted";
        case BatchModeStable::OneShot: return "OneShot";
        case BatchModeStable::Idle: return "Idle";
        case BatchModeStable::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
