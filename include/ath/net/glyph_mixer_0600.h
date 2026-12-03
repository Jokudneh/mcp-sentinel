// include/ath/net/glyph_mixer_0600.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <vector>
#include <cstddef>
#include <mutex>
#include <algorithm>
#include <cstring>
#include "ath/net/batch_index_05e9.h"
#include "ath/audio/node_filter_05de.h"

namespace ath::net {

static constexpr const char* kBuild_0600 = "41.30-beta";

enum class NodeModeSparse : uint16_t {
    Idle = 0,
    Predicted = 1,
    Locked = 4,
    Looping = 12,
    Active = 5,
    Sleeping = 6,
    Ready = 7,
    Faded = 14,
    Unique = 16,
    Retired = 36,
    OneShot = 10,
    Queued = 22,
    Duplicate = 13,
    Shared = 15,
    Ordered = 28,
    Reliable = 30,
    Trigger = 32,
    Streaming = 34,
    Unreliable = 18,
    Awake = 19,
    Dirty = 20,
    Sequenced = 84,
    Muted = 44,
    Clean = 23,
    Sensor = 96,
    Ducked = 50,
    Resolved = 26,
    Occluded = 108,
    Draining = 56,
    Kinematic = 116,
    Stalled = 31,
    Visible = 62,
    Staged = 33,
    Late = 35,
    Evicted = 136,
    Acked = 140,
    Interpolated = 72,
    None = 37,
    Closed = 38
};
inline const char* toString(NodeModeSparse v) {
    switch (v) {
        case NodeModeSparse::Idle: return "Idle";
        case NodeModeSparse::Predicted: return "Predicted";
        case NodeModeSparse::Locked: return "Locked";
        case NodeModeSparse::Looping: return "Looping";
        case NodeModeSparse::Active: return "Active";
        case NodeModeSparse::Sleeping: return "Sleeping";
        case NodeModeSparse::Ready: return "Ready";
        case NodeModeSparse::Faded: return "Faded";
        case NodeModeSparse::Unique: return "Unique";
        case NodeModeSparse::Retired: return "Retired";
        case NodeModeSparse::OneShot: return "OneShot";
        case NodeModeSparse::Queued: return "Queued";
        case NodeModeSparse::Duplicate: return "Duplicate";
        case NodeModeSparse::Shared: return "Shared";
        case NodeModeSparse::Ordered: return "Ordered";
        case NodeModeSparse::Reliable: return "Reliable";
        case NodeModeSparse::Trigger: return "Trigger";
        case NodeModeSparse::Streaming: return "Streaming";
        case NodeModeSparse::Unreliable: return "Unreliable";
        case NodeModeSparse::Awake: return "Awake";
        case NodeModeSparse::Dirty: return "Dirty";
        case NodeModeSparse::Sequenced: return "Sequenced";
        case NodeModeSparse::Muted: return "Muted";
        case NodeModeSparse::Clean: return "Clean";
        case NodeModeSparse::Sensor: return "Sensor";
        case NodeModeSparse::Ducked: return "Ducked";
        case NodeModeSparse::Resolved: return "Resolved";
        case NodeModeSparse::Occluded: return "Occluded";
        case NodeModeSparse::Draining: return "Draining";
        case NodeModeSparse::Kinematic: return "Kinematic";
        case NodeModeSparse::Stalled: return "Stalled";
        case NodeModeSparse::Visible: return "Visible";
        case NodeModeSparse::Staged: return "Staged";
        case NodeModeSparse::Late: return "Late";
        case NodeModeSparse::Evicted: return "Evicted";
        case NodeModeSparse::Acked: return "Acked";
        case NodeModeSparse::Interpolated: return "Interpolated";
        case NodeModeSparse::None: return "None";
        case NodeModeSparse::Closed: return "Closed";
    }
    return "?";
}

// RegionActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct RegionActor {
    int32_t lod{};
    uint64_t flags{};
    uint64_t tick{};
    uint16_t ping{};
};
class ChunkBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActor(const RegionActor* base, const RegionActor* cur, size_t count, ChunkBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
    }
    w.flush();
    return changed;
}

