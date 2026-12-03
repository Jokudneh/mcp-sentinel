// src/render/shaders/cell_codec_066b.cpp
// ath engine 41.30-beta -- render/shaders
#include <vector>
#include <condition_variable>
#include <memory>
#include <string>
#include <utility>
#include <cstddef>
#include <cstring>
#include <mutex>
#include <cstdlib>
#include "ath/audio/chunk_planner_0634.h"

namespace ath::render {

static constexpr const char* kBuild_066b = "41.30-beta";

enum class NodeModePacked : uint16_t {
    Faded = 0,
    Streaming = 4,
    Sensor = 8,
    Dirty = 6,
    Dynamic = 16,
    Trigger = 10,
    Authoritative = 7,
    Closed = 14,
    Queued = 9,
    Stalled = 36,
    OneShot = 11,
    Active = 22
};
inline const char* toString(NodeModePacked v) {
    switch (v) {
        case NodeModePacked::Faded: return "Faded";
        case NodeModePacked::Streaming: return "Streaming";
        case NodeModePacked::Sensor: return "Sensor";
        case NodeModePacked::Dirty: return "Dirty";
        case NodeModePacked::Dynamic: return "Dynamic";
        case NodeModePacked::Trigger: return "Trigger";
        case NodeModePacked::Authoritative: return "Authoritative";
        case NodeModePacked::Closed: return "Closed";
        case NodeModePacked::Queued: return "Queued";
        case NodeModePacked::Stalled: return "Stalled";
        case NodeModePacked::OneShot: return "OneShot";
        case NodeModePacked::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashReplicaMixMt(const void* data, size_t n, uint32_t seed = 0x3CB543C6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6C820D01u; k = (k << 12) | (k >> 20); k *= 0x7D1F4A89u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x61FAF21Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6C820D01u; t = (t << 12) | (t >> 20); t *= 0x7D1F4A89u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

enum class FenceState : uint16_t {
    Duplicate = 0,
    Looping = 1,
    Late = 4,
    Idle = 6,
    Authoritative = 8,
    Acked = 10,
    Locked = 24,
    Retired = 28,
    Faded = 16,
    Trigger = 9,
    Interpolated = 20,
    None = 11,
    Ducked = 48,
    Predicted = 13,
    Resident = 29,
    Static = 15,
    Open = 32,
    Sensor = 17,
    Shared = 18,
    OneShot = 19,
    Evicted = 21,
    Active = 22,
    Closed = 88,
    Pending = 46,
    Unique = 25,
    Ready = 100,
    Unreliable = 52,
    Corrected = 54,
    Awake = 56,
    Visible = 30,
    Kinematic = 31,
    Lost = 62,
    Dirty = 33
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::Looping: return "Looping";
        case FenceState::Late: return "Late";
        case FenceState::Idle: return "Idle";
        case FenceState::Authoritative: return "Authoritative";
        case FenceState::Acked: return "Acked";
        case FenceState::Locked: return "Locked";
        case FenceState::Retired: return "Retired";
        case FenceState::Faded: return "Faded";
        case FenceState::Trigger: return "Trigger";
        case FenceState::Interpolated: return "Interpolated";
        case FenceState::None: return "None";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Predicted: return "Predicted";
        case FenceState::Resident: return "Resident";
        case FenceState::Static: return "Static";
        case FenceState::Open: return "Open";
        case FenceState::Sensor: return "Sensor";
        case FenceState::Shared: return "Shared";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Evicted: return "Evicted";
        case FenceState::Active: return "Active";
        case FenceState::Closed: return "Closed";
        case FenceState::Pending: return "Pending";
        case FenceState::Unique: return "Unique";
        case FenceState::Ready: return "Ready";
        case FenceState::Unreliable: return "Unreliable";
        case FenceState::Corrected: return "Corrected";
        case FenceState::Awake: return "Awake";
        case FenceState::Visible: return "Visible";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::Lost: return "Lost";
        case FenceState::Dirty: return "Dirty";
    }
    return "?";
}

// EntryTable: reflected CRC table for polynomial 0x10050105.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x12E5972Bu, 0x05C12C5Du, 0x1724BB76u, 0x0B8258BAu, 0x1967CF91u,
    0x0E4374E7u, 0x1CA6E3CCu, 0x1704B174u, 0x05E1265Fu, 0x12C59D29u, 0x00200A02u,
    0x1C86E9CEu, 0x0E637EE5u, 0x1947C593u, 0x0BA252B8u, 0x0E0360E3u, 0x1CE6F7C8u,
    0x0BC24CBEu, 0x1927DB95u, 0x05813859u, 0x1764AF72u, 0x00401404u, 0x12A5832Fu,
    0x1907D197u, 0x0BE246BCu, 0x1CC6FDCAu, 0x0E236AE1u, 0x1285892Du, 0x00601E06u,
    0x1744A570u, 0x05A1325Bu, 0x1C06C1C6u, 0x0EE356EDu, 0x19C7ED9Bu, 0x0B227AB0u,
    0x1784997Cu, 0x05610E57u, 0x1245B521u, 0x00A0220Au, 0x0B0270B2u, 0x19E7E799u,
    0x0EC35CEFu, 0x1C26CBC4u, 0x00802808u, 0x1265BF23u, 0x05410455u, 0x17A4937Eu,
    0x1205A125u, 0x00E0360Eu, 0x17C48D78u, 0x05211A53u, 0x1987F99Fu, 0x0B626EB4u,
    0x1C46D5C2u, 0x0EA342E9u, 0x05011051u, 0x17E4877Au, 0x00C03C0Cu, 0x1225AB27u,
    0x0E8348EBu, 0x1C66DFC0u, 0x0B4264B6u, 0x19A7F39Du, 0x18078187u, 0x0AE216ACu,
    0x1DC6ADDAu, 0x0F233AF1u, 0x1385D93Du, 0x01604E16u, 0x1644F560u, 0x04A1624Bu,
    0x0F0330F3u, 0x1DE6A7D8u, 0x0AC21CAEu, 0x18278B85u, 0x04816849u, 0x1664FF62u,
    0x01404414u, 0x13A5D33Fu, 0x1604E164u, 0x04E1764Fu, 0x13C5CD39u, 0x01205A12u,
    0x1D86B9DEu, 0x0F632EF5u, 0x18479583u, 0x0AA202A8u, 0x01005010u, 0x13E5C73Bu,
    0x04C17C4Du, 0x1624EB66u, 0x0A8208AAu, 0x18679F81u, 0x0F4324F7u, 0x1DA6B3DCu,
    0x04014041u, 0x16E4D76Au, 0x01C06C1Cu, 0x1325FB37u, 0x0F8318FBu, 0x1D668FD0u,
    0x0A4234A6u, 0x18A7A38Du, 0x1305F135u, 0x01E0661Eu, 0x16C4DD68u, 0x04214A43u,
    0x1887A98Fu, 0x0A623EA4u, 0x1D4685D2u, 0x0FA312F9u, 0x0A0220A2u, 0x18E7B789u,
    0x0FC30CFFu, 0x1D269BD4u, 0x01807818u, 0x1365EF33u, 0x04415445u, 0x16A4C36Eu,
    0x1D0691D6u, 0x0FE306FDu, 0x18C7BD8Bu, 0x0A222AA0u, 0x1684C96Cu, 0x04615E47u,
    0x1345E531u, 0x01A0721Au, 0x10050105u, 0x02E0962Eu, 0x15C42D58u, 0x0721BA73u,
    0x1B8759BFu, 0x0962CE94u, 0x1E4675E2u, 0x0CA3E2C9u, 0x0701B071u, 0x15E4275Au,
    0x02C09C2Cu, 0x10250B07u, 0x0C83E8CBu, 0x1E667FE0u, 0x0942C496u, 0x1BA753BDu,
    0x1E0661E6u, 0x0CE3F6CDu, 0x1BC74DBBu, 0x0922DA90u, 0x1584395Cu, 0x0761AE77u,
    0x10451501u, 0x02A0822Au, 0x0902D092u, 0x1BE747B9u, 0x0CC3FCCFu, 0x1E266BE4u,
    0x02808828u, 0x10651F03u, 0x0741A475u, 0x15A4335Eu, 0x0C03C0C3u, 0x1EE657E8u,
    0x09C2EC9Eu, 0x1B277BB5u, 0x07819879u, 0x15640F52u, 0x0240B424u, 0x10A5230Fu,
    0x1B0771B7u, 0x09E2E69Cu, 0x1EC65DEAu, 0x0C23CAC1u, 0x1085290Du, 0x0260BE26u,
    0x15440550u, 0x07A1927Bu, 0x0200A020u, 0x10E5370Bu, 0x07C18C7Du, 0x15241B56u,
    0x0982F89Au, 0x1B676FB1u, 0x0C43D4C7u, 0x1EA643ECu, 0x15041154u, 0x07E1867Fu,
    0x10C53D09u, 0x0220AA22u, 0x1E8649EEu, 0x0C63DEC5u, 0x1B4765B3u, 0x09A2F298u,
    0x08028082u, 0x1AE717A9u, 0x0DC3ACDFu, 0x1F263BF4u, 0x0380D838u, 0x11654F13u,
    0x0641F465u, 0x14A4634Eu, 0x1F0631F6u, 0x0DE3A6DDu, 0x1AC71DABu, 0x08228A80u,
    0x1484694Cu, 0x0661FE67u, 0x11454511u, 0x03A0D23Au, 0x0601E061u, 0x14E4774Au,
    0x03C0CC3Cu, 0x11255B17u, 0x0D83B8DBu, 0x1F662FF0u, 0x08429486u, 0x1AA703ADu,
    0x11055115u, 0x03E0C63Eu, 0x14C47D48u, 0x0621EA63u, 0x1A8709AFu, 0x08629E84u,
    0x1F4625F2u, 0x0DA3B2D9u, 0x14044144u, 0x06E1D66Fu, 0x11C56D19u, 0x0320FA32u,
    0x1F8619FEu, 0x0D638ED5u, 0x1A4735A3u, 0x08A2A288u, 0x0300F030u, 0x11E5671Bu,
    0x06C1DC6Du, 0x14244B46u, 0x0882A88Au, 0x1A673FA1u, 0x0D4384D7u, 0x1FA613FCu,
    0x1A0721A7u, 0x08E2B68Cu, 0x1FC60DFAu, 0x0D239AD1u, 0x1185791Du, 0x0360EE36u,
    0x14445540u, 0x06A1C26Bu, 0x0D0390D3u, 0x1FE607F8u, 0x08C2BC8Eu, 0x1A272BA5u,
    0x0681C869u, 0x14645F42u, 0x0340E434u, 0x11A5731Fu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketVecDense: 3-component vector helpers.
struct TicketVecDense { float x, y, z; };
inline TicketVecDense operator+(TicketVecDense a, TicketVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecDense operator-(TicketVecDense a, TicketVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecDense operator*(TicketVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecDense a, TicketVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecDense cross(TicketVecDense a, TicketVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecDense a) { return std::sqrt(dot(a, a)); }
inline TicketVecDense normalize(TicketVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecDense{0, 0, 0}; }
inline TicketVecDense lerp(TicketVecDense a, TicketVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x862D7453u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE8CC0E09u; k = (k << 13) | (k >> 19); k *= 0x33644A7Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBC163CE9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE8CC0E09u; t = (t << 13) | (t >> 19); t *= 0x33644A7Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaState : uint16_t {
    Muted = 0,
    Culled = 4,
    Predicted = 2,
    Ordered = 3,
    Awake = 16,
    Streaming = 10,
    Retired = 12,
    Static = 28,
    Dynamic = 32,
    Ducked = 9,
    Dirty = 11,
    None = 13,
    Resolved = 48,
    Stalled = 52,
    Locked = 29,
    Resident = 30,
    Late = 64,
    Interpolated = 17,
    Pending = 72,
    Corrected = 76,
    Occluded = 40,
    Looping = 84,
    Duplicate = 22,
    Acked = 23,
    Idle = 96,
    Shared = 100,
    Kinematic = 26,
    Sensor = 27,
    Visible = 112,
    Sleeping = 31,
    Clean = 33
};
inline const char* toString(ReplicaState v) {
    switch (v) {
        case ReplicaState::Muted: return "Muted";
        case ReplicaState::Culled: return "Culled";
        case ReplicaState::Predicted: return "Predicted";
        case ReplicaState::Ordered: return "Ordered";
        case ReplicaState::Awake: return "Awake";
        case ReplicaState::Streaming: return "Streaming";
        case ReplicaState::Retired: return "Retired";
        case ReplicaState::Static: return "Static";
        case ReplicaState::Dynamic: return "Dynamic";
        case ReplicaState::Ducked: return "Ducked";
        case ReplicaState::Dirty: return "Dirty";
        case ReplicaState::None: return "None";
        case ReplicaState::Resolved: return "Resolved";
        case ReplicaState::Stalled: return "Stalled";
        case ReplicaState::Locked: return "Locked";
        case ReplicaState::Resident: return "Resident";
        case ReplicaState::Late: return "Late";
        case ReplicaState::Interpolated: return "Interpolated";
        case ReplicaState::Pending: return "Pending";
        case ReplicaState::Corrected: return "Corrected";
        case ReplicaState::Occluded: return "Occluded";
        case ReplicaState::Looping: return "Looping";
        case ReplicaState::Duplicate: return "Duplicate";
        case ReplicaState::Acked: return "Acked";
        case ReplicaState::Idle: return "Idle";
        case ReplicaState::Shared: return "Shared";
        case ReplicaState::Kinematic: return "Kinematic";
        case ReplicaState::Sensor: return "Sensor";
        case ReplicaState::Visible: return "Visible";
        case ReplicaState::Sleeping: return "Sleeping";
        case ReplicaState::Clean: return "Clean";
    }
    return "?";
}

enum class ChannelStateFast : uint16_t {
    Interpolated = 0,
    Stalled = 1,
    Shared = 4,
    Queued = 12,
    Resident = 5,
    Retired = 6,
    Reliable = 13,
    None = 14,
    Static = 32,
    Kinematic = 9,
    Dirty = 40,
    Resolved = 11,
    Unreliable = 15,
    Idle = 16,
    Faded = 17,
    Closed = 18,
    Authoritative = 19,
    Unique = 34,
    Open = 20,
    Staged = 38,
    Evicted = 21,
    Duplicate = 42,
    Locked = 44,
    Streaming = 23,
    Clean = 96,
    Predicted = 50,
    OneShot = 26,
    Dynamic = 108,
    Corrected = 56,
    Trigger = 58,
    Visible = 30,
    Late = 124
};
inline const char* toString(ChannelStateFast v) {
    switch (v) {
        case ChannelStateFast::Interpolated: return "Interpolated";
        case ChannelStateFast::Stalled: return "Stalled";
        case ChannelStateFast::Shared: return "Shared";
        case ChannelStateFast::Queued: return "Queued";
        case ChannelStateFast::Resident: return "Resident";
        case ChannelStateFast::Retired: return "Retired";
        case ChannelStateFast::Reliable: return "Reliable";
        case ChannelStateFast::None: return "None";
        case ChannelStateFast::Static: return "Static";
        case ChannelStateFast::Kinematic: return "Kinematic";
        case ChannelStateFast::Dirty: return "Dirty";
        case ChannelStateFast::Resolved: return "Resolved";
        case ChannelStateFast::Unreliable: return "Unreliable";
        case ChannelStateFast::Idle: return "Idle";
        case ChannelStateFast::Faded: return "Faded";
        case ChannelStateFast::Closed: return "Closed";
        case ChannelStateFast::Authoritative: return "Authoritative";
        case ChannelStateFast::Unique: return "Unique";
        case ChannelStateFast::Open: return "Open";
        case ChannelStateFast::Staged: return "Staged";
        case ChannelStateFast::Evicted: return "Evicted";
        case ChannelStateFast::Duplicate: return "Duplicate";
        case ChannelStateFast::Locked: return "Locked";
        case ChannelStateFast::Streaming: return "Streaming";
        case ChannelStateFast::Clean: return "Clean";
        case ChannelStateFast::Predicted: return "Predicted";
        case ChannelStateFast::OneShot: return "OneShot";
        case ChannelStateFast::Dynamic: return "Dynamic";
        case ChannelStateFast::Corrected: return "Corrected";
        case ChannelStateFast::Trigger: return "Trigger";
        case ChannelStateFast::Visible: return "Visible";
        case ChannelStateFast::Late: return "Late";
    }
    return "?";
}

inline uint32_t hashEntryMixSparse(const void* data, size_t n, uint32_t seed = 0xF7AA379Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8A891849u; k = (k << 11) | (k >> 21); k *= 0x2E9361F3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE9F0EB3Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8A891849u; t = (t << 11) | (t >> 21); t *= 0x2E9361F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xC22FD6E6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA01158EFu; k = (k << 12) | (k >> 20); k *= 0x7F4BEF15u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x7BB535E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA01158EFu; t = (t << 12) | (t >> 20); t *= 0x7F4BEF15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// PixelVecLinear: 3-component vector helpers.
struct PixelVecLinear { float x, y, z; };
inline PixelVecLinear operator+(PixelVecLinear a, PixelVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLinear operator-(PixelVecLinear a, PixelVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLinear operator*(PixelVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLinear a, PixelVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLinear cross(PixelVecLinear a, PixelVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLinear a) { return std::sqrt(dot(a, a)); }
inline PixelVecLinear normalize(PixelVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecLinear{0, 0, 0}; }
inline PixelVecLinear lerp(PixelVecLinear a, PixelVecLinear b, float t) { return a + (b - a) * t; }

} // namespace ath::render
