// src/render/post/fence_planner_025b.cpp
// ath engine 41.30-beta -- render/post
#include <string>
#include <vector>
#include <cstdlib>
#include <array>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_025b = "41.30-beta";

enum class RegionStateLinear : uint16_t {
    Duplicate = 0,
    Streaming = 1,
    Occluded = 2,
    Stalled = 12,
    Shared = 4,
    Unique = 5,
    Predicted = 6,
    Late = 28,
    Faded = 8,
    Resident = 9,
    Sequenced = 10,
    Queued = 22,
    Open = 13,
    Clean = 14,
    Ordered = 29,
    Looping = 15,
    Evicted = 16,
    Muted = 34,
    Active = 72,
    Locked = 38,
    Awake = 80,
    Trigger = 42,
    Closed = 23,
    Interpolated = 24,
    Culled = 48,
    Corrected = 25,
    Kinematic = 26,
    OneShot = 54,
    Resolved = 30,
    Sensor = 116,
    None = 31
};
inline const char* toString(RegionStateLinear v) {
    switch (v) {
        case RegionStateLinear::Duplicate: return "Duplicate";
        case RegionStateLinear::Streaming: return "Streaming";
        case RegionStateLinear::Occluded: return "Occluded";
        case RegionStateLinear::Stalled: return "Stalled";
        case RegionStateLinear::Shared: return "Shared";
        case RegionStateLinear::Unique: return "Unique";
        case RegionStateLinear::Predicted: return "Predicted";
        case RegionStateLinear::Late: return "Late";
        case RegionStateLinear::Faded: return "Faded";
        case RegionStateLinear::Resident: return "Resident";
        case RegionStateLinear::Sequenced: return "Sequenced";
        case RegionStateLinear::Queued: return "Queued";
        case RegionStateLinear::Open: return "Open";
        case RegionStateLinear::Clean: return "Clean";
        case RegionStateLinear::Ordered: return "Ordered";
        case RegionStateLinear::Looping: return "Looping";
        case RegionStateLinear::Evicted: return "Evicted";
        case RegionStateLinear::Muted: return "Muted";
        case RegionStateLinear::Active: return "Active";
        case RegionStateLinear::Locked: return "Locked";
        case RegionStateLinear::Awake: return "Awake";
        case RegionStateLinear::Trigger: return "Trigger";
        case RegionStateLinear::Closed: return "Closed";
        case RegionStateLinear::Interpolated: return "Interpolated";
        case RegionStateLinear::Culled: return "Culled";
        case RegionStateLinear::Corrected: return "Corrected";
        case RegionStateLinear::Kinematic: return "Kinematic";
        case RegionStateLinear::OneShot: return "OneShot";
        case RegionStateLinear::Resolved: return "Resolved";
        case RegionStateLinear::Sensor: return "Sensor";
        case RegionStateLinear::None: return "None";
    }
    return "?";
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x037522A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x302DE16Fu; k = (k << 11) | (k >> 21); k *= 0xBFAEFFB9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x25ADCC20u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x302DE16Fu; t = (t << 11) | (t >> 21); t *= 0xBFAEFFB9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecMt: 3-component vector helpers.
struct EpochVecMt { float x, y, z; };
inline EpochVecMt operator+(EpochVecMt a, EpochVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecMt operator-(EpochVecMt a, EpochVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecMt operator*(EpochVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecMt a, EpochVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecMt cross(EpochVecMt a, EpochVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecMt a) { return std::sqrt(dot(a, a)); }
inline EpochVecMt normalize(EpochVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecMt{0, 0, 0}; }
inline EpochVecMt lerp(EpochVecMt a, EpochVecMt b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixFast(const void* data, size_t n, uint32_t seed = 0xE4BB037Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3C460399u; k = (k << 16) | (k >> 16); k *= 0xD4E7A677u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF988D866u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3C460399u; t = (t << 16) | (t >> 16); t *= 0xD4E7A677u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryShared { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class SlotRegistryShared {
public:
    HandleSlotRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryShared h) {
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xD346C812u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x773B9931u; k = (k << 17) | (k >> 15); k *= 0x904AA967u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x24096749u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x773B9931u; t = (t << 17) | (t >> 15); t *= 0x904AA967u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchKind : uint16_t {
    Ordered = 0,
    Reliable = 1,
    None = 8,
    Dirty = 6,
    Resident = 16,
    Occluded = 5,
    Stalled = 7,
    Duplicate = 9,
    Muted = 10,
    Resolved = 11,
    OneShot = 12,
    Draining = 13,
    Culled = 24,
    Streaming = 14,
    Retired = 15,
    Sequenced = 17,
    Pending = 18,
    Visible = 34,
    Predicted = 36,
    Unreliable = 19,
    Sensor = 20,
    Ready = 84,
    Staged = 44,
    Interpolated = 23
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Ordered: return "Ordered";
        case BatchKind::Reliable: return "Reliable";
        case BatchKind::None: return "None";
        case BatchKind::Dirty: return "Dirty";
        case BatchKind::Resident: return "Resident";
        case BatchKind::Occluded: return "Occluded";
        case BatchKind::Stalled: return "Stalled";
        case BatchKind::Duplicate: return "Duplicate";
        case BatchKind::Muted: return "Muted";
        case BatchKind::Resolved: return "Resolved";
        case BatchKind::OneShot: return "OneShot";
        case BatchKind::Draining: return "Draining";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Streaming: return "Streaming";
        case BatchKind::Retired: return "Retired";
        case BatchKind::Sequenced: return "Sequenced";
        case BatchKind::Pending: return "Pending";
        case BatchKind::Visible: return "Visible";
        case BatchKind::Predicted: return "Predicted";
        case BatchKind::Unreliable: return "Unreliable";
        case BatchKind::Sensor: return "Sensor";
        case BatchKind::Ready: return "Ready";
        case BatchKind::Staged: return "Staged";
        case BatchKind::Interpolated: return "Interpolated";
    }
    return "?";
}

// ReplicaVecLinear: 3-component vector helpers.
struct ReplicaVecLinear { float x, y, z; };
inline ReplicaVecLinear operator+(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLinear operator-(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLinear operator*(ReplicaVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLinear a, ReplicaVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLinear cross(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLinear a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLinear normalize(ReplicaVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLinear{0, 0, 0}; }
inline ReplicaVecLinear lerp(ReplicaVecLinear a, ReplicaVecLinear b, float t) { return a + (b - a) * t; }

// TileTable: reflected CRC table for polynomial 0xA605C57D.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x89608696u, 0x5ECA87D7u, 0xD7AA0141u, 0xBD950FAEu, 0x34F58938u,
    0xE35F8879u, 0x6A3F0EEFu, 0x372195A7u, 0xBE411331u, 0x69EB1270u, 0xE08B94E6u,
    0x8AB49A09u, 0x03D41C9Fu, 0xD47E1DDEu, 0x5D1E9B48u, 0x6E432B4Eu, 0xE723ADD8u,
    0x3089AC99u, 0xB9E92A0Fu, 0xD3D624E0u, 0x5AB6A276u, 0x8D1CA337u, 0x047C25A1u,
    0x5962BEE9u, 0xD002387Fu, 0x07A8393Eu, 0x8EC8BFA8u, 0xE4F7B147u, 0x6D9737D1u,
    0xBA3D3690u, 0x335DB006u, 0xDC86569Cu, 0x55E6D00Au, 0x824CD14Bu, 0x0B2C57DDu,
    0x61135932u, 0xE873DFA4u, 0x3FD9DEE5u, 0xB6B95873u, 0xEBA7C33Bu, 0x62C745ADu,
    0xB56D44ECu, 0x3C0DC27Au, 0x5632CC95u, 0xDF524A03u, 0x08F84B42u, 0x8198CDD4u,
    0xB2C57DD2u, 0x3BA5FB44u, 0xEC0FFA05u, 0x656F7C93u, 0x0F50727Cu, 0x8630F4EAu,
    0x519AF5ABu, 0xD8FA733Du, 0x85E4E875u, 0x0C846EE3u, 0xDB2E6FA2u, 0x524EE934u,
    0x3871E7DBu, 0xB111614Du, 0x66BB600Cu, 0xEFDBE69Au, 0xF50727C3u, 0x7C67A155u,
    0xABCDA014u, 0x22AD2682u, 0x4892286Du, 0xC1F2AEFBu, 0x1658AFBAu, 0x9F38292Cu,
    0xC226B264u, 0x4B4634F2u, 0x9CEC35B3u, 0x158CB325u, 0x7FB3BDCAu, 0xF6D33B5Cu,
    0x21793A1Du, 0xA819BC8Bu, 0x9B440C8Du, 0x12248A1Bu, 0xC58E8B5Au, 0x4CEE0DCCu,
    0x26D10323u, 0xAFB185B5u, 0x781B84F4u, 0xF17B0262u, 0xAC65992Au, 0x25051FBCu,
    0xF2AF1EFDu, 0x7BCF986Bu, 0x11F09684u, 0x98901012u, 0x4F3A1153u, 0xC65A97C5u,
    0x2981715Fu, 0xA0E1F7C9u, 0x774BF688u, 0xFE2B701Eu, 0x94147EF1u, 0x1D74F867u,
    0xCADEF926u, 0x43BE7FB0u, 0x1EA0E4F8u, 0x97C0626Eu, 0x406A632Fu, 0xC90AE5B9u,
    0xA335EB56u, 0x2A556DC0u, 0xFDFF6C81u, 0x749FEA17u, 0x47C25A11u, 0xCEA2DC87u,
    0x1908DDC6u, 0x90685B50u, 0xFA5755BFu, 0x7337D329u, 0xA49DD268u, 0x2DFD54FEu,
    0x70E3CFB6u, 0xF9834920u, 0x2E294861u, 0xA749CEF7u, 0xCD76C018u, 0x4416468Eu,
    0x93BC47CFu, 0x1ADCC159u, 0xA605C57Du, 0x2F6543EBu, 0xF8CF42AAu, 0x71AFC43Cu,
    0x1B90CAD3u, 0x92F04C45u, 0x455A4D04u, 0xCC3ACB92u, 0x912450DAu, 0x1844D64Cu,
    0xCFEED70Du, 0x468E519Bu, 0x2CB15F74u, 0xA5D1D9E2u, 0x727BD8A3u, 0xFB1B5E35u,
    0xC846EE33u, 0x412668A5u, 0x968C69E4u, 0x1FECEF72u, 0x75D3E19Du, 0xFCB3670Bu,
    0x2B19664Au, 0xA279E0DCu, 0xFF677B94u, 0x7607FD02u, 0xA1ADFC43u, 0x28CD7AD5u,
    0x42F2743Au, 0xCB92F2ACu, 0x1C38F3EDu, 0x9558757Bu, 0x7A8393E1u, 0xF3E31577u,
    0x24491436u, 0xAD2992A0u, 0xC7169C4Fu, 0x4E761AD9u, 0x99DC1B98u, 0x10BC9D0Eu,
    0x4DA20646u, 0xC4C280D0u, 0x13688191u, 0x9A080707u, 0xF03709E8u, 0x79578F7Eu,
    0xAEFD8E3Fu, 0x279D08A9u, 0x14C0B8AFu, 0x9DA03E39u, 0x4A0A3F78u, 0xC36AB9EEu,
    0xA955B701u, 0x20353197u, 0xF79F30D6u, 0x7EFFB640u, 0x23E12D08u, 0xAA81AB9Eu,
    0x7D2BAADFu, 0xF44B2C49u, 0x9E7422A6u, 0x1714A430u, 0xC0BEA571u, 0x49DE23E7u,
    0x5302E2BEu, 0xDA626428u, 0x0DC86569u, 0x84A8E3FFu, 0xEE97ED10u, 0x67F76B86u,
    0xB05D6AC7u, 0x393DEC51u, 0x64237719u, 0xED43F18Fu, 0x3AE9F0CEu, 0xB3897658u,
    0xD9B678B7u, 0x50D6FE21u, 0x877CFF60u, 0x0E1C79F6u, 0x3D41C9F0u, 0xB4214F66u,
    0x638B4E27u, 0xEAEBC8B1u, 0x80D4C65Eu, 0x09B440C8u, 0xDE1E4189u, 0x577EC71Fu,
    0x0A605C57u, 0x8300DAC1u, 0x54AADB80u, 0xDDCA5D16u, 0xB7F553F9u, 0x3E95D56Fu,
    0xE93FD42Eu, 0x605F52B8u, 0x8F84B422u, 0x06E432B4u, 0xD14E33F5u, 0x582EB563u,
    0x3211BB8Cu, 0xBB713D1Au, 0x6CDB3C5Bu, 0xE5BBBACDu, 0xB8A52185u, 0x31C5A713u,
    0xE66FA652u, 0x6F0F20C4u, 0x05302E2Bu, 0x8C50A8BDu, 0x5BFAA9FCu, 0xD29A2F6Au,
    0xE1C79F6Cu, 0x68A719FAu, 0xBF0D18BBu, 0x366D9E2Du, 0x5C5290C2u, 0xD5321654u,
    0x02981715u, 0x8BF89183u, 0xD6E60ACBu, 0x5F868C5Du, 0x882C8D1Cu, 0x014C0B8Au,
    0x6B730565u, 0xE21383F3u, 0x35B982B2u, 0xBCD90424u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TileMode : uint16_t {
    Locked = 0,
    Sequenced = 2,
    Culled = 8,
    Pending = 3,
    Sleeping = 16,
    Unreliable = 5,
    Kinematic = 6,
    Faded = 14,
    Draining = 32,
    Trigger = 9,
    Ducked = 10,
    None = 11,
    Stalled = 12,
    Dynamic = 52,
    Retired = 56,
    Evicted = 60,
    Clean = 33,
    Looping = 68,
    Resolved = 18,
    Duplicate = 38,
    Acked = 80,
    Closed = 84,
    Corrected = 88,
    OneShot = 92,
    Awake = 24,
    Resident = 25,
    Predicted = 104,
    Authoritative = 54,
    Streaming = 28,
    Reliable = 116,
    Open = 30
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Locked: return "Locked";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Culled: return "Culled";
        case TileMode::Pending: return "Pending";
        case TileMode::Sleeping: return "Sleeping";
        case TileMode::Unreliable: return "Unreliable";
        case TileMode::Kinematic: return "Kinematic";
        case TileMode::Faded: return "Faded";
        case TileMode::Draining: return "Draining";
        case TileMode::Trigger: return "Trigger";
        case TileMode::Ducked: return "Ducked";
        case TileMode::None: return "None";
        case TileMode::Stalled: return "Stalled";
        case TileMode::Dynamic: return "Dynamic";
        case TileMode::Retired: return "Retired";
        case TileMode::Evicted: return "Evicted";
        case TileMode::Clean: return "Clean";
        case TileMode::Looping: return "Looping";
        case TileMode::Resolved: return "Resolved";
        case TileMode::Duplicate: return "Duplicate";
        case TileMode::Acked: return "Acked";
        case TileMode::Closed: return "Closed";
        case TileMode::Corrected: return "Corrected";
        case TileMode::OneShot: return "OneShot";
        case TileMode::Awake: return "Awake";
        case TileMode::Resident: return "Resident";
        case TileMode::Predicted: return "Predicted";
        case TileMode::Authoritative: return "Authoritative";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Reliable: return "Reliable";
        case TileMode::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x1754D411u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE50E7AD7u; k = (k << 14) | (k >> 18); k *= 0xAE234C17u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x60A07C7Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE50E7AD7u; t = (t << 14) | (t >> 18); t *= 0xAE234C17u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandTableOrdered: reflected CRC table for polynomial 0x8D9F8821.
static const uint32_t kIslandTableOrdered[256] = {
    0x00000000u, 0xB0D3DEDEu, 0x7A98ADFFu, 0xCA4B7321u, 0xF5315BFEu, 0x45E28520u,
    0x8FA9F601u, 0x3F7A28DFu, 0xF15DA7BFu, 0x418E7961u, 0x8BC50A40u, 0x3B16D49Eu,
    0x046CFC41u, 0xB4BF229Fu, 0x7EF451BEu, 0xCE278F60u, 0xF9845F3Du, 0x495781E3u,
    0x831CF2C2u, 0x33CF2C1Cu, 0x0CB504C3u, 0xBC66DA1Du, 0x762DA93Cu, 0xC6FE77E2u,
    0x08D9F882u, 0xB80A265Cu, 0x7241557Du, 0xC2928BA3u, 0xFDE8A37Cu, 0x4D3B7DA2u,
    0x87700E83u, 0x37A3D05Du, 0xE837AE39u, 0x58E470E7u, 0x92AF03C6u, 0x227CDD18u,
    0x1D06F5C7u, 0xADD52B19u, 0x679E5838u, 0xD74D86E6u, 0x196A0986u, 0xA9B9D758u,
    0x63F2A479u, 0xD3217AA7u, 0xEC5B5278u, 0x5C888CA6u, 0x96C3FF87u, 0x26102159u,
    0x11B3F104u, 0xA1602FDAu, 0x6B2B5CFBu, 0xDBF88225u, 0xE482AAFAu, 0x54517424u,
    0x9E1A0705u, 0x2EC9D9DBu, 0xE0EE56BBu, 0x503D8865u, 0x9A76FB44u, 0x2AA5259Au,
    0x15DF0D45u, 0xA50CD39Bu, 0x6F47A0BAu, 0xDF947E64u, 0xCB504C31u, 0x7B8392EFu,
    0xB1C8E1CEu, 0x011B3F10u, 0x3E6117CFu, 0x8EB2C911u, 0x44F9BA30u, 0xF42A64EEu,
    0x3A0DEB8Eu, 0x8ADE3550u, 0x40954671u, 0xF04698AFu, 0xCF3CB070u, 0x7FEF6EAEu,
    0xB5A41D8Fu, 0x0577C351u, 0x32D4130Cu, 0x8207CDD2u, 0x484CBEF3u, 0xF89F602Du,
    0xC7E548F2u, 0x7736962Cu, 0xBD7DE50Du, 0x0DAE3BD3u, 0xC389B4B3u, 0x735A6A6Du,
    0xB911194Cu, 0x09C2C792u, 0x36B8EF4Du, 0x866B3193u, 0x4C2042B2u, 0xFCF39C6Cu,
    0x2367E208u, 0x93B43CD6u, 0x59FF4FF7u, 0xE92C9129u, 0xD656B9F6u, 0x66856728u,
    0xACCE1409u, 0x1C1DCAD7u, 0xD23A45B7u, 0x62E99B69u, 0xA8A2E848u, 0x18713696u,
    0x270B1E49u, 0x97D8C097u, 0x5D93B3B6u, 0xED406D68u, 0xDAE3BD35u, 0x6A3063EBu,
    0xA07B10CAu, 0x10A8CE14u, 0x2FD2E6CBu, 0x9F013815u, 0x554A4B34u, 0xE59995EAu,
    0x2BBE1A8Au, 0x9B6DC454u, 0x5126B775u, 0xE1F569ABu, 0xDE8F4174u, 0x6E5C9FAAu,
    0xA417EC8Bu, 0x14C43255u, 0x8D9F8821u, 0x3D4C56FFu, 0xF70725DEu, 0x47D4FB00u,
    0x78AED3DFu, 0xC87D0D01u, 0x02367E20u, 0xB2E5A0FEu, 0x7CC22F9Eu, 0xCC11F140u,
    0x065A8261u, 0xB6895CBFu, 0x89F37460u, 0x3920AABEu, 0xF36BD99Fu, 0x43B80741u,
    0x741BD71Cu, 0xC4C809C2u, 0x0E837AE3u, 0xBE50A43Du, 0x812A8CE2u, 0x31F9523Cu,
    0xFBB2211Du, 0x4B61FFC3u, 0x854670A3u, 0x3595AE7Du, 0xFFDEDD5Cu, 0x4F0D0382u,
    0x70772B5Du, 0xC0A4F583u, 0x0AEF86A2u, 0xBA3C587Cu, 0x65A82618u, 0xD57BF8C6u,
    0x1F308BE7u, 0xAFE35539u, 0x90997DE6u, 0x204AA338u, 0xEA01D019u, 0x5AD20EC7u,
    0x94F581A7u, 0x24265F79u, 0xEE6D2C58u, 0x5EBEF286u, 0x61C4DA59u, 0xD1170487u,
    0x1B5C77A6u, 0xAB8FA978u, 0x9C2C7925u, 0x2CFFA7FBu, 0xE6B4D4DAu, 0x56670A04u,
    0x691D22DBu, 0xD9CEFC05u, 0x13858F24u, 0xA35651FAu, 0x6D71DE9Au, 0xDDA20044u,
    0x17E97365u, 0xA73AADBBu, 0x98408564u, 0x28935BBAu, 0xE2D8289Bu, 0x520BF645u,
    0x46CFC410u, 0xF61C1ACEu, 0x3C5769EFu, 0x8C84B731u, 0xB3FE9FEEu, 0x032D4130u,
    0xC9663211u, 0x79B5ECCFu, 0xB79263AFu, 0x0741BD71u, 0xCD0ACE50u, 0x7DD9108Eu,
    0x42A33851u, 0xF270E68Fu, 0x383B95AEu, 0x88E84B70u, 0xBF4B9B2Du, 0x0F9845F3u,
    0xC5D336D2u, 0x7500E80Cu, 0x4A7AC0D3u, 0xFAA91E0Du, 0x30E26D2Cu, 0x8031B3F2u,
    0x4E163C92u, 0xFEC5E24Cu, 0x348E916Du, 0x845D4FB3u, 0xBB27676Cu, 0x0BF4B9B2u,
    0xC1BFCA93u, 0x716C144Du, 0xAEF86A29u, 0x1E2BB4F7u, 0xD460C7D6u, 0x64B31908u,
    0x5BC931D7u, 0xEB1AEF09u, 0x21519C28u, 0x918242F6u, 0x5FA5CD96u, 0xEF761348u,
    0x253D6069u, 0x95EEBEB7u, 0xAA949668u, 0x1A4748B6u, 0xD00C3B97u, 0x60DFE549u,
    0x577C3514u, 0xE7AFEBCAu, 0x2DE498EBu, 0x9D374635u, 0xA24D6EEAu, 0x129EB034u,
    0xD8D5C315u, 0x68061DCBu, 0xA62192ABu, 0x16F24C75u, 0xDCB93F54u, 0x6C6AE18Au,
    0x5310C955u, 0xE3C3178Bu, 0x298864AAu, 0x995BBA74u,
};
inline uint32_t crcIslandTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xE349A6CCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB927E65u; k = (k << 12) | (k >> 20); k *= 0xD36BA583u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6AC2108Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB927E65u; t = (t << 12) | (t >> 20); t *= 0xD36BA583u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaTableStable: reflected CRC table for polynomial 0xF6CC73EB.
static const uint32_t kReplicaTableStable[256] = {
    0x00000000u, 0x763C57E3u, 0xEC78AFC6u, 0x9A44F825u, 0x3569B85Bu, 0x4355EFB8u,
    0xD911179Du, 0xAF2D407Eu, 0x6AD370B6u, 0x1CEF2755u, 0x86ABDF70u, 0xF0978893u,
    0x5FBAC8EDu, 0x29869F0Eu, 0xB3C2672Bu, 0xC5FE30C8u, 0xD5A6E16Cu, 0xA39AB68Fu,
    0x39DE4EAAu, 0x4FE21949u, 0xE0CF5937u, 0x96F30ED4u, 0x0CB7F6F1u, 0x7A8BA112u,
    0xBF7591DAu, 0xC949C639u, 0x530D3E1Cu, 0x253169FFu, 0x8A1C2981u, 0xFC207E62u,
    0x66648647u, 0x1058D1A4u, 0x46D5250Fu, 0x30E972ECu, 0xAAAD8AC9u, 0xDC91DD2Au,
    0x73BC9D54u, 0x0580CAB7u, 0x9FC43292u, 0xE9F86571u, 0x2C0655B9u, 0x5A3A025Au,
    0xC07EFA7Fu, 0xB642AD9Cu, 0x196FEDE2u, 0x6F53BA01u, 0xF5174224u, 0x832B15C7u,
    0x9373C463u, 0xE54F9380u, 0x7F0B6BA5u, 0x09373C46u, 0xA61A7C38u, 0xD0262BDBu,
    0x4A62D3FEu, 0x3C5E841Du, 0xF9A0B4D5u, 0x8F9CE336u, 0x15D81B13u, 0x63E44CF0u,
    0xCCC90C8Eu, 0xBAF55B6Du, 0x20B1A348u, 0x568DF4ABu, 0x8DAA4A1Eu, 0xFB961DFDu,
    0x61D2E5D8u, 0x17EEB23Bu, 0xB8C3F245u, 0xCEFFA5A6u, 0x54BB5D83u, 0x22870A60u,
    0xE7793AA8u, 0x91456D4Bu, 0x0B01956Eu, 0x7D3DC28Du, 0xD21082F3u, 0xA42CD510u,
    0x3E682D35u, 0x48547AD6u, 0x580CAB72u, 0x2E30FC91u, 0xB47404B4u, 0xC2485357u,
    0x6D651329u, 0x1B5944CAu, 0x811DBCEFu, 0xF721EB0Cu, 0x32DFDBC4u, 0x44E38C27u,
    0xDEA77402u, 0xA89B23E1u, 0x07B6639Fu, 0x718A347Cu, 0xEBCECC59u, 0x9DF29BBAu,
    0xCB7F6F11u, 0xBD4338F2u, 0x2707C0D7u, 0x513B9734u, 0xFE16D74Au, 0x882A80A9u,
    0x126E788Cu, 0x64522F6Fu, 0xA1AC1FA7u, 0xD7904844u, 0x4DD4B061u, 0x3BE8E782u,
    0x94C5A7FCu, 0xE2F9F01Fu, 0x78BD083Au, 0x0E815FD9u, 0x1ED98E7Du, 0x68E5D99Eu,
    0xF2A121BBu, 0x849D7658u, 0x2BB03626u, 0x5D8C61C5u, 0xC7C899E0u, 0xB1F4CE03u,
    0x740AFECBu, 0x0236A928u, 0x9872510Du, 0xEE4E06EEu, 0x41634690u, 0x375F1173u,
    0xAD1BE956u, 0xDB27BEB5u, 0xF6CC73EBu, 0x80F02408u, 0x1AB4DC2Du, 0x6C888BCEu,
    0xC3A5CBB0u, 0xB5999C53u, 0x2FDD6476u, 0x59E13395u, 0x9C1F035Du, 0xEA2354BEu,
    0x7067AC9Bu, 0x065BFB78u, 0xA976BB06u, 0xDF4AECE5u, 0x450E14C0u, 0x33324323u,
    0x236A9287u, 0x5556C564u, 0xCF123D41u, 0xB92E6AA2u, 0x16032ADCu, 0x603F7D3Fu,
    0xFA7B851Au, 0x8C47D2F9u, 0x49B9E231u, 0x3F85B5D2u, 0xA5C14DF7u, 0xD3FD1A14u,
    0x7CD05A6Au, 0x0AEC0D89u, 0x90A8F5ACu, 0xE694A24Fu, 0xB01956E4u, 0xC6250107u,
    0x5C61F922u, 0x2A5DAEC1u, 0x8570EEBFu, 0xF34CB95Cu, 0x69084179u, 0x1F34169Au,
    0xDACA2652u, 0xACF671B1u, 0x36B28994u, 0x408EDE77u, 0xEFA39E09u, 0x999FC9EAu,
    0x03DB31CFu, 0x75E7662Cu, 0x65BFB788u, 0x1383E06Bu, 0x89C7184Eu, 0xFFFB4FADu,
    0x50D60FD3u, 0x26EA5830u, 0xBCAEA015u, 0xCA92F7F6u, 0x0F6CC73Eu, 0x795090DDu,
    0xE31468F8u, 0x95283F1Bu, 0x3A057F65u, 0x4C392886u, 0xD67DD0A3u, 0xA0418740u,
    0x7B6639F5u, 0x0D5A6E16u, 0x971E9633u, 0xE122C1D0u, 0x4E0F81AEu, 0x3833D64Du,
    0xA2772E68u, 0xD44B798Bu, 0x11B54943u, 0x67891EA0u, 0xFDCDE685u, 0x8BF1B166u,
    0x24DCF118u, 0x52E0A6FBu, 0xC8A45EDEu, 0xBE98093Du, 0xAEC0D899u, 0xD8FC8F7Au,
    0x42B8775Fu, 0x348420BCu, 0x9BA960C2u, 0xED953721u, 0x77D1CF04u, 0x01ED98E7u,
    0xC413A82Fu, 0xB22FFFCCu, 0x286B07E9u, 0x5E57500Au, 0xF17A1074u, 0x87464797u,
    0x1D02BFB2u, 0x6B3EE851u, 0x3DB31CFAu, 0x4B8F4B19u, 0xD1CBB33Cu, 0xA7F7E4DFu,
    0x08DAA4A1u, 0x7EE6F342u, 0xE4A20B67u, 0x929E5C84u, 0x57606C4Cu, 0x215C3BAFu,
    0xBB18C38Au, 0xCD249469u, 0x6209D417u, 0x143583F4u, 0x8E717BD1u, 0xF84D2C32u,
    0xE815FD96u, 0x9E29AA75u, 0x046D5250u, 0x725105B3u, 0xDD7C45CDu, 0xAB40122Eu,
    0x3104EA0Bu, 0x4738BDE8u, 0x82C68D20u, 0xF4FADAC3u, 0x6EBE22E6u, 0x18827505u,
    0xB7AF357Bu, 0xC1936298u, 0x5BD79ABDu, 0x2DEBCD5Eu,
};
inline uint32_t crcReplicaTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
