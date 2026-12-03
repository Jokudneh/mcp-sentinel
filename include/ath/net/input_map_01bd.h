// include/ath/net/input_map_01bd.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <utility>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <condition_variable>
#include "ath/audio/bucket_store_0a12.h"

namespace ath::net {

static constexpr const char* kBuild_01bd = "41.30-beta";

// LaneActorLocal: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct LaneActorLocal {
    int32_t stance{};
    int32_t health{};
    uint64_t anim{};
};
class EntryBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLaneActorLocal(const LaneActorLocal* base, const LaneActorLocal* cur, size_t count, EntryBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
    }
    w.flush();
    return changed;
}

// FenceTableLocal: reflected CRC table for polynomial 0x46008EF7.
static const uint32_t kFenceTableLocal[256] = {
    0x00000000u, 0x2A545583u, 0x54A8AB06u, 0x7EFCFE85u, 0x25504BE3u, 0x0F041E60u,
    0x71F8E0E5u, 0x5BACB566u, 0x4AA097C6u, 0x60F4C245u, 0x1E083CC0u, 0x345C6943u,
    0x6FF0DC25u, 0x45A489A6u, 0x3B587723u, 0x110C22A0u, 0x19403263u, 0x331467E0u,
    0x4DE89965u, 0x67BCCCE6u, 0x3C107980u, 0x16442C03u, 0x68B8D286u, 0x42EC8705u,
    0x53E0A5A5u, 0x79B4F026u, 0x07480EA3u, 0x2D1C5B20u, 0x76B0EE46u, 0x5CE4BBC5u,
    0x22184540u, 0x084C10C3u, 0x328064C6u, 0x18D43145u, 0x6628CFC0u, 0x4C7C9A43u,
    0x17D02F25u, 0x3D847AA6u, 0x43788423u, 0x692CD1A0u, 0x7820F300u, 0x5274A683u,
    0x2C885806u, 0x06DC0D85u, 0x5D70B8E3u, 0x7724ED60u, 0x09D813E5u, 0x238C4666u,
    0x2BC056A5u, 0x01940326u, 0x7F68FDA3u, 0x553CA820u, 0x0E901D46u, 0x24C448C5u,
    0x5A38B640u, 0x706CE3C3u, 0x6160C163u, 0x4B3494E0u, 0x35C86A65u, 0x1F9C3FE6u,
    0x44308A80u, 0x6E64DF03u, 0x10982186u, 0x3ACC7405u, 0x6500C98Cu, 0x4F549C0Fu,
    0x31A8628Au, 0x1BFC3709u, 0x4050826Fu, 0x6A04D7ECu, 0x14F82969u, 0x3EAC7CEAu,
    0x2FA05E4Au, 0x05F40BC9u, 0x7B08F54Cu, 0x515CA0CFu, 0x0AF015A9u, 0x20A4402Au,
    0x5E58BEAFu, 0x740CEB2Cu, 0x7C40FBEFu, 0x5614AE6Cu, 0x28E850E9u, 0x02BC056Au,
    0x5910B00Cu, 0x7344E58Fu, 0x0DB81B0Au, 0x27EC4E89u, 0x36E06C29u, 0x1CB439AAu,
    0x6248C72Fu, 0x481C92ACu, 0x13B027CAu, 0x39E47249u, 0x47188CCCu, 0x6D4CD94Fu,
    0x5780AD4Au, 0x7DD4F8C9u, 0x0328064Cu, 0x297C53CFu, 0x72D0E6A9u, 0x5884B32Au,
    0x26784DAFu, 0x0C2C182Cu, 0x1D203A8Cu, 0x37746F0Fu, 0x4988918Au, 0x63DCC409u,
    0x3870716Fu, 0x122424ECu, 0x6CD8DA69u, 0x468C8FEAu, 0x4EC09F29u, 0x6494CAAAu,
    0x1A68342Fu, 0x303C61ACu, 0x6B90D4CAu, 0x41C48149u, 0x3F387FCCu, 0x156C2A4Fu,
    0x046008EFu, 0x2E345D6Cu, 0x50C8A3E9u, 0x7A9CF66Au, 0x2130430Cu, 0x0B64168Fu,
    0x7598E80Au, 0x5FCCBD89u, 0x46008EF7u, 0x6C54DB74u, 0x12A825F1u, 0x38FC7072u,
    0x6350C514u, 0x49049097u, 0x37F86E12u, 0x1DAC3B91u, 0x0CA01931u, 0x26F44CB2u,
    0x5808B237u, 0x725CE7B4u, 0x29F052D2u, 0x03A40751u, 0x7D58F9D4u, 0x570CAC57u,
    0x5F40BC94u, 0x7514E917u, 0x0BE81792u, 0x21BC4211u, 0x7A10F777u, 0x5044A2F4u,
    0x2EB85C71u, 0x04EC09F2u, 0x15E02B52u, 0x3FB47ED1u, 0x41488054u, 0x6B1CD5D7u,
    0x30B060B1u, 0x1AE43532u, 0x6418CBB7u, 0x4E4C9E34u, 0x7480EA31u, 0x5ED4BFB2u,
    0x20284137u, 0x0A7C14B4u, 0x51D0A1D2u, 0x7B84F451u, 0x05780AD4u, 0x2F2C5F57u,
    0x3E207DF7u, 0x14742874u, 0x6A88D6F1u, 0x40DC8372u, 0x1B703614u, 0x31246397u,
    0x4FD89D12u, 0x658CC891u, 0x6DC0D852u, 0x47948DD1u, 0x39687354u, 0x133C26D7u,
    0x489093B1u, 0x62C4C632u, 0x1C3838B7u, 0x366C6D34u, 0x27604F94u, 0x0D341A17u,
    0x73C8E492u, 0x599CB111u, 0x02300477u, 0x286451F4u, 0x5698AF71u, 0x7CCCFAF2u,
    0x2300477Bu, 0x095412F8u, 0x77A8EC7Du, 0x5DFCB9FEu, 0x06500C98u, 0x2C04591Bu,
    0x52F8A79Eu, 0x78ACF21Du, 0x69A0D0BDu, 0x43F4853Eu, 0x3D087BBBu, 0x175C2E38u,
    0x4CF09B5Eu, 0x66A4CEDDu, 0x18583058u, 0x320C65DBu, 0x3A407518u, 0x1014209Bu,
    0x6EE8DE1Eu, 0x44BC8B9Du, 0x1F103EFBu, 0x35446B78u, 0x4BB895FDu, 0x61ECC07Eu,
    0x70E0E2DEu, 0x5AB4B75Du, 0x244849D8u, 0x0E1C1C5Bu, 0x55B0A93Du, 0x7FE4FCBEu,
    0x0118023Bu, 0x2B4C57B8u, 0x118023BDu, 0x3BD4763Eu, 0x452888BBu, 0x6F7CDD38u,
    0x34D0685Eu, 0x1E843DDDu, 0x6078C358u, 0x4A2C96DBu, 0x5B20B47Bu, 0x7174E1F8u,
    0x0F881F7Du, 0x25DC4AFEu, 0x7E70FF98u, 0x5424AA1Bu, 0x2AD8549Eu, 0x008C011Du,
    0x08C011DEu, 0x2294445Du, 0x5C68BAD8u, 0x763CEF5Bu, 0x2D905A3Du, 0x07C40FBEu,
    0x7938F13Bu, 0x536CA4B8u, 0x42608618u, 0x6834D39Bu, 0x16C82D1Eu, 0x3C9C789Du,
    0x6730CDFBu, 0x4D649878u, 0x339866FDu, 0x19CC337Eu,
};
inline uint32_t crcFenceTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardHeader: wire header with sequence/ack window of 32 packets.
struct ShardHeader {
    uint16_t protocol = 0x604C;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EpochHeaderLite: wire header with sequence/ack window of 16 packets.
struct EpochHeaderLite {
    uint16_t protocol = 0x3ABC;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ReplicaEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaEntity {
    uint64_t state{};
    int32_t weapon{};
    uint64_t ammo{};
    uint16_t score{};
    int32_t seq{};
};
class EntryBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntity(const ReplicaEntity* base, const ReplicaEntity* cur, size_t count, EntryBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

// IslandEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct IslandEntity {
    uint64_t stance{};
    uint64_t anim{};
    uint8_t health{};
};
class SpanBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandEntity(const IslandEntity* base, const IslandEntity* cur, size_t count, SpanBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 4);
    }
    w.flush();
    return changed;
}

