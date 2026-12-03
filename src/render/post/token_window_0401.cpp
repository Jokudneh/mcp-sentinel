// src/render/post/token_window_0401.cpp
// ath engine 41.30-beta -- render/post
#include <array>
#include <cstring>
#include <functional>
#include <utility>
#include <condition_variable>
#include <new>
#include <memory>

namespace ath::render {

static constexpr const char* kBuild_0401 = "41.30-beta";

inline uint32_t hashEntryMixLocal(const void* data, size_t n, uint32_t seed = 0xD917CAF7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4858C015u; k = (k << 11) | (k >> 21); k *= 0x2790848Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3D9E8911u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4858C015u; t = (t << 11) | (t >> 21); t *= 0x2790848Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

inline uint32_t hashChunkMixDense(const void* data, size_t n, uint32_t seed = 0xCCF9EE5Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE1182607u; k = (k << 12) | (k >> 20); k *= 0xBE997919u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFB1E2C37u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE1182607u; t = (t << 12) | (t >> 20); t *= 0xBE997919u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

enum class SpanKind : uint16_t {
    Lost = 0,
    Culled = 2,
    Evicted = 3,
    Trigger = 6,
    Interpolated = 4,
    Unreliable = 5,
    Corrected = 12,
    None = 7,
    Sleeping = 8,
    Closed = 9,
    Late = 40,
    Unique = 22,
    Resolved = 13,
    Retired = 26,
    Clean = 56,
    Draining = 15,
    Visible = 32,
    Reliable = 17,
    Acked = 36,
    Sensor = 19,
    Shared = 20,
    Queued = 21,
    Dynamic = 23,
    Pending = 92,
    Duplicate = 96,
    Locked = 25,
    Open = 52,
    Staged = 108,
    Sequenced = 28,
    Authoritative = 29,
    Resident = 120,
    Idle = 124,
    Occluded = 33,
    Looping = 34
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::Lost: return "Lost";
        case SpanKind::Culled: return "Culled";
        case SpanKind::Evicted: return "Evicted";
        case SpanKind::Trigger: return "Trigger";
        case SpanKind::Interpolated: return "Interpolated";
        case SpanKind::Unreliable: return "Unreliable";
        case SpanKind::Corrected: return "Corrected";
        case SpanKind::None: return "None";
        case SpanKind::Sleeping: return "Sleeping";
        case SpanKind::Closed: return "Closed";
        case SpanKind::Late: return "Late";
        case SpanKind::Unique: return "Unique";
        case SpanKind::Resolved: return "Resolved";
        case SpanKind::Retired: return "Retired";
        case SpanKind::Clean: return "Clean";
        case SpanKind::Draining: return "Draining";
        case SpanKind::Visible: return "Visible";
        case SpanKind::Reliable: return "Reliable";
        case SpanKind::Acked: return "Acked";
        case SpanKind::Sensor: return "Sensor";
        case SpanKind::Shared: return "Shared";
        case SpanKind::Queued: return "Queued";
        case SpanKind::Dynamic: return "Dynamic";
        case SpanKind::Pending: return "Pending";
        case SpanKind::Duplicate: return "Duplicate";
        case SpanKind::Locked: return "Locked";
        case SpanKind::Open: return "Open";
        case SpanKind::Staged: return "Staged";
        case SpanKind::Sequenced: return "Sequenced";
        case SpanKind::Authoritative: return "Authoritative";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Idle: return "Idle";
        case SpanKind::Occluded: return "Occluded";
        case SpanKind::Looping: return "Looping";
    }
    return "?";
}

enum class GlyphModeDense : uint16_t {
    Looping = 0,
    Visible = 1,
    Awake = 2,
    Resolved = 3,
    Faded = 4,
    Ready = 20,
    Lost = 6,
    Authoritative = 7,
    Pending = 8,
    Culled = 9,
    Open = 10,
    Locked = 11,
    Acked = 12,
    Ordered = 13,
    Sensor = 14,
    None = 15,
    Staged = 16,
    Draining = 17,
    Ducked = 72,
    Late = 19,
    Kinematic = 40,
    Dynamic = 21,
    Predicted = 88,
    Stalled = 23,
    Streaming = 24,
    Corrected = 100,
    Retired = 26,
    Occluded = 27,
    Unique = 56,
    Shared = 29,
    Reliable = 30
};
inline const char* toString(GlyphModeDense v) {
    switch (v) {
        case GlyphModeDense::Looping: return "Looping";
        case GlyphModeDense::Visible: return "Visible";
        case GlyphModeDense::Awake: return "Awake";
        case GlyphModeDense::Resolved: return "Resolved";
        case GlyphModeDense::Faded: return "Faded";
        case GlyphModeDense::Ready: return "Ready";
        case GlyphModeDense::Lost: return "Lost";
        case GlyphModeDense::Authoritative: return "Authoritative";
        case GlyphModeDense::Pending: return "Pending";
        case GlyphModeDense::Culled: return "Culled";
        case GlyphModeDense::Open: return "Open";
        case GlyphModeDense::Locked: return "Locked";
        case GlyphModeDense::Acked: return "Acked";
        case GlyphModeDense::Ordered: return "Ordered";
        case GlyphModeDense::Sensor: return "Sensor";
        case GlyphModeDense::None: return "None";
        case GlyphModeDense::Staged: return "Staged";
        case GlyphModeDense::Draining: return "Draining";
        case GlyphModeDense::Ducked: return "Ducked";
        case GlyphModeDense::Late: return "Late";
        case GlyphModeDense::Kinematic: return "Kinematic";
        case GlyphModeDense::Dynamic: return "Dynamic";
        case GlyphModeDense::Predicted: return "Predicted";
        case GlyphModeDense::Stalled: return "Stalled";
        case GlyphModeDense::Streaming: return "Streaming";
        case GlyphModeDense::Corrected: return "Corrected";
        case GlyphModeDense::Retired: return "Retired";
        case GlyphModeDense::Occluded: return "Occluded";
        case GlyphModeDense::Unique: return "Unique";
        case GlyphModeDense::Shared: return "Shared";
        case GlyphModeDense::Reliable: return "Reliable";
    }
    return "?";
}

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// NodeTableDense: reflected CRC table for polynomial 0x95D5B90D.
static const uint32_t kNodeTableDense[256] = {
    0x00000000u, 0xD8ED35D5u, 0x9A7119B1u, 0x429C2C64u, 0x1F494179u, 0xC7A474ACu,
    0x853858C8u, 0x5DD56D1Du, 0x3E9282F2u, 0xE67FB727u, 0xA4E39B43u, 0x7C0EAE96u,
    0x21DBC38Bu, 0xF936F65Eu, 0xBBAADA3Au, 0x6347EFEFu, 0x7D2505E4u, 0xA5C83031u,
    0xE7541C55u, 0x3FB92980u, 0x626C449Du, 0xBA817148u, 0xF81D5D2Cu, 0x20F068F9u,
    0x43B78716u, 0x9B5AB2C3u, 0xD9C69EA7u, 0x012BAB72u, 0x5CFEC66Fu, 0x8413F3BAu,
    0xC68FDFDEu, 0x1E62EA0Bu, 0xFA4A0BC8u, 0x22A73E1Du, 0x603B1279u, 0xB8D627ACu,
    0xE5034AB1u, 0x3DEE7F64u, 0x7F725300u, 0xA79F66D5u, 0xC4D8893Au, 0x1C35BCEFu,
    0x5EA9908Bu, 0x8644A55Eu, 0xDB91C843u, 0x037CFD96u, 0x41E0D1F2u, 0x990DE427u,
    0x876F0E2Cu, 0x5F823BF9u, 0x1D1E179Du, 0xC5F32248u, 0x98264F55u, 0x40CB7A80u,
    0x025756E4u, 0xDABA6331u, 0xB9FD8CDEu, 0x6110B90Bu, 0x238C956Fu, 0xFB61A0BAu,
    0xA6B4CDA7u, 0x7E59F872u, 0x3CC5D416u, 0xE428E1C3u, 0xDF3F658Bu, 0x07D2505Eu,
    0x454E7C3Au, 0x9DA349EFu, 0xC07624F2u, 0x189B1127u, 0x5A073D43u, 0x82EA0896u,
    0xE1ADE779u, 0x3940D2ACu, 0x7BDCFEC8u, 0xA331CB1Du, 0xFEE4A600u, 0x260993D5u,
    0x6495BFB1u, 0xBC788A64u, 0xA21A606Fu, 0x7AF755BAu, 0x386B79DEu, 0xE0864C0Bu,
    0xBD532116u, 0x65BE14C3u, 0x272238A7u, 0xFFCF0D72u, 0x9C88E29Du, 0x4465D748u,
    0x06F9FB2Cu, 0xDE14CEF9u, 0x83C1A3E4u, 0x5B2C9631u, 0x19B0BA55u, 0xC15D8F80u,
    0x25756E43u, 0xFD985B96u, 0xBF0477F2u, 0x67E94227u, 0x3A3C2F3Au, 0xE2D11AEFu,
    0xA04D368Bu, 0x78A0035Eu, 0x1BE7ECB1u, 0xC30AD964u, 0x8196F500u, 0x597BC0D5u,
    0x04AEADC8u, 0xDC43981Du, 0x9EDFB479u, 0x463281ACu, 0x58506BA7u, 0x80BD5E72u,
    0xC2217216u, 0x1ACC47C3u, 0x47192ADEu, 0x9FF41F0Bu, 0xDD68336Fu, 0x058506BAu,
    0x66C2E955u, 0xBE2FDC80u, 0xFCB3F0E4u, 0x245EC531u, 0x798BA82Cu, 0xA1669DF9u,
    0xE3FAB19Du, 0x3B178448u, 0x95D5B90Du, 0x4D388CD8u, 0x0FA4A0BCu, 0xD7499569u,
    0x8A9CF874u, 0x5271CDA1u, 0x10EDE1C5u, 0xC800D410u, 0xAB473BFFu, 0x73AA0E2Au,
    0x3136224Eu, 0xE9DB179Bu, 0xB40E7A86u, 0x6CE34F53u, 0x2E7F6337u, 0xF69256E2u,
    0xE8F0BCE9u, 0x301D893Cu, 0x7281A558u, 0xAA6C908Du, 0xF7B9FD90u, 0x2F54C845u,
    0x6DC8E421u, 0xB525D1F4u, 0xD6623E1Bu, 0x0E8F0BCEu, 0x4C1327AAu, 0x94FE127Fu,
    0xC92B7F62u, 0x11C64AB7u, 0x535A66D3u, 0x8BB75306u, 0x6F9FB2C5u, 0xB7728710u,
    0xF5EEAB74u, 0x2D039EA1u, 0x70D6F3BCu, 0xA83BC669u, 0xEAA7EA0Du, 0x324ADFD8u,
    0x510D3037u, 0x89E005E2u, 0xCB7C2986u, 0x13911C53u, 0x4E44714Eu, 0x96A9449Bu,
    0xD43568FFu, 0x0CD85D2Au, 0x12BAB721u, 0xCA5782F4u, 0x88CBAE90u, 0x50269B45u,
    0x0DF3F658u, 0xD51EC38Du, 0x9782EFE9u, 0x4F6FDA3Cu, 0x2C2835D3u, 0xF4C50006u,
    0xB6592C62u, 0x6EB419B7u, 0x336174AAu, 0xEB8C417Fu, 0xA9106D1Bu, 0x71FD58CEu,
    0x4AEADC86u, 0x9207E953u, 0xD09BC537u, 0x0876F0E2u, 0x55A39DFFu, 0x8D4EA82Au,
    0xCFD2844Eu, 0x173FB19Bu, 0x74785E74u, 0xAC956BA1u, 0xEE0947C5u, 0x36E47210u,
    0x6B311F0Du, 0xB3DC2AD8u, 0xF14006BCu, 0x29AD3369u, 0x37CFD962u, 0xEF22ECB7u,
    0xADBEC0D3u, 0x7553F506u, 0x2886981Bu, 0xF06BADCEu, 0xB2F781AAu, 0x6A1AB47Fu,
    0x095D5B90u, 0xD1B06E45u, 0x932C4221u, 0x4BC177F4u, 0x16141AE9u, 0xCEF92F3Cu,
    0x8C650358u, 0x5488368Du, 0xB0A0D74Eu, 0x684DE29Bu, 0x2AD1CEFFu, 0xF23CFB2Au,
    0xAFE99637u, 0x7704A3E2u, 0x35988F86u, 0xED75BA53u, 0x8E3255BCu, 0x56DF6069u,
    0x14434C0Du, 0xCCAE79D8u, 0x917B14C5u, 0x49962110u, 0x0B0A0D74u, 0xD3E738A1u,
    0xCD85D2AAu, 0x1568E77Fu, 0x57F4CB1Bu, 0x8F19FECEu, 0xD2CC93D3u, 0x0A21A606u,
    0x48BD8A62u, 0x9050BFB7u, 0xF3175058u, 0x2BFA658Du, 0x696649E9u, 0xB18B7C3Cu,
    0xEC5E1121u, 0x34B324F4u, 0x762F0890u, 0xAEC23D45u,
};
inline uint32_t crcNodeTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashNodeMixOrdered(const void* data, size_t n, uint32_t seed = 0xF81B2C31u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6265B093u; k = (k << 15) | (k >> 17); k *= 0xFD34220Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x657B5DF3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6265B093u; t = (t << 15) | (t >> 17); t *= 0xFD34220Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochKind : uint16_t {
    Acked = 0,
    Ducked = 1,
    Looping = 2,
    Late = 12,
    Resolved = 16,
    Sleeping = 5,
    Closed = 24,
    Stalled = 7,
    Corrected = 32,
    Interpolated = 9,
    Unreliable = 20,
    Queued = 44,
    Open = 13,
    Ordered = 14,
    Awake = 15,
    Ready = 17,
    Faded = 64,
    Static = 18,
    Draining = 72,
    Kinematic = 19,
    None = 80
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Acked: return "Acked";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Late: return "Late";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Open: return "Open";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Static: return "Static";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::None: return "None";
    }
    return "?";
}

enum class CellModeSparse : uint16_t {
    Ready = 0,
    Duplicate = 1,
    Occluded = 2,
    Open = 3,
    Sequenced = 8,
    Resident = 10,
    Awake = 6,
    Locked = 7,
    Predicted = 16,
    Corrected = 36,
    Ducked = 11,
    Looping = 12,
    OneShot = 48,
    Authoritative = 52,
    Unique = 56,
    Acked = 15,
    Evicted = 17,
    Visible = 18,
    Sleeping = 72,
    Idle = 19,
    Unreliable = 40,
    Muted = 84,
    Late = 22,
    Stalled = 92,
    Dynamic = 24,
    Clean = 100,
    Lost = 26,
    Culled = 27
};
inline const char* toString(CellModeSparse v) {
    switch (v) {
        case CellModeSparse::Ready: return "Ready";
        case CellModeSparse::Duplicate: return "Duplicate";
        case CellModeSparse::Occluded: return "Occluded";
        case CellModeSparse::Open: return "Open";
        case CellModeSparse::Sequenced: return "Sequenced";
        case CellModeSparse::Resident: return "Resident";
        case CellModeSparse::Awake: return "Awake";
        case CellModeSparse::Locked: return "Locked";
        case CellModeSparse::Predicted: return "Predicted";
        case CellModeSparse::Corrected: return "Corrected";
        case CellModeSparse::Ducked: return "Ducked";
        case CellModeSparse::Looping: return "Looping";
        case CellModeSparse::OneShot: return "OneShot";
        case CellModeSparse::Authoritative: return "Authoritative";
        case CellModeSparse::Unique: return "Unique";
        case CellModeSparse::Acked: return "Acked";
        case CellModeSparse::Evicted: return "Evicted";
        case CellModeSparse::Visible: return "Visible";
        case CellModeSparse::Sleeping: return "Sleeping";
        case CellModeSparse::Idle: return "Idle";
        case CellModeSparse::Unreliable: return "Unreliable";
        case CellModeSparse::Muted: return "Muted";
        case CellModeSparse::Late: return "Late";
        case CellModeSparse::Stalled: return "Stalled";
        case CellModeSparse::Dynamic: return "Dynamic";
        case CellModeSparse::Clean: return "Clean";
        case CellModeSparse::Lost: return "Lost";
        case CellModeSparse::Culled: return "Culled";
    }
    return "?";
}

} // namespace ath::render