enum class ShardModeStable : uint16_t {
    Draining = 0,
    Retired = 1,
    Stalled = 8,
    Ready = 6,
    Duplicate = 4,
    Lost = 5,
    Sleeping = 12,
    Locked = 7,
    Resolved = 16,
    Evicted = 36,
    Pending = 10,
    Unreliable = 11,
    Kinematic = 24,
    Dynamic = 26,
    Occluded = 14,
    Late = 30,
    Resident = 32,
    Predicted = 17,
    Visible = 18,
    Sensor = 19,
    Dirty = 20,
    Trigger = 21,
    Clean = 88,
    Ordered = 46,
    Corrected = 96,
    Active = 50,
    Sequenced = 27,
    Interpolated = 108,
    Culled = 28,
    Ducked = 29,
    Shared = 120,
    Streaming = 62,
    Staged = 64,
    Open = 66,
    Muted = 34
};
inline const char* toString(ShardModeStable v) {
    switch (v) {
        case ShardModeStable::Draining: return "Draining";
        case ShardModeStable::Retired: return "Retired";
        case ShardModeStable::Stalled: return "Stalled";
        case ShardModeStable::Ready: return "Ready";
        case ShardModeStable::Duplicate: return "Duplicate";
        case ShardModeStable::Lost: return "Lost";
        case ShardModeStable::Sleeping: return "Sleeping";
        case ShardModeStable::Locked: return "Locked";
        case ShardModeStable::Resolved: return "Resolved";
        case ShardModeStable::Evicted: return "Evicted";
        case ShardModeStable::Pending: return "Pending";
        case ShardModeStable::Unreliable: return "Unreliable";
        case ShardModeStable::Kinematic: return "Kinematic";
        case ShardModeStable::Dynamic: return "Dynamic";
        case ShardModeStable::Occluded: return "Occluded";
        case ShardModeStable::Late: return "Late";
        case ShardModeStable::Resident: return "Resident";
        case ShardModeStable::Predicted: return "Predicted";
        case ShardModeStable::Visible: return "Visible";
        case ShardModeStable::Sensor: return "Sensor";
        case ShardModeStable::Dirty: return "Dirty";
        case ShardModeStable::Trigger: return "Trigger";
        case ShardModeStable::Clean: return "Clean";
        case ShardModeStable::Ordered: return "Ordered";
        case ShardModeStable::Corrected: return "Corrected";
        case ShardModeStable::Active: return "Active";
        case ShardModeStable::Sequenced: return "Sequenced";
        case ShardModeStable::Interpolated: return "Interpolated";
        case ShardModeStable::Culled: return "Culled";
        case ShardModeStable::Ducked: return "Ducked";
        case ShardModeStable::Shared: return "Shared";
        case ShardModeStable::Streaming: return "Streaming";
        case ShardModeStable::Staged: return "Staged";
        case ShardModeStable::Open: return "Open";
        case ShardModeStable::Muted: return "Muted";
    }
    return "?";
}

// FrameActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FrameActor {
    int32_t state{};
    int32_t anim{};
    uint8_t tick{};
    uint32_t mask{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActor(const FrameActor* base, const FrameActor* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

// FrameHeaderDense: wire header with sequence/ack window of 16 packets.
struct FrameHeaderDense {
    uint16_t protocol = 0x6E18;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FrameHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TileHeader: wire header with sequence/ack window of 16 packets.
struct TileHeader {
    uint16_t protocol = 0x02C9;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TileHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PixelTable: reflected CRC table for polynomial 0x40478C29.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x77F27CBCu, 0x6F6BE12Bu, 0x18999D97u, 0x5E58DA05u, 0x29AAA6B9u,
    0x31333B2Eu, 0x46C14792u, 0x3C3EAC59u, 0x4BCCD0E5u, 0x53554D72u, 0x24A731CEu,
    0x6266765Cu, 0x15940AE0u, 0x0D0D9777u, 0x7AFFEBCBu, 0x787D58B2u, 0x0F8F240Eu,
    0x1716B999u, 0x60E4C525u, 0x262582B7u, 0x51D7FE0Bu, 0x494E639Cu, 0x3EBC1F20u,
    0x4443F4EBu, 0x33B18857u, 0x2B2815C0u, 0x5CDA697Cu, 0x1A1B2EEEu, 0x6DE95252u,
    0x7570CFC5u, 0x0282B379u, 0x7075A937u, 0x0787D58Bu, 0x1F1E481Cu, 0x68EC34A0u,
    0x2E2D7332u, 0x59DF0F8Eu, 0x41469219u, 0x36B4EEA5u, 0x4C4B056Eu, 0x3BB979D2u,
    0x2320E445u, 0x54D298F9u, 0x1213DF6Bu, 0x65E1A3D7u, 0x7D783E40u, 0x0A8A42FCu,
    0x0808F185u, 0x7FFA8D39u, 0x676310AEu, 0x10916C12u, 0x56502B80u, 0x21A2573Cu,
    0x393BCAABu, 0x4EC9B617u, 0x34365DDCu, 0x43C42160u, 0x5B5DBCF7u, 0x2CAFC04Bu,
    0x6A6E87D9u, 0x1D9CFB65u, 0x050566F2u, 0x72F71A4Eu, 0x60644A3Du, 0x17963681u,
    0x0F0FAB16u, 0x78FDD7AAu, 0x3E3C9038u, 0x49CEEC84u, 0x51577113u, 0x26A50DAFu,
    0x5C5AE664u, 0x2BA89AD8u, 0x3331074Fu, 0x44C37BF3u, 0x02023C61u, 0x75F040DDu,
    0x6D69DD4Au, 0x1A9BA1F6u, 0x1819128Fu, 0x6FEB6E33u, 0x7772F3A4u, 0x00808F18u,
    0x4641C88Au, 0x31B3B436u, 0x292A29A1u, 0x5ED8551Du, 0x2427BED6u, 0x53D5C26Au,
    0x4B4C5FFDu, 0x3CBE2341u, 0x7A7F64D3u, 0x0D8D186Fu, 0x151485F8u, 0x62E6F944u,
    0x1011E30Au, 0x67E39FB6u, 0x7F7A0221u, 0x08887E9Du, 0x4E49390Fu, 0x39BB45B3u,
    0x2122D824u, 0x56D0A498u, 0x2C2F4F53u, 0x5BDD33EFu, 0x4344AE78u, 0x34B6D2C4u,
    0x72779556u, 0x0585E9EAu, 0x1D1C747Du, 0x6AEE08C1u, 0x686CBBB8u, 0x1F9EC704u,
    0x07075A93u, 0x70F5262Fu, 0x363461BDu, 0x41C61D01u, 0x595F8096u, 0x2EADFC2Au,
    0x545217E1u, 0x23A06B5Du, 0x3B39F6CAu, 0x4CCB8A76u, 0x0A0ACDE4u, 0x7DF8B158u,
    0x65612CCFu, 0x12935073u, 0x40478C29u, 0x37B5F095u, 0x2F2C6D02u, 0x58DE11BEu,
    0x1E1F562Cu, 0x69ED2A90u, 0x7174B707u, 0x0686CBBBu, 0x7C792070u, 0x0B8B5CCCu,
    0x1312C15Bu, 0x64E0BDE7u, 0x2221FA75u, 0x55D386C9u, 0x4D4A1B5Eu, 0x3AB867E2u,
    0x383AD49Bu, 0x4FC8A827u, 0x575135B0u, 0x20A3490Cu, 0x66620E9Eu, 0x11907222u,
    0x0909EFB5u, 0x7EFB9309u, 0x040478C2u, 0x73F6047Eu, 0x6B6F99E9u, 0x1C9DE555u,
    0x5A5CA2C7u, 0x2DAEDE7Bu, 0x353743ECu, 0x42C53F50u, 0x3032251Eu, 0x47C059A2u,
    0x5F59C435u, 0x28ABB889u, 0x6E6AFF1Bu, 0x199883A7u, 0x01011E30u, 0x76F3628Cu,
    0x0C0C8947u, 0x7BFEF5FBu, 0x6367686Cu, 0x149514D0u, 0x52545342u, 0x25A62FFEu,
    0x3D3FB269u, 0x4ACDCED5u, 0x484F7DACu, 0x3FBD0110u, 0x27249C87u, 0x50D6E03Bu,
    0x1617A7A9u, 0x61E5DB15u, 0x797C4682u, 0x0E8E3A3Eu, 0x7471D1F5u, 0x0383AD49u,
    0x1B1A30DEu, 0x6CE84C62u, 0x2A290BF0u, 0x5DDB774Cu, 0x4542EADBu, 0x32B09667u,
    0x2023C614u, 0x57D1BAA8u, 0x4F48273Fu, 0x38BA5B83u, 0x7E7B1C11u, 0x098960ADu,
    0x1110FD3Au, 0x66E28186u, 0x1C1D6A4Du, 0x6BEF16F1u, 0x73768B66u, 0x0484F7DAu,
    0x4245B048u, 0x35B7CCF4u, 0x2D2E5163u, 0x5ADC2DDFu, 0x585E9EA6u, 0x2FACE21Au,
    0x37357F8Du, 0x40C70331u, 0x060644A3u, 0x71F4381Fu, 0x696DA588u, 0x1E9FD934u,
    0x646032FFu, 0x13924E43u, 0x0B0BD3D4u, 0x7CF9AF68u, 0x3A38E8FAu, 0x4DCA9446u,
    0x555309D1u, 0x22A1756Du, 0x50566F23u, 0x27A4139Fu, 0x3F3D8E08u, 0x48CFF2B4u,
    0x0E0EB526u, 0x79FCC99Au, 0x6165540Du, 0x169728B1u, 0x6C68C37Au, 0x1B9ABFC6u,
    0x03032251u, 0x74F15EEDu, 0x3230197Fu, 0x45C265C3u, 0x5D5BF854u, 0x2AA984E8u,
    0x282B3791u, 0x5FD94B2Du, 0x4740D6BAu, 0x30B2AA06u, 0x7673ED94u, 0x01819128u,
    0x19180CBFu, 0x6EEA7003u, 0x14159BC8u, 0x63E7E774u, 0x7B7E7AE3u, 0x0C8C065Fu,
    0x4A4D41CDu, 0x3DBF3D71u, 0x2526A0E6u, 0x52D4DC5Au,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardHeaderLocal: wire header with sequence/ack window of 32 packets.
struct ShardHeaderLocal {
    uint16_t protocol = 0xECD8;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class ReplicaKind : uint16_t {
    Duplicate = 0,
    Reliable = 4,
    Unreliable = 2,
    Authoritative = 12,
    Staged = 16,
    Active = 20,
    Corrected = 24,
    Pending = 28,
    Late = 8,
    Resolved = 9,
    Sequenced = 40,
    Open = 44,
    Dynamic = 48,
    Predicted = 52,
    Closed = 14,
    Draining = 60,
    Unique = 17,
    Evicted = 68,
    Ordered = 18,
    Idle = 38,
    Sensor = 41,
    Resident = 21,
    Kinematic = 45
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Duplicate: return "Duplicate";
        case ReplicaKind::Reliable: return "Reliable";
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Late: return "Late";
        case ReplicaKind::Resolved: return "Resolved";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Closed: return "Closed";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Unique: return "Unique";
        case ReplicaKind::Evicted: return "Evicted";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Idle: return "Idle";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Kinematic: return "Kinematic";
    }
    return "?";
}

class SpanWriterEx {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class ChunkReader {
public:
    ChunkReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct SlotMsgFast {
    int32_t entityId{};
    float yaw{};
    uint64_t flags{};
    float pitch{};
    uint8_t anim{};
    uint32_t lod{};
};
inline void write(SpanWriterEx& w, const SlotMsgFast& s) {
    w.writeVarint(0x7CE8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
}
inline bool read(ChunkReader& r, SlotMsgFast& s) {
    if (r.readVarint() != 0x7CE8u) return false;
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 14);
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// RegionActorLinear: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct RegionActorLinear {
    uint32_t ammo{};
    uint16_t health{};
    uint32_t ping{};
};
class CellBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorLinear(const RegionActorLinear* base, const RegionActorLinear* cur, size_t count, CellBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
    }
    w.flush();
    return changed;
}

// ReplicaHeader: wire header with sequence/ack window of 16 packets.
struct ReplicaHeader {
    uint16_t protocol = 0x3FAB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ReplicaHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ReplicaHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