class RegionWriter {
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
class CursorReaderFast {
public:
    CursorReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneMsgMt {
    float velZ{};
    float pitch{};
    uint8_t flags{};
    uint8_t team{};
    uint16_t entityId{};
    uint8_t tick{};
    float velX{};
    int32_t lod{};
};
inline void write(RegionWriter& w, const LaneMsgMt& s) {
    w.writeVarint(0xE9E7);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
}
inline bool read(CursorReaderFast& r, LaneMsgMt& s) {
    if (r.readVarint() != 0xE9E7u) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.flags = static_cast<uint8_t>(r.readBits(8));
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.entityId = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.lod = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

// ChannelHeader: wire header with sequence/ack window of 16 packets.
struct ChannelHeader {
    uint16_t protocol = 0xD868;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChannelHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChannelHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SocketHeader: wire header with sequence/ack window of 16 packets.
struct SocketHeader {
    uint16_t protocol = 0xB187;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SocketHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SocketHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class HandleState : uint16_t {
    Occluded = 0,
    Reliable = 2,
    Pending = 3,
    Predicted = 4,
    Unique = 8,
    Awake = 5,
    Idle = 6,
    Late = 7,
    Queued = 9,
    Kinematic = 10,
    Duplicate = 40,
    Active = 22,
    Corrected = 24,
    Dirty = 26,
    Retired = 28,
    Faded = 60,
    Staged = 32,
    Interpolated = 68,
    Stalled = 18,
    Culled = 19,
    Sensor = 41,
    Dynamic = 21,
    Muted = 23,
    Ready = 46,
    Closed = 25,
    Visible = 50,
    Draining = 27,
    Lost = 54,
    Ordered = 29,
    Locked = 116,
    Resident = 61,
    Static = 31,
    Streaming = 33,
    Authoritative = 66,
    Clean = 136,
    Resolved = 35,
    Shared = 36,
    Sleeping = 148,
    Unreliable = 76,
    Ducked = 78
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Occluded: return "Occluded";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Pending: return "Pending";
        case HandleState::Predicted: return "Predicted";
        case HandleState::Unique: return "Unique";
        case HandleState::Awake: return "Awake";
        case HandleState::Idle: return "Idle";
        case HandleState::Late: return "Late";
        case HandleState::Queued: return "Queued";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Active: return "Active";
        case HandleState::Corrected: return "Corrected";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Retired: return "Retired";
        case HandleState::Faded: return "Faded";
        case HandleState::Staged: return "Staged";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Culled: return "Culled";
        case HandleState::Sensor: return "Sensor";
        case HandleState::Dynamic: return "Dynamic";
        case HandleState::Muted: return "Muted";
        case HandleState::Ready: return "Ready";
        case HandleState::Closed: return "Closed";
        case HandleState::Visible: return "Visible";
        case HandleState::Draining: return "Draining";
        case HandleState::Lost: return "Lost";
        case HandleState::Ordered: return "Ordered";
        case HandleState::Locked: return "Locked";
        case HandleState::Resident: return "Resident";
        case HandleState::Static: return "Static";
        case HandleState::Streaming: return "Streaming";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Clean: return "Clean";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Shared: return "Shared";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Unreliable: return "Unreliable";
        case HandleState::Ducked: return "Ducked";
    }
    return "?";
}

class FrameWriter {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketMsgStable {
    uint8_t seq{};
    uint16_t team{};
    uint64_t entityId{};
    uint16_t state{};
    float posZ{};
    float velZ{};
    uint32_t tick{};
};
inline void write(FrameWriter& w, const TicketMsgStable& s) {
    w.writeVarint(0x8B18);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
}
inline bool read(SlotReader& r, TicketMsgStable& s) {
    if (r.readVarint() != 0x8B18u) return false;
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// NodeTableDense: reflected CRC table for polynomial 0x1CE08ADB.
static const uint32_t kNodeTableDense[256] = {
    0x00000000u, 0x1A5CE3FEu, 0x0D78D24Bu, 0x172431B5u, 0x1AF1A496u, 0x00AD4768u,
    0x178976DDu, 0x0DD59523u, 0x0C225C9Bu, 0x167EBF65u, 0x015A8ED0u, 0x1B066D2Eu,
    0x16D3F80Du, 0x0C8F1BF3u, 0x1BAB2A46u, 0x01F7C9B8u, 0x1844B936u, 0x02185AC8u,
    0x153C6B7Du, 0x0F608883u, 0x02B51DA0u, 0x18E9FE5Eu, 0x0FCDCFEBu, 0x15912C15u,
    0x1466E5ADu, 0x0E3A0653u, 0x191E37E6u, 0x0342D418u, 0x0E97413Bu, 0x14CBA2C5u,
    0x03EF9370u, 0x19B3708Eu, 0x094867DBu, 0x13148425u, 0x0430B590u, 0x1E6C566Eu,
    0x13B9C34Du, 0x09E520B3u, 0x1EC11106u, 0x049DF2F8u, 0x056A3B40u, 0x1F36D8BEu,
    0x0812E90Bu, 0x124E0AF5u, 0x1F9B9FD6u, 0x05C77C28u, 0x12E34D9Du, 0x08BFAE63u,
    0x110CDEEDu, 0x0B503D13u, 0x1C740CA6u, 0x0628EF58u, 0x0BFD7A7Bu, 0x11A19985u,
    0x0685A830u, 0x1CD94BCEu, 0x1D2E8276u, 0x07726188u, 0x1056503Du, 0x0A0AB3C3u,
    0x07DF26E0u, 0x1D83C51Eu, 0x0AA7F4ABu, 0x10FB1755u, 0x1290CFB6u, 0x08CC2C48u,
    0x1FE81DFDu, 0x05B4FE03u, 0x08616B20u, 0x123D88DEu, 0x0519B96Bu, 0x1F455A95u,
    0x1EB2932Du, 0x04EE70D3u, 0x13CA4166u, 0x0996A298u, 0x044337BBu, 0x1E1FD445u,
    0x093BE5F0u, 0x1367060Eu, 0x0AD47680u, 0x1088957Eu, 0x07ACA4CBu, 0x1DF04735u,
    0x1025D216u, 0x0A7931E8u, 0x1D5D005Du, 0x0701E3A3u, 0x06F62A1Bu, 0x1CAAC9E5u,
    0x0B8EF850u, 0x11D21BAEu, 0x1C078E8Du, 0x065B6D73u, 0x117F5CC6u, 0x0B23BF38u,
    0x1BD8A86Du, 0x01844B93u, 0x16A07A26u, 0x0CFC99D8u, 0x01290CFBu, 0x1B75EF05u,
    0x0C51DEB0u, 0x160D3D4Eu, 0x17FAF4F6u, 0x0DA61708u, 0x1A8226BDu, 0x00DEC543u,
    0x0D0B5060u, 0x1757B39Eu, 0x0073822Bu, 0x1A2F61D5u, 0x039C115Bu, 0x19C0F2A5u,
    0x0EE4C310u, 0x14B820EEu, 0x196DB5CDu, 0x03315633u, 0x14156786u, 0x0E498478u,
    0x0FBE4DC0u, 0x15E2AE3Eu, 0x02C69F8Bu, 0x189A7C75u, 0x154FE956u, 0x0F130AA8u,
    0x18373B1Du, 0x026BD8E3u, 0x1CE08ADBu, 0x06BC6925u, 0x11985890u, 0x0BC4BB6Eu,
    0x06112E4Du, 0x1C4DCDB3u, 0x0B69FC06u, 0x11351FF8u, 0x10C2D640u, 0x0A9E35BEu,
    0x1DBA040Bu, 0x07E6E7F5u, 0x0A3372D6u, 0x106F9128u, 0x074BA09Du, 0x1D174363u,
    0x04A433EDu, 0x1EF8D013u, 0x09DCE1A6u, 0x13800258u, 0x1E55977Bu, 0x04097485u,
    0x132D4530u, 0x0971A6CEu, 0x08866F76u, 0x12DA8C88u, 0x05FEBD3Du, 0x1FA25EC3u,
    0x1277CBE0u, 0x082B281Eu, 0x1F0F19ABu, 0x0553FA55u, 0x15A8ED00u, 0x0FF40EFEu,
    0x18D03F4Bu, 0x028CDCB5u, 0x0F594996u, 0x1505AA68u, 0x02219BDDu, 0x187D7823u,
    0x198AB19Bu, 0x03D65265u, 0x14F263D0u, 0x0EAE802Eu, 0x037B150Du, 0x1927F6F3u,
    0x0E03C746u, 0x145F24B8u, 0x0DEC5436u, 0x17B0B7C8u, 0x0094867Du, 0x1AC86583u,
    0x171DF0A0u, 0x0D41135Eu, 0x1A6522EBu, 0x0039C115u, 0x01CE08ADu, 0x1B92EB53u,
    0x0CB6DAE6u, 0x16EA3918u, 0x1B3FAC3Bu, 0x01634FC5u, 0x16477E70u, 0x0C1B9D8Eu,
    0x0E70456Du, 0x142CA693u, 0x03089726u, 0x195474D8u, 0x1481E1FBu, 0x0EDD0205u,
    0x19F933B0u, 0x03A5D04Eu, 0x025219F6u, 0x180EFA08u, 0x0F2ACBBDu, 0x15762843u,
    0x18A3BD60u, 0x02FF5E9Eu, 0x15DB6F2Bu, 0x0F878CD5u, 0x1634FC5Bu, 0x0C681FA5u,
    0x1B4C2E10u, 0x0110CDEEu, 0x0CC558CDu, 0x1699BB33u, 0x01BD8A86u, 0x1BE16978u,
    0x1A16A0C0u, 0x004A433Eu, 0x176E728Bu, 0x0D329175u, 0x00E70456u, 0x1ABBE7A8u,
    0x0D9FD61Du, 0x17C335E3u, 0x073822B6u, 0x1D64C148u, 0x0A40F0FDu, 0x101C1303u,
    0x1DC98620u, 0x079565DEu, 0x10B1546Bu, 0x0AEDB795u, 0x0B1A7E2Du, 0x11469DD3u,
    0x0662AC66u, 0x1C3E4F98u, 0x11EBDABBu, 0x0BB73945u, 0x1C9308F0u, 0x06CFEB0Eu,
    0x1F7C9B80u, 0x0520787Eu, 0x120449CBu, 0x0858AA35u, 0x058D3F16u, 0x1FD1DCE8u,
    0x08F5ED5Du, 0x12A90EA3u, 0x135EC71Bu, 0x090224E5u, 0x1E261550u, 0x047AF6AEu,
    0x09AF638Du, 0x13F38073u, 0x04D7B1C6u, 0x1E8B5238u,
};
inline uint32_t crcNodeTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
