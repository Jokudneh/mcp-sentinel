// src/net/schema/frame_window_05d7.cpp
// ath engine 41.30-beta -- net/schema
#include <utility>
#include <string>
#include <thread>
#include <new>
#include <vector>

namespace ath::net {

static constexpr const char* kBuild_05d7 = "41.30-beta";

enum class ShardKind : uint16_t {
    Ready = 0,
    Dirty = 4,
    Faded = 8,
    Duplicate = 3,
    Muted = 9,
    Shared = 5,
    Active = 12,
    Locked = 28,
    Visible = 32,
    Unique = 36,
    Looping = 40,
    Reliable = 11,
    Awake = 48,
    Acked = 13,
    Lost = 14,
    Evicted = 60,
    Clean = 16,
    Culled = 34,
    None = 72,
    Predicted = 76,
    Idle = 41
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Ready: return "Ready";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Active: return "Active";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Visible: return "Visible";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Culled: return "Culled";
        case ShardKind::None: return "None";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Idle: return "Idle";
    }
    return "?";
}

class ShardWriterDense {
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
struct InputMsgMt {
    uint64_t armor{};
    float yaw{};
    uint64_t score{};
    uint32_t team{};
    float pitch{};
    uint16_t weapon{};
    uint8_t tick{};
};
inline void write(ShardWriterDense& w, const InputMsgMt& s) {
    w.writeVarint(0x000C);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(IslandReader& r, InputMsgMt& s) {
    if (r.readVarint() != 0x000Cu) return false;
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint32_t>(r.readBits(16));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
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

enum class BoneKindDense : uint16_t {
    Late = 0,
    Streaming = 4,
    Ready = 2,
    Dynamic = 3,
    Evicted = 16,
    Closed = 10,
    Stalled = 24,
    Sleeping = 14,
    Pending = 8,
    Dirty = 18,
    Authoritative = 11,
    Resident = 22,
    OneShot = 12,
    Predicted = 13,
    Draining = 28,
    Static = 30,
    Unreliable = 64,
    Interpolated = 17,
    Faded = 19,
    Ordered = 20,
    Queued = 40,
    Shared = 84,
    Acked = 23,
    Sensor = 25
};
inline const char* toString(BoneKindDense v) {
    switch (v) {
        case BoneKindDense::Late: return "Late";
        case BoneKindDense::Streaming: return "Streaming";
        case BoneKindDense::Ready: return "Ready";
        case BoneKindDense::Dynamic: return "Dynamic";
        case BoneKindDense::Evicted: return "Evicted";
        case BoneKindDense::Closed: return "Closed";
        case BoneKindDense::Stalled: return "Stalled";
        case BoneKindDense::Sleeping: return "Sleeping";
        case BoneKindDense::Pending: return "Pending";
        case BoneKindDense::Dirty: return "Dirty";
        case BoneKindDense::Authoritative: return "Authoritative";
        case BoneKindDense::Resident: return "Resident";
        case BoneKindDense::OneShot: return "OneShot";
        case BoneKindDense::Predicted: return "Predicted";
        case BoneKindDense::Draining: return "Draining";
        case BoneKindDense::Static: return "Static";
        case BoneKindDense::Unreliable: return "Unreliable";
        case BoneKindDense::Interpolated: return "Interpolated";
        case BoneKindDense::Faded: return "Faded";
        case BoneKindDense::Ordered: return "Ordered";
        case BoneKindDense::Queued: return "Queued";
        case BoneKindDense::Shared: return "Shared";
        case BoneKindDense::Acked: return "Acked";
        case BoneKindDense::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x411C7440u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5F4367ABu; k = (k << 15) | (k >> 17); k *= 0x8A4B2B0Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x02966347u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5F4367ABu; t = (t << 15) | (t >> 17); t *= 0x8A4B2B0Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandKindPacked : uint16_t {
    Visible = 0,
    Active = 1,
    Kinematic = 8,
    Draining = 6,
    Unreliable = 9,
    Ordered = 5,
    Staged = 7,
    Static = 10,
    Retired = 32,
    Idle = 11,
    Dirty = 40,
    Evicted = 22,
    Faded = 48,
    Locked = 26,
    Clean = 28,
    Dynamic = 15,
    Stalled = 33,
    Resolved = 17,
    Closed = 36,
    Culled = 76,
    Sleeping = 80,
    Acked = 84,
    Predicted = 23,
    Resident = 92,
    Unique = 24,
    Interpolated = 100,
    Corrected = 52
};
inline const char* toString(IslandKindPacked v) {
    switch (v) {
        case IslandKindPacked::Visible: return "Visible";
        case IslandKindPacked::Active: return "Active";
        case IslandKindPacked::Kinematic: return "Kinematic";
        case IslandKindPacked::Draining: return "Draining";
        case IslandKindPacked::Unreliable: return "Unreliable";
        case IslandKindPacked::Ordered: return "Ordered";
        case IslandKindPacked::Staged: return "Staged";
        case IslandKindPacked::Static: return "Static";
        case IslandKindPacked::Retired: return "Retired";
        case IslandKindPacked::Idle: return "Idle";
        case IslandKindPacked::Dirty: return "Dirty";
        case IslandKindPacked::Evicted: return "Evicted";
        case IslandKindPacked::Faded: return "Faded";
        case IslandKindPacked::Locked: return "Locked";
        case IslandKindPacked::Clean: return "Clean";
        case IslandKindPacked::Dynamic: return "Dynamic";
        case IslandKindPacked::Stalled: return "Stalled";
        case IslandKindPacked::Resolved: return "Resolved";
        case IslandKindPacked::Closed: return "Closed";
        case IslandKindPacked::Culled: return "Culled";
        case IslandKindPacked::Sleeping: return "Sleeping";
        case IslandKindPacked::Acked: return "Acked";
        case IslandKindPacked::Predicted: return "Predicted";
        case IslandKindPacked::Resident: return "Resident";
        case IslandKindPacked::Unique: return "Unique";
        case IslandKindPacked::Interpolated: return "Interpolated";
        case IslandKindPacked::Corrected: return "Corrected";
    }
    return "?";
}

enum class ContactModeOrdered : uint16_t {
    Unreliable = 0,
    Staged = 4,
    Sleeping = 2,
    Kinematic = 3,
    Faded = 5,
    Ordered = 6,
    Resolved = 7,
    Authoritative = 8,
    Duplicate = 9,
    Dynamic = 18,
    Sequenced = 10,
    Ready = 11,
    Open = 12,
    Occluded = 26,
    Retired = 14,
    Stalled = 30,
    Looping = 16,
    Streaming = 17,
    Closed = 72,
    Muted = 19,
    Resident = 80,
    Dirty = 21,
    Active = 88,
    Static = 92,
    None = 48,
    Acked = 50,
    Ducked = 27,
    Late = 28,
    Queued = 112,
    Predicted = 29,
    Visible = 60,
    Lost = 31,
    Locked = 128,
    Clean = 33,
    Trigger = 34,
    Reliable = 35,
    Corrected = 36,
    Interpolated = 37,
    Unique = 38
};
inline const char* toString(ContactModeOrdered v) {
    switch (v) {
        case ContactModeOrdered::Unreliable: return "Unreliable";
        case ContactModeOrdered::Staged: return "Staged";
        case ContactModeOrdered::Sleeping: return "Sleeping";
        case ContactModeOrdered::Kinematic: return "Kinematic";
        case ContactModeOrdered::Faded: return "Faded";
        case ContactModeOrdered::Ordered: return "Ordered";
        case ContactModeOrdered::Resolved: return "Resolved";
        case ContactModeOrdered::Authoritative: return "Authoritative";
        case ContactModeOrdered::Duplicate: return "Duplicate";
        case ContactModeOrdered::Dynamic: return "Dynamic";
        case ContactModeOrdered::Sequenced: return "Sequenced";
        case ContactModeOrdered::Ready: return "Ready";
        case ContactModeOrdered::Open: return "Open";
        case ContactModeOrdered::Occluded: return "Occluded";
        case ContactModeOrdered::Retired: return "Retired";
        case ContactModeOrdered::Stalled: return "Stalled";
        case ContactModeOrdered::Looping: return "Looping";
        case ContactModeOrdered::Streaming: return "Streaming";
        case ContactModeOrdered::Closed: return "Closed";
        case ContactModeOrdered::Muted: return "Muted";
        case ContactModeOrdered::Resident: return "Resident";
        case ContactModeOrdered::Dirty: return "Dirty";
        case ContactModeOrdered::Active: return "Active";
        case ContactModeOrdered::Static: return "Static";
        case ContactModeOrdered::None: return "None";
        case ContactModeOrdered::Acked: return "Acked";
        case ContactModeOrdered::Ducked: return "Ducked";
        case ContactModeOrdered::Late: return "Late";
        case ContactModeOrdered::Queued: return "Queued";
        case ContactModeOrdered::Predicted: return "Predicted";
        case ContactModeOrdered::Visible: return "Visible";
        case ContactModeOrdered::Lost: return "Lost";
        case ContactModeOrdered::Locked: return "Locked";
        case ContactModeOrdered::Clean: return "Clean";
        case ContactModeOrdered::Trigger: return "Trigger";
        case ContactModeOrdered::Reliable: return "Reliable";
        case ContactModeOrdered::Corrected: return "Corrected";
        case ContactModeOrdered::Interpolated: return "Interpolated";
        case ContactModeOrdered::Unique: return "Unique";
    }
    return "?";
}

// FrameTable: reflected CRC table for polynomial 0x2CAF8A39.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x1513A0D2u, 0x2A2741A4u, 0x3F34E176u, 0x0D11973Bu, 0x180237E9u,
    0x2736D69Fu, 0x3225764Du, 0x1A232E76u, 0x0F308EA4u, 0x30046FD2u, 0x2517CF00u,
    0x1732B94Du, 0x0221199Fu, 0x3D15F8E9u, 0x2806583Bu, 0x34465CECu, 0x2155FC3Eu,
    0x1E611D48u, 0x0B72BD9Au, 0x3957CBD7u, 0x2C446B05u, 0x13708A73u, 0x06632AA1u,
    0x2E65729Au, 0x3B76D248u, 0x0442333Eu, 0x115193ECu, 0x2374E5A1u, 0x36674573u,
    0x0953A405u, 0x1C4004D7u, 0x31D3ADABu, 0x24C00D79u, 0x1BF4EC0Fu, 0x0EE74CDDu,
    0x3CC23A90u, 0x29D19A42u, 0x16E57B34u, 0x03F6DBE6u, 0x2BF083DDu, 0x3EE3230Fu,
    0x01D7C279u, 0x14C462ABu, 0x26E114E6u, 0x33F2B434u, 0x0CC65542u, 0x19D5F590u,
    0x0595F147u, 0x10865195u, 0x2FB2B0E3u, 0x3AA11031u, 0x0884667Cu, 0x1D97C6AEu,
    0x22A327D8u, 0x37B0870Au, 0x1FB6DF31u, 0x0AA57FE3u, 0x35919E95u, 0x20823E47u,
    0x12A7480Au, 0x07B4E8D8u, 0x388009AEu, 0x2D93A97Cu, 0x3AF84F25u, 0x2FEBEFF7u,
    0x10DF0E81u, 0x05CCAE53u, 0x37E9D81Eu, 0x22FA78CCu, 0x1DCE99BAu, 0x08DD3968u,
    0x20DB6153u, 0x35C8C181u, 0x0AFC20F7u, 0x1FEF8025u, 0x2DCAF668u, 0x38D956BAu,
    0x07EDB7CCu, 0x12FE171Eu, 0x0EBE13C9u, 0x1BADB31Bu, 0x2499526Du, 0x318AF2BFu,
    0x03AF84F2u, 0x16BC2420u, 0x2988C556u, 0x3C9B6584u, 0x149D3DBFu, 0x018E9D6Du,
    0x3EBA7C1Bu, 0x2BA9DCC9u, 0x198CAA84u, 0x0C9F0A56u, 0x33ABEB20u, 0x26B84BF2u,
    0x0B2BE28Eu, 0x1E38425Cu, 0x210CA32Au, 0x341F03F8u, 0x063A75B5u, 0x1329D567u,
    0x2C1D3411u, 0x390E94C3u, 0x1108CCF8u, 0x041B6C2Au, 0x3B2F8D5Cu, 0x2E3C2D8Eu,
    0x1C195BC3u, 0x090AFB11u, 0x363E1A67u, 0x232DBAB5u, 0x3F6DBE62u, 0x2A7E1EB0u,
    0x154AFFC6u, 0x00595F14u, 0x327C2959u, 0x276F898Bu, 0x185B68FDu, 0x0D48C82Fu,
    0x254E9014u, 0x305D30C6u, 0x0F69D1B0u, 0x1A7A7162u, 0x285F072Fu, 0x3D4CA7FDu,
    0x0278468Bu, 0x176BE659u, 0x2CAF8A39u, 0x39BC2AEBu, 0x0688CB9Du, 0x139B6B4Fu,
    0x21BE1D02u, 0x34ADBDD0u, 0x0B995CA6u, 0x1E8AFC74u, 0x368CA44Fu, 0x239F049Du,
    0x1CABE5EBu, 0x09B84539u, 0x3B9D3374u, 0x2E8E93A6u, 0x11BA72D0u, 0x04A9D202u,
    0x18E9D6D5u, 0x0DFA7607u, 0x32CE9771u, 0x27DD37A3u, 0x15F841EEu, 0x00EBE13Cu,
    0x3FDF004Au, 0x2ACCA098u, 0x02CAF8A3u, 0x17D95871u, 0x28EDB907u, 0x3DFE19D5u,
    0x0FDB6F98u, 0x1AC8CF4Au, 0x25FC2E3Cu, 0x30EF8EEEu, 0x1D7C2792u, 0x086F8740u,
    0x375B6636u, 0x2248C6E4u, 0x106DB0A9u, 0x057E107Bu, 0x3A4AF10Du, 0x2F5951DFu,
    0x075F09E4u, 0x124CA936u, 0x2D784840u, 0x386BE892u, 0x0A4E9EDFu, 0x1F5D3E0Du,
    0x2069DF7Bu, 0x357A7FA9u, 0x293A7B7Eu, 0x3C29DBACu, 0x031D3ADAu, 0x160E9A08u,
    0x242BEC45u, 0x31384C97u, 0x0E0CADE1u, 0x1B1F0D33u, 0x33195508u, 0x260AF5DAu,
    0x193E14ACu, 0x0C2DB47Eu, 0x3E08C233u, 0x2B1B62E1u, 0x142F8397u, 0x013C2345u,
    0x1657C51Cu, 0x034465CEu, 0x3C7084B8u, 0x2963246Au, 0x1B465227u, 0x0E55F2F5u,
    0x31611383u, 0x2472B351u, 0x0C74EB6Au, 0x19674BB8u, 0x2653AACEu, 0x33400A1Cu,
    0x01657C51u, 0x1476DC83u, 0x2B423DF5u, 0x3E519D27u, 0x221199F0u, 0x37023922u,
    0x0836D854u, 0x1D257886u, 0x2F000ECBu, 0x3A13AE19u, 0x05274F6Fu, 0x1034EFBDu,
    0x3832B786u, 0x2D211754u, 0x1215F622u, 0x070656F0u, 0x352320BDu, 0x2030806Fu,
    0x1F046119u, 0x0A17C1CBu, 0x278468B7u, 0x3297C865u, 0x0DA32913u, 0x18B089C1u,
    0x2A95FF8Cu, 0x3F865F5Eu, 0x00B2BE28u, 0x15A11EFAu, 0x3DA746C1u, 0x28B4E613u,
    0x17800765u, 0x0293A7B7u, 0x30B6D1FAu, 0x25A57128u, 0x1A91905Eu, 0x0F82308Cu,
    0x13C2345Bu, 0x06D19489u, 0x39E575FFu, 0x2CF6D52Du, 0x1ED3A360u, 0x0BC003B2u,
    0x34F4E2C4u, 0x21E74216u, 0x09E11A2Du, 0x1CF2BAFFu, 0x23C65B89u, 0x36D5FB5Bu,
    0x04F08D16u, 0x11E32DC4u, 0x2ED7CCB2u, 0x3BC46C60u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
