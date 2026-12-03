// src/render/passes/anchor_heap_0618.cpp
// ath engine 41.30-beta -- render/passes
#include <utility>
#include <array>
#include <thread>
#include <algorithm>
#include <string>
#include <functional>
#include <cstdlib>
#include <condition_variable>
#include <memory>
#include <cmath>
#include "ath/net/entry_scheduler_053c.h"

namespace ath::render {

static constexpr const char* kBuild_0618 = "41.30-beta";

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// HandleVecFast: 3-component vector helpers.
struct HandleVecFast { float x, y, z; };
inline HandleVecFast operator+(HandleVecFast a, HandleVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecFast operator-(HandleVecFast a, HandleVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecFast operator*(HandleVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecFast a, HandleVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecFast cross(HandleVecFast a, HandleVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecFast a) { return std::sqrt(dot(a, a)); }
inline HandleVecFast normalize(HandleVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecFast{0, 0, 0}; }
inline HandleVecFast lerp(HandleVecFast a, HandleVecFast b, float t) { return a + (b - a) * t; }

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// GlyphSinkFast: ring of formatted log records; oldest overwritten when full.
class GlyphSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xAECDC41Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC24A00B3u; k = (k << 16) | (k >> 16); k *= 0x4F3A92E5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x072F5D98u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC24A00B3u; t = (t << 16) | (t >> 16); t *= 0x4F3A92E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TileKindStable : uint16_t {
    Ready = 0,
    Kinematic = 1,
    Looping = 8,
    Interpolated = 3,
    Resolved = 4,
    Closed = 5,
    Acked = 24,
    Unreliable = 7,
    Queued = 9,
    Predicted = 36,
    Draining = 10,
    Locked = 44,
    Dirty = 48,
    Faded = 13,
    Unique = 28,
    Evicted = 15,
    Muted = 16,
    Ordered = 68,
    Late = 18,
    Sleeping = 19,
    Dynamic = 20,
    Shared = 42,
    Visible = 45,
    OneShot = 46,
    Sequenced = 96,
    Trigger = 100,
    None = 104,
    Resident = 27,
    Active = 29,
    Ducked = 30,
    Retired = 31,
    Stalled = 62,
    Streaming = 32,
    Open = 33,
    Static = 136
};
inline const char* toString(TileKindStable v) {
    switch (v) {
        case TileKindStable::Ready: return "Ready";
        case TileKindStable::Kinematic: return "Kinematic";
        case TileKindStable::Looping: return "Looping";
        case TileKindStable::Interpolated: return "Interpolated";
        case TileKindStable::Resolved: return "Resolved";
        case TileKindStable::Closed: return "Closed";
        case TileKindStable::Acked: return "Acked";
        case TileKindStable::Unreliable: return "Unreliable";
        case TileKindStable::Queued: return "Queued";
        case TileKindStable::Predicted: return "Predicted";
        case TileKindStable::Draining: return "Draining";
        case TileKindStable::Locked: return "Locked";
        case TileKindStable::Dirty: return "Dirty";
        case TileKindStable::Faded: return "Faded";
        case TileKindStable::Unique: return "Unique";
        case TileKindStable::Evicted: return "Evicted";
        case TileKindStable::Muted: return "Muted";
        case TileKindStable::Ordered: return "Ordered";
        case TileKindStable::Late: return "Late";
        case TileKindStable::Sleeping: return "Sleeping";
        case TileKindStable::Dynamic: return "Dynamic";
        case TileKindStable::Shared: return "Shared";
        case TileKindStable::Visible: return "Visible";
        case TileKindStable::OneShot: return "OneShot";
        case TileKindStable::Sequenced: return "Sequenced";
        case TileKindStable::Trigger: return "Trigger";
        case TileKindStable::None: return "None";
        case TileKindStable::Resident: return "Resident";
        case TileKindStable::Active: return "Active";
        case TileKindStable::Ducked: return "Ducked";
        case TileKindStable::Retired: return "Retired";
        case TileKindStable::Stalled: return "Stalled";
        case TileKindStable::Streaming: return "Streaming";
        case TileKindStable::Open: return "Open";
        case TileKindStable::Static: return "Static";
    }
    return "?";
}

// IslandTableLinear: reflected CRC table for polynomial 0xFA1C1FEB.
static const uint32_t kIslandTableLinear[256] = {
    0x00000000u, 0x70B3864Bu, 0xE1670C96u, 0x91D48ADDu, 0x36F626FBu, 0x4645A0B0u,
    0xD7912A6Du, 0xA722AC26u, 0x6DEC4DF6u, 0x1D5FCBBDu, 0x8C8B4160u, 0xFC38C72Bu,
    0x5B1A6B0Du, 0x2BA9ED46u, 0xBA7D679Bu, 0xCACEE1D0u, 0xDBD89BECu, 0xAB6B1DA7u,
    0x3ABF977Au, 0x4A0C1131u, 0xED2EBD17u, 0x9D9D3B5Cu, 0x0C49B181u, 0x7CFA37CAu,
    0xB634D61Au, 0xC6875051u, 0x5753DA8Cu, 0x27E05CC7u, 0x80C2F0E1u, 0xF07176AAu,
    0x61A5FC77u, 0x11167A3Cu, 0x4389080Fu, 0x333A8E44u, 0xA2EE0499u, 0xD25D82D2u,
    0x757F2EF4u, 0x05CCA8BFu, 0x94182262u, 0xE4ABA429u, 0x2E6545F9u, 0x5ED6C3B2u,
    0xCF02496Fu, 0xBFB1CF24u, 0x18936302u, 0x6820E549u, 0xF9F46F94u, 0x8947E9DFu,
    0x985193E3u, 0xE8E215A8u, 0x79369F75u, 0x0985193Eu, 0xAEA7B518u, 0xDE143353u,
    0x4FC0B98Eu, 0x3F733FC5u, 0xF5BDDE15u, 0x850E585Eu, 0x14DAD283u, 0x646954C8u,
    0xC34BF8EEu, 0xB3F87EA5u, 0x222CF478u, 0x529F7233u, 0x8712101Eu, 0xF7A19655u,
    0x66751C88u, 0x16C69AC3u, 0xB1E436E5u, 0xC157B0AEu, 0x50833A73u, 0x2030BC38u,
    0xEAFE5DE8u, 0x9A4DDBA3u, 0x0B99517Eu, 0x7B2AD735u, 0xDC087B13u, 0xACBBFD58u,
    0x3D6F7785u, 0x4DDCF1CEu, 0x5CCA8BF2u, 0x2C790DB9u, 0xBDAD8764u, 0xCD1E012Fu,
    0x6A3CAD09u, 0x1A8F2B42u, 0x8B5BA19Fu, 0xFBE827D4u, 0x3126C604u, 0x4195404Fu,
    0xD041CA92u, 0xA0F24CD9u, 0x07D0E0FFu, 0x776366B4u, 0xE6B7EC69u, 0x96046A22u,
    0xC49B1811u, 0xB4289E5Au, 0x25FC1487u, 0x554F92CCu, 0xF26D3EEAu, 0x82DEB8A1u,
    0x130A327Cu, 0x63B9B437u, 0xA97755E7u, 0xD9C4D3ACu, 0x48105971u, 0x38A3DF3Au,
    0x9F81731Cu, 0xEF32F557u, 0x7EE67F8Au, 0x0E55F9C1u, 0x1F4383FDu, 0x6FF005B6u,
    0xFE248F6Bu, 0x8E970920u, 0x29B5A506u, 0x5906234Du, 0xC8D2A990u, 0xB8612FDBu,
    0x72AFCE0Bu, 0x021C4840u, 0x93C8C29Du, 0xE37B44D6u, 0x4459E8F0u, 0x34EA6EBBu,
    0xA53EE466u, 0xD58D622Du, 0xFA1C1FEBu, 0x8AAF99A0u, 0x1B7B137Du, 0x6BC89536u,
    0xCCEA3910u, 0xBC59BF5Bu, 0x2D8D3586u, 0x5D3EB3CDu, 0x97F0521Du, 0xE743D456u,
    0x76975E8Bu, 0x0624D8C0u, 0xA10674E6u, 0xD1B5F2ADu, 0x40617870u, 0x30D2FE3Bu,
    0x21C48407u, 0x5177024Cu, 0xC0A38891u, 0xB0100EDAu, 0x1732A2FCu, 0x678124B7u,
    0xF655AE6Au, 0x86E62821u, 0x4C28C9F1u, 0x3C9B4FBAu, 0xAD4FC567u, 0xDDFC432Cu,
    0x7ADEEF0Au, 0x0A6D6941u, 0x9BB9E39Cu, 0xEB0A65D7u, 0xB99517E4u, 0xC92691AFu,
    0x58F21B72u, 0x28419D39u, 0x8F63311Fu, 0xFFD0B754u, 0x6E043D89u, 0x1EB7BBC2u,
    0xD4795A12u, 0xA4CADC59u, 0x351E5684u, 0x45ADD0CFu, 0xE28F7CE9u, 0x923CFAA2u,
    0x03E8707Fu, 0x735BF634u, 0x624D8C08u, 0x12FE0A43u, 0x832A809Eu, 0xF39906D5u,
    0x54BBAAF3u, 0x24082CB8u, 0xB5DCA665u, 0xC56F202Eu, 0x0FA1C1FEu, 0x7F1247B5u,
    0xEEC6CD68u, 0x9E754B23u, 0x3957E705u, 0x49E4614Eu, 0xD830EB93u, 0xA8836DD8u,
    0x7D0E0FF5u, 0x0DBD89BEu, 0x9C690363u, 0xECDA8528u, 0x4BF8290Eu, 0x3B4BAF45u,
    0xAA9F2598u, 0xDA2CA3D3u, 0x10E24203u, 0x6051C448u, 0xF1854E95u, 0x8136C8DEu,
    0x261464F8u, 0x56A7E2B3u, 0xC773686Eu, 0xB7C0EE25u, 0xA6D69419u, 0xD6651252u,
    0x47B1988Fu, 0x37021EC4u, 0x9020B2E2u, 0xE09334A9u, 0x7147BE74u, 0x01F4383Fu,
    0xCB3AD9EFu, 0xBB895FA4u, 0x2A5DD579u, 0x5AEE5332u, 0xFDCCFF14u, 0x8D7F795Fu,
    0x1CABF382u, 0x6C1875C9u, 0x3E8707FAu, 0x4E3481B1u, 0xDFE00B6Cu, 0xAF538D27u,
    0x08712101u, 0x78C2A74Au, 0xE9162D97u, 0x99A5ABDCu, 0x536B4A0Cu, 0x23D8CC47u,
    0xB20C469Au, 0xC2BFC0D1u, 0x659D6CF7u, 0x152EEABCu, 0x84FA6061u, 0xF449E62Au,
    0xE55F9C16u, 0x95EC1A5Du, 0x04389080u, 0x748B16CBu, 0xD3A9BAEDu, 0xA31A3CA6u,
    0x32CEB67Bu, 0x427D3030u, 0x88B3D1E0u, 0xF80057ABu, 0x69D4DD76u, 0x19675B3Du,
    0xBE45F71Bu, 0xCEF67150u, 0x5F22FB8Du, 0x2F917DC6u,
};
inline uint32_t crcIslandTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSocketMixSparse(const void* data, size_t n, uint32_t seed = 0xC770A03Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBFED377Du; k = (k << 13) | (k >> 19); k *= 0xA6959817u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9C686A37u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBFED377Du; t = (t << 13) | (t >> 19); t *= 0xA6959817u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

enum class BatchKindPacked : uint16_t {
    Muted = 0,
    OneShot = 1,
    Corrected = 8,
    Predicted = 12,
    Lost = 4,
    Active = 10,
    Unreliable = 6,
    Occluded = 7,
    Idle = 32,
    Queued = 9,
    Open = 20,
    Streaming = 11
};
inline const char* toString(BatchKindPacked v) {
    switch (v) {
        case BatchKindPacked::Muted: return "Muted";
        case BatchKindPacked::OneShot: return "OneShot";
        case BatchKindPacked::Corrected: return "Corrected";
        case BatchKindPacked::Predicted: return "Predicted";
        case BatchKindPacked::Lost: return "Lost";
        case BatchKindPacked::Active: return "Active";
        case BatchKindPacked::Unreliable: return "Unreliable";
        case BatchKindPacked::Occluded: return "Occluded";
        case BatchKindPacked::Idle: return "Idle";
        case BatchKindPacked::Queued: return "Queued";
        case BatchKindPacked::Open: return "Open";
        case BatchKindPacked::Streaming: return "Streaming";
    }
    return "?";
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

// NodeVecShared: 3-component vector helpers.
struct NodeVecShared { float x, y, z; };
inline NodeVecShared operator+(NodeVecShared a, NodeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecShared operator-(NodeVecShared a, NodeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecShared operator*(NodeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecShared a, NodeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecShared cross(NodeVecShared a, NodeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecShared a) { return std::sqrt(dot(a, a)); }
inline NodeVecShared normalize(NodeVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecShared{0, 0, 0}; }
inline NodeVecShared lerp(NodeVecShared a, NodeVecShared b, float t) { return a + (b - a) * t; }

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xBFCD2E90u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3DE2B2D7u; k = (k << 17) | (k >> 15); k *= 0x68EB6FABu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC74D1CAAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3DE2B2D7u; t = (t << 17) | (t >> 15); t *= 0x68EB6FABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xAB58F27Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x482C9C4Bu; k = (k << 14) | (k >> 18); k *= 0xBAF32D1Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2D6C0BFEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x482C9C4Bu; t = (t << 14) | (t >> 18); t *= 0xBAF32D1Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVecLocal: 3-component vector helpers.
struct FrameVecLocal { float x, y, z; };
inline FrameVecLocal operator+(FrameVecLocal a, FrameVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLocal operator-(FrameVecLocal a, FrameVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLocal operator*(FrameVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLocal a, FrameVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLocal cross(FrameVecLocal a, FrameVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLocal a) { return std::sqrt(dot(a, a)); }
inline FrameVecLocal normalize(FrameVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecLocal{0, 0, 0}; }
inline FrameVecLocal lerp(FrameVecLocal a, FrameVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMixShared(const void* data, size_t n, uint32_t seed = 0x612067BCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x97A8E31Du; k = (k << 16) | (k >> 16); k *= 0x8F761ABFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4C05C18Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x97A8E31Du; t = (t << 16) | (t >> 16); t *= 0x8F761ABFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryLinear { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BatchRegistryLinear {
public:
    HandleBatchRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryLinear h) {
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

} // namespace ath::render
