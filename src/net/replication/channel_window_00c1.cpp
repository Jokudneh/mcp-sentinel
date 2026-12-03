// src/net/replication/channel_window_00c1.cpp
// ath engine 41.30-beta -- net/replication
#include <cmath>
#include <cstdint>
#include <atomic>
#include <functional>
#include <string>
#include "ath/audio/slot_ring_005e.h"
#include "ath/net/channel_window_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_00c1 = "41.30-beta";

enum class LaneModeStable : uint16_t {
    Dirty = 0,
    Faded = 1,
    Sleeping = 2,
    Ready = 3,
    Unreliable = 4,
    Kinematic = 5,
    Evicted = 24,
    Idle = 14,
    Predicted = 8,
    Corrected = 18,
    Visible = 10,
    Resident = 11,
    Static = 48,
    Trigger = 52,
    Open = 28,
    None = 60,
    Late = 16,
    Resolved = 17,
    Staged = 19,
    Retired = 20,
    Interpolated = 21,
    Sensor = 84,
    Queued = 22,
    Unique = 23,
    Looping = 25,
    Dynamic = 26,
    Duplicate = 27,
    Occluded = 29
};
inline const char* toString(LaneModeStable v) {
    switch (v) {
        case LaneModeStable::Dirty: return "Dirty";
        case LaneModeStable::Faded: return "Faded";
        case LaneModeStable::Sleeping: return "Sleeping";
        case LaneModeStable::Ready: return "Ready";
        case LaneModeStable::Unreliable: return "Unreliable";
        case LaneModeStable::Kinematic: return "Kinematic";
        case LaneModeStable::Evicted: return "Evicted";
        case LaneModeStable::Idle: return "Idle";
        case LaneModeStable::Predicted: return "Predicted";
        case LaneModeStable::Corrected: return "Corrected";
        case LaneModeStable::Visible: return "Visible";
        case LaneModeStable::Resident: return "Resident";
        case LaneModeStable::Static: return "Static";
        case LaneModeStable::Trigger: return "Trigger";
        case LaneModeStable::Open: return "Open";
        case LaneModeStable::None: return "None";
        case LaneModeStable::Late: return "Late";
        case LaneModeStable::Resolved: return "Resolved";
        case LaneModeStable::Staged: return "Staged";
        case LaneModeStable::Retired: return "Retired";
        case LaneModeStable::Interpolated: return "Interpolated";
        case LaneModeStable::Sensor: return "Sensor";
        case LaneModeStable::Queued: return "Queued";
        case LaneModeStable::Unique: return "Unique";
        case LaneModeStable::Looping: return "Looping";
        case LaneModeStable::Dynamic: return "Dynamic";
        case LaneModeStable::Duplicate: return "Duplicate";
        case LaneModeStable::Occluded: return "Occluded";
    }
    return "?";
}

class InputWriter {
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
class LaneReaderFast {
public:
    LaneReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellState {
    float posX{};
    float velX{};
    uint64_t armor{};
    uint32_t state{};
    uint32_t score{};
};
inline void write(InputWriter& w, const CellState& s) {
    w.writeVarint(0x899C);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
}
inline bool read(LaneReaderFast& r, CellState& s) {
    if (r.readVarint() != 0x899Cu) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// BatchActorLocal: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BatchActorLocal {
    uint8_t ammo{};
    uint32_t team{};
    uint32_t anim{};
    uint32_t mask{};
    uint16_t weapon{};
    int32_t score{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBatchActorLocal(const BatchActorLocal* base, const BatchActorLocal* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        if (cur[i].score != base[i].score) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].score), 8);
    }
    w.flush();
    return changed;
}

