// include/ath/net/input_sampler_02e4.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <vector>
#include <cmath>
#include <string>
#include <array>
#include <atomic>
#include <cstddef>
#include "ath/core/probe_registry_0276.h"
#include "ath/core/tile_scheduler_02ce.h"

namespace ath::net {

static constexpr const char* kBuild_02e4 = "41.30-beta";

enum class BatchStateLite : uint16_t {
    None = 0,
    Staged = 1,
    Dirty = 2,
    Shared = 6,
    Acked = 16,
    Ordered = 10,
    Dynamic = 7,
    Kinematic = 28,
    Static = 8,
    Retired = 36,
    Resolved = 40,
    Predicted = 44,
    Interpolated = 48,
    Unreliable = 52,
    Ducked = 14,
    Open = 60,
    Visible = 17,
    Duplicate = 34,
    Ready = 72,
    Reliable = 38,
    Closed = 41,
    Active = 21,
    Awake = 22,
    OneShot = 23,
    Culled = 24,
    Sleeping = 100,
    Evicted = 53,
    Trigger = 108,
    Faded = 29,
    Authoritative = 58,
    Corrected = 30
};
inline const char* toString(BatchStateLite v) {
    switch (v) {
        case BatchStateLite::None: return "None";
        case BatchStateLite::Staged: return "Staged";
        case BatchStateLite::Dirty: return "Dirty";
        case BatchStateLite::Shared: return "Shared";
        case BatchStateLite::Acked: return "Acked";
        case BatchStateLite::Ordered: return "Ordered";
        case BatchStateLite::Dynamic: return "Dynamic";
        case BatchStateLite::Kinematic: return "Kinematic";
        case BatchStateLite::Static: return "Static";
        case BatchStateLite::Retired: return "Retired";
        case BatchStateLite::Resolved: return "Resolved";
        case BatchStateLite::Predicted: return "Predicted";
        case BatchStateLite::Interpolated: return "Interpolated";
        case BatchStateLite::Unreliable: return "Unreliable";
        case BatchStateLite::Ducked: return "Ducked";
        case BatchStateLite::Open: return "Open";
        case BatchStateLite::Visible: return "Visible";
        case BatchStateLite::Duplicate: return "Duplicate";
        case BatchStateLite::Ready: return "Ready";
        case BatchStateLite::Reliable: return "Reliable";
        case BatchStateLite::Closed: return "Closed";
        case BatchStateLite::Active: return "Active";
        case BatchStateLite::Awake: return "Awake";
        case BatchStateLite::OneShot: return "OneShot";
        case BatchStateLite::Culled: return "Culled";
        case BatchStateLite::Sleeping: return "Sleeping";
        case BatchStateLite::Evicted: return "Evicted";
        case BatchStateLite::Trigger: return "Trigger";
        case BatchStateLite::Faded: return "Faded";
        case BatchStateLite::Authoritative: return "Authoritative";
        case BatchStateLite::Corrected: return "Corrected";
    }
    return "?";
}

// ShardHeader: wire header with sequence/ack window of 32 packets.
struct ShardHeader {
    uint16_t protocol = 0x794C;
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

// BatchHeader: wire header with sequence/ack window of 32 packets.
struct BatchHeader {
    uint16_t protocol = 0xE0A7;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphHeaderPacked: wire header with sequence/ack window of 32 packets.
struct GlyphHeaderPacked {
    uint16_t protocol = 0xB51F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(GlyphHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const GlyphHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChannelHeaderLocal: wire header with sequence/ack window of 16 packets.
struct ChannelHeaderLocal {
    uint16_t protocol = 0xBFC0;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChannelHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChannelHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChannelSinkSparse: ring of formatted log records; oldest overwritten when full.
class ChannelSinkSparse {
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

// ContactSinkShared: ring of formatted log records; oldest overwritten when full.
class ContactSinkShared {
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

// IslandEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct IslandEntity {
    uint16_t mask{};
    uint16_t team{};
    int32_t anim{};
    int32_t state{};
};
class ReplicaBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandEntity(const IslandEntity* base, const IslandEntity* cur, size_t count, ReplicaBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 32);
    }
    w.flush();
    return changed;
}

// FrameTableStable: reflected CRC table for polynomial 0xD79FBDED.
static const uint32_t kFrameTableStable[256] = {
    0x00000000u, 0x044DBC63u, 0x089B78C6u, 0x0CD6C4A5u, 0x1136F18Cu, 0x157B4DEFu,
    0x19AD894Au, 0x1DE03529u, 0x226DE318u, 0x26205F7Bu, 0x2AF69BDEu, 0x2EBB27BDu,
    0x335B1294u, 0x3716AEF7u, 0x3BC06A52u, 0x3F8DD631u, 0x44DBC630u, 0x40967A53u,
    0x4C40BEF6u, 0x480D0295u, 0x55ED37BCu, 0x51A08BDFu, 0x5D764F7Au, 0x593BF319u,
    0x66B62528u, 0x62FB994Bu, 0x6E2D5DEEu, 0x6A60E18Du, 0x7780D4A4u, 0x73CD68C7u,
    0x7F1BAC62u, 0x7B561001u, 0x89B78C60u, 0x8DFA3003u, 0x812CF4A6u, 0x856148C5u,
    0x98817DECu, 0x9CCCC18Fu, 0x901A052Au, 0x9457B949u, 0xABDA6F78u, 0xAF97D31Bu,
    0xA34117BEu, 0xA70CABDDu, 0xBAEC9EF4u, 0xBEA12297u, 0xB277E632u, 0xB63A5A51u,
    0xCD6C4A50u, 0xC921F633u, 0xC5F73296u, 0xC1BA8EF5u, 0xDC5ABBDCu, 0xD81707BFu,
    0xD4C1C31Au, 0xD08C7F79u, 0xEF01A948u, 0xEB4C152Bu, 0xE79AD18Eu, 0xE3D76DEDu,
    0xFE3758C4u, 0xFA7AE4A7u, 0xF6AC2002u, 0xF2E19C61u, 0xBC50631Bu, 0xB81DDF78u,
    0xB4CB1BDDu, 0xB086A7BEu, 0xAD669297u, 0xA92B2EF4u, 0xA5FDEA51u, 0xA1B05632u,
    0x9E3D8003u, 0x9A703C60u, 0x96A6F8C5u, 0x92EB44A6u, 0x8F0B718Fu, 0x8B46CDECu,
    0x87900949u, 0x83DDB52Au, 0xF88BA52Bu, 0xFCC61948u, 0xF010DDEDu, 0xF45D618Eu,
    0xE9BD54A7u, 0xEDF0E8C4u, 0xE1262C61u, 0xE56B9002u, 0xDAE64633u, 0xDEABFA50u,
    0xD27D3EF5u, 0xD6308296u, 0xCBD0B7BFu, 0xCF9D0BDCu, 0xC34BCF79u, 0xC706731Au,
    0x35E7EF7Bu, 0x31AA5318u, 0x3D7C97BDu, 0x39312BDEu, 0x24D11EF7u, 0x209CA294u,
    0x2C4A6631u, 0x2807DA52u, 0x178A0C63u, 0x13C7B000u, 0x1F1174A5u, 0x1B5CC8C6u,
    0x06BCFDEFu, 0x02F1418Cu, 0x0E278529u, 0x0A6A394Au, 0x713C294Bu, 0x75719528u,
    0x79A7518Du, 0x7DEAEDEEu, 0x600AD8C7u, 0x644764A4u, 0x6891A001u, 0x6CDC1C62u,
    0x5351CA53u, 0x571C7630u, 0x5BCAB295u, 0x5F870EF6u, 0x42673BDFu, 0x462A87BCu,
    0x4AFC4319u, 0x4EB1FF7Au, 0xD79FBDEDu, 0xD3D2018Eu, 0xDF04C52Bu, 0xDB497948u,
    0xC6A94C61u, 0xC2E4F002u, 0xCE3234A7u, 0xCA7F88C4u, 0xF5F25EF5u, 0xF1BFE296u,
    0xFD692633u, 0xF9249A50u, 0xE4C4AF79u, 0xE089131Au, 0xEC5FD7BFu, 0xE8126BDCu,
    0x93447BDDu, 0x9709C7BEu, 0x9BDF031Bu, 0x9F92BF78u, 0x82728A51u, 0x863F3632u,
    0x8AE9F297u, 0x8EA44EF4u, 0xB12998C5u, 0xB56424A6u, 0xB9B2E003u, 0xBDFF5C60u,
    0xA01F6949u, 0xA452D52Au, 0xA884118Fu, 0xACC9ADECu, 0x5E28318Du, 0x5A658DEEu,
    0x56B3494Bu, 0x52FEF528u, 0x4F1EC001u, 0x4B537C62u, 0x4785B8C7u, 0x43C804A4u,
    0x7C45D295u, 0x78086EF6u, 0x74DEAA53u, 0x70931630u, 0x6D732319u, 0x693E9F7Au,
    0x65E85BDFu, 0x61A5E7BCu, 0x1AF3F7BDu, 0x1EBE4BDEu, 0x12688F7Bu, 0x16253318u,
    0x0BC50631u, 0x0F88BA52u, 0x035E7EF7u, 0x0713C294u, 0x389E14A5u, 0x3CD3A8C6u,
    0x30056C63u, 0x3448D000u, 0x29A8E529u, 0x2DE5594Au, 0x21339DEFu, 0x257E218Cu,
    0x6BCFDEF6u, 0x6F826295u, 0x6354A630u, 0x67191A53u, 0x7AF92F7Au, 0x7EB49319u,
    0x726257BCu, 0x762FEBDFu, 0x49A23DEEu, 0x4DEF818Du, 0x41394528u, 0x4574F94Bu,
    0x5894CC62u, 0x5CD97001u, 0x500FB4A4u, 0x544208C7u, 0x2F1418C6u, 0x2B59A4A5u,
    0x278F6000u, 0x23C2DC63u, 0x3E22E94Au, 0x3A6F5529u, 0x36B9918Cu, 0x32F42DEFu,
    0x0D79FBDEu, 0x093447BDu, 0x05E28318u, 0x01AF3F7Bu, 0x1C4F0A52u, 0x1802B631u,
    0x14D47294u, 0x1099CEF7u, 0xE2785296u, 0xE635EEF5u, 0xEAE32A50u, 0xEEAE9633u,
    0xF34EA31Au, 0xF7031F79u, 0xFBD5DBDCu, 0xFF9867BFu, 0xC015B18Eu, 0xC4580DEDu,
    0xC88EC948u, 0xCCC3752Bu, 0xD1234002u, 0xD56EFC61u, 0xD9B838C4u, 0xDDF584A7u,
    0xA6A394A6u, 0xA2EE28C5u, 0xAE38EC60u, 0xAA755003u, 0xB795652Au, 0xB3D8D949u,
    0xBF0E1DECu, 0xBB43A18Fu, 0x84CE77BEu, 0x8083CBDDu, 0x8C550F78u, 0x8818B31Bu,
    0x95F88632u, 0x91B53A51u, 0x9D63FEF4u, 0x992E4297u,
};
inline uint32_t crcFrameTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaEntityShared: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ReplicaEntityShared {
    uint64_t seq{};
    uint16_t flags{};
    uint16_t score{};
};
class ChunkBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntityShared(const ReplicaEntityShared* base, const ReplicaEntityShared* cur, size_t count, ChunkBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 16);
    }
    w.flush();
    return changed;
}

// ContactTablePacked: reflected CRC table for polynomial 0x1D13BAE7.
static const uint32_t kContactTablePacked[256] = {
    0x00000000u, 0x173297EFu, 0x14425A11u, 0x0370CDFEu, 0x12A3C1EDu, 0x05915602u,
    0x06E19BFCu, 0x11D30C13u, 0x1F60F615u, 0x085261FAu, 0x0B22AC04u, 0x1C103BEBu,
    0x0DC337F8u, 0x1AF1A017u, 0x19816DE9u, 0x0EB3FA06u, 0x04E699E5u, 0x13D40E0Au,
    0x10A4C3F4u, 0x0796541Bu, 0x16455808u, 0x0177CFE7u, 0x02070219u, 0x153595F6u,
    0x1B866FF0u, 0x0CB4F81Fu, 0x0FC435E1u, 0x18F6A20Eu, 0x0925AE1Du, 0x1E1739F2u,
    0x1D67F40Cu, 0x0A5563E3u, 0x09CD33CAu, 0x1EFFA425u, 0x1D8F69DBu, 0x0ABDFE34u,
    0x1B6EF227u, 0x0C5C65C8u, 0x0F2CA836u, 0x181E3FD9u, 0x16ADC5DFu, 0x019F5230u,
    0x02EF9FCEu, 0x15DD0821u, 0x040E0432u, 0x133C93DDu, 0x104C5E23u, 0x077EC9CCu,
    0x0D2BAA2Fu, 0x1A193DC0u, 0x1969F03Eu, 0x0E5B67D1u, 0x1F886BC2u, 0x08BAFC2Du,
    0x0BCA31D3u, 0x1CF8A63Cu, 0x124B5C3Au, 0x0579CBD5u, 0x0609062Bu, 0x113B91C4u,
    0x00E89DD7u, 0x17DA0A38u, 0x14AAC7C6u, 0x03985029u, 0x139A6794u, 0x04A8F07Bu,
    0x07D83D85u, 0x10EAAA6Au, 0x0139A679u, 0x160B3196u, 0x157BFC68u, 0x02496B87u,
    0x0CFA9181u, 0x1BC8066Eu, 0x18B8CB90u, 0x0F8A5C7Fu, 0x1E59506Cu, 0x096BC783u,
    0x0A1B0A7Du, 0x1D299D92u, 0x177CFE71u, 0x004E699Eu, 0x033EA460u, 0x140C338Fu,
    0x05DF3F9Cu, 0x12EDA873u, 0x119D658Du, 0x06AFF262u, 0x081C0864u, 0x1F2E9F8Bu,
    0x1C5E5275u, 0x0B6CC59Au, 0x1ABFC989u, 0x0D8D5E66u, 0x0EFD9398u, 0x19CF0477u,
    0x1A57545Eu, 0x0D65C3B1u, 0x0E150E4Fu, 0x192799A0u, 0x08F495B3u, 0x1FC6025Cu,
    0x1CB6CFA2u, 0x0B84584Du, 0x0537A24Bu, 0x120535A4u, 0x1175F85Au, 0x06476FB5u,
    0x179463A6u, 0x00A6F449u, 0x03D639B7u, 0x14E4AE58u, 0x1EB1CDBBu, 0x09835A54u,
    0x0AF397AAu, 0x1DC10045u, 0x0C120C56u, 0x1B209BB9u, 0x18505647u, 0x0F62C1A8u,
    0x01D13BAEu, 0x16E3AC41u, 0x159361BFu, 0x02A1F650u, 0x1372FA43u, 0x04406DACu,
    0x0730A052u, 0x100237BDu, 0x1D13BAE7u, 0x0A212D08u, 0x0951E0F6u, 0x1E637719u,
    0x0FB07B0Au, 0x1882ECE5u, 0x1BF2211Bu, 0x0CC0B6F4u, 0x02734CF2u, 0x1541DB1Du,
    0x163116E3u, 0x0103810Cu, 0x10D08D1Fu, 0x07E21AF0u, 0x0492D70Eu, 0x13A040E1u,
    0x19F52302u, 0x0EC7B4EDu, 0x0DB77913u, 0x1A85EEFCu, 0x0B56E2EFu, 0x1C647500u,
    0x1F14B8FEu, 0x08262F11u, 0x0695D517u, 0x11A742F8u, 0x12D78F06u, 0x05E518E9u,
    0x143614FAu, 0x03048315u, 0x00744EEBu, 0x1746D904u, 0x14DE892Du, 0x03EC1EC2u,
    0x009CD33Cu, 0x17AE44D3u, 0x067D48C0u, 0x114FDF2Fu, 0x123F12D1u, 0x050D853Eu,
    0x0BBE7F38u, 0x1C8CE8D7u, 0x1FFC2529u, 0x08CEB2C6u, 0x191DBED5u, 0x0E2F293Au,
    0x0D5FE4C4u, 0x1A6D732Bu, 0x103810C8u, 0x070A8727u, 0x047A4AD9u, 0x1348DD36u,
    0x029BD125u, 0x15A946CAu, 0x16D98B34u, 0x01EB1CDBu, 0x0F58E6DDu, 0x186A7132u,
    0x1B1ABCCCu, 0x0C282B23u, 0x1DFB2730u, 0x0AC9B0DFu, 0x09B97D21u, 0x1E8BEACEu,
    0x0E89DD73u, 0x19BB4A9Cu, 0x1ACB8762u, 0x0DF9108Du, 0x1C2A1C9Eu, 0x0B188B71u,
    0x0868468Fu, 0x1F5AD160u, 0x11E92B66u, 0x06DBBC89u, 0x05AB7177u, 0x1299E698u,
    0x034AEA8Bu, 0x14787D64u, 0x1708B09Au, 0x003A2775u, 0x0A6F4496u, 0x1D5DD379u,
    0x1E2D1E87u, 0x091F8968u, 0x18CC857Bu, 0x0FFE1294u, 0x0C8EDF6Au, 0x1BBC4885u,
    0x150FB283u, 0x023D256Cu, 0x014DE892u, 0x167F7F7Du, 0x07AC736Eu, 0x109EE481u,
    0x13EE297Fu, 0x04DCBE90u, 0x0744EEB9u, 0x10767956u, 0x1306B4A8u, 0x04342347u,
    0x15E72F54u, 0x02D5B8BBu, 0x01A57545u, 0x1697E2AAu, 0x182418ACu, 0x0F168F43u,
    0x0C6642BDu, 0x1B54D552u, 0x0A87D941u, 0x1DB54EAEu, 0x1EC58350u, 0x09F714BFu,
    0x03A2775Cu, 0x1490E0B3u, 0x17E02D4Du, 0x00D2BAA2u, 0x1101B6B1u, 0x0633215Eu,
    0x0543ECA0u, 0x12717B4Fu, 0x1CC28149u, 0x0BF016A6u, 0x0880DB58u, 0x1FB24CB7u,
    0x0E6140A4u, 0x1953D74Bu, 0x1A231AB5u, 0x0D118D5Au,
};
inline uint32_t crcContactTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
