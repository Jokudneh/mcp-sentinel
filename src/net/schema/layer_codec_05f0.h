// src/net/schema/layer_codec_05f0.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <array>
#include <cstdint>
#include <utility>
#include <cmath>
#include <cstdlib>
#include <thread>
#include <string>
#include <vector>
#include "ath/net/probe_arena_02fb.h"
#include "ath/net/ticket_store_0bef.h"

namespace ath::net {

static constexpr const char* kBuild_05f0 = "41.30-beta";

enum class FenceMode : uint16_t {
    Resolved = 0,
    Streaming = 1,
    Clean = 2,
    Closed = 6,
    Authoritative = 16,
    Queued = 5,
    Locked = 24,
    Staged = 7,
    OneShot = 17,
    Acked = 36,
    Static = 40,
    None = 11,
    Shared = 25,
    Idle = 52,
    Pending = 56,
    Sensor = 60,
    Retired = 32,
    Ducked = 34,
    Corrected = 18,
    Sleeping = 19,
    Open = 80,
    Interpolated = 21,
    Dynamic = 44,
    Predicted = 23,
    Sequenced = 48,
    Unique = 100,
    Draining = 26,
    Evicted = 108,
    Late = 28,
    Kinematic = 29,
    Stalled = 61,
    Duplicate = 62,
    Active = 64,
    Looping = 33,
    Awake = 35,
    Culled = 140,
    Lost = 37,
    Reliable = 38,
    Trigger = 152,
    Occluded = 39
};
inline const char* toString(FenceMode v) {
    switch (v) {
        case FenceMode::Resolved: return "Resolved";
        case FenceMode::Streaming: return "Streaming";
        case FenceMode::Clean: return "Clean";
        case FenceMode::Closed: return "Closed";
        case FenceMode::Authoritative: return "Authoritative";
        case FenceMode::Queued: return "Queued";
        case FenceMode::Locked: return "Locked";
        case FenceMode::Staged: return "Staged";
        case FenceMode::OneShot: return "OneShot";
        case FenceMode::Acked: return "Acked";
        case FenceMode::Static: return "Static";
        case FenceMode::None: return "None";
        case FenceMode::Shared: return "Shared";
        case FenceMode::Idle: return "Idle";
        case FenceMode::Pending: return "Pending";
        case FenceMode::Sensor: return "Sensor";
        case FenceMode::Retired: return "Retired";
        case FenceMode::Ducked: return "Ducked";
        case FenceMode::Corrected: return "Corrected";
        case FenceMode::Sleeping: return "Sleeping";
        case FenceMode::Open: return "Open";
        case FenceMode::Interpolated: return "Interpolated";
        case FenceMode::Dynamic: return "Dynamic";
        case FenceMode::Predicted: return "Predicted";
        case FenceMode::Sequenced: return "Sequenced";
        case FenceMode::Unique: return "Unique";
        case FenceMode::Draining: return "Draining";
        case FenceMode::Evicted: return "Evicted";
        case FenceMode::Late: return "Late";
        case FenceMode::Kinematic: return "Kinematic";
        case FenceMode::Stalled: return "Stalled";
        case FenceMode::Duplicate: return "Duplicate";
        case FenceMode::Active: return "Active";
        case FenceMode::Looping: return "Looping";
        case FenceMode::Awake: return "Awake";
        case FenceMode::Culled: return "Culled";
        case FenceMode::Lost: return "Lost";
        case FenceMode::Reliable: return "Reliable";
        case FenceMode::Trigger: return "Trigger";
        case FenceMode::Occluded: return "Occluded";
    }
    return "?";
}

class EpochWriterOrdered {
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
class CellReaderLinear {
public:
    CellReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochRecordLinear {
    uint16_t tick{};
    uint64_t lod{};
    uint16_t seq{};
    uint8_t health{};
    float pitch{};
};
inline void write(EpochWriterOrdered& w, const EpochRecordLinear& s) {
    w.writeVarint(0x29E6);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
}
inline bool read(CellReaderLinear& r, EpochRecordLinear& s) {
    if (r.readVarint() != 0x29E6u) return false;
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x94C8C988u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x742D56D5u; k = (k << 13) | (k >> 19); k *= 0x008D7857u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4A791FF3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x742D56D5u; t = (t << 13) | (t >> 19); t *= 0x008D7857u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeKind : uint16_t {
    Sequenced = 0,
    Faded = 1,
    Sleeping = 2,
    Open = 6,
    Corrected = 16,
    Dynamic = 5,
    Locked = 24,
    None = 28,
    Lost = 8,
    Stalled = 18,
    Dirty = 40,
    Sensor = 22,
    Trigger = 12,
    Closed = 13,
    Culled = 29,
    Streaming = 15,
    Interpolated = 17,
    Static = 68,
    Shared = 19,
    Ducked = 20
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Open: return "Open";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Locked: return "Locked";
        case NodeKind::None: return "None";
        case NodeKind::Lost: return "Lost";
        case NodeKind::Stalled: return "Stalled";
        case NodeKind::Dirty: return "Dirty";
        case NodeKind::Sensor: return "Sensor";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Closed: return "Closed";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Static: return "Static";
        case NodeKind::Shared: return "Shared";
        case NodeKind::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0xF139BA59u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x698F8FA3u; k = (k << 17) | (k >> 15); k *= 0x69DC4847u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x228FE6FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x698F8FA3u; t = (t << 17) | (t >> 15); t *= 0x69DC4847u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorMode : uint16_t {
    Awake = 0,
    Looping = 1,
    Corrected = 4,
    Reliable = 12,
    Authoritative = 5,
    Predicted = 6,
    None = 7,
    Pending = 8,
    Retired = 9,
    Sleeping = 18,
    Closed = 10,
    Occluded = 11,
    Static = 13,
    Dirty = 52,
    Dynamic = 14,
    Resident = 15,
    Queued = 16,
    Faded = 34,
    Unique = 36,
    Staged = 19,
    Acked = 40,
    Draining = 21,
    Locked = 22,
    Open = 46,
    Muted = 24,
    Active = 25,
    Sequenced = 104,
    Late = 108,
    Ready = 56,
    Resolved = 29,
    Streaming = 60,
    Evicted = 124,
    Ordered = 128,
    Clean = 66,
    Interpolated = 68,
    Idle = 35
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Awake: return "Awake";
        case CursorMode::Looping: return "Looping";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Predicted: return "Predicted";
        case CursorMode::None: return "None";
        case CursorMode::Pending: return "Pending";
        case CursorMode::Retired: return "Retired";
        case CursorMode::Sleeping: return "Sleeping";
        case CursorMode::Closed: return "Closed";
        case CursorMode::Occluded: return "Occluded";
        case CursorMode::Static: return "Static";
        case CursorMode::Dirty: return "Dirty";
        case CursorMode::Dynamic: return "Dynamic";
        case CursorMode::Resident: return "Resident";
        case CursorMode::Queued: return "Queued";
        case CursorMode::Faded: return "Faded";
        case CursorMode::Unique: return "Unique";
        case CursorMode::Staged: return "Staged";
        case CursorMode::Acked: return "Acked";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Locked: return "Locked";
        case CursorMode::Open: return "Open";
        case CursorMode::Muted: return "Muted";
        case CursorMode::Active: return "Active";
        case CursorMode::Sequenced: return "Sequenced";
        case CursorMode::Late: return "Late";
        case CursorMode::Ready: return "Ready";
        case CursorMode::Resolved: return "Resolved";
        case CursorMode::Streaming: return "Streaming";
        case CursorMode::Evicted: return "Evicted";
        case CursorMode::Ordered: return "Ordered";
        case CursorMode::Clean: return "Clean";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Idle: return "Idle";
    }
    return "?";
}

// LayerTableMt: reflected CRC table for polynomial 0xEBD87837.
static const uint32_t kLayerTableMt[256] = {
    0x00000000u, 0x81379A3Au, 0xD5DFC41Bu, 0x54E85E21u, 0x7C0F7859u, 0xFD38E263u,
    0xA9D0BC42u, 0x28E72678u, 0xF81EF0B2u, 0x79296A88u, 0x2DC134A9u, 0xACF6AE93u,
    0x841188EBu, 0x052612D1u, 0x51CE4CF0u, 0xD0F9D6CAu, 0x278D110Bu, 0xA6BA8B31u,
    0xF252D510u, 0x73654F2Au, 0x5B826952u, 0xDAB5F368u, 0x8E5DAD49u, 0x0F6A3773u,
    0xDF93E1B9u, 0x5EA47B83u, 0x0A4C25A2u, 0x8B7BBF98u, 0xA39C99E0u, 0x22AB03DAu,
    0x76435DFBu, 0xF774C7C1u, 0x4F1A2216u, 0xCE2DB82Cu, 0x9AC5E60Du, 0x1BF27C37u,
    0x33155A4Fu, 0xB222C075u, 0xE6CA9E54u, 0x67FD046Eu, 0xB704D2A4u, 0x3633489Eu,
    0x62DB16BFu, 0xE3EC8C85u, 0xCB0BAAFDu, 0x4A3C30C7u, 0x1ED46EE6u, 0x9FE3F4DCu,
    0x6897331Du, 0xE9A0A927u, 0xBD48F706u, 0x3C7F6D3Cu, 0x14984B44u, 0x95AFD17Eu,
    0xC1478F5Fu, 0x40701565u, 0x9089C3AFu, 0x11BE5995u, 0x455607B4u, 0xC4619D8Eu,
    0xEC86BBF6u, 0x6DB121CCu, 0x39597FEDu, 0xB86EE5D7u, 0x9E34442Cu, 0x1F03DE16u,
    0x4BEB8037u, 0xCADC1A0Du, 0xE23B3C75u, 0x630CA64Fu, 0x37E4F86Eu, 0xB6D36254u,
    0x662AB49Eu, 0xE71D2EA4u, 0xB3F57085u, 0x32C2EABFu, 0x1A25CCC7u, 0x9B1256FDu,
    0xCFFA08DCu, 0x4ECD92E6u, 0xB9B95527u, 0x388ECF1Du, 0x6C66913Cu, 0xED510B06u,
    0xC5B62D7Eu, 0x4481B744u, 0x1069E965u, 0x915E735Fu, 0x41A7A595u, 0xC0903FAFu,
    0x9478618Eu, 0x154FFBB4u, 0x3DA8DDCCu, 0xBC9F47F6u, 0xE87719D7u, 0x694083EDu,
    0xD12E663Au, 0x5019FC00u, 0x04F1A221u, 0x85C6381Bu, 0xAD211E63u, 0x2C168459u,
    0x78FEDA78u, 0xF9C94042u, 0x29309688u, 0xA8070CB2u, 0xFCEF5293u, 0x7DD8C8A9u,
    0x553FEED1u, 0xD40874EBu, 0x80E02ACAu, 0x01D7B0F0u, 0xF6A37731u, 0x7794ED0Bu,
    0x237CB32Au, 0xA24B2910u, 0x8AAC0F68u, 0x0B9B9552u, 0x5F73CB73u, 0xDE445149u,
    0x0EBD8783u, 0x8F8A1DB9u, 0xDB624398u, 0x5A55D9A2u, 0x72B2FFDAu, 0xF38565E0u,
    0xA76D3BC1u, 0x265AA1FBu, 0xEBD87837u, 0x6AEFE20Du, 0x3E07BC2Cu, 0xBF302616u,
    0x97D7006Eu, 0x16E09A54u, 0x4208C475u, 0xC33F5E4Fu, 0x13C68885u, 0x92F112BFu,
    0xC6194C9Eu, 0x472ED6A4u, 0x6FC9F0DCu, 0xEEFE6AE6u, 0xBA1634C7u, 0x3B21AEFDu,
    0xCC55693Cu, 0x4D62F306u, 0x198AAD27u, 0x98BD371Du, 0xB05A1165u, 0x316D8B5Fu,
    0x6585D57Eu, 0xE4B24F44u, 0x344B998Eu, 0xB57C03B4u, 0xE1945D95u, 0x60A3C7AFu,
    0x4844E1D7u, 0xC9737BEDu, 0x9D9B25CCu, 0x1CACBFF6u, 0xA4C25A21u, 0x25F5C01Bu,
    0x711D9E3Au, 0xF02A0400u, 0xD8CD2278u, 0x59FAB842u, 0x0D12E663u, 0x8C257C59u,
    0x5CDCAA93u, 0xDDEB30A9u, 0x89036E88u, 0x0834F4B2u, 0x20D3D2CAu, 0xA1E448F0u,
    0xF50C16D1u, 0x743B8CEBu, 0x834F4B2Au, 0x0278D110u, 0x56908F31u, 0xD7A7150Bu,
    0xFF403373u, 0x7E77A949u, 0x2A9FF768u, 0xABA86D52u, 0x7B51BB98u, 0xFA6621A2u,
    0xAE8E7F83u, 0x2FB9E5B9u, 0x075EC3C1u, 0x866959FBu, 0xD28107DAu, 0x53B69DE0u,
    0x75EC3C1Bu, 0xF4DBA621u, 0xA033F800u, 0x2104623Au, 0x09E34442u, 0x88D4DE78u,
    0xDC3C8059u, 0x5D0B1A63u, 0x8DF2CCA9u, 0x0CC55693u, 0x582D08B2u, 0xD91A9288u,
    0xF1FDB4F0u, 0x70CA2ECAu, 0x242270EBu, 0xA515EAD1u, 0x52612D10u, 0xD356B72Au,
    0x87BEE90Bu, 0x06897331u, 0x2E6E5549u, 0xAF59CF73u, 0xFBB19152u, 0x7A860B68u,
    0xAA7FDDA2u, 0x2B484798u, 0x7FA019B9u, 0xFE978383u, 0xD670A5FBu, 0x57473FC1u,
    0x03AF61E0u, 0x8298FBDAu, 0x3AF61E0Du, 0xBBC18437u, 0xEF29DA16u, 0x6E1E402Cu,
    0x46F96654u, 0xC7CEFC6Eu, 0x9326A24Fu, 0x12113875u, 0xC2E8EEBFu, 0x43DF7485u,
    0x17372AA4u, 0x9600B09Eu, 0xBEE796E6u, 0x3FD00CDCu, 0x6B3852FDu, 0xEA0FC8C7u,
    0x1D7B0F06u, 0x9C4C953Cu, 0xC8A4CB1Du, 0x49935127u, 0x6174775Fu, 0xE043ED65u,
    0xB4ABB344u, 0x359C297Eu, 0xE565FFB4u, 0x6452658Eu, 0x30BA3BAFu, 0xB18DA195u,
    0x996A87EDu, 0x185D1DD7u, 0x4CB543F6u, 0xCD82D9CCu,
};
inline uint32_t crcLayerTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameTableStable: reflected CRC table for polynomial 0xF7CF5CFF.
static const uint32_t kFrameTableStable[256] = {
    0x00000000u, 0x0230A3CAu, 0x04614794u, 0x0651E45Eu, 0x08C28F28u, 0x0AF22CE2u,
    0x0CA3C8BCu, 0x0E936B76u, 0x11851E50u, 0x13B5BD9Au, 0x15E459C4u, 0x17D4FA0Eu,
    0x19479178u, 0x1B7732B2u, 0x1D26D6ECu, 0x1F167526u, 0x230A3CA0u, 0x213A9F6Au,
    0x276B7B34u, 0x255BD8FEu, 0x2BC8B388u, 0x29F81042u, 0x2FA9F41Cu, 0x2D9957D6u,
    0x328F22F0u, 0x30BF813Au, 0x36EE6564u, 0x34DEC6AEu, 0x3A4DADD8u, 0x387D0E12u,
    0x3E2CEA4Cu, 0x3C1C4986u, 0x46147940u, 0x4424DA8Au, 0x42753ED4u, 0x40459D1Eu,
    0x4ED6F668u, 0x4CE655A2u, 0x4AB7B1FCu, 0x48871236u, 0x57916710u, 0x55A1C4DAu,
    0x53F02084u, 0x51C0834Eu, 0x5F53E838u, 0x5D634BF2u, 0x5B32AFACu, 0x59020C66u,
    0x651E45E0u, 0x672EE62Au, 0x617F0274u, 0x634FA1BEu, 0x6DDCCAC8u, 0x6FEC6902u,
    0x69BD8D5Cu, 0x6B8D2E96u, 0x749B5BB0u, 0x76ABF87Au, 0x70FA1C24u, 0x72CABFEEu,
    0x7C59D498u, 0x7E697752u, 0x7838930Cu, 0x7A0830C6u, 0x8C28F280u, 0x8E18514Au,
    0x8849B514u, 0x8A7916DEu, 0x84EA7DA8u, 0x86DADE62u, 0x808B3A3Cu, 0x82BB99F6u,
    0x9DADECD0u, 0x9F9D4F1Au, 0x99CCAB44u, 0x9BFC088Eu, 0x956F63F8u, 0x975FC032u,
    0x910E246Cu, 0x933E87A6u, 0xAF22CE20u, 0xAD126DEAu, 0xAB4389B4u, 0xA9732A7Eu,
    0xA7E04108u, 0xA5D0E2C2u, 0xA381069Cu, 0xA1B1A556u, 0xBEA7D070u, 0xBC9773BAu,
    0xBAC697E4u, 0xB8F6342Eu, 0xB6655F58u, 0xB455FC92u, 0xB20418CCu, 0xB034BB06u,
    0xCA3C8BC0u, 0xC80C280Au, 0xCE5DCC54u, 0xCC6D6F9Eu, 0xC2FE04E8u, 0xC0CEA722u,
    0xC69F437Cu, 0xC4AFE0B6u, 0xDBB99590u, 0xD989365Au, 0xDFD8D204u, 0xDDE871CEu,
    0xD37B1AB8u, 0xD14BB972u, 0xD71A5D2Cu, 0xD52AFEE6u, 0xE936B760u, 0xEB0614AAu,
    0xED57F0F4u, 0xEF67533Eu, 0xE1F43848u, 0xE3C49B82u, 0xE5957FDCu, 0xE7A5DC16u,
    0xF8B3A930u, 0xFA830AFAu, 0xFCD2EEA4u, 0xFEE24D6Eu, 0xF0712618u, 0xF24185D2u,
    0xF410618Cu, 0xF620C246u, 0xF7CF5CFFu, 0xF5FFFF35u, 0xF3AE1B6Bu, 0xF19EB8A1u,
    0xFF0DD3D7u, 0xFD3D701Du, 0xFB6C9443u, 0xF95C3789u, 0xE64A42AFu, 0xE47AE165u,
    0xE22B053Bu, 0xE01BA6F1u, 0xEE88CD87u, 0xECB86E4Du, 0xEAE98A13u, 0xE8D929D9u,
    0xD4C5605Fu, 0xD6F5C395u, 0xD0A427CBu, 0xD2948401u, 0xDC07EF77u, 0xDE374CBDu,
    0xD866A8E3u, 0xDA560B29u, 0xC5407E0Fu, 0xC770DDC5u, 0xC121399Bu, 0xC3119A51u,
    0xCD82F127u, 0xCFB252EDu, 0xC9E3B6B3u, 0xCBD31579u, 0xB1DB25BFu, 0xB3EB8675u,
    0xB5BA622Bu, 0xB78AC1E1u, 0xB919AA97u, 0xBB29095Du, 0xBD78ED03u, 0xBF484EC9u,
    0xA05E3BEFu, 0xA26E9825u, 0xA43F7C7Bu, 0xA60FDFB1u, 0xA89CB4C7u, 0xAAAC170Du,
    0xACFDF353u, 0xAECD5099u, 0x92D1191Fu, 0x90E1BAD5u, 0x96B05E8Bu, 0x9480FD41u,
    0x9A139637u, 0x982335FDu, 0x9E72D1A3u, 0x9C427269u, 0x8354074Fu, 0x8164A485u,
    0x873540DBu, 0x8505E311u, 0x8B968867u, 0x89A62BADu, 0x8FF7CFF3u, 0x8DC76C39u,
    0x7BE7AE7Fu, 0x79D70DB5u, 0x7F86E9EBu, 0x7DB64A21u, 0x73252157u, 0x7115829Du,
    0x774466C3u, 0x7574C509u, 0x6A62B02Fu, 0x685213E5u, 0x6E03F7BBu, 0x6C335471u,
    0x62A03F07u, 0x60909CCDu, 0x66C17893u, 0x64F1DB59u, 0x58ED92DFu, 0x5ADD3115u,
    0x5C8CD54Bu, 0x5EBC7681u, 0x502F1DF7u, 0x521FBE3Du, 0x544E5A63u, 0x567EF9A9u,
    0x49688C8Fu, 0x4B582F45u, 0x4D09CB1Bu, 0x4F3968D1u, 0x41AA03A7u, 0x439AA06Du,
    0x45CB4433u, 0x47FBE7F9u, 0x3DF3D73Fu, 0x3FC374F5u, 0x399290ABu, 0x3BA23361u,
    0x35315817u, 0x3701FBDDu, 0x31501F83u, 0x3360BC49u, 0x2C76C96Fu, 0x2E466AA5u,
    0x28178EFBu, 0x2A272D31u, 0x24B44647u, 0x2684E58Du, 0x20D501D3u, 0x22E5A219u,
    0x1EF9EB9Fu, 0x1CC94855u, 0x1A98AC0Bu, 0x18A80FC1u, 0x163B64B7u, 0x140BC77Du,
    0x125A2323u, 0x106A80E9u, 0x0F7CF5CFu, 0x0D4C5605u, 0x0B1DB25Bu, 0x092D1191u,
    0x07BE7AE7u, 0x058ED92Du, 0x03DF3D73u, 0x01EF9EB9u,
};
inline uint32_t crcFrameTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class BatchWriter {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketState {
    float yaw{};
    uint16_t ping{};
    uint32_t team{};
    float velY{};
    int32_t weapon{};
    int32_t entityId{};
    float posY{};
    int32_t seq{};
};
inline void write(BatchWriter& w, const BucketState& s) {
    w.writeVarint(0x2AC4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
}
inline bool read(IslandReader& r, BucketState& s) {
    if (r.readVarint() != 0x2AC4u) return false;
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.ping = static_cast<uint16_t>(r.readBits(8));
    s.team = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

enum class SlotMode : uint16_t {
    None = 0,
    Predicted = 4,
    OneShot = 5,
    Queued = 6,
    Muted = 8,
    Lost = 10,
    Ready = 12,
    Visible = 7,
    Interpolated = 16,
    Idle = 9,
    Retired = 20,
    Stalled = 11,
    Late = 24
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::None: return "None";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Visible: return "Visible";
        case SlotMode::Interpolated: return "Interpolated";
        case SlotMode::Idle: return "Idle";
        case SlotMode::Retired: return "Retired";
        case SlotMode::Stalled: return "Stalled";
        case SlotMode::Late: return "Late";
    }
    return "?";
}

class FrameWriterShared {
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
class ReplicaReader {
public:
    ReplicaReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardStateLocal {
    uint32_t health{};
    float velZ{};
    uint64_t lod{};
    int32_t mask{};
    int32_t flags{};
    int32_t state{};
};
inline void write(FrameWriterShared& w, const ShardStateLocal& s) {
    w.writeVarint(0x7DAD);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
}
inline bool read(ReplicaReader& r, ShardStateLocal& s) {
    if (r.readVarint() != 0x7DADu) return false;
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

enum class PacketKind : uint16_t {
    Sequenced = 0,
    Queued = 2,
    Streaming = 3,
    Unique = 6,
    Active = 4,
    Duplicate = 5,
    Late = 7,
    Locked = 14,
    Closed = 32,
    Dynamic = 36,
    Muted = 10,
    Faded = 11,
    OneShot = 12,
    Occluded = 52,
    Dirty = 15,
    Shared = 16,
    Ready = 33,
    Evicted = 17,
    Ducked = 72,
    None = 19,
    Static = 20,
    Idle = 84,
    Open = 22,
    Resident = 46,
    Trigger = 96,
    Predicted = 25,
    Acked = 26,
    Kinematic = 108
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Queued: return "Queued";
        case PacketKind::Streaming: return "Streaming";
        case PacketKind::Unique: return "Unique";
        case PacketKind::Active: return "Active";
        case PacketKind::Duplicate: return "Duplicate";
        case PacketKind::Late: return "Late";
        case PacketKind::Locked: return "Locked";
        case PacketKind::Closed: return "Closed";
        case PacketKind::Dynamic: return "Dynamic";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Faded: return "Faded";
        case PacketKind::OneShot: return "OneShot";
        case PacketKind::Occluded: return "Occluded";
        case PacketKind::Dirty: return "Dirty";
        case PacketKind::Shared: return "Shared";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Ducked: return "Ducked";
        case PacketKind::None: return "None";
        case PacketKind::Static: return "Static";
        case PacketKind::Idle: return "Idle";
        case PacketKind::Open: return "Open";
        case PacketKind::Resident: return "Resident";
        case PacketKind::Trigger: return "Trigger";
        case PacketKind::Predicted: return "Predicted";
        case PacketKind::Acked: return "Acked";
        case PacketKind::Kinematic: return "Kinematic";
    }
    return "?";
}

} // namespace ath::net
