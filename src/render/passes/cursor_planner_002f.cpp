// src/render/passes/cursor_planner_002f.cpp
// ath engine 41.30-beta -- render/passes
#include <functional>
#include <algorithm>
#include <utility>
#include <cstddef>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_002f = "41.30-beta";

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x80E9BAC0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB12E490Fu; k = (k << 13) | (k >> 19); k *= 0x342E46FBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xEE1A3D02u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB12E490Fu; t = (t << 13) | (t >> 19); t *= 0x342E46FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerKind : uint16_t {
    Streaming = 0,
    Shared = 4,
    Interpolated = 8,
    Unreliable = 3,
    Lost = 5,
    Sensor = 6,
    Queued = 24,
    None = 7,
    Pending = 9,
    Draining = 18,
    Resolved = 10,
    Retired = 22,
    Faded = 12,
    Dynamic = 52,
    Reliable = 14,
    Evicted = 15,
    Kinematic = 16,
    Awake = 17,
    Clean = 19,
    Ducked = 38,
    Sequenced = 40,
    OneShot = 21,
    Open = 23,
    Visible = 46
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Sensor: return "Sensor";
        case LayerKind::Queued: return "Queued";
        case LayerKind::None: return "None";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Draining: return "Draining";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Retired: return "Retired";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Awake: return "Awake";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Ducked: return "Ducked";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Open: return "Open";
        case LayerKind::Visible: return "Visible";
    }
    return "?";
}

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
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

enum class EpochState : uint16_t {
    Sequenced = 0,
    Corrected = 4,
    Queued = 2,
    Sleeping = 12,
    Ducked = 5,
    Resolved = 10,
    Streaming = 6,
    Ready = 7,
    Unreliable = 32,
    Draining = 18,
    Locked = 11,
    Predicted = 44,
    Pending = 13,
    Shared = 14,
    Stalled = 56,
    Static = 60,
    Late = 16,
    Reliable = 68,
    Unique = 19,
    Clean = 76,
    Faded = 20,
    OneShot = 84,
    Kinematic = 45
};
inline const char* toString(EpochState v) {
    switch (v) {
        case EpochState::Sequenced: return "Sequenced";
        case EpochState::Corrected: return "Corrected";
        case EpochState::Queued: return "Queued";
        case EpochState::Sleeping: return "Sleeping";
        case EpochState::Ducked: return "Ducked";
        case EpochState::Resolved: return "Resolved";
        case EpochState::Streaming: return "Streaming";
        case EpochState::Ready: return "Ready";
        case EpochState::Unreliable: return "Unreliable";
        case EpochState::Draining: return "Draining";
        case EpochState::Locked: return "Locked";
        case EpochState::Predicted: return "Predicted";
        case EpochState::Pending: return "Pending";
        case EpochState::Shared: return "Shared";
        case EpochState::Stalled: return "Stalled";
        case EpochState::Static: return "Static";
        case EpochState::Late: return "Late";
        case EpochState::Reliable: return "Reliable";
        case EpochState::Unique: return "Unique";
        case EpochState::Clean: return "Clean";
        case EpochState::Faded: return "Faded";
        case EpochState::OneShot: return "OneShot";
        case EpochState::Kinematic: return "Kinematic";
    }
    return "?";
}

