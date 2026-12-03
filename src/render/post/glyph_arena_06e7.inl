// src/render/post/glyph_arena_06e7.inl
// ath engine 41.30-beta -- render/post
#include <condition_variable>
#include <new>
#include <cstring>
#include <mutex>
#include <vector>
#include <functional>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_06e7 = "41.30-beta";

// PixelRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistrySparse { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class PixelRegistrySparse {
public:
    HandlePixelRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistrySparse h) {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixLinear(const void* data, size_t n, uint32_t seed = 0x60EAADB3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA7B222BDu; k = (k << 16) | (k >> 16); k *= 0x79DAA1B7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB613BCD7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA7B222BDu; t = (t << 16) | (t >> 16); t *= 0x79DAA1B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixStable(const void* data, size_t n, uint32_t seed = 0x9266C678u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE885206Du; k = (k << 12) | (k >> 20); k *= 0x581E00ADu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE77A1177u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE885206Du; t = (t << 12) | (t >> 20); t *= 0x581E00ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xDDC428E1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90D472BFu; k = (k << 17) | (k >> 15); k *= 0x1BCB249Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x21455F19u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90D472BFu; t = (t << 17) | (t >> 15); t *= 0x1BCB249Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameStateStable : uint16_t {
    Streaming = 0,
    Predicted = 1,
    Locked = 8,
    Unique = 6,
    Open = 4,
    None = 10,
    Unreliable = 12,
    Lost = 7,
    Trigger = 32,
    Stalled = 9,
    Ducked = 20,
    Pending = 11,
    Ordered = 48,
    Looping = 13
};
inline const char* toString(FrameStateStable v) {
    switch (v) {
        case FrameStateStable::Streaming: return "Streaming";
        case FrameStateStable::Predicted: return "Predicted";
        case FrameStateStable::Locked: return "Locked";
        case FrameStateStable::Unique: return "Unique";
        case FrameStateStable::Open: return "Open";
        case FrameStateStable::None: return "None";
        case FrameStateStable::Unreliable: return "Unreliable";
        case FrameStateStable::Lost: return "Lost";
        case FrameStateStable::Trigger: return "Trigger";
        case FrameStateStable::Stalled: return "Stalled";
        case FrameStateStable::Ducked: return "Ducked";
        case FrameStateStable::Pending: return "Pending";
        case FrameStateStable::Ordered: return "Ordered";
        case FrameStateStable::Looping: return "Looping";
    }
    return "?";
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xCC962E5Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8D35844Fu; k = (k << 13) | (k >> 19); k *= 0xC78AF399u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE2CC8AA5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8D35844Fu; t = (t << 13) | (t >> 19); t *= 0xC78AF399u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryOrdered { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class ContactRegistryOrdered {
public:
    HandleContactRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryOrdered h) {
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

inline uint32_t hashAnchorMixLinear(const void* data, size_t n, uint32_t seed = 0xB743A592u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB38B6F3u; k = (k << 15) | (k >> 17); k *= 0xC59E0CEFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5BC51438u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB38B6F3u; t = (t << 15) | (t >> 17); t *= 0xC59E0CEFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x7CA8A968u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC0BC082Du; k = (k << 17) | (k >> 15); k *= 0x6686DD05u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4F68A416u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC0BC082Du; t = (t << 17) | (t >> 15); t *= 0x6686DD05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVecEx: 3-component vector helpers.
struct HandleVecEx { float x, y, z; };
inline HandleVecEx operator+(HandleVecEx a, HandleVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecEx operator-(HandleVecEx a, HandleVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecEx operator*(HandleVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecEx a, HandleVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecEx cross(HandleVecEx a, HandleVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecEx a) { return std::sqrt(dot(a, a)); }
inline HandleVecEx normalize(HandleVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecEx{0, 0, 0}; }
inline HandleVecEx lerp(HandleVecEx a, HandleVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashChannelMixSparse(const void* data, size_t n, uint32_t seed = 0xE5BE8A33u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCDF69A0Fu; k = (k << 14) | (k >> 18); k *= 0x22CE6535u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x99F4E094u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCDF69A0Fu; t = (t << 14) | (t >> 18); t *= 0x22CE6535u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMixStable(const void* data, size_t n, uint32_t seed = 0xAC1A8526u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6DA256Fu; k = (k << 14) | (k >> 18); k *= 0x45DF170Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x41E7DD8Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6DA256Fu; t = (t << 14) | (t >> 18); t *= 0x45DF170Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x7D892C01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x17DD266Fu; k = (k << 11) | (k >> 21); k *= 0x8C19BE83u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x38DCA5CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x17DD266Fu; t = (t << 11) | (t >> 21); t *= 0x8C19BE83u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketKindStable : uint16_t {
    Ducked = 0,
    Stalled = 2,
    Occluded = 3,
    Culled = 6,
    Lost = 16,
    Queued = 5,
    Staged = 24,
    Acked = 7,
    Resolved = 32,
    Interpolated = 9,
    Unreliable = 10,
    Shared = 44,
    Pending = 25,
    Predicted = 52,
    Clean = 14,
    OneShot = 15,
    Draining = 17,
    Awake = 18,
    Ordered = 19,
    Looping = 38,
    Muted = 20,
    Duplicate = 42,
    Trigger = 22,
    Visible = 92,
    Faded = 48,
    Streaming = 50,
    Resident = 26,
    Idle = 54,
    None = 112,
    Kinematic = 116
};
inline const char* toString(TicketKindStable v) {
    switch (v) {
        case TicketKindStable::Ducked: return "Ducked";
        case TicketKindStable::Stalled: return "Stalled";
        case TicketKindStable::Occluded: return "Occluded";
        case TicketKindStable::Culled: return "Culled";
        case TicketKindStable::Lost: return "Lost";
        case TicketKindStable::Queued: return "Queued";
        case TicketKindStable::Staged: return "Staged";
        case TicketKindStable::Acked: return "Acked";
        case TicketKindStable::Resolved: return "Resolved";
        case TicketKindStable::Interpolated: return "Interpolated";
        case TicketKindStable::Unreliable: return "Unreliable";
        case TicketKindStable::Shared: return "Shared";
        case TicketKindStable::Pending: return "Pending";
        case TicketKindStable::Predicted: return "Predicted";
        case TicketKindStable::Clean: return "Clean";
        case TicketKindStable::OneShot: return "OneShot";
        case TicketKindStable::Draining: return "Draining";
        case TicketKindStable::Awake: return "Awake";
        case TicketKindStable::Ordered: return "Ordered";
        case TicketKindStable::Looping: return "Looping";
        case TicketKindStable::Muted: return "Muted";
        case TicketKindStable::Duplicate: return "Duplicate";
        case TicketKindStable::Trigger: return "Trigger";
        case TicketKindStable::Visible: return "Visible";
        case TicketKindStable::Faded: return "Faded";
        case TicketKindStable::Streaming: return "Streaming";
        case TicketKindStable::Resident: return "Resident";
        case TicketKindStable::Idle: return "Idle";
        case TicketKindStable::None: return "None";
        case TicketKindStable::Kinematic: return "Kinematic";
    }
    return "?";
}

} // namespace ath::render