class GlyphWriterPacked {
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
class TokenReaderFast {
public:
    TokenReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanState {
    uint32_t health{};
    float posX{};
    uint32_t anim{};
    uint32_t team{};
    uint32_t score{};
    float velY{};
    float posY{};
    float yaw{};
};
inline void write(GlyphWriterPacked& w, const SpanState& s) {
    w.writeVarint(0x00A2);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
}
inline bool read(TokenReaderFast& r, SpanState& s) {
    if (r.readVarint() != 0x00A2u) return false;
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<uint32_t>(r.readBits(32));
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// BatchTable: reflected CRC table for polynomial 0x589846D1.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x79597AAEu, 0x438278FFu, 0x3ADB0251u, 0x36347C5Du, 0x4F6D06F3u,
    0x75B604A2u, 0x0CEF7E0Cu, 0x6C68F8BAu, 0x15318214u, 0x2FEA8045u, 0x56B3FAEBu,
    0x5A5C84E7u, 0x2305FE49u, 0x19DEFC18u, 0x608786B6u, 0x69E17CD7u, 0x10B80679u,
    0x2A630428u, 0x533A7E86u, 0x5FD5008Au, 0x268C7A24u, 0x1C577875u, 0x650E02DBu,
    0x0589846Du, 0x7CD0FEC3u, 0x460BFC92u, 0x3F52863Cu, 0x33BDF830u, 0x4AE4829Eu,
    0x703F80CFu, 0x0966FA61u, 0x62F2740Du, 0x1BAB0EA3u, 0x21700CF2u, 0x5829765Cu,
    0x54C60850u, 0x2D9F72FEu, 0x174470AFu, 0x6E1D0A01u, 0x0E9A8CB7u, 0x77C3F619u,
    0x4D18F448u, 0x34418EE6u, 0x38AEF0EAu, 0x41F78A44u, 0x7B2C8815u, 0x0275F2BBu,
    0x0B1308DAu, 0x724A7274u, 0x48917025u, 0x31C80A8Bu, 0x3D277487u, 0x447E0E29u,
    0x7EA50C78u, 0x07FC76D6u, 0x677BF060u, 0x1E228ACEu, 0x24F9889Fu, 0x5DA0F231u,
    0x514F8C3Du, 0x2816F693u, 0x12CDF4C2u, 0x6B948E6Cu, 0x74D465B9u, 0x0D8D1F17u,
    0x37561D46u, 0x4E0F67E8u, 0x42E019E4u, 0x3BB9634Au, 0x0162611Bu, 0x783B1BB5u,
    0x18BC9D03u, 0x61E5E7ADu, 0x5B3EE5FCu, 0x22679F52u, 0x2E88E15Eu, 0x57D19BF0u,
    0x6D0A99A1u, 0x1453E30Fu, 0x1D35196Eu, 0x646C63C0u, 0x5EB76191u, 0x27EE1B3Fu,
    0x2B016533u, 0x52581F9Du, 0x68831DCCu, 0x11DA6762u, 0x715DE1D4u, 0x08049B7Au,
    0x32DF992Bu, 0x4B86E385u, 0x47699D89u, 0x3E30E727u, 0x04EBE576u, 0x7DB29FD8u,
    0x162611B4u, 0x6F7F6B1Au, 0x55A4694Bu, 0x2CFD13E5u, 0x20126DE9u, 0x594B1747u,
    0x63901516u, 0x1AC96FB8u, 0x7A4EE90Eu, 0x031793A0u, 0x39CC91F1u, 0x4095EB5Fu,
    0x4C7A9553u, 0x3523EFFDu, 0x0FF8EDACu, 0x76A19702u, 0x7FC76D63u, 0x069E17CDu,
    0x3C45159Cu, 0x451C6F32u, 0x49F3113Eu, 0x30AA6B90u, 0x0A7169C1u, 0x7328136Fu,
    0x13AF95D9u, 0x6AF6EF77u, 0x502DED26u, 0x29749788u, 0x259BE984u, 0x5CC2932Au,
    0x6619917Bu, 0x1F40EBD5u, 0x589846D1u, 0x21C13C7Fu, 0x1B1A3E2Eu, 0x62434480u,
    0x6EAC3A8Cu, 0x17F54022u, 0x2D2E4273u, 0x547738DDu, 0x34F0BE6Bu, 0x4DA9C4C5u,
    0x7772C694u, 0x0E2BBC3Au, 0x02C4C236u, 0x7B9DB898u, 0x4146BAC9u, 0x381FC067u,
    0x31793A06u, 0x482040A8u, 0x72FB42F9u, 0x0BA23857u, 0x074D465Bu, 0x7E143CF5u,
    0x44CF3EA4u, 0x3D96440Au, 0x5D11C2BCu, 0x2448B812u, 0x1E93BA43u, 0x67CAC0EDu,
    0x6B25BEE1u, 0x127CC44Fu, 0x28A7C61Eu, 0x51FEBCB0u, 0x3A6A32DCu, 0x43334872u,
    0x79E84A23u, 0x00B1308Du, 0x0C5E4E81u, 0x7507342Fu, 0x4FDC367Eu, 0x36854CD0u,
    0x5602CA66u, 0x2F5BB0C8u, 0x1580B299u, 0x6CD9C837u, 0x6036B63Bu, 0x196FCC95u,
    0x23B4CEC4u, 0x5AEDB46Au, 0x538B4E0Bu, 0x2AD234A5u, 0x100936F4u, 0x69504C5Au,
    0x65BF3256u, 0x1CE648F8u, 0x263D4AA9u, 0x5F643007u, 0x3FE3B6B1u, 0x46BACC1Fu,
    0x7C61CE4Eu, 0x0538B4E0u, 0x09D7CAECu, 0x708EB042u, 0x4A55B213u, 0x330CC8BDu,
    0x2C4C2368u, 0x551559C6u, 0x6FCE5B97u, 0x16972139u, 0x1A785F35u, 0x6321259Bu,
    0x59FA27CAu, 0x20A35D64u, 0x4024DBD2u, 0x397DA17Cu, 0x03A6A32Du, 0x7AFFD983u,
    0x7610A78Fu, 0x0F49DD21u, 0x3592DF70u, 0x4CCBA5DEu, 0x45AD5FBFu, 0x3CF42511u,
    0x062F2740u, 0x7F765DEEu, 0x739923E2u, 0x0AC0594Cu, 0x301B5B1Du, 0x494221B3u,
    0x29C5A705u, 0x509CDDABu, 0x6A47DFFAu, 0x131EA554u, 0x1FF1DB58u, 0x66A8A1F6u,
    0x5C73A3A7u, 0x252AD909u, 0x4EBE5765u, 0x37E72DCBu, 0x0D3C2F9Au, 0x74655534u,
    0x788A2B38u, 0x01D35196u, 0x3B0853C7u, 0x42512969u, 0x22D6AFDFu, 0x5B8FD571u,
    0x6154D720u, 0x180DAD8Eu, 0x14E2D382u, 0x6DBBA92Cu, 0x5760AB7Du, 0x2E39D1D3u,
    0x275F2BB2u, 0x5E06511Cu, 0x64DD534Du, 0x1D8429E3u, 0x116B57EFu, 0x68322D41u,
    0x52E92F10u, 0x2BB055BEu, 0x4B37D308u, 0x326EA9A6u, 0x08B5ABF7u, 0x71ECD159u,
    0x7D03AF55u, 0x045AD5FBu, 0x3E81D7AAu, 0x47D8AD04u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