// PixelTableLite: reflected CRC table for polynomial 0xA6FA2FEB.
static const uint32_t kPixelTableLite[256] = {
    0x00000000u, 0x5AC4A9EBu, 0xB58953D6u, 0xEF4DFA3Du, 0x26E6F87Bu, 0x7C225190u,
    0x936FABADu, 0xC9AB0246u, 0x4DCDF0F6u, 0x1709591Du, 0xF844A320u, 0xA2800ACBu,
    0x6B2B088Du, 0x31EFA166u, 0xDEA25B5Bu, 0x8466F2B0u, 0x9B9BE1ECu, 0xC15F4807u,
    0x2E12B23Au, 0x74D61BD1u, 0xBD7D1997u, 0xE7B9B07Cu, 0x08F44A41u, 0x5230E3AAu,
    0xD656111Au, 0x8C92B8F1u, 0x63DF42CCu, 0x391BEB27u, 0xF0B0E961u, 0xAA74408Au,
    0x4539BAB7u, 0x1FFD135Cu, 0x7AC39C0Fu, 0x200735E4u, 0xCF4ACFD9u, 0x958E6632u,
    0x5C256474u, 0x06E1CD9Fu, 0xE9AC37A2u, 0xB3689E49u, 0x370E6CF9u, 0x6DCAC512u,
    0x82873F2Fu, 0xD84396C4u, 0x11E89482u, 0x4B2C3D69u, 0xA461C754u, 0xFEA56EBFu,
    0xE1587DE3u, 0xBB9CD408u, 0x54D12E35u, 0x0E1587DEu, 0xC7BE8598u, 0x9D7A2C73u,
    0x7237D64Eu, 0x28F37FA5u, 0xAC958D15u, 0xF65124FEu, 0x191CDEC3u, 0x43D87728u,
    0x8A73756Eu, 0xD0B7DC85u, 0x3FFA26B8u, 0x653E8F53u, 0xF587381Eu, 0xAF4391F5u,
    0x400E6BC8u, 0x1ACAC223u, 0xD361C065u, 0x89A5698Eu, 0x66E893B3u, 0x3C2C3A58u,
    0xB84AC8E8u, 0xE28E6103u, 0x0DC39B3Eu, 0x570732D5u, 0x9EAC3093u, 0xC4689978u,
    0x2B256345u, 0x71E1CAAEu, 0x6E1CD9F2u, 0x34D87019u, 0xDB958A24u, 0x815123CFu,
    0x48FA2189u, 0x123E8862u, 0xFD73725Fu, 0xA7B7DBB4u, 0x23D12904u, 0x791580EFu,
    0x96587AD2u, 0xCC9CD339u, 0x0537D17Fu, 0x5FF37894u, 0xB0BE82A9u, 0xEA7A2B42u,
    0x8F44A411u, 0xD5800DFAu, 0x3ACDF7C7u, 0x60095E2Cu, 0xA9A25C6Au, 0xF366F581u,
    0x1C2B0FBCu, 0x46EFA657u, 0xC28954E7u, 0x984DFD0Cu, 0x77000731u, 0x2DC4AEDAu,
    0xE46FAC9Cu, 0xBEAB0577u, 0x51E6FF4Au, 0x0B2256A1u, 0x14DF45FDu, 0x4E1BEC16u,
    0xA156162Bu, 0xFB92BFC0u, 0x3239BD86u, 0x68FD146Du, 0x87B0EE50u, 0xDD7447BBu,
    0x5912B50Bu, 0x03D61CE0u, 0xEC9BE6DDu, 0xB65F4F36u, 0x7FF44D70u, 0x2530E49Bu,
    0xCA7D1EA6u, 0x90B9B74Du, 0xA6FA2FEBu, 0xFC3E8600u, 0x13737C3Du, 0x49B7D5D6u,
    0x801CD790u, 0xDAD87E7Bu, 0x35958446u, 0x6F512DADu, 0xEB37DF1Du, 0xB1F376F6u,
    0x5EBE8CCBu, 0x047A2520u, 0xCDD12766u, 0x97158E8Du, 0x785874B0u, 0x229CDD5Bu,
    0x3D61CE07u, 0x67A567ECu, 0x88E89DD1u, 0xD22C343Au, 0x1B87367Cu, 0x41439F97u,
    0xAE0E65AAu, 0xF4CACC41u, 0x70AC3EF1u, 0x2A68971Au, 0xC5256D27u, 0x9FE1C4CCu,
    0x564AC68Au, 0x0C8E6F61u, 0xE3C3955Cu, 0xB9073CB7u, 0xDC39B3E4u, 0x86FD1A0Fu,
    0x69B0E032u, 0x337449D9u, 0xFADF4B9Fu, 0xA01BE274u, 0x4F561849u, 0x1592B1A2u,
    0x91F44312u, 0xCB30EAF9u, 0x247D10C4u, 0x7EB9B92Fu, 0xB712BB69u, 0xEDD61282u,
    0x029BE8BFu, 0x585F4154u, 0x47A25208u, 0x1D66FBE3u, 0xF22B01DEu, 0xA8EFA835u,
    0x6144AA73u, 0x3B800398u, 0xD4CDF9A5u, 0x8E09504Eu, 0x0A6FA2FEu, 0x50AB0B15u,
    0xBFE6F128u, 0xE52258C3u, 0x2C895A85u, 0x764DF36Eu, 0x99000953u, 0xC3C4A0B8u,
    0x537D17F5u, 0x09B9BE1Eu, 0xE6F44423u, 0xBC30EDC8u, 0x759BEF8Eu, 0x2F5F4665u,
    0xC012BC58u, 0x9AD615B3u, 0x1EB0E703u, 0x44744EE8u, 0xAB39B4D5u, 0xF1FD1D3Eu,
    0x38561F78u, 0x6292B693u, 0x8DDF4CAEu, 0xD71BE545u, 0xC8E6F619u, 0x92225FF2u,
    0x7D6FA5CFu, 0x27AB0C24u, 0xEE000E62u, 0xB4C4A789u, 0x5B895DB4u, 0x014DF45Fu,
    0x852B06EFu, 0xDFEFAF04u, 0x30A25539u, 0x6A66FCD2u, 0xA3CDFE94u, 0xF909577Fu,
    0x1644AD42u, 0x4C8004A9u, 0x29BE8BFAu, 0x737A2211u, 0x9C37D82Cu, 0xC6F371C7u,
    0x0F587381u, 0x559CDA6Au, 0xBAD12057u, 0xE01589BCu, 0x64737B0Cu, 0x3EB7D2E7u,
    0xD1FA28DAu, 0x8B3E8131u, 0x42958377u, 0x18512A9Cu, 0xF71CD0A1u, 0xADD8794Au,
    0xB2256A16u, 0xE8E1C3FDu, 0x07AC39C0u, 0x5D68902Bu, 0x94C3926Du, 0xCE073B86u,
    0x214AC1BBu, 0x7B8E6850u, 0xFFE89AE0u, 0xA52C330Bu, 0x4A61C936u, 0x10A560DDu,
    0xD90E629Bu, 0x83CACB70u, 0x6C87314Du, 0x364398A6u,
};
inline uint32_t crcPixelTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashCursorMixShared(const void* data, size_t n, uint32_t seed = 0x0C2784F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD01FC8D3u; k = (k << 15) | (k >> 17); k *= 0x949CE403u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF3B28A73u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD01FC8D3u; t = (t << 15) | (t >> 17); t *= 0x949CE403u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixMt(const void* data, size_t n, uint32_t seed = 0xE144D7FCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA74B21B5u; k = (k << 12) | (k >> 20); k *= 0xC6EF5663u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x581921ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA74B21B5u; t = (t << 12) | (t >> 20); t *= 0xC6EF5663u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardKindOrdered : uint16_t {
    Clean = 0,
    Ordered = 1,
    Occluded = 4,
    Authoritative = 3,
    Duplicate = 16,
    Interpolated = 5,
    Staged = 12,
    Resident = 28,
    Sensor = 32,
    Streaming = 36,
    Acked = 40,
    Dirty = 11,
    Ready = 13,
    Locked = 14,
    Draining = 15,
    Resolved = 30,
    Closed = 64,
    Predicted = 34,
    Retired = 18,
    None = 76,
    Shared = 20,
    OneShot = 84,
    Corrected = 44,
    Reliable = 46,
    Lost = 96,
    Sleeping = 50,
    Late = 26,
    Unique = 108,
    Evicted = 56,
    Unreliable = 29,
    Dynamic = 120,
    Stalled = 62
};
inline const char* toString(ShardKindOrdered v) {
    switch (v) {
        case ShardKindOrdered::Clean: return "Clean";
        case ShardKindOrdered::Ordered: return "Ordered";
        case ShardKindOrdered::Occluded: return "Occluded";
        case ShardKindOrdered::Authoritative: return "Authoritative";
        case ShardKindOrdered::Duplicate: return "Duplicate";
        case ShardKindOrdered::Interpolated: return "Interpolated";
        case ShardKindOrdered::Staged: return "Staged";
        case ShardKindOrdered::Resident: return "Resident";
        case ShardKindOrdered::Sensor: return "Sensor";
        case ShardKindOrdered::Streaming: return "Streaming";
        case ShardKindOrdered::Acked: return "Acked";
        case ShardKindOrdered::Dirty: return "Dirty";
        case ShardKindOrdered::Ready: return "Ready";
        case ShardKindOrdered::Locked: return "Locked";
        case ShardKindOrdered::Draining: return "Draining";
        case ShardKindOrdered::Resolved: return "Resolved";
        case ShardKindOrdered::Closed: return "Closed";
        case ShardKindOrdered::Predicted: return "Predicted";
        case ShardKindOrdered::Retired: return "Retired";
        case ShardKindOrdered::None: return "None";
        case ShardKindOrdered::Shared: return "Shared";
        case ShardKindOrdered::OneShot: return "OneShot";
        case ShardKindOrdered::Corrected: return "Corrected";
        case ShardKindOrdered::Reliable: return "Reliable";
        case ShardKindOrdered::Lost: return "Lost";
        case ShardKindOrdered::Sleeping: return "Sleeping";
        case ShardKindOrdered::Late: return "Late";
        case ShardKindOrdered::Unique: return "Unique";
        case ShardKindOrdered::Evicted: return "Evicted";
        case ShardKindOrdered::Unreliable: return "Unreliable";
        case ShardKindOrdered::Dynamic: return "Dynamic";
        case ShardKindOrdered::Stalled: return "Stalled";
    }
    return "?";
}

} // namespace ath::render
