// include/ath/net/ticket_arena_0322.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <new>
#include <utility>
#include <cstdint>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <functional>

namespace ath::net {

static constexpr const char* kBuild_0322 = "41.30-beta";

class HandleWriterShared {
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
class TileReaderOrdered {
public:
    TileReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ReplicaMsg {
    uint16_t stance{};
    float yaw{};
    float pitch{};
    uint16_t armor{};
    uint8_t score{};
    uint32_t seq{};
};
inline void write(HandleWriterShared& w, const ReplicaMsg& s) {
    w.writeVarint(0x553D);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
}
inline bool read(TileReaderOrdered& r, ReplicaMsg& s) {
    if (r.readVarint() != 0x553Du) return false;
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

// LayerHeaderLocal: wire header with sequence/ack window of 16 packets.
struct LayerHeaderLocal {
    uint16_t protocol = 0x234A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LayerHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LayerHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// FrameHeader: wire header with sequence/ack window of 32 packets.
struct FrameHeader {
    uint16_t protocol = 0xDBAA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FrameHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// HandleActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct HandleActor {
    uint32_t score{};
    uint64_t armor{};
    uint32_t state{};
    uint64_t ammo{};
    uint8_t entityId{};
    uint64_t stance{};
};
class PacketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaHandleActor(const HandleActor* base, const HandleActor* cur, size_t count, PacketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
}

// NodeTableFast: reflected CRC table for polynomial 0x65956C2F.
static const uint32_t kNodeTableFast[256] = {
    0x00000000u, 0x18382463u, 0x307048C6u, 0x28486CA5u, 0x60E0918Cu, 0x78D8B5EFu,
    0x5090D94Au, 0x48A8FD29u, 0x0AEBFB47u, 0x12D3DF24u, 0x3A9BB381u, 0x22A397E2u,
    0x6A0B6ACBu, 0x72334EA8u, 0x5A7B220Du, 0x4243066Eu, 0x15D7F68Eu, 0x0DEFD2EDu,
    0x25A7BE48u, 0x3D9F9A2Bu, 0x75376702u, 0x6D0F4361u, 0x45472FC4u, 0x5D7F0BA7u,
    0x1F3C0DC9u, 0x070429AAu, 0x2F4C450Fu, 0x3774616Cu, 0x7FDC9C45u, 0x67E4B826u,
    0x4FACD483u, 0x5794F0E0u, 0x2BAFED1Cu, 0x3397C97Fu, 0x1BDFA5DAu, 0x03E781B9u,
    0x4B4F7C90u, 0x537758F3u, 0x7B3F3456u, 0x63071035u, 0x2144165Bu, 0x397C3238u,
    0x11345E9Du, 0x090C7AFEu, 0x41A487D7u, 0x599CA3B4u, 0x71D4CF11u, 0x69ECEB72u,
    0x3E781B92u, 0x26403FF1u, 0x0E085354u, 0x16307737u, 0x5E988A1Eu, 0x46A0AE7Du,
    0x6EE8C2D8u, 0x76D0E6BBu, 0x3493E0D5u, 0x2CABC4B6u, 0x04E3A813u, 0x1CDB8C70u,
    0x54737159u, 0x4C4B553Au, 0x6403399Fu, 0x7C3B1DFCu, 0x575FDA38u, 0x4F67FE5Bu,
    0x672F92FEu, 0x7F17B69Du, 0x37BF4BB4u, 0x2F876FD7u, 0x07CF0372u, 0x1FF72711u,
    0x5DB4217Fu, 0x458C051Cu, 0x6DC469B9u, 0x75FC4DDAu, 0x3D54B0F3u, 0x256C9490u,
    0x0D24F835u, 0x151CDC56u, 0x42882CB6u, 0x5AB008D5u, 0x72F86470u, 0x6AC04013u,
    0x2268BD3Au, 0x3A509959u, 0x1218F5FCu, 0x0A20D19Fu, 0x4863D7F1u, 0x505BF392u,
    0x78139F37u, 0x602BBB54u, 0x2883467Du, 0x30BB621Eu, 0x18F30EBBu, 0x00CB2AD8u,
    0x7CF03724u, 0x64C81347u, 0x4C807FE2u, 0x54B85B81u, 0x1C10A6A8u, 0x042882CBu,
    0x2C60EE6Eu, 0x3458CA0Du, 0x761BCC63u, 0x6E23E800u, 0x466B84A5u, 0x5E53A0C6u,
    0x16FB5DEFu, 0x0EC3798Cu, 0x268B1529u, 0x3EB3314Au, 0x6927C1AAu, 0x711FE5C9u,
    0x5957896Cu, 0x416FAD0Fu, 0x09C75026u, 0x11FF7445u, 0x39B718E0u, 0x218F3C83u,
    0x63CC3AEDu, 0x7BF41E8Eu, 0x53BC722Bu, 0x4B845648u, 0x032CAB61u, 0x1B148F02u,
    0x335CE3A7u, 0x2B64C7C4u, 0x65956C2Fu, 0x7DAD484Cu, 0x55E524E9u, 0x4DDD008Au,
    0x0575FDA3u, 0x1D4DD9C0u, 0x3505B565u, 0x2D3D9106u, 0x6F7E9768u, 0x7746B30Bu,
    0x5F0EDFAEu, 0x4736FBCDu, 0x0F9E06E4u, 0x17A62287u, 0x3FEE4E22u, 0x27D66A41u,
    0x70429AA1u, 0x687ABEC2u, 0x4032D267u, 0x580AF604u, 0x10A20B2Du, 0x089A2F4Eu,
    0x20D243EBu, 0x38EA6788u, 0x7AA961E6u, 0x62914585u, 0x4AD92920u, 0x52E10D43u,
    0x1A49F06Au, 0x0271D409u, 0x2A39B8ACu, 0x32019CCFu, 0x4E3A8133u, 0x5602A550u,
    0x7E4AC9F5u, 0x6672ED96u, 0x2EDA10BFu, 0x36E234DCu, 0x1EAA5879u, 0x06927C1Au,
    0x44D17A74u, 0x5CE95E17u, 0x74A132B2u, 0x6C9916D1u, 0x2431EBF8u, 0x3C09CF9Bu,
    0x1441A33Eu, 0x0C79875Du, 0x5BED77BDu, 0x43D553DEu, 0x6B9D3F7Bu, 0x73A51B18u,
    0x3B0DE631u, 0x2335C252u, 0x0B7DAEF7u, 0x13458A94u, 0x51068CFAu, 0x493EA899u,
    0x6176C43Cu, 0x794EE05Fu, 0x31E61D76u, 0x29DE3915u, 0x019655B0u, 0x19AE71D3u,
    0x32CAB617u, 0x2AF29274u, 0x02BAFED1u, 0x1A82DAB2u, 0x522A279Bu, 0x4A1203F8u,
    0x625A6F5Du, 0x7A624B3Eu, 0x38214D50u, 0x20196933u, 0x08510596u, 0x106921F5u,
    0x58C1DCDCu, 0x40F9F8BFu, 0x68B1941Au, 0x7089B079u, 0x271D4099u, 0x3F2564FAu,
    0x176D085Fu, 0x0F552C3Cu, 0x47FDD115u, 0x5FC5F576u, 0x778D99D3u, 0x6FB5BDB0u,
    0x2DF6BBDEu, 0x35CE9FBDu, 0x1D86F318u, 0x05BED77Bu, 0x4D162A52u, 0x552E0E31u,
    0x7D666294u, 0x655E46F7u, 0x19655B0Bu, 0x015D7F68u, 0x291513CDu, 0x312D37AEu,
    0x7985CA87u, 0x61BDEEE4u, 0x49F58241u, 0x51CDA622u, 0x138EA04Cu, 0x0BB6842Fu,
    0x23FEE88Au, 0x3BC6CCE9u, 0x736E31C0u, 0x6B5615A3u, 0x431E7906u, 0x5B265D65u,
    0x0CB2AD85u, 0x148A89E6u, 0x3CC2E543u, 0x24FAC120u, 0x6C523C09u, 0x746A186Au,
    0x5C2274CFu, 0x441A50ACu, 0x065956C2u, 0x1E6172A1u, 0x36291E04u, 0x2E113A67u,
    0x66B9C74Eu, 0x7E81E32Du, 0x56C98F88u, 0x4EF1ABEBu,
};
inline uint32_t crcNodeTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ProbeEntity {
    uint8_t lod{};
    uint64_t team{};
    uint16_t weapon{};
    int32_t flags{};
    uint32_t stance{};
    uint32_t ammo{};
};
class BoneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntity(const ProbeEntity* base, const ProbeEntity* cur, size_t count, BoneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
    }
    w.flush();
    return changed;
}

class EpochWriterFast {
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
class BatchReaderMt {
public:
    BatchReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardRecord {
    uint8_t seq{};
    uint16_t tick{};
    int32_t flags{};
    float velX{};
    uint8_t ammo{};
    uint16_t mask{};
    uint64_t team{};
    int32_t score{};
    float velY{};
};
inline void write(EpochWriterFast& w, const ShardRecord& s) {
    w.writeVarint(0xD0CE);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
}
inline bool read(BatchReaderMt& r, ShardRecord& s) {
    if (r.readVarint() != 0xD0CEu) return false;
    s.seq = static_cast<uint8_t>(r.readBits(8));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

} // namespace ath::net
