// include/ath/render/layer_tracker_0045.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <string>
#include <functional>
#include <mutex>
#include <cstring>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_0045 = "41.30-beta";

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

inline uint32_t hashFenceMixLite(const void* data, size_t n, uint32_t seed = 0x839C6715u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA752ED1Fu; k = (k << 17) | (k >> 15); k *= 0xADD2AD17u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x88EFB355u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA752ED1Fu; t = (t << 17) | (t >> 15); t *= 0xADD2AD17u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKindPacked : uint16_t {
    Streaming = 0,
    Kinematic = 4,
    Active = 2,
    Trigger = 3,
    Sleeping = 8,
    Draining = 20,
    Occluded = 12,
    Queued = 14,
    Ordered = 9,
    Unreliable = 10,
    Resident = 21,
    None = 44,
    Static = 24,
    Dirty = 52,
    Shared = 15,
    Acked = 16,
    Visible = 32
};
inline const char* toString(AnchorKindPacked v) {
    switch (v) {
        case AnchorKindPacked::Streaming: return "Streaming";
        case AnchorKindPacked::Kinematic: return "Kinematic";
        case AnchorKindPacked::Active: return "Active";
        case AnchorKindPacked::Trigger: return "Trigger";
        case AnchorKindPacked::Sleeping: return "Sleeping";
        case AnchorKindPacked::Draining: return "Draining";
        case AnchorKindPacked::Occluded: return "Occluded";
        case AnchorKindPacked::Queued: return "Queued";
        case AnchorKindPacked::Ordered: return "Ordered";
        case AnchorKindPacked::Unreliable: return "Unreliable";
        case AnchorKindPacked::Resident: return "Resident";
        case AnchorKindPacked::None: return "None";
        case AnchorKindPacked::Static: return "Static";
        case AnchorKindPacked::Dirty: return "Dirty";
        case AnchorKindPacked::Shared: return "Shared";
        case AnchorKindPacked::Acked: return "Acked";
        case AnchorKindPacked::Visible: return "Visible";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0x28F8A463.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x07628D13u, 0x0EC51A26u, 0x09A79735u, 0x1D8A344Cu, 0x1AE8B95Fu,
    0x134F2E6Au, 0x142DA379u, 0x3B146898u, 0x3C76E58Bu, 0x35D172BEu, 0x32B3FFADu,
    0x269E5CD4u, 0x21FCD1C7u, 0x285B46F2u, 0x2F39CBE1u, 0x27D999F7u, 0x20BB14E4u,
    0x291C83D1u, 0x2E7E0EC2u, 0x3A53ADBBu, 0x3D3120A8u, 0x3496B79Du, 0x33F43A8Eu,
    0x1CCDF16Fu, 0x1BAF7C7Cu, 0x1208EB49u, 0x156A665Au, 0x0147C523u, 0x06254830u,
    0x0F82DF05u, 0x08E05216u, 0x1E427B29u, 0x1920F63Au, 0x1087610Fu, 0x17E5EC1Cu,
    0x03C84F65u, 0x04AAC276u, 0x0D0D5543u, 0x0A6FD850u, 0x255613B1u, 0x22349EA2u,
    0x2B930997u, 0x2CF18484u, 0x38DC27FDu, 0x3FBEAAEEu, 0x36193DDBu, 0x317BB0C8u,
    0x399BE2DEu, 0x3EF96FCDu, 0x375EF8F8u, 0x303C75EBu, 0x2411D692u, 0x23735B81u,
    0x2AD4CCB4u, 0x2DB641A7u, 0x028F8A46u, 0x05ED0755u, 0x0C4A9060u, 0x0B281D73u,
    0x1F05BE0Au, 0x18673319u, 0x11C0A42Cu, 0x16A2293Fu, 0x3C84F652u, 0x3BE67B41u,
    0x3241EC74u, 0x35236167u, 0x210EC21Eu, 0x266C4F0Du, 0x2FCBD838u, 0x28A9552Bu,
    0x07909ECAu, 0x00F213D9u, 0x095584ECu, 0x0E3709FFu, 0x1A1AAA86u, 0x1D782795u,
    0x14DFB0A0u, 0x13BD3DB3u, 0x1B5D6FA5u, 0x1C3FE2B6u, 0x15987583u, 0x12FAF890u,
    0x06D75BE9u, 0x01B5D6FAu, 0x081241CFu, 0x0F70CCDCu, 0x2049073Du, 0x272B8A2Eu,
    0x2E8C1D1Bu, 0x29EE9008u, 0x3DC33371u, 0x3AA1BE62u, 0x33062957u, 0x3464A444u,
    0x22C68D7Bu, 0x25A40068u, 0x2C03975Du, 0x2B611A4Eu, 0x3F4CB937u, 0x382E3424u,
    0x3189A311u, 0x36EB2E02u, 0x19D2E5E3u, 0x1EB068F0u, 0x1717FFC5u, 0x107572D6u,
    0x0458D1AFu, 0x033A5CBCu, 0x0A9DCB89u, 0x0DFF469Au, 0x051F148Cu, 0x027D999Fu,
    0x0BDA0EAAu, 0x0CB883B9u, 0x189520C0u, 0x1FF7ADD3u, 0x16503AE6u, 0x1132B7F5u,
    0x3E0B7C14u, 0x3969F107u, 0x30CE6632u, 0x37ACEB21u, 0x23814858u, 0x24E3C54Bu,
    0x2D44527Eu, 0x2A26DF6Du, 0x28F8A463u, 0x2F9A2970u, 0x263DBE45u, 0x215F3356u,
    0x3572902Fu, 0x32101D3Cu, 0x3BB78A09u, 0x3CD5071Au, 0x13ECCCFBu, 0x148E41E8u,
    0x1D29D6DDu, 0x1A4B5BCEu, 0x0E66F8B7u, 0x090475A4u, 0x00A3E291u, 0x07C16F82u,
    0x0F213D94u, 0x0843B087u, 0x01E427B2u, 0x0686AAA1u, 0x12AB09D8u, 0x15C984CBu,
    0x1C6E13FEu, 0x1B0C9EEDu, 0x3435550Cu, 0x3357D81Fu, 0x3AF04F2Au, 0x3D92C239u,
    0x29BF6140u, 0x2EDDEC53u, 0x277A7B66u, 0x2018F675u, 0x36BADF4Au, 0x31D85259u,
    0x387FC56Cu, 0x3F1D487Fu, 0x2B30EB06u, 0x2C526615u, 0x25F5F120u, 0x22977C33u,
    0x0DAEB7D2u, 0x0ACC3AC1u, 0x036BADF4u, 0x040920E7u, 0x1024839Eu, 0x17460E8Du,
    0x1EE199B8u, 0x198314ABu, 0x116346BDu, 0x1601CBAEu, 0x1FA65C9Bu, 0x18C4D188u,
    0x0CE972F1u, 0x0B8BFFE2u, 0x022C68D7u, 0x054EE5C4u, 0x2A772E25u, 0x2D15A336u,
    0x24B23403u, 0x23D0B910u, 0x37FD1A69u, 0x309F977Au, 0x3938004Fu, 0x3E5A8D5Cu,
    0x147C5231u, 0x131EDF22u, 0x1AB94817u, 0x1DDBC504u, 0x09F6667Du, 0x0E94EB6Eu,
    0x07337C5Bu, 0x0051F148u, 0x2F683AA9u, 0x280AB7BAu, 0x21AD208Fu, 0x26CFAD9Cu,
    0x32E20EE5u, 0x358083F6u, 0x3C2714C3u, 0x3B4599D0u, 0x33A5CBC6u, 0x34C746D5u,
    0x3D60D1E0u, 0x3A025CF3u, 0x2E2FFF8Au, 0x294D7299u, 0x20EAE5ACu, 0x278868BFu,
    0x08B1A35Eu, 0x0FD32E4Du, 0x0674B978u, 0x0116346Bu, 0x153B9712u, 0x12591A01u,
    0x1BFE8D34u, 0x1C9C0027u, 0x0A3E2918u, 0x0D5CA40Bu, 0x04FB333Eu, 0x0399BE2Du,
    0x17B41D54u, 0x10D69047u, 0x19710772u, 0x1E138A61u, 0x312A4180u, 0x3648CC93u,
    0x3FEF5BA6u, 0x388DD6B5u, 0x2CA075CCu, 0x2BC2F8DFu, 0x22656FEAu, 0x2507E2F9u,
    0x2DE7B0EFu, 0x2A853DFCu, 0x2322AAC9u, 0x244027DAu, 0x306D84A3u, 0x370F09B0u,
    0x3EA89E85u, 0x39CA1396u, 0x16F3D877u, 0x11915564u, 0x1836C251u, 0x1F544F42u,
    0x0B79EC3Bu, 0x0C1B6128u, 0x05BCF61Du, 0x02DE7B0Eu,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMixSparse(const void* data, size_t n, uint32_t seed = 0x53870BBEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x16B5D07Du; k = (k << 16) | (k >> 16); k *= 0x87C7B255u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE816705Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x16B5D07Du; t = (t << 16) | (t >> 16); t *= 0x87C7B255u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x0C30F09Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90078601u; k = (k << 15) | (k >> 17); k *= 0xB2D55B3Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC5781A08u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90078601u; t = (t << 15) | (t >> 17); t *= 0xB2D55B3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanState : uint16_t {
    Sensor = 0,
    Sleeping = 1,
    Reliable = 4,
    Ducked = 12,
    Queued = 5,
    Late = 20,
    Streaming = 6,
    Visible = 7,
    Corrected = 32,
    Occluded = 18,
    Ordered = 40,
    Awake = 11,
    Dirty = 13,
    Culled = 14,
    Sequenced = 56,
    Ready = 60,
    Looping = 33,
    Shared = 34,
    Dynamic = 72
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Sensor: return "Sensor";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Reliable: return "Reliable";
        case SpanState::Ducked: return "Ducked";
        case SpanState::Queued: return "Queued";
        case SpanState::Late: return "Late";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Visible: return "Visible";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Awake: return "Awake";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Culled: return "Culled";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Ready: return "Ready";
        case SpanState::Looping: return "Looping";
        case SpanState::Shared: return "Shared";
        case SpanState::Dynamic: return "Dynamic";
    }
    return "?";
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xE90028C2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0B413845u; k = (k << 14) | (k >> 18); k *= 0xE7FDB8C5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x20B5AE61u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0B413845u; t = (t << 14) | (t >> 18); t *= 0xE7FDB8C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenState : uint16_t {
    Resident = 0,
    Ordered = 1,
    Sleeping = 8,
    Sensor = 6,
    Unreliable = 9,
    Idle = 20,
    Reliable = 7,
    Staged = 10,
    Trigger = 32,
    Evicted = 11,
    Pending = 12,
    Open = 13,
    Ready = 14,
    Authoritative = 15,
    Ducked = 28,
    Corrected = 16,
    Resolved = 33,
    Retired = 68,
    Static = 36,
    None = 76,
    Kinematic = 80,
    Locked = 21,
    Visible = 44,
    Draining = 23,
    Stalled = 48,
    Lost = 50,
    Clean = 104,
    Culled = 27
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Resident: return "Resident";
        case TokenState::Ordered: return "Ordered";
        case TokenState::Sleeping: return "Sleeping";
        case TokenState::Sensor: return "Sensor";
        case TokenState::Unreliable: return "Unreliable";
        case TokenState::Idle: return "Idle";
        case TokenState::Reliable: return "Reliable";
        case TokenState::Staged: return "Staged";
        case TokenState::Trigger: return "Trigger";
        case TokenState::Evicted: return "Evicted";
        case TokenState::Pending: return "Pending";
        case TokenState::Open: return "Open";
        case TokenState::Ready: return "Ready";
        case TokenState::Authoritative: return "Authoritative";
        case TokenState::Ducked: return "Ducked";
        case TokenState::Corrected: return "Corrected";
        case TokenState::Resolved: return "Resolved";
        case TokenState::Retired: return "Retired";
        case TokenState::Static: return "Static";
        case TokenState::None: return "None";
        case TokenState::Kinematic: return "Kinematic";
        case TokenState::Locked: return "Locked";
        case TokenState::Visible: return "Visible";
        case TokenState::Draining: return "Draining";
        case TokenState::Stalled: return "Stalled";
        case TokenState::Lost: return "Lost";
        case TokenState::Clean: return "Clean";
        case TokenState::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0xFB819675u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD302499u; k = (k << 17) | (k >> 15); k *= 0xB8AF8AA5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x154EE3C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD302499u; t = (t << 17) | (t >> 15); t *= 0xB8AF8AA5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMixLocal(const void* data, size_t n, uint32_t seed = 0xFC4651E0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x85D26833u; k = (k << 17) | (k >> 15); k *= 0xF8132C17u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x35391A9Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x85D26833u; t = (t << 17) | (t >> 15); t *= 0xF8132C17u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotVecStable: 3-component vector helpers.
struct SlotVecStable { float x, y, z; };
inline SlotVecStable operator+(SlotVecStable a, SlotVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecStable operator-(SlotVecStable a, SlotVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecStable operator*(SlotVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecStable a, SlotVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecStable cross(SlotVecStable a, SlotVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecStable a) { return std::sqrt(dot(a, a)); }
inline SlotVecStable normalize(SlotVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecStable{0, 0, 0}; }
inline SlotVecStable lerp(SlotVecStable a, SlotVecStable b, float t) { return a + (b - a) * t; }

enum class CellKindShared : uint16_t {
    Late = 0,
    Acked = 1,
    Resolved = 4,
    Predicted = 3,
    Duplicate = 16,
    Looping = 5,
    Active = 6,
    Retired = 7,
    Ordered = 8,
    Unique = 36,
    Draining = 10,
    Queued = 44,
    Sensor = 12,
    Clean = 26,
    Visible = 14,
    Ducked = 15,
    Closed = 64,
    Stalled = 17,
    Sequenced = 18,
    Resident = 76,
    Culled = 20,
    Lost = 84,
    Staged = 22,
    Authoritative = 46,
    None = 24,
    Evicted = 25,
    Open = 27,
    Streaming = 54,
    Dirty = 112,
    Dynamic = 29,
    Pending = 30,
    Reliable = 124,
    Ready = 32,
    Muted = 132
};
inline const char* toString(CellKindShared v) {
    switch (v) {
        case CellKindShared::Late: return "Late";
        case CellKindShared::Acked: return "Acked";
        case CellKindShared::Resolved: return "Resolved";
        case CellKindShared::Predicted: return "Predicted";
        case CellKindShared::Duplicate: return "Duplicate";
        case CellKindShared::Looping: return "Looping";
        case CellKindShared::Active: return "Active";
        case CellKindShared::Retired: return "Retired";
        case CellKindShared::Ordered: return "Ordered";
        case CellKindShared::Unique: return "Unique";
        case CellKindShared::Draining: return "Draining";
        case CellKindShared::Queued: return "Queued";
        case CellKindShared::Sensor: return "Sensor";
        case CellKindShared::Clean: return "Clean";
        case CellKindShared::Visible: return "Visible";
        case CellKindShared::Ducked: return "Ducked";
        case CellKindShared::Closed: return "Closed";
        case CellKindShared::Stalled: return "Stalled";
        case CellKindShared::Sequenced: return "Sequenced";
        case CellKindShared::Resident: return "Resident";
        case CellKindShared::Culled: return "Culled";
        case CellKindShared::Lost: return "Lost";
        case CellKindShared::Staged: return "Staged";
        case CellKindShared::Authoritative: return "Authoritative";
        case CellKindShared::None: return "None";
        case CellKindShared::Evicted: return "Evicted";
        case CellKindShared::Open: return "Open";
        case CellKindShared::Streaming: return "Streaming";
        case CellKindShared::Dirty: return "Dirty";
        case CellKindShared::Dynamic: return "Dynamic";
        case CellKindShared::Pending: return "Pending";
        case CellKindShared::Reliable: return "Reliable";
        case CellKindShared::Ready: return "Ready";
        case CellKindShared::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::render
