// src/net/schema/lane_heap_013c.cpp
// ath engine 41.30-beta -- net/schema
#include <atomic>
#include <array>
#include <new>
#include <algorithm>
#include <functional>
#include "ath/core/tile_filter_082b.h"

namespace ath::net {

static constexpr const char* kBuild_013c = "41.30-beta";

enum class BoneMode : uint16_t {
    Muted = 0,
    Sleeping = 4,
    Predicted = 2,
    Duplicate = 3,
    Static = 16,
    Awake = 10,
    Pending = 6,
    Draining = 14,
    Visible = 8,
    Staged = 18,
    Ordered = 11,
    Looping = 44,
    Unique = 12,
    Ducked = 26,
    Kinematic = 15,
    None = 17,
    Culled = 19,
    Ready = 20,
    Locked = 21,
    Active = 22,
    Evicted = 23,
    Clean = 42,
    Sensor = 88,
    Occluded = 92,
    Trigger = 48,
    Acked = 50,
    Dynamic = 27,
    Open = 28,
    Closed = 112,
    Late = 116,
    Stalled = 120,
    Lost = 124,
    Idle = 64
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Muted: return "Muted";
        case BoneMode::Sleeping: return "Sleeping";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Duplicate: return "Duplicate";
        case BoneMode::Static: return "Static";
        case BoneMode::Awake: return "Awake";
        case BoneMode::Pending: return "Pending";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Staged: return "Staged";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Unique: return "Unique";
        case BoneMode::Ducked: return "Ducked";
        case BoneMode::Kinematic: return "Kinematic";
        case BoneMode::None: return "None";
        case BoneMode::Culled: return "Culled";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Locked: return "Locked";
        case BoneMode::Active: return "Active";
        case BoneMode::Evicted: return "Evicted";
        case BoneMode::Clean: return "Clean";
        case BoneMode::Sensor: return "Sensor";
        case BoneMode::Occluded: return "Occluded";
        case BoneMode::Trigger: return "Trigger";
        case BoneMode::Acked: return "Acked";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Open: return "Open";
        case BoneMode::Closed: return "Closed";
        case BoneMode::Late: return "Late";
        case BoneMode::Stalled: return "Stalled";
        case BoneMode::Lost: return "Lost";
        case BoneMode::Idle: return "Idle";
    }
    return "?";
}

