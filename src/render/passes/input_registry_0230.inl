// src/render/passes/input_registry_0230.inl
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <condition_variable>
#include <cstdint>
#include <utility>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_0230 = "41.30-beta";

enum class SpanMode : uint16_t {
    None = 0,
    Ducked = 1,
    Duplicate = 2,
    Trigger = 6,
    Idle = 4,
    Active = 5,
    Kinematic = 24,
    Reliable = 7,
    Queued = 32,
    Late = 9,
    Interpolated = 10,
    Locked = 22,
    Acked = 48,
    Draining = 13
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::None: return "None";
        case SpanMode::Ducked: return "Ducked";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Trigger: return "Trigger";
        case SpanMode::Idle: return "Idle";
        case SpanMode::Active: return "Active";
        case SpanMode::Kinematic: return "Kinematic";
        case SpanMode::Reliable: return "Reliable";
        case SpanMode::Queued: return "Queued";
        case SpanMode::Late: return "Late";
        case SpanMode::Interpolated: return "Interpolated";
        case SpanMode::Locked: return "Locked";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Draining: return "Draining";
    }
    return "?";
}

// SocketSinkFast: ring of formatted log records; oldest overwritten when full.
class SocketSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ChunkModeLinear : uint16_t {
    Ordered = 0,
    Clean = 2,
    Unreliable = 8,
    Streaming = 3,
    Corrected = 16,
    Looping = 5,
    Faded = 12,
    Resident = 28,
    Staged = 32,
    Retired = 18,
    Reliable = 10,
    Kinematic = 11,
    Authoritative = 48,
    Duplicate = 52
};
inline const char* toString(ChunkModeLinear v) {
    switch (v) {
        case ChunkModeLinear::Ordered: return "Ordered";
        case ChunkModeLinear::Clean: return "Clean";
        case ChunkModeLinear::Unreliable: return "Unreliable";
        case ChunkModeLinear::Streaming: return "Streaming";
        case ChunkModeLinear::Corrected: return "Corrected";
        case ChunkModeLinear::Looping: return "Looping";
        case ChunkModeLinear::Faded: return "Faded";
        case ChunkModeLinear::Resident: return "Resident";
        case ChunkModeLinear::Staged: return "Staged";
        case ChunkModeLinear::Retired: return "Retired";
        case ChunkModeLinear::Reliable: return "Reliable";
        case ChunkModeLinear::Kinematic: return "Kinematic";
        case ChunkModeLinear::Authoritative: return "Authoritative";
        case ChunkModeLinear::Duplicate: return "Duplicate";
    }
    return "?";
}

