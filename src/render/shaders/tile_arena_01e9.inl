// src/render/shaders/tile_arena_01e9.inl
// ath engine 41.30-beta -- render/shaders
#include <cstddef>
#include <memory>
#include <cstdint>
#include <utility>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_01e9 = "41.30-beta";

// ChannelRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryShared { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChannelRegistryShared {
public:
    HandleChannelRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryShared h) {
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

inline uint32_t hashChannelMixShared(const void* data, size_t n, uint32_t seed = 0x6D94B742u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7556B24Bu; k = (k << 13) | (k >> 19); k *= 0xD7D1E4F9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE3835880u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7556B24Bu; t = (t << 13) | (t >> 19); t *= 0xD7D1E4F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

enum class FrameMode : uint16_t {
    Queued = 0,
    Culled = 2,
    Stalled = 3,
    Late = 4,
    Faded = 16,
    Resolved = 20,
    Sleeping = 6,
    Kinematic = 28,
    Dynamic = 8,
    Awake = 9,
    Closed = 10,
    Ready = 11,
    None = 48,
    Corrected = 13,
    Acked = 14,
    Sensor = 15,
    Ordered = 64,
    Visible = 17,
    Pending = 18,
    Open = 76,
    Interpolated = 21,
    Trigger = 22,
    Streaming = 23,
    Lost = 46,
    Resident = 24,
    Authoritative = 100,
    Unique = 52,
    Locked = 27,
    Evicted = 56,
    Duplicate = 116,
    Retired = 60,
    Muted = 31,
    Idle = 128,
    Unreliable = 33,
    Active = 68,
    Draining = 35,
    Occluded = 72,
    Clean = 148,
    Ducked = 38
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Queued: return "Queued";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::Late: return "Late";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Sleeping: return "Sleeping";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Closed: return "Closed";
        case FrameMode::Ready: return "Ready";
        case FrameMode::None: return "None";
        case FrameMode::Corrected: return "Corrected";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Ordered: return "Ordered";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Pending: return "Pending";
        case FrameMode::Open: return "Open";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Resident: return "Resident";
        case FrameMode::Authoritative: return "Authoritative";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Evicted: return "Evicted";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Active: return "Active";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Ducked: return "Ducked";
    }
    return "?";
}

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

enum class ShardState : uint16_t {
    Sleeping = 0,
    Active = 1,
    Visible = 4,
    OneShot = 3,
    Open = 5,
    Dirty = 6,
    Authoritative = 12,
    Static = 7,
    Ducked = 8,
    Retired = 9,
    Sequenced = 20,
    Trigger = 11,
    Dynamic = 13,
    Predicted = 14,
    Staged = 15,
    Corrected = 30,
    Faded = 64,
    Resident = 34,
    Idle = 72,
    Streaming = 76,
    Lost = 40,
    Shared = 21,
    Pending = 44,
    Clean = 23,
    Duplicate = 48,
    Awake = 25,
    Acked = 26
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Active: return "Active";
        case ShardState::Visible: return "Visible";
        case ShardState::OneShot: return "OneShot";
        case ShardState::Open: return "Open";
        case ShardState::Dirty: return "Dirty";
        case ShardState::Authoritative: return "Authoritative";
        case ShardState::Static: return "Static";
        case ShardState::Ducked: return "Ducked";
        case ShardState::Retired: return "Retired";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Trigger: return "Trigger";
        case ShardState::Dynamic: return "Dynamic";
        case ShardState::Predicted: return "Predicted";
        case ShardState::Staged: return "Staged";
        case ShardState::Corrected: return "Corrected";
        case ShardState::Faded: return "Faded";
        case ShardState::Resident: return "Resident";
        case ShardState::Idle: return "Idle";
        case ShardState::Streaming: return "Streaming";
        case ShardState::Lost: return "Lost";
        case ShardState::Shared: return "Shared";
        case ShardState::Pending: return "Pending";
        case ShardState::Clean: return "Clean";
        case ShardState::Duplicate: return "Duplicate";
        case ShardState::Awake: return "Awake";
        case ShardState::Acked: return "Acked";
    }
    return "?";
}