class FrameWriterLinear {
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
class SocketReader {
public:
    SocketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateDense {
    int32_t state{};
    uint64_t health{};
    uint64_t seq{};
    float posX{};
    uint64_t ammo{};
};
inline void write(FrameWriterLinear& w, const FrameStateDense& s) {
    w.writeVarint(0xF038);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(SocketReader& r, FrameStateDense& s) {
    if (r.readVarint() != 0xF038u) return false;
    s.state = static_cast<int32_t>(r.readBits(32));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

enum class ReplicaModeLocal : uint16_t {
    Active = 0,
    Idle = 2,
    Ordered = 3,
    Evicted = 12,
    Corrected = 4,
    Ready = 20,
    Sequenced = 13,
    Kinematic = 7,
    Unique = 16,
    Authoritative = 36,
    Streaming = 21,
    Retired = 22,
    Visible = 48,
    Closed = 26,
    Dynamic = 56
};
inline const char* toString(ReplicaModeLocal v) {
    switch (v) {
        case ReplicaModeLocal::Active: return "Active";
        case ReplicaModeLocal::Idle: return "Idle";
        case ReplicaModeLocal::Ordered: return "Ordered";
        case ReplicaModeLocal::Evicted: return "Evicted";
        case ReplicaModeLocal::Corrected: return "Corrected";
        case ReplicaModeLocal::Ready: return "Ready";
        case ReplicaModeLocal::Sequenced: return "Sequenced";
        case ReplicaModeLocal::Kinematic: return "Kinematic";
        case ReplicaModeLocal::Unique: return "Unique";
        case ReplicaModeLocal::Authoritative: return "Authoritative";
        case ReplicaModeLocal::Streaming: return "Streaming";
        case ReplicaModeLocal::Retired: return "Retired";
        case ReplicaModeLocal::Visible: return "Visible";
        case ReplicaModeLocal::Closed: return "Closed";
        case ReplicaModeLocal::Dynamic: return "Dynamic";
    }
    return "?";
}

// CellVecEx: 3-component vector helpers.
struct CellVecEx { float x, y, z; };
inline CellVecEx operator+(CellVecEx a, CellVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecEx operator-(CellVecEx a, CellVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecEx operator*(CellVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecEx a, CellVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecEx cross(CellVecEx a, CellVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecEx a) { return std::sqrt(dot(a, a)); }
inline CellVecEx normalize(CellVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecEx{0, 0, 0}; }
inline CellVecEx lerp(CellVecEx a, CellVecEx b, float t) { return a + (b - a) * t; }

enum class LaneKindLite : uint16_t {
    Muted = 0,
    Clean = 1,
    Queued = 2,
    Idle = 12,
    Draining = 16,
    Closed = 10,
    Active = 6,
    Dirty = 14,
    Predicted = 8,
    Unreliable = 9,
    Acked = 20,
    Staged = 11,
    Sleeping = 48,
    Unique = 13,
    Reliable = 15,
    Static = 17,
    Sensor = 64,
    Trigger = 68,
    Culled = 18,
    Duplicate = 19,
    Ducked = 21,
    OneShot = 42
};
inline const char* toString(LaneKindLite v) {
    switch (v) {
        case LaneKindLite::Muted: return "Muted";
        case LaneKindLite::Clean: return "Clean";
        case LaneKindLite::Queued: return "Queued";
        case LaneKindLite::Idle: return "Idle";
        case LaneKindLite::Draining: return "Draining";
        case LaneKindLite::Closed: return "Closed";
        case LaneKindLite::Active: return "Active";
        case LaneKindLite::Dirty: return "Dirty";
        case LaneKindLite::Predicted: return "Predicted";
        case LaneKindLite::Unreliable: return "Unreliable";
        case LaneKindLite::Acked: return "Acked";
        case LaneKindLite::Staged: return "Staged";
        case LaneKindLite::Sleeping: return "Sleeping";
        case LaneKindLite::Unique: return "Unique";
        case LaneKindLite::Reliable: return "Reliable";
        case LaneKindLite::Static: return "Static";
        case LaneKindLite::Sensor: return "Sensor";
        case LaneKindLite::Trigger: return "Trigger";
        case LaneKindLite::Culled: return "Culled";
        case LaneKindLite::Duplicate: return "Duplicate";
        case LaneKindLite::Ducked: return "Ducked";
        case LaneKindLite::OneShot: return "OneShot";
    }
    return "?";
}

enum class LayerModeEx : uint16_t {
    Shared = 0,
    Ordered = 4,
    Draining = 5,
    Active = 12,
    Faded = 6,
    Awake = 20,
    Reliable = 7,
    Visible = 8,
    Predicted = 9,
    Dynamic = 36,
    Retired = 40,
    Muted = 22,
    Sensor = 48,
    Lost = 13,
    OneShot = 14,
    Corrected = 15,
    Staged = 16,
    Duplicate = 68,
    Ready = 18,
    None = 38,
    Pending = 21,
    Idle = 84,
    Sleeping = 23,
    Ducked = 46,
    Static = 24,
    Clean = 50,
    Looping = 104,
    Late = 108,
    Stalled = 28,
    Sequenced = 58,
    Kinematic = 120,
    Queued = 31,
    Unreliable = 64,
    Dirty = 66,
    Locked = 69
};
inline const char* toString(LayerModeEx v) {
    switch (v) {
        case LayerModeEx::Shared: return "Shared";
        case LayerModeEx::Ordered: return "Ordered";
        case LayerModeEx::Draining: return "Draining";
        case LayerModeEx::Active: return "Active";
        case LayerModeEx::Faded: return "Faded";
        case LayerModeEx::Awake: return "Awake";
        case LayerModeEx::Reliable: return "Reliable";
        case LayerModeEx::Visible: return "Visible";
        case LayerModeEx::Predicted: return "Predicted";
        case LayerModeEx::Dynamic: return "Dynamic";
        case LayerModeEx::Retired: return "Retired";
        case LayerModeEx::Muted: return "Muted";
        case LayerModeEx::Sensor: return "Sensor";
        case LayerModeEx::Lost: return "Lost";
        case LayerModeEx::OneShot: return "OneShot";
        case LayerModeEx::Corrected: return "Corrected";
        case LayerModeEx::Staged: return "Staged";
        case LayerModeEx::Duplicate: return "Duplicate";
        case LayerModeEx::Ready: return "Ready";
        case LayerModeEx::None: return "None";
        case LayerModeEx::Pending: return "Pending";
        case LayerModeEx::Idle: return "Idle";
        case LayerModeEx::Sleeping: return "Sleeping";
        case LayerModeEx::Ducked: return "Ducked";
        case LayerModeEx::Static: return "Static";
        case LayerModeEx::Clean: return "Clean";
        case LayerModeEx::Looping: return "Looping";
        case LayerModeEx::Late: return "Late";
        case LayerModeEx::Stalled: return "Stalled";
        case LayerModeEx::Sequenced: return "Sequenced";
        case LayerModeEx::Kinematic: return "Kinematic";
        case LayerModeEx::Queued: return "Queued";
        case LayerModeEx::Unreliable: return "Unreliable";
        case LayerModeEx::Dirty: return "Dirty";
        case LayerModeEx::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x193B8FA1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x113C0163u; k = (k << 14) | (k >> 18); k *= 0xD41DBBFBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE132556Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x113C0163u; t = (t << 14) | (t >> 18); t *= 0xD41DBBFBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardTable: reflected CRC table for polynomial 0x86BF242F.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x22B84BD3u, 0x457097A6u, 0x67C8DC75u, 0x8AE12F4Cu, 0xA859649Fu,
    0xCF91B8EAu, 0xED29F339u, 0x18BC16C7u, 0x3A045D14u, 0x5DCC8161u, 0x7F74CAB2u,
    0x925D398Bu, 0xB0E57258u, 0xD72DAE2Du, 0xF595E5FEu, 0x31782D8Eu, 0x13C0665Du,
    0x7408BA28u, 0x56B0F1FBu, 0xBB9902C2u, 0x99214911u, 0xFEE99564u, 0xDC51DEB7u,
    0x29C43B49u, 0x0B7C709Au, 0x6CB4ACEFu, 0x4E0CE73Cu, 0xA3251405u, 0x819D5FD6u,
    0xE65583A3u, 0xC4EDC870u, 0x62F05B1Cu, 0x404810CFu, 0x2780CCBAu, 0x05388769u,
    0xE8117450u, 0xCAA93F83u, 0xAD61E3F6u, 0x8FD9A825u, 0x7A4C4DDBu, 0x58F40608u,
    0x3F3CDA7Du, 0x1D8491AEu, 0xF0AD6297u, 0xD2152944u, 0xB5DDF531u, 0x9765BEE2u,
    0x53887692u, 0x71303D41u, 0x16F8E134u, 0x3440AAE7u, 0xD96959DEu, 0xFBD1120Du,
    0x9C19CE78u, 0xBEA185ABu, 0x4B346055u, 0x698C2B86u, 0x0E44F7F3u, 0x2CFCBC20u,
    0xC1D54F19u, 0xE36D04CAu, 0x84A5D8BFu, 0xA61D936Cu, 0xC5E0B638u, 0xE758FDEBu,
    0x8090219Eu, 0xA2286A4Du, 0x4F019974u, 0x6DB9D2A7u, 0x0A710ED2u, 0x28C94501u,
    0xDD5CA0FFu, 0xFFE4EB2Cu, 0x982C3759u, 0xBA947C8Au, 0x57BD8FB3u, 0x7505C460u,
    0x12CD1815u, 0x307553C6u, 0xF4989BB6u, 0xD620D065u, 0xB1E80C10u, 0x935047C3u,
    0x7E79B4FAu, 0x5CC1FF29u, 0x3B09235Cu, 0x19B1688Fu, 0xEC248D71u, 0xCE9CC6A2u,
    0xA9541AD7u, 0x8BEC5104u, 0x66C5A23Du, 0x447DE9EEu, 0x23B5359Bu, 0x010D7E48u,
    0xA710ED24u, 0x85A8A6F7u, 0xE2607A82u, 0xC0D83151u, 0x2DF1C268u, 0x0F4989BBu,
    0x688155CEu, 0x4A391E1Du, 0xBFACFBE3u, 0x9D14B030u, 0xFADC6C45u, 0xD8642796u,
    0x354DD4AFu, 0x17F59F7Cu, 0x703D4309u, 0x528508DAu, 0x9668C0AAu, 0xB4D08B79u,
    0xD318570Cu, 0xF1A01CDFu, 0x1C89EFE6u, 0x3E31A435u, 0x59F97840u, 0x7B413393u,
    0x8ED4D66Du, 0xAC6C9DBEu, 0xCBA441CBu, 0xE91C0A18u, 0x0435F921u, 0x268DB2F2u,
    0x41456E87u, 0x63FD2554u, 0x86BF242Fu, 0xA4076FFCu, 0xC3CFB389u, 0xE177F85Au,
    0x0C5E0B63u, 0x2EE640B0u, 0x492E9CC5u, 0x6B96D716u, 0x9E0332E8u, 0xBCBB793Bu,
    0xDB73A54Eu, 0xF9CBEE9Du, 0x14E21DA4u, 0x365A5677u, 0x51928A02u, 0x732AC1D1u,
    0xB7C709A1u, 0x957F4272u, 0xF2B79E07u, 0xD00FD5D4u, 0x3D2626EDu, 0x1F9E6D3Eu,
    0x7856B14Bu, 0x5AEEFA98u, 0xAF7B1F66u, 0x8DC354B5u, 0xEA0B88C0u, 0xC8B3C313u,
    0x259A302Au, 0x07227BF9u, 0x60EAA78Cu, 0x4252EC5Fu, 0xE44F7F33u, 0xC6F734E0u,
    0xA13FE895u, 0x8387A346u, 0x6EAE507Fu, 0x4C161BACu, 0x2BDEC7D9u, 0x09668C0Au,
    0xFCF369F4u, 0xDE4B2227u, 0xB983FE52u, 0x9B3BB581u, 0x761246B8u, 0x54AA0D6Bu,
    0x3362D11Eu, 0x11DA9ACDu, 0xD53752BDu, 0xF78F196Eu, 0x9047C51Bu, 0xB2FF8EC8u,
    0x5FD67DF1u, 0x7D6E3622u, 0x1AA6EA57u, 0x381EA184u, 0xCD8B447Au, 0xEF330FA9u,
    0x88FBD3DCu, 0xAA43980Fu, 0x476A6B36u, 0x65D220E5u, 0x021AFC90u, 0x20A2B743u,
    0x435F9217u, 0x61E7D9C4u, 0x062F05B1u, 0x24974E62u, 0xC9BEBD5Bu, 0xEB06F688u,
    0x8CCE2AFDu, 0xAE76612Eu, 0x5BE384D0u, 0x795BCF03u, 0x1E931376u, 0x3C2B58A5u,
    0xD102AB9Cu, 0xF3BAE04Fu, 0x94723C3Au, 0xB6CA77E9u, 0x7227BF99u, 0x509FF44Au,
    0x3757283Fu, 0x15EF63ECu, 0xF8C690D5u, 0xDA7EDB06u, 0xBDB60773u, 0x9F0E4CA0u,
    0x6A9BA95Eu, 0x4823E28Du, 0x2FEB3EF8u, 0x0D53752Bu, 0xE07A8612u, 0xC2C2CDC1u,
    0xA50A11B4u, 0x87B25A67u, 0x21AFC90Bu, 0x031782D8u, 0x64DF5EADu, 0x4667157Eu,
    0xAB4EE647u, 0x89F6AD94u, 0xEE3E71E1u, 0xCC863A32u, 0x3913DFCCu, 0x1BAB941Fu,
    0x7C63486Au, 0x5EDB03B9u, 0xB3F2F080u, 0x914ABB53u, 0xF6826726u, 0xD43A2CF5u,
    0x10D7E485u, 0x326FAF56u, 0x55A77323u, 0x771F38F0u, 0x9A36CBC9u, 0xB88E801Au,
    0xDF465C6Fu, 0xFDFE17BCu, 0x086BF242u, 0x2AD3B991u, 0x4D1B65E4u, 0x6FA32E37u,
    0x828ADD0Eu, 0xA03296DDu, 0xC7FA4AA8u, 0xE542017Bu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTable: reflected CRC table for polynomial 0xC7E8D0F5.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x89B4A2C9u, 0x9CB8E479u, 0x150C46B0u, 0xB6A06919u, 0x3F14CBD0u,
    0x2A188D60u, 0xA3AC2FA9u, 0xE29173D9u, 0x6B25D110u, 0x7E2997A0u, 0xF79D3569u,
    0x54311AC0u, 0xDD85B809u, 0xC889FEB9u, 0x413D5C70u, 0x4AF34659u, 0xC347E490u,
    0xD64BA220u, 0x5FFF00E9u, 0xFC532F40u, 0x75E78D89u, 0x60EBCB39u, 0xE95F69F0u,
    0xA8623580u, 0x21D69749u, 0x34DAD1F9u, 0xBD6E7330u, 0x1EC25C99u, 0x9776FE50u,
    0x827AB8E0u, 0x0BCE1A29u, 0x95E68CB2u, 0x1C522E7Bu, 0x095E68CBu, 0x80EACA02u,
    0x2346E5ABu, 0xAAF24762u, 0xBFFE01D2u, 0x364AA31Bu, 0x7777FF6Bu, 0xFEC35DA2u,
    0xEBCF1B12u, 0x627BB9DBu, 0xC1D79672u, 0x486334BBu, 0x5D6F720Bu, 0xD4DBD0C2u,
    0xDF15CAEBu, 0x56A16822u, 0x43AD2E92u, 0xCA198C5Bu, 0x69B5A3F2u, 0xE001013Bu,
    0xF50D478Bu, 0x7CB9E542u, 0x3D84B932u, 0xB4301BFBu, 0xA13C5D4Bu, 0x2888FF82u,
    0x8B24D02Bu, 0x029072E2u, 0x179C3452u, 0x9E28969Bu, 0xA41CB88Fu, 0x2DA81A46u,
    0x38A45CF6u, 0xB110FE3Fu, 0x12BCD196u, 0x9B08735Fu, 0x8E0435EFu, 0x07B09726u,
    0x468DCB56u, 0xCF39699Fu, 0xDA352F2Fu, 0x53818DE6u, 0xF02DA24Fu, 0x79990086u,
    0x6C954636u, 0xE521E4FFu, 0xEEEFFED6u, 0x675B5C1Fu, 0x72571AAFu, 0xFBE3B866u,
    0x584F97CFu, 0xD1FB3506u, 0xC4F773B6u, 0x4D43D17Fu, 0x0C7E8D0Fu, 0x85CA2FC6u,
    0x90C66976u, 0x1972CBBFu, 0xBADEE416u, 0x336A46DFu, 0x2666006Fu, 0xAFD2A2A6u,
    0x31FA343Du, 0xB84E96F4u, 0xAD42D044u, 0x24F6728Du, 0x875A5D24u, 0x0EEEFFEDu,
    0x1BE2B95Du, 0x92561B94u, 0xD36B47E4u, 0x5ADFE52Du, 0x4FD3A39Du, 0xC6670154u,
    0x65CB2EFDu, 0xEC7F8C34u, 0xF973CA84u, 0x70C7684Du, 0x7B097264u, 0xF2BDD0ADu,
    0xE7B1961Du, 0x6E0534D4u, 0xCDA91B7Du, 0x441DB9B4u, 0x5111FF04u, 0xD8A55DCDu,
    0x999801BDu, 0x102CA374u, 0x0520E5C4u, 0x8C94470Du, 0x2F3868A4u, 0xA68CCA6Du,
    0xB3808CDDu, 0x3A342E14u, 0xC7E8D0F5u, 0x4E5C723Cu, 0x5B50348Cu, 0xD2E49645u,
    0x7148B9ECu, 0xF8FC1B25u, 0xEDF05D95u, 0x6444FF5Cu, 0x2579A32Cu, 0xACCD01E5u,
    0xB9C14755u, 0x3075E59Cu, 0x93D9CA35u, 0x1A6D68FCu, 0x0F612E4Cu, 0x86D58C85u,
    0x8D1B96ACu, 0x04AF3465u, 0x11A372D5u, 0x9817D01Cu, 0x3BBBFFB5u, 0xB20F5D7Cu,
    0xA7031BCCu, 0x2EB7B905u, 0x6F8AE575u, 0xE63E47BCu, 0xF332010Cu, 0x7A86A3C5u,
    0xD92A8C6Cu, 0x509E2EA5u, 0x45926815u, 0xCC26CADCu, 0x520E5C47u, 0xDBBAFE8Eu,
    0xCEB6B83Eu, 0x47021AF7u, 0xE4AE355Eu, 0x6D1A9797u, 0x7816D127u, 0xF1A273EEu,
    0xB09F2F9Eu, 0x392B8D57u, 0x2C27CBE7u, 0xA593692Eu, 0x063F4687u, 0x8F8BE44Eu,
    0x9A87A2FEu, 0x13330037u, 0x18FD1A1Eu, 0x9149B8D7u, 0x8445FE67u, 0x0DF15CAEu,
    0xAE5D7307u, 0x27E9D1CEu, 0x32E5977Eu, 0xBB5135B7u, 0xFA6C69C7u, 0x73D8CB0Eu,
    0x66D48DBEu, 0xEF602F77u, 0x4CCC00DEu, 0xC578A217u, 0xD074E4A7u, 0x59C0466Eu,
    0x63F4687Au, 0xEA40CAB3u, 0xFF4C8C03u, 0x76F82ECAu, 0xD5540163u, 0x5CE0A3AAu,
    0x49ECE51Au, 0xC05847D3u, 0x81651BA3u, 0x08D1B96Au, 0x1DDDFFDAu, 0x94695D13u,
    0x37C572BAu, 0xBE71D073u, 0xAB7D96C3u, 0x22C9340Au, 0x29072E23u, 0xA0B38CEAu,
    0xB5BFCA5Au, 0x3C0B6893u, 0x9FA7473Au, 0x1613E5F3u, 0x031FA343u, 0x8AAB018Au,
    0xCB965DFAu, 0x4222FF33u, 0x572EB983u, 0xDE9A1B4Au, 0x7D3634E3u, 0xF482962Au,
    0xE18ED09Au, 0x683A7253u, 0xF612E4C8u, 0x7FA64601u, 0x6AAA00B1u, 0xE31EA278u,
    0x40B28DD1u, 0xC9062F18u, 0xDC0A69A8u, 0x55BECB61u, 0x14839711u, 0x9D3735D8u,
    0x883B7368u, 0x018FD1A1u, 0xA223FE08u, 0x2B975CC1u, 0x3E9B1A71u, 0xB72FB8B8u,
    0xBCE1A291u, 0x35550058u, 0x205946E8u, 0xA9EDE421u, 0x0A41CB88u, 0x83F56941u,
    0x96F92FF1u, 0x1F4D8D38u, 0x5E70D148u, 0xD7C47381u, 0xC2C83531u, 0x4B7C97F8u,
    0xE8D0B851u, 0x61641A98u, 0x74685C28u, 0xFDDCFEE1u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashChannelMixStable(const void* data, size_t n, uint32_t seed = 0xC0D16B36u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x05B78459u; k = (k << 14) | (k >> 18); k *= 0xE7C1AAE5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE91FA1D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x05B78459u; t = (t << 14) | (t >> 18); t *= 0xE7C1AAE5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandTable: reflected CRC table for polynomial 0x069BC86D.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x002386F2u, 0x00470DE4u, 0x00648B16u, 0x008E1BC8u, 0x00AD9D3Au,
    0x00C9162Cu, 0x00EA90DEu, 0x011C3790u, 0x013FB162u, 0x015B3A74u, 0x0178BC86u,
    0x01922C58u, 0x01B1AAAAu, 0x01D521BCu, 0x01F6A74Eu, 0x02386F20u, 0x021BE9D2u,
    0x027F62C4u, 0x025CE436u, 0x02B674E8u, 0x0295F21Au, 0x02F1790Cu, 0x02D2FFFEu,
    0x032458B0u, 0x0307DE42u, 0x03635554u, 0x0340D3A6u, 0x03AA4378u, 0x0389C58Au,
    0x03ED4E9Cu, 0x03CEC86Eu, 0x0470DE40u, 0x045358B2u, 0x0437D3A4u, 0x04145556u,
    0x04FEC588u, 0x04DD437Au, 0x04B9C86Cu, 0x049A4E9Eu, 0x056CE9D0u, 0x054F6F22u,
    0x052BE434u, 0x050862C6u, 0x05E2F218u, 0x05C174EAu, 0x05A5FFFCu, 0x0586790Eu,
    0x0648B160u, 0x066B3792u, 0x060FBC84u, 0x062C3A76u, 0x06C6AAA8u, 0x06E52C5Au,
    0x0681A74Cu, 0x06A221BEu, 0x075486F0u, 0x07770002u, 0x07138B14u, 0x07300DE6u,
    0x07DA9D38u, 0x07F91BCAu, 0x079D90DCu, 0x07BE162Eu, 0x05D62C5Bu, 0x05F5AAA9u,
    0x059121BFu, 0x05B2A74Du, 0x05583793u, 0x057BB161u, 0x051F3A77u, 0x053CBC85u,
    0x04CA1BCBu, 0x04E99D39u, 0x048D162Fu, 0x04AE90DDu, 0x04440003u, 0x046786F1u,
    0x04030DE7u, 0x04208B15u, 0x07EE437Bu, 0x07CDC589u, 0x07A94E9Fu, 0x078AC86Du,
    0x076058B3u, 0x0743DE41u, 0x07275557u, 0x0704D3A5u, 0x06F274EBu, 0x06D1F219u,
    0x06B5790Fu, 0x0696FFFDu, 0x067C6F23u, 0x065FE9D1u, 0x063B62C7u, 0x0618E435u,
    0x01A6F21Bu, 0x018574E9u, 0x01E1FFFFu, 0x01C2790Du, 0x0128E9D3u, 0x010B6F21u,
    0x016FE437u, 0x014C62C5u, 0x00BAC58Bu, 0x00994379u, 0x00FDC86Fu, 0x00DE4E9Du,
    0x0034DE43u, 0x001758B1u, 0x0073D3A7u, 0x00505555u, 0x039E9D3Bu, 0x03BD1BC9u,
    0x03D990DFu, 0x03FA162Du, 0x031086F3u, 0x03330001u, 0x03578B17u, 0x03740DE5u,
    0x0282AAABu, 0x02A12C59u, 0x02C5A74Fu, 0x02E621BDu, 0x020CB163u, 0x022F3791u,
    0x024BBC87u, 0x02683A75u, 0x069BC86Du, 0x06B84E9Fu, 0x06DCC589u, 0x06FF437Bu,
    0x0615D3A5u, 0x06365557u, 0x0652DE41u, 0x067158B3u, 0x0787FFFDu, 0x07A4790Fu,
    0x07C0F219u, 0x07E374EBu, 0x0709E435u, 0x072A62C7u, 0x074EE9D1u, 0x076D6F23u,
    0x04A3A74Du, 0x048021BFu, 0x04E4AAA9u, 0x04C72C5Bu, 0x042DBC85u, 0x040E3A77u,
    0x046AB161u, 0x04493793u, 0x05BF90DDu, 0x059C162Fu, 0x05F89D39u, 0x05DB1BCBu,
    0x05318B15u, 0x05120DE7u, 0x057686F1u, 0x05550003u, 0x02EB162Du, 0x02C890DFu,
    0x02AC1BC9u, 0x028F9D3Bu, 0x02650DE5u, 0x02468B17u, 0x02220001u, 0x020186F3u,
    0x03F721BDu, 0x03D4A74Fu, 0x03B02C59u, 0x0393AAABu, 0x03793A75u, 0x035ABC87u,
    0x033E3791u, 0x031DB163u, 0x00D3790Du, 0x00F0FFFFu, 0x009474E9u, 0x00B7F21Bu,
    0x005D62C5u, 0x007EE437u, 0x001A6F21u, 0x0039E9D3u, 0x01CF4E9Du, 0x01ECC86Fu,
    0x01884379u, 0x01ABC58Bu, 0x01415555u, 0x0162D3A7u, 0x010658B1u, 0x0125DE43u,
    0x034DE436u, 0x036E62C4u, 0x030AE9D2u, 0x03296F20u, 0x03C3FFFEu, 0x03E0790Cu,
    0x0384F21Au, 0x03A774E8u, 0x0251D3A6u, 0x02725554u, 0x0216DE42u, 0x023558B0u,
    0x02DFC86Eu, 0x02FC4E9Cu, 0x0298C58Au, 0x02BB4378u, 0x01758B16u, 0x01560DE4u,
    0x013286F2u, 0x01110000u, 0x01FB90DEu, 0x01D8162Cu, 0x01BC9D3Au, 0x019F1BC8u,
    0x0069BC86u, 0x004A3A74u, 0x002EB162u, 0x000D3790u, 0x00E7A74Eu, 0x00C421BCu,
    0x00A0AAAAu, 0x00832C58u, 0x073D3A76u, 0x071EBC84u, 0x077A3792u, 0x0759B160u,
    0x07B321BEu, 0x0790A74Cu, 0x07F42C5Au, 0x07D7AAA8u, 0x06210DE6u, 0x06028B14u,
    0x06660002u, 0x064586F0u, 0x06AF162Eu, 0x068C90DCu, 0x06E81BCAu, 0x06CB9D38u,
    0x05055556u, 0x0526D3A4u, 0x054258B2u, 0x0561DE40u, 0x058B4E9Eu, 0x05A8C86Cu,
    0x05CC437Au, 0x05EFC588u, 0x041962C6u, 0x043AE434u, 0x045E6F22u, 0x047DE9D0u,
    0x0497790Eu, 0x04B4FFFCu, 0x04D074EAu, 0x04F3F218u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class FenceWriterShared {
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
class ReplicaReaderLocal {
public:
    ReplicaReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceMsg {
    uint64_t health{};
    uint16_t armor{};
    float posZ{};
    int32_t flags{};
    uint8_t score{};
    uint32_t stance{};
};
inline void write(FenceWriterShared& w, const VoiceMsg& s) {
    w.writeVarint(0x9E63);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
}
inline bool read(ReplicaReaderLocal& r, VoiceMsg& s) {
    if (r.readVarint() != 0x9E63u) return false;
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint16_t>(r.readBits(8));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class TicketWriterDense {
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
class CursorReaderStable {
public:
    CursorReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryState {
    uint64_t flags{};
    float posY{};
    uint16_t score{};
    uint64_t mask{};
    float posZ{};
    float velX{};
};
inline void write(TicketWriterDense& w, const EntryState& s) {
    w.writeVarint(0x8E6A);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
}
inline bool read(CursorReaderStable& r, EntryState& s) {
    if (r.readVarint() != 0x8E6Au) return false;
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

class CursorWriterLocal {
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
class ProbeReader {
public:
    ProbeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphState {
    int32_t weapon{};
    float posY{};
    uint32_t ping{};
    uint16_t ammo{};
    float pitch{};
    uint8_t team{};
};
inline void write(CursorWriterLocal& w, const GlyphState& s) {
    w.writeVarint(0xD8B9);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
}
inline bool read(ProbeReader& r, GlyphState& s) {
    if (r.readVarint() != 0xD8B9u) return false;
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.ammo = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.team = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

enum class LayerKind : uint16_t {
    Queued = 0,
    Dynamic = 1,
    Locked = 4,
    Stalled = 3,
    Clean = 16,
    Late = 5,
    Corrected = 24,
    Occluded = 7,
    Static = 32,
    Ordered = 36,
    Pending = 20,
    Streaming = 11,
    Resolved = 48,
    Unique = 13,
    OneShot = 14,
    Awake = 30,
    Evicted = 17,
    Acked = 34,
    Looping = 72,
    Unreliable = 19,
    Ready = 40,
    None = 21,
    Interpolated = 22,
    Sleeping = 23,
    Closed = 25,
    Ducked = 26,
    Faded = 27,
    Muted = 54,
    Open = 28,
    Lost = 29,
    Staged = 120,
    Predicted = 31,
    Draining = 128,
    Idle = 33,
    Authoritative = 136,
    Retired = 35,
    Sequenced = 144,
    Active = 74,
    Reliable = 38,
    Trigger = 39
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Queued: return "Queued";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Locked: return "Locked";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Late: return "Late";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Static: return "Static";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Unique: return "Unique";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Awake: return "Awake";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Looping: return "Looping";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Ready: return "Ready";
        case LayerKind::None: return "None";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Ducked: return "Ducked";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Open: return "Open";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Staged: return "Staged";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Draining: return "Draining";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Retired: return "Retired";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Active: return "Active";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Trigger: return "Trigger";
    }
    return "?";
}

// FenceTable: reflected CRC table for polynomial 0x1D764E5F.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x0EF4128Au, 0x1DE82514u, 0x131C379Eu, 0x013CD697u, 0x0FC8C41Du,
    0x1CD4F383u, 0x1220E109u, 0x0279AD2Eu, 0x0C8DBFA4u, 0x1F91883Au, 0x11659AB0u,
    0x03457BB9u, 0x0DB16933u, 0x1EAD5EADu, 0x10594C27u, 0x04F35A5Cu, 0x0A0748D6u,
    0x191B7F48u, 0x17EF6DC2u, 0x05CF8CCBu, 0x0B3B9E41u, 0x1827A9DFu, 0x16D3BB55u,
    0x068AF772u, 0x087EE5F8u, 0x1B62D266u, 0x1596C0ECu, 0x07B621E5u, 0x0942336Fu,
    0x1A5E04F1u, 0x14AA167Bu, 0x09E6B4B8u, 0x0712A632u, 0x140E91ACu, 0x1AFA8326u,
    0x08DA622Fu, 0x062E70A5u, 0x1532473Bu, 0x1BC655B1u, 0x0B9F1996u, 0x056B0B1Cu,
    0x16773C82u, 0x18832E08u, 0x0AA3CF01u, 0x0457DD8Bu, 0x174BEA15u, 0x19BFF89Fu,
    0x0D15EEE4u, 0x03E1FC6Eu, 0x10FDCBF0u, 0x1E09D97Au, 0x0C293873u, 0x02DD2AF9u,
    0x11C11D67u, 0x1F350FEDu, 0x0F6C43CAu, 0x01985140u, 0x128466DEu, 0x1C707454u,
    0x0E50955Du, 0x00A487D7u, 0x13B8B049u, 0x1D4CA2C3u, 0x13CD6970u, 0x1D397BFAu,
    0x0E254C64u, 0x00D15EEEu, 0x12F1BFE7u, 0x1C05AD6Du, 0x0F199AF3u, 0x01ED8879u,
    0x11B4C45Eu, 0x1F40D6D4u, 0x0C5CE14Au, 0x02A8F3C0u, 0x108812C9u, 0x1E7C0043u,
    0x0D6037DDu, 0x03942557u, 0x173E332Cu, 0x19CA21A6u, 0x0AD61638u, 0x042204B2u,
    0x1602E5BBu, 0x18F6F731u, 0x0BEAC0AFu, 0x051ED225u, 0x15479E02u, 0x1BB38C88u,
    0x08AFBB16u, 0x065BA99Cu, 0x147B4895u, 0x1A8F5A1Fu, 0x09936D81u, 0x07677F0Bu,
    0x1A2BDDC8u, 0x14DFCF42u, 0x07C3F8DCu, 0x0937EA56u, 0x1B170B5Fu, 0x15E319D5u,
    0x06FF2E4Bu, 0x080B3CC1u, 0x185270E6u, 0x16A6626Cu, 0x05BA55F2u, 0x0B4E4778u,
    0x196EA671u, 0x179AB4FBu, 0x04868365u, 0x0A7291EFu, 0x1ED88794u, 0x102C951Eu,
    0x0330A280u, 0x0DC4B00Au, 0x1FE45103u, 0x11104389u, 0x020C7417u, 0x0CF8669Du,
    0x1CA12ABAu, 0x12553830u, 0x01490FAEu, 0x0FBD1D24u, 0x1D9DFC2Du, 0x1369EEA7u,
    0x0075D939u, 0x0E81CBB3u, 0x1D764E5Fu, 0x13825CD5u, 0x009E6B4Bu, 0x0E6A79C1u,
    0x1C4A98C8u, 0x12BE8A42u, 0x01A2BDDCu, 0x0F56AF56u, 0x1F0FE371u, 0x11FBF1FBu,
    0x02E7C665u, 0x0C13D4EFu, 0x1E3335E6u, 0x10C7276Cu, 0x03DB10F2u, 0x0D2F0278u,
    0x19851403u, 0x17710689u, 0x046D3117u, 0x0A99239Du, 0x18B9C294u, 0x164DD01Eu,
    0x0551E780u, 0x0BA5F50Au, 0x1BFCB92Du, 0x1508ABA7u, 0x06149C39u, 0x08E08EB3u,
    0x1AC06FBAu, 0x14347D30u, 0x07284AAEu, 0x09DC5824u, 0x1490FAE7u, 0x1A64E86Du,
    0x0978DFF3u, 0x078CCD79u, 0x15AC2C70u, 0x1B583EFAu, 0x08440964u, 0x06B01BEEu,
    0x16E957C9u, 0x181D4543u, 0x0B0172DDu, 0x05F56057u, 0x17D5815Eu, 0x192193D4u,
    0x0A3DA44Au, 0x04C9B6C0u, 0x1063A0BBu, 0x1E97B231u, 0x0D8B85AFu, 0x037F9725u,
    0x115F762Cu, 0x1FAB64A6u, 0x0CB75338u, 0x024341B2u, 0x121A0D95u, 0x1CEE1F1Fu,
    0x0FF22881u, 0x01063A0Bu, 0x1326DB02u, 0x1DD2C988u, 0x0ECEFE16u, 0x003AEC9Cu,
    0x0EBB272Fu, 0x004F35A5u, 0x1353023Bu, 0x1DA710B1u, 0x0F87F1B8u, 0x0173E332u,
    0x126FD4ACu, 0x1C9BC626u, 0x0CC28A01u, 0x0236988Bu, 0x112AAF15u, 0x1FDEBD9Fu,
    0x0DFE5C96u, 0x030A4E1Cu, 0x10167982u, 0x1EE26B08u, 0x0A487D73u, 0x04BC6FF9u,
    0x17A05867u, 0x19544AEDu, 0x0B74ABE4u, 0x0580B96Eu, 0x169C8EF0u, 0x18689C7Au,
    0x0831D05Du, 0x06C5C2D7u, 0x15D9F549u, 0x1B2DE7C3u, 0x090D06CAu, 0x07F91440u,
    0x14E523DEu, 0x1A113154u, 0x075D9397u, 0x09A9811Du, 0x1AB5B683u, 0x1441A409u,
    0x06614500u, 0x0895578Au, 0x1B896014u, 0x157D729Eu, 0x05243EB9u, 0x0BD02C33u,
    0x18CC1BADu, 0x16380927u, 0x0418E82Eu, 0x0AECFAA4u, 0x19F0CD3Au, 0x1704DFB0u,
    0x03AEC9CBu, 0x0D5ADB41u, 0x1E46ECDFu, 0x10B2FE55u, 0x02921F5Cu, 0x0C660DD6u,
    0x1F7A3A48u, 0x118E28C2u, 0x01D764E5u, 0x0F23766Fu, 0x1C3F41F1u, 0x12CB537Bu,
    0x00EBB272u, 0x0E1FA0F8u, 0x1D039766u, 0x13F785ECu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
