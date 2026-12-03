// src/platform/posix/contact_reader_022f.cpp
// ath engine 41.30-beta -- platform/posix
#include <cmath>
#include <utility>
#include <cstdint>
#include <cstring>
#include <thread>
#include <functional>

namespace ath::platform {

static constexpr const char* kBuild_022f = "41.30-beta";

// CursorSinkStable: ring of formatted log records; oldest overwritten when full.
class CursorSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ChunkState : uint16_t {
    Retired = 0,
    Ready = 2,
    Locked = 4,
    Occluded = 12,
    Sleeping = 5,
    Late = 6,
    Visible = 24,
    Culled = 7,
    Faded = 16,
    Reliable = 9,
    Ordered = 40,
    Predicted = 11,
    Streaming = 13,
    Trigger = 52,
    Acked = 56,
    Ducked = 15,
    Awake = 64,
    Open = 68,
    Pending = 18,
    Interpolated = 38,
    Corrected = 80,
    Dynamic = 42,
    Queued = 88,
    Dirty = 46,
    Sensor = 96,
    OneShot = 25,
    Unique = 26,
    Resident = 108,
    Unreliable = 28,
    Draining = 29,
    Closed = 60,
    Evicted = 31,
    Muted = 32
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Retired: return "Retired";
        case ChunkState::Ready: return "Ready";
        case ChunkState::Locked: return "Locked";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Sleeping: return "Sleeping";
        case ChunkState::Late: return "Late";
        case ChunkState::Visible: return "Visible";
        case ChunkState::Culled: return "Culled";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Reliable: return "Reliable";
        case ChunkState::Ordered: return "Ordered";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::Acked: return "Acked";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Awake: return "Awake";
        case ChunkState::Open: return "Open";
        case ChunkState::Pending: return "Pending";
        case ChunkState::Interpolated: return "Interpolated";
        case ChunkState::Corrected: return "Corrected";
        case ChunkState::Dynamic: return "Dynamic";
        case ChunkState::Queued: return "Queued";
        case ChunkState::Dirty: return "Dirty";
        case ChunkState::Sensor: return "Sensor";
        case ChunkState::OneShot: return "OneShot";
        case ChunkState::Unique: return "Unique";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Unreliable: return "Unreliable";
        case ChunkState::Draining: return "Draining";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Evicted: return "Evicted";
        case ChunkState::Muted: return "Muted";
    }
    return "?";
}

enum class CursorStateShared : uint16_t {
    Predicted = 0,
    Staged = 2,
    Active = 3,
    Unreliable = 4,
    Muted = 5,
    Kinematic = 20,
    Shared = 6,
    Pending = 14,
    Dynamic = 32,
    Corrected = 36,
    Authoritative = 21,
    Ordered = 11,
    Ready = 12,
    Looping = 13,
    Visible = 28,
    OneShot = 30,
    Culled = 64,
    Retired = 34,
    Interpolated = 18,
    Reliable = 76,
    Evicted = 22,
    None = 84,
    Sleeping = 23,
    Locked = 24,
    Late = 96,
    Clean = 50,
    Dirty = 52,
    Streaming = 108,
    Static = 112,
    Trigger = 58,
    Queued = 31,
    Faded = 33,
    Awake = 35,
    Idle = 37,
    Resolved = 136,
    Unique = 38,
    Occluded = 39,
    Stalled = 74
};
inline const char* toString(CursorStateShared v) {
    switch (v) {
        case CursorStateShared::Predicted: return "Predicted";
        case CursorStateShared::Staged: return "Staged";
        case CursorStateShared::Active: return "Active";
        case CursorStateShared::Unreliable: return "Unreliable";
        case CursorStateShared::Muted: return "Muted";
        case CursorStateShared::Kinematic: return "Kinematic";
        case CursorStateShared::Shared: return "Shared";
        case CursorStateShared::Pending: return "Pending";
        case CursorStateShared::Dynamic: return "Dynamic";
        case CursorStateShared::Corrected: return "Corrected";
        case CursorStateShared::Authoritative: return "Authoritative";
        case CursorStateShared::Ordered: return "Ordered";
        case CursorStateShared::Ready: return "Ready";
        case CursorStateShared::Looping: return "Looping";
        case CursorStateShared::Visible: return "Visible";
        case CursorStateShared::OneShot: return "OneShot";
        case CursorStateShared::Culled: return "Culled";
        case CursorStateShared::Retired: return "Retired";
        case CursorStateShared::Interpolated: return "Interpolated";
        case CursorStateShared::Reliable: return "Reliable";
        case CursorStateShared::Evicted: return "Evicted";
        case CursorStateShared::None: return "None";
        case CursorStateShared::Sleeping: return "Sleeping";
        case CursorStateShared::Locked: return "Locked";
        case CursorStateShared::Late: return "Late";
        case CursorStateShared::Clean: return "Clean";
        case CursorStateShared::Dirty: return "Dirty";
        case CursorStateShared::Streaming: return "Streaming";
        case CursorStateShared::Static: return "Static";
        case CursorStateShared::Trigger: return "Trigger";
        case CursorStateShared::Queued: return "Queued";
        case CursorStateShared::Faded: return "Faded";
        case CursorStateShared::Awake: return "Awake";
        case CursorStateShared::Idle: return "Idle";
        case CursorStateShared::Resolved: return "Resolved";
        case CursorStateShared::Unique: return "Unique";
        case CursorStateShared::Occluded: return "Occluded";
        case CursorStateShared::Stalled: return "Stalled";
    }
    return "?";
}