// SlotTableMt: reflected CRC table for polynomial 0xAC34E43B.
static const uint32_t kSlotTableMt[256] = {
    0x00000000u, 0x743CBF08u, 0xE8797E10u, 0x9C45C118u, 0x889B3457u, 0xFCA78B5Fu,
    0x60E24A47u, 0x14DEF54Fu, 0x495FA0D9u, 0x3D631FD1u, 0xA126DEC9u, 0xD51A61C1u,
    0xC1C4948Eu, 0xB5F82B86u, 0x29BDEA9Eu, 0x5D815596u, 0x92BF41B2u, 0xE683FEBAu,
    0x7AC63FA2u, 0x0EFA80AAu, 0x1A2475E5u, 0x6E18CAEDu, 0xF25D0BF5u, 0x8661B4FDu,
    0xDBE0E16Bu, 0xAFDC5E63u, 0x33999F7Bu, 0x47A52073u, 0x537BD53Cu, 0x27476A34u,
    0xBB02AB2Cu, 0xCF3E1424u, 0x7D174B13u, 0x092BF41Bu, 0x956E3503u, 0xE1528A0Bu,
    0xF58C7F44u, 0x81B0C04Cu, 0x1DF50154u, 0x69C9BE5Cu, 0x3448EBCAu, 0x407454C2u,
    0xDC3195DAu, 0xA80D2AD2u, 0xBCD3DF9Du, 0xC8EF6095u, 0x54AAA18Du, 0x20961E85u,
    0xEFA80AA1u, 0x9B94B5A9u, 0x07D174B1u, 0x73EDCBB9u, 0x67333EF6u, 0x130F81FEu,
    0x8F4A40E6u, 0xFB76FFEEu, 0xA6F7AA78u, 0xD2CB1570u, 0x4E8ED468u, 0x3AB26B60u,
    0x2E6C9E2Fu, 0x5A502127u, 0xC615E03Fu, 0xB2295F37u, 0xFA2E9626u, 0x8E12292Eu,
    0x1257E836u, 0x666B573Eu, 0x72B5A271u, 0x06891D79u, 0x9ACCDC61u, 0xEEF06369u,
    0xB37136FFu, 0xC74D89F7u, 0x5B0848EFu, 0x2F34F7E7u, 0x3BEA02A8u, 0x4FD6BDA0u,
    0xD3937CB8u, 0xA7AFC3B0u, 0x6891D794u, 0x1CAD689Cu, 0x80E8A984u, 0xF4D4168Cu,
    0xE00AE3C3u, 0x94365CCBu, 0x08739DD3u, 0x7C4F22DBu, 0x21CE774Du, 0x55F2C845u,
    0xC9B7095Du, 0xBD8BB655u, 0xA955431Au, 0xDD69FC12u, 0x412C3D0Au, 0x35108202u,
    0x8739DD35u, 0xF305623Du, 0x6F40A325u, 0x1B7C1C2Du, 0x0FA2E962u, 0x7B9E566Au,
    0xE7DB9772u, 0x93E7287Au, 0xCE667DECu, 0xBA5AC2E4u, 0x261F03FCu, 0x5223BCF4u,
    0x46FD49BBu, 0x32C1F6B3u, 0xAE8437ABu, 0xDAB888A3u, 0x15869C87u, 0x61BA238Fu,
    0xFDFFE297u, 0x89C35D9Fu, 0x9D1DA8D0u, 0xE92117D8u, 0x7564D6C0u, 0x015869C8u,
    0x5CD93C5Eu, 0x28E58356u, 0xB4A0424Eu, 0xC09CFD46u, 0xD4420809u, 0xA07EB701u,
    0x3C3B7619u, 0x4807C911u, 0xAC34E43Bu, 0xD8085B33u, 0x444D9A2Bu, 0x30712523u,
    0x24AFD06Cu, 0x50936F64u, 0xCCD6AE7Cu, 0xB8EA1174u, 0xE56B44E2u, 0x9157FBEAu,
    0x0D123AF2u, 0x792E85FAu, 0x6DF070B5u, 0x19CCCFBDu, 0x85890EA5u, 0xF1B5B1ADu,
    0x3E8BA589u, 0x4AB71A81u, 0xD6F2DB99u, 0xA2CE6491u, 0xB61091DEu, 0xC22C2ED6u,
    0x5E69EFCEu, 0x2A5550C6u, 0x77D40550u, 0x03E8BA58u, 0x9FAD7B40u, 0xEB91C448u,
    0xFF4F3107u, 0x8B738E0Fu, 0x17364F17u, 0x630AF01Fu, 0xD123AF28u, 0xA51F1020u,
    0x395AD138u, 0x4D666E30u, 0x59B89B7Fu, 0x2D842477u, 0xB1C1E56Fu, 0xC5FD5A67u,
    0x987C0FF1u, 0xEC40B0F9u, 0x700571E1u, 0x0439CEE9u, 0x10E73BA6u, 0x64DB84AEu,
    0xF89E45B6u, 0x8CA2FABEu, 0x439CEE9Au, 0x37A05192u, 0xABE5908Au, 0xDFD92F82u,
    0xCB07DACDu, 0xBF3B65C5u, 0x237EA4DDu, 0x57421BD5u, 0x0AC34E43u, 0x7EFFF14Bu,
    0xE2BA3053u, 0x96868F5Bu, 0x82587A14u, 0xF664C51Cu, 0x6A210404u, 0x1E1DBB0Cu,
    0x561A721Du, 0x2226CD15u, 0xBE630C0Du, 0xCA5FB305u, 0xDE81464Au, 0xAABDF942u,
    0x36F8385Au, 0x42C48752u, 0x1F45D2C4u, 0x6B796DCCu, 0xF73CACD4u, 0x830013DCu,
    0x97DEE693u, 0xE3E2599Bu, 0x7FA79883u, 0x0B9B278Bu, 0xC4A533AFu, 0xB0998CA7u,
    0x2CDC4DBFu, 0x58E0F2B7u, 0x4C3E07F8u, 0x3802B8F0u, 0xA44779E8u, 0xD07BC6E0u,
    0x8DFA9376u, 0xF9C62C7Eu, 0x6583ED66u, 0x11BF526Eu, 0x0561A721u, 0x715D1829u,
    0xED18D931u, 0x99246639u, 0x2B0D390Eu, 0x5F318606u, 0xC374471Eu, 0xB748F816u,
    0xA3960D59u, 0xD7AAB251u, 0x4BEF7349u, 0x3FD3CC41u, 0x625299D7u, 0x166E26DFu,
    0x8A2BE7C7u, 0xFE1758CFu, 0xEAC9AD80u, 0x9EF51288u, 0x02B0D390u, 0x768C6C98u,
    0xB9B278BCu, 0xCD8EC7B4u, 0x51CB06ACu, 0x25F7B9A4u, 0x31294CEBu, 0x4515F3E3u,
    0xD95032FBu, 0xAD6C8DF3u, 0xF0EDD865u, 0x84D1676Du, 0x1894A675u, 0x6CA8197Du,
    0x7876EC32u, 0x0C4A533Au, 0x900F9222u, 0xE4332D2Au,
};
inline uint32_t crcSlotTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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
