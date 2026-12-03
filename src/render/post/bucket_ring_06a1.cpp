// src/render/post/bucket_ring_06a1.cpp
// ath engine 41.30-beta -- render/post
#include <algorithm>
#include <mutex>
#include <new>
#include <array>
#include <thread>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_06a1 = "41.30-beta";

// ChannelVecDense: 3-component vector helpers.
struct ChannelVecDense { float x, y, z; };
inline ChannelVecDense operator+(ChannelVecDense a, ChannelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecDense operator-(ChannelVecDense a, ChannelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecDense operator*(ChannelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecDense a, ChannelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecDense cross(ChannelVecDense a, ChannelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecDense a) { return std::sqrt(dot(a, a)); }
inline ChannelVecDense normalize(ChannelVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecDense{0, 0, 0}; }
inline ChannelVecDense lerp(ChannelVecDense a, ChannelVecDense b, float t) { return a + (b - a) * t; }

enum class ShardKind : uint16_t {
    Unique = 0,
    Idle = 4,
    Closed = 2,
    Staged = 6,
    Open = 8,
    Active = 5,
    Sensor = 7,
    Unreliable = 14,
    Culled = 9,
    Lost = 10,
    Muted = 40,
    Interpolated = 44,
    Locked = 12,
    None = 13,
    Ducked = 15,
    Queued = 16,
    Draining = 64,
    Clean = 68,
    Retired = 18,
    Corrected = 76,
    Ready = 41,
    Awake = 84,
    Dynamic = 88,
    Resolved = 92,
    Streaming = 96,
    Looping = 25,
    Shared = 26,
    Kinematic = 27,
    Ordered = 28,
    OneShot = 116,
    Static = 30,
    Trigger = 31,
    Occluded = 65,
    Sequenced = 66,
    Late = 69
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Unique: return "Unique";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Closed: return "Closed";
        case ShardKind::Staged: return "Staged";
        case ShardKind::Open: return "Open";
        case ShardKind::Active: return "Active";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Interpolated: return "Interpolated";
        case ShardKind::Locked: return "Locked";
        case ShardKind::None: return "None";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::Ready: return "Ready";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Resolved: return "Resolved";
        case ShardKind::Streaming: return "Streaming";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Ordered: return "Ordered";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Static: return "Static";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Late: return "Late";
    }
    return "?";
}

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class FrameKindMt : uint16_t {
    Late = 0,
    Shared = 1,
    Stalled = 2,
    Retired = 3,
    Open = 4,
    Unreliable = 5,
    Reliable = 6,
    Ordered = 14,
    Kinematic = 8,
    Corrected = 9,
    Culled = 10,
    Unique = 44,
    Sequenced = 12,
    Acked = 26,
    Faded = 15,
    Authoritative = 30,
    Dirty = 16,
    Active = 17,
    Trigger = 18,
    Visible = 76,
    Dynamic = 80,
    Pending = 42,
    Resident = 88,
    Lost = 23,
    Static = 24,
    Idle = 25,
    Looping = 27,
    Closed = 28,
    Muted = 56,
    Locked = 29,
    Sensor = 31,
    Occluded = 32,
    OneShot = 64,
    Streaming = 132,
    Clean = 34,
    Queued = 35
};
inline const char* toString(FrameKindMt v) {
    switch (v) {
        case FrameKindMt::Late: return "Late";
        case FrameKindMt::Shared: return "Shared";
        case FrameKindMt::Stalled: return "Stalled";
        case FrameKindMt::Retired: return "Retired";
        case FrameKindMt::Open: return "Open";
        case FrameKindMt::Unreliable: return "Unreliable";
        case FrameKindMt::Reliable: return "Reliable";
        case FrameKindMt::Ordered: return "Ordered";
        case FrameKindMt::Kinematic: return "Kinematic";
        case FrameKindMt::Corrected: return "Corrected";
        case FrameKindMt::Culled: return "Culled";
        case FrameKindMt::Unique: return "Unique";
        case FrameKindMt::Sequenced: return "Sequenced";
        case FrameKindMt::Acked: return "Acked";
        case FrameKindMt::Faded: return "Faded";
        case FrameKindMt::Authoritative: return "Authoritative";
        case FrameKindMt::Dirty: return "Dirty";
        case FrameKindMt::Active: return "Active";
        case FrameKindMt::Trigger: return "Trigger";
        case FrameKindMt::Visible: return "Visible";
        case FrameKindMt::Dynamic: return "Dynamic";
        case FrameKindMt::Pending: return "Pending";
        case FrameKindMt::Resident: return "Resident";
        case FrameKindMt::Lost: return "Lost";
        case FrameKindMt::Static: return "Static";
        case FrameKindMt::Idle: return "Idle";
        case FrameKindMt::Looping: return "Looping";
        case FrameKindMt::Closed: return "Closed";
        case FrameKindMt::Muted: return "Muted";
        case FrameKindMt::Locked: return "Locked";
        case FrameKindMt::Sensor: return "Sensor";
        case FrameKindMt::Occluded: return "Occluded";
        case FrameKindMt::OneShot: return "OneShot";
        case FrameKindMt::Streaming: return "Streaming";
        case FrameKindMt::Clean: return "Clean";
        case FrameKindMt::Queued: return "Queued";
    }
    return "?";
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xA985210Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x51DC7EA5u; k = (k << 14) | (k >> 18); k *= 0x70AEAE15u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD193B5FBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x51DC7EA5u; t = (t << 14) | (t >> 18); t *= 0x70AEAE15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTableDense: reflected CRC table for polynomial 0x4C85CF49.
static const uint32_t kSocketTableDense[256] = {
    0x00000000u, 0x14261DFFu, 0x284C3BFEu, 0x3C6A2601u, 0x509877FCu, 0x44BE6A03u,
    0x78D44C02u, 0x6CF251FDu, 0x383B716Bu, 0x2C1D6C94u, 0x10774A95u, 0x0451576Au,
    0x68A30697u, 0x7C851B68u, 0x40EF3D69u, 0x54C92096u, 0x7076E2D6u, 0x6450FF29u,
    0x583AD928u, 0x4C1CC4D7u, 0x20EE952Au, 0x34C888D5u, 0x08A2AED4u, 0x1C84B32Bu,
    0x484D93BDu, 0x5C6B8E42u, 0x6001A843u, 0x7427B5BCu, 0x18D5E441u, 0x0CF3F9BEu,
    0x3099DFBFu, 0x24BFC240u, 0x79E65B3Fu, 0x6DC046C0u, 0x51AA60C1u, 0x458C7D3Eu,
    0x297E2CC3u, 0x3D58313Cu, 0x0132173Du, 0x15140AC2u, 0x41DD2A54u, 0x55FB37ABu,
    0x699111AAu, 0x7DB70C55u, 0x11455DA8u, 0x05634057u, 0x39096656u, 0x2D2F7BA9u,
    0x0990B9E9u, 0x1DB6A416u, 0x21DC8217u, 0x35FA9FE8u, 0x5908CE15u, 0x4D2ED3EAu,
    0x7144F5EBu, 0x6562E814u, 0x31ABC882u, 0x258DD57Du, 0x19E7F37Cu, 0x0DC1EE83u,
    0x6133BF7Eu, 0x7515A281u, 0x497F8480u, 0x5D59997Fu, 0x6AC728EDu, 0x7EE13512u,
    0x428B1313u, 0x56AD0EECu, 0x3A5F5F11u, 0x2E7942EEu, 0x121364EFu, 0x06357910u,
    0x52FC5986u, 0x46DA4479u, 0x7AB06278u, 0x6E967F87u, 0x02642E7Au, 0x16423385u,
    0x2A281584u, 0x3E0E087Bu, 0x1AB1CA3Bu, 0x0E97D7C4u, 0x32FDF1C5u, 0x26DBEC3Au,
    0x4A29BDC7u, 0x5E0FA038u, 0x62658639u, 0x76439BC6u, 0x228ABB50u, 0x36ACA6AFu,
    0x0AC680AEu, 0x1EE09D51u, 0x7212CCACu, 0x6634D153u, 0x5A5EF752u, 0x4E78EAADu,
    0x132173D2u, 0x07076E2Du, 0x3B6D482Cu, 0x2F4B55D3u, 0x43B9042Eu, 0x579F19D1u,
    0x6BF53FD0u, 0x7FD3222Fu, 0x2B1A02B9u, 0x3F3C1F46u, 0x03563947u, 0x177024B8u,
    0x7B827545u, 0x6FA468BAu, 0x53CE4EBBu, 0x47E85344u, 0x63579104u, 0x77718CFBu,
    0x4B1BAAFAu, 0x5F3DB705u, 0x33CFE6F8u, 0x27E9FB07u, 0x1B83DD06u, 0x0FA5C0F9u,
    0x5B6CE06Fu, 0x4F4AFD90u, 0x7320DB91u, 0x6706C66Eu, 0x0BF49793u, 0x1FD28A6Cu,
    0x23B8AC6Du, 0x379EB192u, 0x4C85CF49u, 0x58A3D2B6u, 0x64C9F4B7u, 0x70EFE948u,
    0x1C1DB8B5u, 0x083BA54Au, 0x3451834Bu, 0x20779EB4u, 0x74BEBE22u, 0x6098A3DDu,
    0x5CF285DCu, 0x48D49823u, 0x2426C9DEu, 0x3000D421u, 0x0C6AF220u, 0x184CEFDFu,
    0x3CF32D9Fu, 0x28D53060u, 0x14BF1661u, 0x00990B9Eu, 0x6C6B5A63u, 0x784D479Cu,
    0x4427619Du, 0x50017C62u, 0x04C85CF4u, 0x10EE410Bu, 0x2C84670Au, 0x38A27AF5u,
    0x54502B08u, 0x407636F7u, 0x7C1C10F6u, 0x683A0D09u, 0x35639476u, 0x21458989u,
    0x1D2FAF88u, 0x0909B277u, 0x65FBE38Au, 0x71DDFE75u, 0x4DB7D874u, 0x5991C58Bu,
    0x0D58E51Du, 0x197EF8E2u, 0x2514DEE3u, 0x3132C31Cu, 0x5DC092E1u, 0x49E68F1Eu,
    0x758CA91Fu, 0x61AAB4E0u, 0x451576A0u, 0x51336B5Fu, 0x6D594D5Eu, 0x797F50A1u,
    0x158D015Cu, 0x01AB1CA3u, 0x3DC13AA2u, 0x29E7275Du, 0x7D2E07CBu, 0x69081A34u,
    0x55623C35u, 0x414421CAu, 0x2DB67037u, 0x39906DC8u, 0x05FA4BC9u, 0x11DC5636u,
    0x2642E7A4u, 0x3264FA5Bu, 0x0E0EDC5Au, 0x1A28C1A5u, 0x76DA9058u, 0x62FC8DA7u,
    0x5E96ABA6u, 0x4AB0B659u, 0x1E7996CFu, 0x0A5F8B30u, 0x3635AD31u, 0x2213B0CEu,
    0x4EE1E133u, 0x5AC7FCCCu, 0x66ADDACDu, 0x728BC732u, 0x56340572u, 0x4212188Du,
    0x7E783E8Cu, 0x6A5E2373u, 0x06AC728Eu, 0x128A6F71u, 0x2EE04970u, 0x3AC6548Fu,
    0x6E0F7419u, 0x7A2969E6u, 0x46434FE7u, 0x52655218u, 0x3E9703E5u, 0x2AB11E1Au,
    0x16DB381Bu, 0x02FD25E4u, 0x5FA4BC9Bu, 0x4B82A164u, 0x77E88765u, 0x63CE9A9Au,
    0x0F3CCB67u, 0x1B1AD698u, 0x2770F099u, 0x3356ED66u, 0x679FCDF0u, 0x73B9D00Fu,
    0x4FD3F60Eu, 0x5BF5EBF1u, 0x3707BA0Cu, 0x2321A7F3u, 0x1F4B81F2u, 0x0B6D9C0Du,
    0x2FD25E4Du, 0x3BF443B2u, 0x079E65B3u, 0x13B8784Cu, 0x7F4A29B1u, 0x6B6C344Eu,
    0x5706124Fu, 0x43200FB0u, 0x17E92F26u, 0x03CF32D9u, 0x3FA514D8u, 0x2B830927u,
    0x477158DAu, 0x53574525u, 0x6F3D6324u, 0x7B1B7EDBu,
};
inline uint32_t crcSocketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class PacketState : uint16_t {
    Kinematic = 0,
    Looping = 1,
    Shared = 8,
    Draining = 3,
    Unreliable = 4,
    Interpolated = 20,
    Retired = 12,
    Duplicate = 7,
    Sequenced = 9,
    Active = 36,
    Late = 10,
    Ready = 44,
    Resolved = 48,
    None = 13,
    Trigger = 56,
    Dirty = 15,
    Static = 16,
    Idle = 17,
    Corrected = 72,
    Ducked = 19,
    Locked = 40,
    Acked = 42,
    Unique = 88,
    Staged = 23,
    Evicted = 96,
    Reliable = 50,
    Culled = 26,
    Stalled = 27,
    Streaming = 28,
    Ordered = 29,
    Visible = 120,
    Dynamic = 62
};
inline const char* toString(PacketState v) {
    switch (v) {
        case PacketState::Kinematic: return "Kinematic";
        case PacketState::Looping: return "Looping";
        case PacketState::Shared: return "Shared";
        case PacketState::Draining: return "Draining";
        case PacketState::Unreliable: return "Unreliable";
        case PacketState::Interpolated: return "Interpolated";
        case PacketState::Retired: return "Retired";
        case PacketState::Duplicate: return "Duplicate";
        case PacketState::Sequenced: return "Sequenced";
        case PacketState::Active: return "Active";
        case PacketState::Late: return "Late";
        case PacketState::Ready: return "Ready";
        case PacketState::Resolved: return "Resolved";
        case PacketState::None: return "None";
        case PacketState::Trigger: return "Trigger";
        case PacketState::Dirty: return "Dirty";
        case PacketState::Static: return "Static";
        case PacketState::Idle: return "Idle";
        case PacketState::Corrected: return "Corrected";
        case PacketState::Ducked: return "Ducked";
        case PacketState::Locked: return "Locked";
        case PacketState::Acked: return "Acked";
        case PacketState::Unique: return "Unique";
        case PacketState::Staged: return "Staged";
        case PacketState::Evicted: return "Evicted";
        case PacketState::Reliable: return "Reliable";
        case PacketState::Culled: return "Culled";
        case PacketState::Stalled: return "Stalled";
        case PacketState::Streaming: return "Streaming";
        case PacketState::Ordered: return "Ordered";
        case PacketState::Visible: return "Visible";
        case PacketState::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class ChunkKindFast : uint16_t {
    Ordered = 0,
    Idle = 2,
    Reliable = 3,
    Culled = 4,
    Corrected = 16,
    Ready = 10,
    Open = 6,
    Muted = 7,
    Resident = 32,
    Late = 9,
    Occluded = 11,
    Dynamic = 12,
    OneShot = 24,
    Duplicate = 13,
    Interpolated = 28,
    Sensor = 15,
    Unique = 64,
    Trigger = 68,
    Faded = 36,
    Visible = 76,
    Kinematic = 80,
    None = 84,
    Unreliable = 22,
    Retired = 46,
    Lost = 48,
    Dirty = 25,
    Awake = 104,
    Sleeping = 54
};
inline const char* toString(ChunkKindFast v) {
    switch (v) {
        case ChunkKindFast::Ordered: return "Ordered";
        case ChunkKindFast::Idle: return "Idle";
        case ChunkKindFast::Reliable: return "Reliable";
        case ChunkKindFast::Culled: return "Culled";
        case ChunkKindFast::Corrected: return "Corrected";
        case ChunkKindFast::Ready: return "Ready";
        case ChunkKindFast::Open: return "Open";
        case ChunkKindFast::Muted: return "Muted";
        case ChunkKindFast::Resident: return "Resident";
        case ChunkKindFast::Late: return "Late";
        case ChunkKindFast::Occluded: return "Occluded";
        case ChunkKindFast::Dynamic: return "Dynamic";
        case ChunkKindFast::OneShot: return "OneShot";
        case ChunkKindFast::Duplicate: return "Duplicate";
        case ChunkKindFast::Interpolated: return "Interpolated";
        case ChunkKindFast::Sensor: return "Sensor";
        case ChunkKindFast::Unique: return "Unique";
        case ChunkKindFast::Trigger: return "Trigger";
        case ChunkKindFast::Faded: return "Faded";
        case ChunkKindFast::Visible: return "Visible";
        case ChunkKindFast::Kinematic: return "Kinematic";
        case ChunkKindFast::None: return "None";
        case ChunkKindFast::Unreliable: return "Unreliable";
        case ChunkKindFast::Retired: return "Retired";
        case ChunkKindFast::Lost: return "Lost";
        case ChunkKindFast::Dirty: return "Dirty";
        case ChunkKindFast::Awake: return "Awake";
        case ChunkKindFast::Sleeping: return "Sleeping";
    }
    return "?";
}

inline uint32_t hashFenceMixOrdered(const void* data, size_t n, uint32_t seed = 0xFE334FF6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x441DF051u; k = (k << 12) | (k >> 20); k *= 0x15F027B9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x03182280u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x441DF051u; t = (t << 12) | (t >> 20); t *= 0x15F027B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x3FFDC054u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF4BBE9B3u; k = (k << 13) | (k >> 19); k *= 0x57A7C58Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x82C7433Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF4BBE9B3u; t = (t << 13) | (t >> 19); t *= 0x57A7C58Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecSparse: 3-component vector helpers.
struct EpochVecSparse { float x, y, z; };
inline EpochVecSparse operator+(EpochVecSparse a, EpochVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecSparse operator-(EpochVecSparse a, EpochVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecSparse operator*(EpochVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecSparse a, EpochVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecSparse cross(EpochVecSparse a, EpochVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecSparse a) { return std::sqrt(dot(a, a)); }
inline EpochVecSparse normalize(EpochVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecSparse{0, 0, 0}; }
inline EpochVecSparse lerp(EpochVecSparse a, EpochVecSparse b, float t) { return a + (b - a) * t; }

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

// SocketTable: reflected CRC table for polynomial 0xAC375BB3.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x37A0FBF8u, 0x6F41F7F0u, 0x58E10C08u, 0xDE83EFE0u, 0xE9231418u,
    0xB1C21810u, 0x8662E3E8u, 0xE56968A7u, 0xD2C9935Fu, 0x8A289F57u, 0xBD8864AFu,
    0x3BEA8747u, 0x0C4A7CBFu, 0x54AB70B7u, 0x630B8B4Fu, 0x92BC6629u, 0xA51C9DD1u,
    0xFDFD91D9u, 0xCA5D6A21u, 0x4C3F89C9u, 0x7B9F7231u, 0x237E7E39u, 0x14DE85C1u,
    0x77D50E8Eu, 0x4075F576u, 0x1894F97Eu, 0x2F340286u, 0xA956E16Eu, 0x9EF61A96u,
    0xC617169Eu, 0xF1B7ED66u, 0x7D167B35u, 0x4AB680CDu, 0x12578CC5u, 0x25F7773Du,
    0xA39594D5u, 0x94356F2Du, 0xCCD46325u, 0xFB7498DDu, 0x987F1392u, 0xAFDFE86Au,
    0xF73EE462u, 0xC09E1F9Au, 0x46FCFC72u, 0x715C078Au, 0x29BD0B82u, 0x1E1DF07Au,
    0xEFAA1D1Cu, 0xD80AE6E4u, 0x80EBEAECu, 0xB74B1114u, 0x3129F2FCu, 0x06890904u,
    0x5E68050Cu, 0x69C8FEF4u, 0x0AC375BBu, 0x3D638E43u, 0x6582824Bu, 0x522279B3u,
    0xD4409A5Bu, 0xE3E061A3u, 0xBB016DABu, 0x8CA19653u, 0xFA2CF66Au, 0xCD8C0D92u,
    0x956D019Au, 0xA2CDFA62u, 0x24AF198Au, 0x130FE272u, 0x4BEEEE7Au, 0x7C4E1582u,
    0x1F459ECDu, 0x28E56535u, 0x7004693Du, 0x47A492C5u, 0xC1C6712Du, 0xF6668AD5u,
    0xAE8786DDu, 0x99277D25u, 0x68909043u, 0x5F306BBBu, 0x07D167B3u, 0x30719C4Bu,
    0xB6137FA3u, 0x81B3845Bu, 0xD9528853u, 0xEEF273ABu, 0x8DF9F8E4u, 0xBA59031Cu,
    0xE2B80F14u, 0xD518F4ECu, 0x537A1704u, 0x64DAECFCu, 0x3C3BE0F4u, 0x0B9B1B0Cu,
    0x873A8D5Fu, 0xB09A76A7u, 0xE87B7AAFu, 0xDFDB8157u, 0x59B962BFu, 0x6E199947u,
    0x36F8954Fu, 0x01586EB7u, 0x6253E5F8u, 0x55F31E00u, 0x0D121208u, 0x3AB2E9F0u,
    0xBCD00A18u, 0x8B70F1E0u, 0xD391FDE8u, 0xE4310610u, 0x1586EB76u, 0x2226108Eu,
    0x7AC71C86u, 0x4D67E77Eu, 0xCB050496u, 0xFCA5FF6Eu, 0xA444F366u, 0x93E4089Eu,
    0xF0EF83D1u, 0xC74F7829u, 0x9FAE7421u, 0xA80E8FD9u, 0x2E6C6C31u, 0x19CC97C9u,
    0x412D9BC1u, 0x768D6039u, 0xAC375BB3u, 0x9B97A04Bu, 0xC376AC43u, 0xF4D657BBu,
    0x72B4B453u, 0x45144FABu, 0x1DF543A3u, 0x2A55B85Bu, 0x495E3314u, 0x7EFEC8ECu,
    0x261FC4E4u, 0x11BF3F1Cu, 0x97DDDCF4u, 0xA07D270Cu, 0xF89C2B04u, 0xCF3CD0FCu,
    0x3E8B3D9Au, 0x092BC662u, 0x51CACA6Au, 0x666A3192u, 0xE008D27Au, 0xD7A82982u,
    0x8F49258Au, 0xB8E9DE72u, 0xDBE2553Du, 0xEC42AEC5u, 0xB4A3A2CDu, 0x83035935u,
    0x0561BADDu, 0x32C14125u, 0x6A204D2Du, 0x5D80B6D5u, 0xD1212086u, 0xE681DB7Eu,
    0xBE60D776u, 0x89C02C8Eu, 0x0FA2CF66u, 0x3802349Eu, 0x60E33896u, 0x5743C36Eu,
    0x34484821u, 0x03E8B3D9u, 0x5B09BFD1u, 0x6CA94429u, 0xEACBA7C1u, 0xDD6B5C39u,
    0x858A5031u, 0xB22AABC9u, 0x439D46AFu, 0x743DBD57u, 0x2CDCB15Fu, 0x1B7C4AA7u,
    0x9D1EA94Fu, 0xAABE52B7u, 0xF25F5EBFu, 0xC5FFA547u, 0xA6F42E08u, 0x9154D5F0u,
    0xC9B5D9F8u, 0xFE152200u, 0x7877C1E8u, 0x4FD73A10u, 0x17363618u, 0x2096CDE0u,
    0x561BADD9u, 0x61BB5621u, 0x395A5A29u, 0x0EFAA1D1u, 0x88984239u, 0xBF38B9C1u,
    0xE7D9B5C9u, 0xD0794E31u, 0xB372C57Eu, 0x84D23E86u, 0xDC33328Eu, 0xEB93C976u,
    0x6DF12A9Eu, 0x5A51D166u, 0x02B0DD6Eu, 0x35102696u, 0xC4A7CBF0u, 0xF3073008u,
    0xABE63C00u, 0x9C46C7F8u, 0x1A242410u, 0x2D84DFE8u, 0x7565D3E0u, 0x42C52818u,
    0x21CEA357u, 0x166E58AFu, 0x4E8F54A7u, 0x792FAF5Fu, 0xFF4D4CB7u, 0xC8EDB74Fu,
    0x900CBB47u, 0xA7AC40BFu, 0x2B0DD6ECu, 0x1CAD2D14u, 0x444C211Cu, 0x73ECDAE4u,
    0xF58E390Cu, 0xC22EC2F4u, 0x9ACFCEFCu, 0xAD6F3504u, 0xCE64BE4Bu, 0xF9C445B3u,
    0xA12549BBu, 0x9685B243u, 0x10E751ABu, 0x2747AA53u, 0x7FA6A65Bu, 0x48065DA3u,
    0xB9B1B0C5u, 0x8E114B3Du, 0xD6F04735u, 0xE150BCCDu, 0x67325F25u, 0x5092A4DDu,
    0x0873A8D5u, 0x3FD3532Du, 0x5CD8D862u, 0x6B78239Au, 0x33992F92u, 0x0439D46Au,
    0x825B3782u, 0xB5FBCC7Au, 0xED1AC072u, 0xDABA3B8Au,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LaneStateLinear : uint16_t {
    Lost = 0,
    Sleeping = 1,
    Sensor = 2,
    Reliable = 3,
    Occluded = 16,
    Clean = 5,
    Visible = 12,
    Muted = 14,
    Streaming = 8,
    None = 18,
    Static = 10,
    Resident = 11,
    Unique = 13,
    Ordered = 15,
    Trigger = 28,
    Queued = 17,
    Pending = 64,
    Retired = 34,
    Draining = 19,
    Late = 38,
    Shared = 40,
    Locked = 21,
    Ducked = 88,
    Sequenced = 23,
    Unreliable = 24,
    Open = 25,
    Dynamic = 26,
    Kinematic = 27,
    Active = 29,
    Duplicate = 30,
    Idle = 31,
    Stalled = 124,
    Awake = 32,
    Culled = 132,
    Faded = 68,
    Acked = 70,
    OneShot = 36,
    Looping = 148
};
inline const char* toString(LaneStateLinear v) {
    switch (v) {
        case LaneStateLinear::Lost: return "Lost";
        case LaneStateLinear::Sleeping: return "Sleeping";
        case LaneStateLinear::Sensor: return "Sensor";
        case LaneStateLinear::Reliable: return "Reliable";
        case LaneStateLinear::Occluded: return "Occluded";
        case LaneStateLinear::Clean: return "Clean";
        case LaneStateLinear::Visible: return "Visible";
        case LaneStateLinear::Muted: return "Muted";
        case LaneStateLinear::Streaming: return "Streaming";
        case LaneStateLinear::None: return "None";
        case LaneStateLinear::Static: return "Static";
        case LaneStateLinear::Resident: return "Resident";
        case LaneStateLinear::Unique: return "Unique";
        case LaneStateLinear::Ordered: return "Ordered";
        case LaneStateLinear::Trigger: return "Trigger";
        case LaneStateLinear::Queued: return "Queued";
        case LaneStateLinear::Pending: return "Pending";
        case LaneStateLinear::Retired: return "Retired";
        case LaneStateLinear::Draining: return "Draining";
        case LaneStateLinear::Late: return "Late";
        case LaneStateLinear::Shared: return "Shared";
        case LaneStateLinear::Locked: return "Locked";
        case LaneStateLinear::Ducked: return "Ducked";
        case LaneStateLinear::Sequenced: return "Sequenced";
        case LaneStateLinear::Unreliable: return "Unreliable";
        case LaneStateLinear::Open: return "Open";
        case LaneStateLinear::Dynamic: return "Dynamic";
        case LaneStateLinear::Kinematic: return "Kinematic";
        case LaneStateLinear::Active: return "Active";
        case LaneStateLinear::Duplicate: return "Duplicate";
        case LaneStateLinear::Idle: return "Idle";
        case LaneStateLinear::Stalled: return "Stalled";
        case LaneStateLinear::Awake: return "Awake";
        case LaneStateLinear::Culled: return "Culled";
        case LaneStateLinear::Faded: return "Faded";
        case LaneStateLinear::Acked: return "Acked";
        case LaneStateLinear::OneShot: return "OneShot";
        case LaneStateLinear::Looping: return "Looping";
    }
    return "?";
}

enum class HandleKind : uint16_t {
    Clean = 0,
    Shared = 1,
    Late = 4,
    Dynamic = 12,
    Dirty = 5,
    Stalled = 6,
    Sensor = 7,
    Authoritative = 28,
    Unreliable = 32,
    Idle = 18,
    Visible = 10,
    OneShot = 11,
    Duplicate = 13,
    Lost = 26,
    Staged = 56,
    Looping = 15,
    Ducked = 33,
    Trigger = 68,
    Resolved = 19,
    Reliable = 20,
    Closed = 40,
    Sequenced = 21,
    Acked = 88,
    Muted = 23,
    Open = 24,
    Culled = 100,
    Kinematic = 52,
    Awake = 108,
    Ordered = 29,
    Interpolated = 58,
    Active = 120,
    Predicted = 124,
    Sleeping = 64,
    Streaming = 34,
    Pending = 35,
    Corrected = 70
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Clean: return "Clean";
        case HandleKind::Shared: return "Shared";
        case HandleKind::Late: return "Late";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Dirty: return "Dirty";
        case HandleKind::Stalled: return "Stalled";
        case HandleKind::Sensor: return "Sensor";
        case HandleKind::Authoritative: return "Authoritative";
        case HandleKind::Unreliable: return "Unreliable";
        case HandleKind::Idle: return "Idle";
        case HandleKind::Visible: return "Visible";
        case HandleKind::OneShot: return "OneShot";
        case HandleKind::Duplicate: return "Duplicate";
        case HandleKind::Lost: return "Lost";
        case HandleKind::Staged: return "Staged";
        case HandleKind::Looping: return "Looping";
        case HandleKind::Ducked: return "Ducked";
        case HandleKind::Trigger: return "Trigger";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Reliable: return "Reliable";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Sequenced: return "Sequenced";
        case HandleKind::Acked: return "Acked";
        case HandleKind::Muted: return "Muted";
        case HandleKind::Open: return "Open";
        case HandleKind::Culled: return "Culled";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Awake: return "Awake";
        case HandleKind::Ordered: return "Ordered";
        case HandleKind::Interpolated: return "Interpolated";
        case HandleKind::Active: return "Active";
        case HandleKind::Predicted: return "Predicted";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Streaming: return "Streaming";
        case HandleKind::Pending: return "Pending";
        case HandleKind::Corrected: return "Corrected";
    }
    return "?";
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x134EF4BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB1E4BAF9u; k = (k << 15) | (k >> 17); k *= 0xCCD468C3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE3C4A9F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB1E4BAF9u; t = (t << 15) | (t >> 17); t *= 0xCCD468C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecEx: 3-component vector helpers.
struct LayerVecEx { float x, y, z; };
inline LayerVecEx operator+(LayerVecEx a, LayerVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecEx operator-(LayerVecEx a, LayerVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecEx operator*(LayerVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecEx a, LayerVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecEx cross(LayerVecEx a, LayerVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecEx a) { return std::sqrt(dot(a, a)); }
inline LayerVecEx normalize(LayerVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecEx{0, 0, 0}; }
inline LayerVecEx lerp(LayerVecEx a, LayerVecEx b, float t) { return a + (b - a) * t; }

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashFrameMixOrdered(const void* data, size_t n, uint32_t seed = 0x934F1BF0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE9FC0F71u; k = (k << 17) | (k >> 15); k *= 0x53CFB4DFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x28FFB235u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE9FC0F71u; t = (t << 17) | (t >> 15); t *= 0x53CFB4DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0x77E57704u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5E90C391u; k = (k << 17) | (k >> 15); k *= 0x98593833u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xFA39DAB1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5E90C391u; t = (t << 17) | (t >> 15); t *= 0x98593833u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMixEx(const void* data, size_t n, uint32_t seed = 0x53EF1AEFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA3C1693Bu; k = (k << 11) | (k >> 21); k *= 0x818D51EBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDAE0F417u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA3C1693Bu; t = (t << 11) | (t >> 21); t *= 0x818D51EBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMixEx(const void* data, size_t n, uint32_t seed = 0x301D020Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB76B0093u; k = (k << 17) | (k >> 15); k *= 0x4A6655B3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDD34ED29u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB76B0093u; t = (t << 17) | (t >> 15); t *= 0x4A6655B3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandMode : uint16_t {
    Locked = 0,
    Kinematic = 2,
    Late = 4,
    Active = 3,
    Acked = 16,
    Clean = 20,
    Lost = 6,
    Culled = 14,
    Retired = 17,
    Interpolated = 36,
    Dirty = 10,
    Idle = 11,
    Corrected = 12,
    Streaming = 13,
    Resident = 28,
    Looping = 15,
    Ducked = 18,
    Queued = 68,
    Trigger = 19,
    Sleeping = 76,
    Shared = 21,
    Open = 22,
    Closed = 23,
    Occluded = 24,
    Authoritative = 25,
    Faded = 26,
    None = 104,
    Stalled = 108,
    OneShot = 29,
    Predicted = 30
};
inline const char* toString(IslandMode v) {
    switch (v) {
        case IslandMode::Locked: return "Locked";
        case IslandMode::Kinematic: return "Kinematic";
        case IslandMode::Late: return "Late";
        case IslandMode::Active: return "Active";
        case IslandMode::Acked: return "Acked";
        case IslandMode::Clean: return "Clean";
        case IslandMode::Lost: return "Lost";
        case IslandMode::Culled: return "Culled";
        case IslandMode::Retired: return "Retired";
        case IslandMode::Interpolated: return "Interpolated";
        case IslandMode::Dirty: return "Dirty";
        case IslandMode::Idle: return "Idle";
        case IslandMode::Corrected: return "Corrected";
        case IslandMode::Streaming: return "Streaming";
        case IslandMode::Resident: return "Resident";
        case IslandMode::Looping: return "Looping";
        case IslandMode::Ducked: return "Ducked";
        case IslandMode::Queued: return "Queued";
        case IslandMode::Trigger: return "Trigger";
        case IslandMode::Sleeping: return "Sleeping";
        case IslandMode::Shared: return "Shared";
        case IslandMode::Open: return "Open";
        case IslandMode::Closed: return "Closed";
        case IslandMode::Occluded: return "Occluded";
        case IslandMode::Authoritative: return "Authoritative";
        case IslandMode::Faded: return "Faded";
        case IslandMode::None: return "None";
        case IslandMode::Stalled: return "Stalled";
        case IslandMode::OneShot: return "OneShot";
        case IslandMode::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