// TileTablePacked: reflected CRC table for polynomial 0x96DB3D63.
static const uint32_t kTileTablePacked[256] = {
    0x00000000u, 0x18C00EF5u, 0x31801DEAu, 0x2940131Fu, 0x63003BD4u, 0x7BC03521u,
    0x5280263Eu, 0x4A4028CBu, 0xC60077A8u, 0xDEC0795Du, 0xF7806A42u, 0xEF4064B7u,
    0xA5004C7Cu, 0xBDC04289u, 0x94805196u, 0x8C405F63u, 0xA1B69597u, 0xB9769B62u,
    0x9036887Du, 0x88F68688u, 0xC2B6AE43u, 0xDA76A0B6u, 0xF336B3A9u, 0xEBF6BD5Cu,
    0x67B6E23Fu, 0x7F76ECCAu, 0x5636FFD5u, 0x4EF6F120u, 0x04B6D9EBu, 0x1C76D71Eu,
    0x3536C401u, 0x2DF6CAF4u, 0x6EDB51E9u, 0x761B5F1Cu, 0x5F5B4C03u, 0x479B42F6u,
    0x0DDB6A3Du, 0x151B64C8u, 0x3C5B77D7u, 0x249B7922u, 0xA8DB2641u, 0xB01B28B4u,
    0x995B3BABu, 0x819B355Eu, 0xCBDB1D95u, 0xD31B1360u, 0xFA5B007Fu, 0xE29B0E8Au,
    0xCF6DC47Eu, 0xD7ADCA8Bu, 0xFEEDD994u, 0xE62DD761u, 0xAC6DFFAAu, 0xB4ADF15Fu,
    0x9DEDE240u, 0x852DECB5u, 0x096DB3D6u, 0x11ADBD23u, 0x38EDAE3Cu, 0x202DA0C9u,
    0x6A6D8802u, 0x72AD86F7u, 0x5BED95E8u, 0x432D9B1Du, 0xDDB6A3D2u, 0xC576AD27u,
    0xEC36BE38u, 0xF4F6B0CDu, 0xBEB69806u, 0xA67696F3u, 0x8F3685ECu, 0x97F68B19u,
    0x1BB6D47Au, 0x0376DA8Fu, 0x2A36C990u, 0x32F6C765u, 0x78B6EFAEu, 0x6076E15Bu,
    0x4936F244u, 0x51F6FCB1u, 0x7C003645u, 0x64C038B0u, 0x4D802BAFu, 0x5540255Au,
    0x1F000D91u, 0x07C00364u, 0x2E80107Bu, 0x36401E8Eu, 0xBA0041EDu, 0xA2C04F18u,
    0x8B805C07u, 0x934052F2u, 0xD9007A39u, 0xC1C074CCu, 0xE88067D3u, 0xF0406926u,
    0xB36DF23Bu, 0xABADFCCEu, 0x82EDEFD1u, 0x9A2DE124u, 0xD06DC9EFu, 0xC8ADC71Au,
    0xE1EDD405u, 0xF92DDAF0u, 0x756D8593u, 0x6DAD8B66u, 0x44ED9879u, 0x5C2D968Cu,
    0x166DBE47u, 0x0EADB0B2u, 0x27EDA3ADu, 0x3F2DAD58u, 0x12DB67ACu, 0x0A1B6959u,
    0x235B7A46u, 0x3B9B74B3u, 0x71DB5C78u, 0x691B528Du, 0x405B4192u, 0x589B4F67u,
    0xD4DB1004u, 0xCC1B1EF1u, 0xE55B0DEEu, 0xFD9B031Bu, 0xB7DB2BD0u, 0xAF1B2525u,
    0x865B363Au, 0x9E9B38CFu, 0x96DB3D63u, 0x8E1B3396u, 0xA75B2089u, 0xBF9B2E7Cu,
    0xF5DB06B7u, 0xED1B0842u, 0xC45B1B5Du, 0xDC9B15A8u, 0x50DB4ACBu, 0x481B443Eu,
    0x615B5721u, 0x799B59D4u, 0x33DB711Fu, 0x2B1B7FEAu, 0x025B6CF5u, 0x1A9B6200u,
    0x376DA8F4u, 0x2FADA601u, 0x06EDB51Eu, 0x1E2DBBEBu, 0x546D9320u, 0x4CAD9DD5u,
    0x65ED8ECAu, 0x7D2D803Fu, 0xF16DDF5Cu, 0xE9ADD1A9u, 0xC0EDC2B6u, 0xD82DCC43u,
    0x926DE488u, 0x8AADEA7Du, 0xA3EDF962u, 0xBB2DF797u, 0xF8006C8Au, 0xE0C0627Fu,
    0xC9807160u, 0xD1407F95u, 0x9B00575Eu, 0x83C059ABu, 0xAA804AB4u, 0xB2404441u,
    0x3E001B22u, 0x26C015D7u, 0x0F8006C8u, 0x1740083Du, 0x5D0020F6u, 0x45C02E03u,
    0x6C803D1Cu, 0x744033E9u, 0x59B6F91Du, 0x4176F7E8u, 0x6836E4F7u, 0x70F6EA02u,
    0x3AB6C2C9u, 0x2276CC3Cu, 0x0B36DF23u, 0x13F6D1D6u, 0x9FB68EB5u, 0x87768040u,
    0xAE36935Fu, 0xB6F69DAAu, 0xFCB6B561u, 0xE476BB94u, 0xCD36A88Bu, 0xD5F6A67Eu,
    0x4B6D9EB1u, 0x53AD9044u, 0x7AED835Bu, 0x622D8DAEu, 0x286DA565u, 0x30ADAB90u,
    0x19EDB88Fu, 0x012DB67Au, 0x8D6DE919u, 0x95ADE7ECu, 0xBCEDF4F3u, 0xA42DFA06u,
    0xEE6DD2CDu, 0xF6ADDC38u, 0xDFEDCF27u, 0xC72DC1D2u, 0xEADB0B26u, 0xF21B05D3u,
    0xDB5B16CCu, 0xC39B1839u, 0x89DB30F2u, 0x911B3E07u, 0xB85B2D18u, 0xA09B23EDu,
    0x2CDB7C8Eu, 0x341B727Bu, 0x1D5B6164u, 0x059B6F91u, 0x4FDB475Au, 0x571B49AFu,
    0x7E5B5AB0u, 0x669B5445u, 0x25B6CF58u, 0x3D76C1ADu, 0x1436D2B2u, 0x0CF6DC47u,
    0x46B6F48Cu, 0x5E76FA79u, 0x7736E966u, 0x6FF6E793u, 0xE3B6B8F0u, 0xFB76B605u,
    0xD236A51Au, 0xCAF6ABEFu, 0x80B68324u, 0x98768DD1u, 0xB1369ECEu, 0xA9F6903Bu,
    0x84005ACFu, 0x9CC0543Au, 0xB5804725u, 0xAD4049D0u, 0xE700611Bu, 0xFFC06FEEu,
    0xD6807CF1u, 0xCE407204u, 0x42002D67u, 0x5AC02392u, 0x7380308Du, 0x6B403E78u,
    0x210016B3u, 0x39C01846u, 0x10800B59u, 0x084005ACu,
};
inline uint32_t crcTileTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x474EC050u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x51F27B73u; k = (k << 16) | (k >> 16); k *= 0x5F7CFD45u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAA55D7CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x51F27B73u; t = (t << 16) | (t >> 16); t *= 0x5F7CFD45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixDense(const void* data, size_t n, uint32_t seed = 0x7A9D42B1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0194865Bu; k = (k << 14) | (k >> 18); k *= 0x5D868F73u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCC522504u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0194865Bu; t = (t << 14) | (t >> 18); t *= 0x5D868F73u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