enum class EntryKindOrdered : uint16_t {
    Corrected = 0,
    Reliable = 2,
    Awake = 8,
    Closed = 3,
    Streaming = 4,
    Unique = 5,
    Late = 24,
    Stalled = 28,
    Acked = 9,
    None = 10,
    Occluded = 40,
    Retired = 11,
    Idle = 12,
    Dirty = 26,
    Kinematic = 56,
    Locked = 30
};
inline const char* toString(EntryKindOrdered v) {
    switch (v) {
        case EntryKindOrdered::Corrected: return "Corrected";
        case EntryKindOrdered::Reliable: return "Reliable";
        case EntryKindOrdered::Awake: return "Awake";
        case EntryKindOrdered::Closed: return "Closed";
        case EntryKindOrdered::Streaming: return "Streaming";
        case EntryKindOrdered::Unique: return "Unique";
        case EntryKindOrdered::Late: return "Late";
        case EntryKindOrdered::Stalled: return "Stalled";
        case EntryKindOrdered::Acked: return "Acked";
        case EntryKindOrdered::None: return "None";
        case EntryKindOrdered::Occluded: return "Occluded";
        case EntryKindOrdered::Retired: return "Retired";
        case EntryKindOrdered::Idle: return "Idle";
        case EntryKindOrdered::Dirty: return "Dirty";
        case EntryKindOrdered::Kinematic: return "Kinematic";
        case EntryKindOrdered::Locked: return "Locked";
    }
    return "?";
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashHandleMixLocal(const void* data, size_t n, uint32_t seed = 0xA3860AFAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4E8D9FDBu; k = (k << 12) | (k >> 20); k *= 0x262DD617u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x97EFB92Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4E8D9FDBu; t = (t << 12) | (t >> 20); t *= 0x262DD617u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerTable: reflected CRC table for polynomial 0x33267241.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x113FEA63u, 0x227FD4C6u, 0x33403EA5u, 0x22B34D0Fu, 0x338CA76Cu,
    0x00CC99C9u, 0x11F373AAu, 0x232A7E9Du, 0x321594FEu, 0x0155AA5Bu, 0x106A4038u,
    0x01993392u, 0x10A6D9F1u, 0x23E6E754u, 0x32D90D37u, 0x201819B9u, 0x3127F3DAu,
    0x0267CD7Fu, 0x1358271Cu, 0x02AB54B6u, 0x1394BED5u, 0x20D48070u, 0x31EB6A13u,
    0x03326724u, 0x120D8D47u, 0x214DB3E2u, 0x30725981u, 0x21812A2Bu, 0x30BEC048u,
    0x03FEFEEDu, 0x12C1148Eu, 0x267CD7F1u, 0x37433D92u, 0x04030337u, 0x153CE954u,
    0x04CF9AFEu, 0x15F0709Du, 0x26B04E38u, 0x378FA45Bu, 0x0556A96Cu, 0x1469430Fu,
    0x27297DAAu, 0x361697C9u, 0x27E5E463u, 0x36DA0E00u, 0x059A30A5u, 0x14A5DAC6u,
    0x0664CE48u, 0x175B242Bu, 0x241B1A8Eu, 0x3524F0EDu, 0x24D78347u, 0x35E86924u,
    0x06A85781u, 0x1797BDE2u, 0x254EB0D5u, 0x34715AB6u, 0x07316413u, 0x160E8E70u,
    0x07FDFDDAu, 0x16C217B9u, 0x2582291Cu, 0x34BDC37Fu, 0x2AB54B61u, 0x3B8AA102u,
    0x08CA9FA7u, 0x19F575C4u, 0x0806066Eu, 0x1939EC0Du, 0x2A79D2A8u, 0x3B4638CBu,
    0x099F35FCu, 0x18A0DF9Fu, 0x2BE0E13Au, 0x3ADF0B59u, 0x2B2C78F3u, 0x3A139290u,
    0x0953AC35u, 0x186C4656u, 0x0AAD52D8u, 0x1B92B8BBu, 0x28D2861Eu, 0x39ED6C7Du,
    0x281E1FD7u, 0x3921F5B4u, 0x0A61CB11u, 0x1B5E2172u, 0x29872C45u, 0x38B8C626u,
    0x0BF8F883u, 0x1AC712E0u, 0x0B34614Au, 0x1A0B8B29u, 0x294BB58Cu, 0x38745FEFu,
    0x0CC99C90u, 0x1DF676F3u, 0x2EB64856u, 0x3F89A235u, 0x2E7AD19Fu, 0x3F453BFCu,
    0x0C050559u, 0x1D3AEF3Au, 0x2FE3E20Du, 0x3EDC086Eu, 0x0D9C36CBu, 0x1CA3DCA8u,
    0x0D50AF02u, 0x1C6F4561u, 0x2F2F7BC4u, 0x3E1091A7u, 0x2CD18529u, 0x3DEE6F4Au,
    0x0EAE51EFu, 0x1F91BB8Cu, 0x0E62C826u, 0x1F5D2245u, 0x2C1D1CE0u, 0x3D22F683u,
    0x0FFBFBB4u, 0x1EC411D7u, 0x2D842F72u, 0x3CBBC511u, 0x2D48B6BBu, 0x3C775CD8u,
    0x0F37627Du, 0x1E08881Eu, 0x33267241u, 0x22199822u, 0x1159A687u, 0x00664CE4u,
    0x11953F4Eu, 0x00AAD52Du, 0x33EAEB88u, 0x22D501EBu, 0x100C0CDCu, 0x0133E6BFu,
    0x3273D81Au, 0x234C3279u, 0x32BF41D3u, 0x2380ABB0u, 0x10C09515u, 0x01FF7F76u,
    0x133E6BF8u, 0x0201819Bu, 0x3141BF3Eu, 0x207E555Du, 0x318D26F7u, 0x20B2CC94u,
    0x13F2F231u, 0x02CD1852u, 0x30141565u, 0x212BFF06u, 0x126BC1A3u, 0x03542BC0u,
    0x12A7586Au, 0x0398B209u, 0x30D88CACu, 0x21E766CFu, 0x155AA5B0u, 0x04654FD3u,
    0x37257176u, 0x261A9B15u, 0x37E9E8BFu, 0x26D602DCu, 0x15963C79u, 0x04A9D61Au,
    0x3670DB2Du, 0x274F314Eu, 0x140F0FEBu, 0x0530E588u, 0x14C39622u, 0x05FC7C41u,
    0x36BC42E4u, 0x2783A887u, 0x3542BC09u, 0x247D566Au, 0x173D68CFu, 0x060282ACu,
    0x17F1F106u, 0x06CE1B65u, 0x358E25C0u, 0x24B1CFA3u, 0x1668C294u, 0x075728F7u,
    0x34171652u, 0x2528FC31u, 0x34DB8F9Bu, 0x25E465F8u, 0x16A45B5Du, 0x079BB13Eu,
    0x19933920u, 0x08ACD343u, 0x3BECEDE6u, 0x2AD30785u, 0x3B20742Fu, 0x2A1F9E4Cu,
    0x195FA0E9u, 0x08604A8Au, 0x3AB947BDu, 0x2B86ADDEu, 0x18C6937Bu, 0x09F97918u,
    0x180A0AB2u, 0x0935E0D1u, 0x3A75DE74u, 0x2B4A3417u, 0x398B2099u, 0x28B4CAFAu,
    0x1BF4F45Fu, 0x0ACB1E3Cu, 0x1B386D96u, 0x0A0787F5u, 0x3947B950u, 0x28785333u,
    0x1AA15E04u, 0x0B9EB467u, 0x38DE8AC2u, 0x29E160A1u, 0x3812130Bu, 0x292DF968u,
    0x1A6DC7CDu, 0x0B522DAEu, 0x3FEFEED1u, 0x2ED004B2u, 0x1D903A17u, 0x0CAFD074u,
    0x1D5CA3DEu, 0x0C6349BDu, 0x3F237718u, 0x2E1C9D7Bu, 0x1CC5904Cu, 0x0DFA7A2Fu,
    0x3EBA448Au, 0x2F85AEE9u, 0x3E76DD43u, 0x2F493720u, 0x1C090985u, 0x0D36E3E6u,
    0x1FF7F768u, 0x0EC81D0Bu, 0x3D8823AEu, 0x2CB7C9CDu, 0x3D44BA67u, 0x2C7B5004u,
    0x1F3B6EA1u, 0x0E0484C2u, 0x3CDD89F5u, 0x2DE26396u, 0x1EA25D33u, 0x0F9DB750u,
    0x1E6EC4FAu, 0x0F512E99u, 0x3C11103Cu, 0x2D2EFA5Fu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
