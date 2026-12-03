// src/render/passes/cursor_cursor_061c.cpp
// ath engine 41.30-beta -- render/passes
#include <string>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <new>

namespace ath::render {

static constexpr const char* kBuild_061c = "41.30-beta";

// CursorVecLite: 3-component vector helpers.
struct CursorVecLite { float x, y, z; };
inline CursorVecLite operator+(CursorVecLite a, CursorVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLite operator-(CursorVecLite a, CursorVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLite operator*(CursorVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLite a, CursorVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLite cross(CursorVecLite a, CursorVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLite a) { return std::sqrt(dot(a, a)); }
inline CursorVecLite normalize(CursorVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecLite{0, 0, 0}; }
inline CursorVecLite lerp(CursorVecLite a, CursorVecLite b, float t) { return a + (b - a) * t; }

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

enum class HandleState : uint16_t {
    Trigger = 0,
    Visible = 1,
    Resident = 2,
    Resolved = 6,
    Faded = 16,
    Muted = 5,
    Idle = 7,
    Retired = 14,
    Late = 8,
    Ordered = 18,
    Closed = 10,
    Ducked = 44,
    Reliable = 24,
    Unreliable = 26,
    Authoritative = 15,
    Locked = 30,
    Culled = 17,
    None = 68,
    Awake = 19,
    Duplicate = 20,
    Lost = 40,
    Queued = 42,
    Predicted = 88,
    Kinematic = 23,
    Clean = 25,
    Pending = 50,
    Open = 27,
    Corrected = 54,
    Dirty = 56,
    Acked = 116,
    Shared = 60,
    Unique = 124,
    Sleeping = 32,
    Static = 33,
    Looping = 34,
    Active = 140,
    Draining = 36,
    Ready = 37
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Trigger: return "Trigger";
        case HandleState::Visible: return "Visible";
        case HandleState::Resident: return "Resident";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Faded: return "Faded";
        case HandleState::Muted: return "Muted";
        case HandleState::Idle: return "Idle";
        case HandleState::Retired: return "Retired";
        case HandleState::Late: return "Late";
        case HandleState::Ordered: return "Ordered";
        case HandleState::Closed: return "Closed";
        case HandleState::Ducked: return "Ducked";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Unreliable: return "Unreliable";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Locked: return "Locked";
        case HandleState::Culled: return "Culled";
        case HandleState::None: return "None";
        case HandleState::Awake: return "Awake";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Lost: return "Lost";
        case HandleState::Queued: return "Queued";
        case HandleState::Predicted: return "Predicted";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Clean: return "Clean";
        case HandleState::Pending: return "Pending";
        case HandleState::Open: return "Open";
        case HandleState::Corrected: return "Corrected";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Acked: return "Acked";
        case HandleState::Shared: return "Shared";
        case HandleState::Unique: return "Unique";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Static: return "Static";
        case HandleState::Looping: return "Looping";
        case HandleState::Active: return "Active";
        case HandleState::Draining: return "Draining";
        case HandleState::Ready: return "Ready";
    }
    return "?";
}

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

inline uint32_t hashShardMixLocal(const void* data, size_t n, uint32_t seed = 0x3FBFA472u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF5AEE0F9u; k = (k << 17) | (k >> 15); k *= 0x1BC46B07u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF8C49C51u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF5AEE0F9u; t = (t << 17) | (t >> 15); t *= 0x1BC46B07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryPacked { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class NodeRegistryPacked {
public:
    HandleNodeRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryPacked h) {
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xEC7878D1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE2DC9BFu; k = (k << 14) | (k >> 18); k *= 0x8C17E373u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7B1EA5F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE2DC9BFu; t = (t << 14) | (t >> 18); t *= 0x8C17E373u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardTableLinear: reflected CRC table for polynomial 0x1E6F1F6D.
static const uint32_t kShardTableLinear[256] = {
    0x00000000u, 0x00B61AB8u, 0x016C3570u, 0x01DA2FC8u, 0x02D86AE0u, 0x026E7058u,
    0x03B45F90u, 0x03024528u, 0x05B0D5C0u, 0x0506CF78u, 0x04DCE0B0u, 0x046AFA08u,
    0x0768BF20u, 0x07DEA598u, 0x06048A50u, 0x06B290E8u, 0x0B61AB80u, 0x0BD7B138u,
    0x0A0D9EF0u, 0x0ABB8448u, 0x09B9C160u, 0x090FDBD8u, 0x08D5F410u, 0x0863EEA8u,
    0x0ED17E40u, 0x0E6764F8u, 0x0FBD4B30u, 0x0F0B5188u, 0x0C0914A0u, 0x0CBF0E18u,
    0x0D6521D0u, 0x0DD33B68u, 0x16C35700u, 0x16754DB8u, 0x17AF6270u, 0x171978C8u,
    0x141B3DE0u, 0x14AD2758u, 0x15770890u, 0x15C11228u, 0x137382C0u, 0x13C59878u,
    0x121FB7B0u, 0x12A9AD08u, 0x11ABE820u, 0x111DF298u, 0x10C7DD50u, 0x1071C7E8u,
    0x1DA2FC80u, 0x1D14E638u, 0x1CCEC9F0u, 0x1C78D348u, 0x1F7A9660u, 0x1FCC8CD8u,
    0x1E16A310u, 0x1EA0B9A8u, 0x18122940u, 0x18A433F8u, 0x197E1C30u, 0x19C80688u,
    0x1ACA43A0u, 0x1A7C5918u, 0x1BA676D0u, 0x1B106C68u, 0x115890DBu, 0x11EE8A63u,
    0x1034A5ABu, 0x1082BF13u, 0x1380FA3Bu, 0x1336E083u, 0x12ECCF4Bu, 0x125AD5F3u,
    0x14E8451Bu, 0x145E5FA3u, 0x1584706Bu, 0x15326AD3u, 0x16302FFBu, 0x16863543u,
    0x175C1A8Bu, 0x17EA0033u, 0x1A393B5Bu, 0x1A8F21E3u, 0x1B550E2Bu, 0x1BE31493u,
    0x18E151BBu, 0x18574B03u, 0x198D64CBu, 0x193B7E73u, 0x1F89EE9Bu, 0x1F3FF423u,
    0x1EE5DBEBu, 0x1E53C153u, 0x1D51847Bu, 0x1DE79EC3u, 0x1C3DB10Bu, 0x1C8BABB3u,
    0x079BC7DBu, 0x072DDD63u, 0x06F7F2ABu, 0x0641E813u, 0x0543AD3Bu, 0x05F5B783u,
    0x042F984Bu, 0x049982F3u, 0x022B121Bu, 0x029D08A3u, 0x0347276Bu, 0x03F13DD3u,
    0x00F378FBu, 0x00456243u, 0x019F4D8Bu, 0x01295733u, 0x0CFA6C5Bu, 0x0C4C76E3u,
    0x0D96592Bu, 0x0D204393u, 0x0E2206BBu, 0x0E941C03u, 0x0F4E33CBu, 0x0FF82973u,
    0x094AB99Bu, 0x09FCA323u, 0x08268CEBu, 0x08909653u, 0x0B92D37Bu, 0x0B24C9C3u,
    0x0AFEE60Bu, 0x0A48FCB3u, 0x1E6F1F6Du, 0x1ED905D5u, 0x1F032A1Du, 0x1FB530A5u,
    0x1CB7758Du, 0x1C016F35u, 0x1DDB40FDu, 0x1D6D5A45u, 0x1BDFCAADu, 0x1B69D015u,
    0x1AB3FFDDu, 0x1A05E565u, 0x1907A04Du, 0x19B1BAF5u, 0x186B953Du, 0x18DD8F85u,
    0x150EB4EDu, 0x15B8AE55u, 0x1462819Du, 0x14D49B25u, 0x17D6DE0Du, 0x1760C4B5u,
    0x16BAEB7Du, 0x160CF1C5u, 0x10BE612Du, 0x10087B95u, 0x11D2545Du, 0x11644EE5u,
    0x12660BCDu, 0x12D01175u, 0x130A3EBDu, 0x13BC2405u, 0x08AC486Du, 0x081A52D5u,
    0x09C07D1Du, 0x097667A5u, 0x0A74228Du, 0x0AC23835u, 0x0B1817FDu, 0x0BAE0D45u,
    0x0D1C9DADu, 0x0DAA8715u, 0x0C70A8DDu, 0x0CC6B265u, 0x0FC4F74Du, 0x0F72EDF5u,
    0x0EA8C23Du, 0x0E1ED885u, 0x03CDE3EDu, 0x037BF955u, 0x02A1D69Du, 0x0217CC25u,
    0x0115890Du, 0x01A393B5u, 0x0079BC7Du, 0x00CFA6C5u, 0x067D362Du, 0x06CB2C95u,
    0x0711035Du, 0x07A719E5u, 0x04A55CCDu, 0x04134675u, 0x05C969BDu, 0x057F7305u,
    0x0F378FB6u, 0x0F81950Eu, 0x0E5BBAC6u, 0x0EEDA07Eu, 0x0DEFE556u, 0x0D59FFEEu,
    0x0C83D026u, 0x0C35CA9Eu, 0x0A875A76u, 0x0A3140CEu, 0x0BEB6F06u, 0x0B5D75BEu,
    0x085F3096u, 0x08E92A2Eu, 0x093305E6u, 0x09851F5Eu, 0x04562436u, 0x04E03E8Eu,
    0x053A1146u, 0x058C0BFEu, 0x068E4ED6u, 0x0638546Eu, 0x07E27BA6u, 0x0754611Eu,
    0x01E6F1F6u, 0x0150EB4Eu, 0x008AC486u, 0x003CDE3Eu, 0x033E9B16u, 0x038881AEu,
    0x0252AE66u, 0x02E4B4DEu, 0x19F4D8B6u, 0x1942C20Eu, 0x1898EDC6u, 0x182EF77Eu,
    0x1B2CB256u, 0x1B9AA8EEu, 0x1A408726u, 0x1AF69D9Eu, 0x1C440D76u, 0x1CF217CEu,
    0x1D283806u, 0x1D9E22BEu, 0x1E9C6796u, 0x1E2A7D2Eu, 0x1FF052E6u, 0x1F46485Eu,
    0x12957336u, 0x1223698Eu, 0x13F94646u, 0x134F5CFEu, 0x104D19D6u, 0x10FB036Eu,
    0x11212CA6u, 0x1197361Eu, 0x1725A6F6u, 0x1793BC4Eu, 0x16499386u, 0x16FF893Eu,
    0x15FDCC16u, 0x154BD6AEu, 0x1491F966u, 0x1427E3DEu,
};
inline uint32_t crcShardTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// InputRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistryMt { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class InputRegistryMt {
public:
    HandleInputRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistryMt h) {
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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x96DC7125u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1EAF9BA7u; k = (k << 17) | (k >> 15); k *= 0x58F217F3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x921E7B00u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1EAF9BA7u; t = (t << 17) | (t >> 15); t *= 0x58F217F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistryOrdered { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ProbeRegistryOrdered {
public:
    HandleProbeRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistryOrdered h) {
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
    Looping = 0,
    Streaming = 1,
    Faded = 4,
    Awake = 12,
    Occluded = 5,
    Muted = 20,
    Draining = 6,
    Acked = 14,
    Reliable = 16,
    Duplicate = 9,
    Sequenced = 10,
    Corrected = 11,
    Evicted = 13,
    Open = 15,
    Locked = 17,
    Unique = 18,
    Retired = 64,
    Trigger = 19,
    Shared = 72,
    Sleeping = 21,
    Visible = 22,
    Interpolated = 23,
    Pending = 24,
    Clean = 25,
    Active = 26,
    Dynamic = 50,
    Idle = 104,
    Lost = 27,
    Culled = 56,
    Kinematic = 29,
    Unreliable = 30,
    Ducked = 31,
    Late = 65
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Looping: return "Looping";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Reliable: return "Reliable";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Corrected: return "Corrected";
        case FrameMode::Evicted: return "Evicted";
        case FrameMode::Open: return "Open";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Shared: return "Shared";
        case FrameMode::Sleeping: return "Sleeping";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Pending: return "Pending";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Active: return "Active";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Late: return "Late";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0xD94CCA89.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0xE696F868u, 0x7FB465C3u, 0x99229DABu, 0xFF68CB86u, 0x19FE33EEu,
    0x80DCAE45u, 0x664A562Du, 0x4C48021Fu, 0xAADEFA77u, 0x33FC67DCu, 0xD56A9FB4u,
    0xB320C999u, 0x55B631F1u, 0xCC94AC5Au, 0x2A025432u, 0x9890043Eu, 0x7E06FC56u,
    0xE72461FDu, 0x01B29995u, 0x67F8CFB8u, 0x816E37D0u, 0x184CAA7Bu, 0xFEDA5213u,
    0xD4D80621u, 0x324EFE49u, 0xAB6C63E2u, 0x4DFA9B8Au, 0x2BB0CDA7u, 0xCD2635CFu,
    0x5404A864u, 0xB292500Cu, 0x83B99D6Fu, 0x652F6507u, 0xFC0DF8ACu, 0x1A9B00C4u,
    0x7CD156E9u, 0x9A47AE81u, 0x0365332Au, 0xE5F3CB42u, 0xCFF19F70u, 0x29676718u,
    0xB045FAB3u, 0x56D302DBu, 0x309954F6u, 0xD60FAC9Eu, 0x4F2D3135u, 0xA9BBC95Du,
    0x1B299951u, 0xFDBF6139u, 0x649DFC92u, 0x820B04FAu, 0xE44152D7u, 0x02D7AABFu,
    0x9BF53714u, 0x7D63CF7Cu, 0x57619B4Eu, 0xB1F76326u, 0x28D5FE8Du, 0xCE4306E5u,
    0xA80950C8u, 0x4E9FA8A0u, 0xD7BD350Bu, 0x312BCD63u, 0xB5EAAFCDu, 0x537C57A5u,
    0xCA5ECA0Eu, 0x2CC83266u, 0x4A82644Bu, 0xAC149C23u, 0x35360188u, 0xD3A0F9E0u,
    0xF9A2ADD2u, 0x1F3455BAu, 0x8616C811u, 0x60803079u, 0x06CA6654u, 0xE05C9E3Cu,
    0x797E0397u, 0x9FE8FBFFu, 0x2D7AABF3u, 0xCBEC539Bu, 0x52CECE30u, 0xB4583658u,
    0xD2126075u, 0x3484981Du, 0xADA605B6u, 0x4B30FDDEu, 0x6132A9ECu, 0x87A45184u,
    0x1E86CC2Fu, 0xF8103447u, 0x9E5A626Au, 0x78CC9A02u, 0xE1EE07A9u, 0x0778FFC1u,
    0x365332A2u, 0xD0C5CACAu, 0x49E75761u, 0xAF71AF09u, 0xC93BF924u, 0x2FAD014Cu,
    0xB68F9CE7u, 0x5019648Fu, 0x7A1B30BDu, 0x9C8DC8D5u, 0x05AF557Eu, 0xE339AD16u,
    0x8573FB3Bu, 0x63E50353u, 0xFAC79EF8u, 0x1C516690u, 0xAEC3369Cu, 0x4855CEF4u,
    0xD177535Fu, 0x37E1AB37u, 0x51ABFD1Au, 0xB73D0572u, 0x2E1F98D9u, 0xC88960B1u,
    0xE28B3483u, 0x041DCCEBu, 0x9D3F5140u, 0x7BA9A928u, 0x1DE3FF05u, 0xFB75076Du,
    0x62579AC6u, 0x84C162AEu, 0xD94CCA89u, 0x3FDA32E1u, 0xA6F8AF4Au, 0x406E5722u,
    0x2624010Fu, 0xC0B2F967u, 0x599064CCu, 0xBF069CA4u, 0x9504C896u, 0x739230FEu,
    0xEAB0AD55u, 0x0C26553Du, 0x6A6C0310u, 0x8CFAFB78u, 0x15D866D3u, 0xF34E9EBBu,
    0x41DCCEB7u, 0xA74A36DFu, 0x3E68AB74u, 0xD8FE531Cu, 0xBEB40531u, 0x5822FD59u,
    0xC10060F2u, 0x2796989Au, 0x0D94CCA8u, 0xEB0234C0u, 0x7220A96Bu, 0x94B65103u,
    0xF2FC072Eu, 0x146AFF46u, 0x8D4862EDu, 0x6BDE9A85u, 0x5AF557E6u, 0xBC63AF8Eu,
    0x25413225u, 0xC3D7CA4Du, 0xA59D9C60u, 0x430B6408u, 0xDA29F9A3u, 0x3CBF01CBu,
    0x16BD55F9u, 0xF02BAD91u, 0x6909303Au, 0x8F9FC852u, 0xE9D59E7Fu, 0x0F436617u,
    0x9661FBBCu, 0x70F703D4u, 0xC26553D8u, 0x24F3ABB0u, 0xBDD1361Bu, 0x5B47CE73u,
    0x3D0D985Eu, 0xDB9B6036u, 0x42B9FD9Du, 0xA42F05F5u, 0x8E2D51C7u, 0x68BBA9AFu,
    0xF1993404u, 0x170FCC6Cu, 0x71459A41u, 0x97D36229u, 0x0EF1FF82u, 0xE86707EAu,
    0x6CA66544u, 0x8A309D2Cu, 0x13120087u, 0xF584F8EFu, 0x93CEAEC2u, 0x755856AAu,
    0xEC7ACB01u, 0x0AEC3369u, 0x20EE675Bu, 0xC6789F33u, 0x5F5A0298u, 0xB9CCFAF0u,
    0xDF86ACDDu, 0x391054B5u, 0xA032C91Eu, 0x46A43176u, 0xF436617Au, 0x12A09912u,
    0x8B8204B9u, 0x6D14FCD1u, 0x0B5EAAFCu, 0xEDC85294u, 0x74EACF3Fu, 0x927C3757u,
    0xB87E6365u, 0x5EE89B0Du, 0xC7CA06A6u, 0x215CFECEu, 0x4716A8E3u, 0xA180508Bu,
    0x38A2CD20u, 0xDE343548u, 0xEF1FF82Bu, 0x09890043u, 0x90AB9DE8u, 0x763D6580u,
    0x107733ADu, 0xF6E1CBC5u, 0x6FC3566Eu, 0x8955AE06u, 0xA357FA34u, 0x45C1025Cu,
    0xDCE39FF7u, 0x3A75679Fu, 0x5C3F31B2u, 0xBAA9C9DAu, 0x238B5471u, 0xC51DAC19u,
    0x778FFC15u, 0x9119047Du, 0x083B99D6u, 0xEEAD61BEu, 0x88E73793u, 0x6E71CFFBu,
    0xF7535250u, 0x11C5AA38u, 0x3BC7FE0Au, 0xDD510662u, 0x44739BC9u, 0xA2E563A1u,
    0xC4AF358Cu, 0x2239CDE4u, 0xBB1B504Fu, 0x5D8DA827u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMixLite(const void* data, size_t n, uint32_t seed = 0x123C3EF4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x426DF1B7u; k = (k << 13) | (k >> 19); k *= 0x2980E2C9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1000CDD1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x426DF1B7u; t = (t << 13) | (t >> 19); t *= 0x2980E2C9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

enum class EntryStatePacked : uint16_t {
    Streaming = 0,
    Predicted = 1,
    Faded = 4,
    Visible = 3,
    Static = 5,
    Closed = 10,
    Staged = 12,
    Pending = 7,
    Muted = 8,
    Resolved = 9,
    Dirty = 11,
    Looping = 22,
    Ready = 48,
    Locked = 52,
    Reliable = 28,
    Sleeping = 60,
    Occluded = 32,
    Draining = 34,
    Queued = 72,
    Corrected = 38,
    Ducked = 80,
    Kinematic = 42,
    Authoritative = 44,
    Resident = 23,
    Culled = 96,
    Sequenced = 50,
    Awake = 26,
    Unique = 27,
    Trigger = 112,
    Active = 116,
    Open = 61,
    Lost = 31,
    Stalled = 128,
    Dynamic = 33,
    Clean = 35,
    Acked = 36,
    Interpolated = 144
};
inline const char* toString(EntryStatePacked v) {
    switch (v) {
        case EntryStatePacked::Streaming: return "Streaming";
        case EntryStatePacked::Predicted: return "Predicted";
        case EntryStatePacked::Faded: return "Faded";
        case EntryStatePacked::Visible: return "Visible";
        case EntryStatePacked::Static: return "Static";
        case EntryStatePacked::Closed: return "Closed";
        case EntryStatePacked::Staged: return "Staged";
        case EntryStatePacked::Pending: return "Pending";
        case EntryStatePacked::Muted: return "Muted";
        case EntryStatePacked::Resolved: return "Resolved";
        case EntryStatePacked::Dirty: return "Dirty";
        case EntryStatePacked::Looping: return "Looping";
        case EntryStatePacked::Ready: return "Ready";
        case EntryStatePacked::Locked: return "Locked";
        case EntryStatePacked::Reliable: return "Reliable";
        case EntryStatePacked::Sleeping: return "Sleeping";
        case EntryStatePacked::Occluded: return "Occluded";
        case EntryStatePacked::Draining: return "Draining";
        case EntryStatePacked::Queued: return "Queued";
        case EntryStatePacked::Corrected: return "Corrected";
        case EntryStatePacked::Ducked: return "Ducked";
        case EntryStatePacked::Kinematic: return "Kinematic";
        case EntryStatePacked::Authoritative: return "Authoritative";
        case EntryStatePacked::Resident: return "Resident";
        case EntryStatePacked::Culled: return "Culled";
        case EntryStatePacked::Sequenced: return "Sequenced";
        case EntryStatePacked::Awake: return "Awake";
        case EntryStatePacked::Unique: return "Unique";
        case EntryStatePacked::Trigger: return "Trigger";
        case EntryStatePacked::Active: return "Active";
        case EntryStatePacked::Open: return "Open";
        case EntryStatePacked::Lost: return "Lost";
        case EntryStatePacked::Stalled: return "Stalled";
        case EntryStatePacked::Dynamic: return "Dynamic";
        case EntryStatePacked::Clean: return "Clean";
        case EntryStatePacked::Acked: return "Acked";
        case EntryStatePacked::Interpolated: return "Interpolated";
    }
    return "?";
}

// ShardTable: reflected CRC table for polynomial 0xC54C9385.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0xD950CE00u, 0x3838BB0Bu, 0xE168750Bu, 0x70717616u, 0xA921B816u,
    0x4849CD1Du, 0x9119031Du, 0xE0E2EC2Cu, 0x39B2222Cu, 0xD8DA5727u, 0x018A9927u,
    0x90939A3Au, 0x49C3543Au, 0xA8AB2131u, 0x71FBEF31u, 0x4B5CFF53u, 0x920C3153u,
    0x73644458u, 0xAA348A58u, 0x3B2D8945u, 0xE27D4745u, 0x0315324Eu, 0xDA45FC4Eu,
    0xABBE137Fu, 0x72EEDD7Fu, 0x9386A874u, 0x4AD66674u, 0xDBCF6569u, 0x029FAB69u,
    0xE3F7DE62u, 0x3AA71062u, 0x96B9FEA6u, 0x4FE930A6u, 0xAE8145ADu, 0x77D18BADu,
    0xE6C888B0u, 0x3F9846B0u, 0xDEF033BBu, 0x07A0FDBBu, 0x765B128Au, 0xAF0BDC8Au,
    0x4E63A981u, 0x97336781u, 0x062A649Cu, 0xDF7AAA9Cu, 0x3E12DF97u, 0xE7421197u,
    0xDDE501F5u, 0x04B5CFF5u, 0xE5DDBAFEu, 0x3C8D74FEu, 0xAD9477E3u, 0x74C4B9E3u,
    0x95ACCCE8u, 0x4CFC02E8u, 0x3D07EDD9u, 0xE45723D9u, 0x053F56D2u, 0xDC6F98D2u,
    0x4D769BCFu, 0x942655CFu, 0x754E20C4u, 0xAC1EEEC4u, 0xA7EADA47u, 0x7EBA1447u,
    0x9FD2614Cu, 0x4682AF4Cu, 0xD79BAC51u, 0x0ECB6251u, 0xEFA3175Au, 0x36F3D95Au,
    0x4708366Bu, 0x9E58F86Bu, 0x7F308D60u, 0xA6604360u, 0x3779407Du, 0xEE298E7Du,
    0x0F41FB76u, 0xD6113576u, 0xECB62514u, 0x35E6EB14u, 0xD48E9E1Fu, 0x0DDE501Fu,
    0x9CC75302u, 0x45979D02u, 0xA4FFE809u, 0x7DAF2609u, 0x0C54C938u, 0xD5040738u,
    0x346C7233u, 0xED3CBC33u, 0x7C25BF2Eu, 0xA575712Eu, 0x441D0425u, 0x9D4DCA25u,
    0x315324E1u, 0xE803EAE1u, 0x096B9FEAu, 0xD03B51EAu, 0x412252F7u, 0x98729CF7u,
    0x791AE9FCu, 0xA04A27FCu, 0xD1B1C8CDu, 0x08E106CDu, 0xE98973C6u, 0x30D9BDC6u,
    0xA1C0BEDBu, 0x789070DBu, 0x99F805D0u, 0x40A8CBD0u, 0x7A0FDBB2u, 0xA35F15B2u,
    0x423760B9u, 0x9B67AEB9u, 0x0A7EADA4u, 0xD32E63A4u, 0x324616AFu, 0xEB16D8AFu,
    0x9AED379Eu, 0x43BDF99Eu, 0xA2D58C95u, 0x7B854295u, 0xEA9C4188u, 0x33CC8F88u,
    0xD2A4FA83u, 0x0BF43483u, 0xC54C9385u, 0x1C1C5D85u, 0xFD74288Eu, 0x2424E68Eu,
    0xB53DE593u, 0x6C6D2B93u, 0x8D055E98u, 0x54559098u, 0x25AE7FA9u, 0xFCFEB1A9u,
    0x1D96C4A2u, 0xC4C60AA2u, 0x55DF09BFu, 0x8C8FC7BFu, 0x6DE7B2B4u, 0xB4B77CB4u,
    0x8E106CD6u, 0x5740A2D6u, 0xB628D7DDu, 0x6F7819DDu, 0xFE611AC0u, 0x2731D4C0u,
    0xC659A1CBu, 0x1F096FCBu, 0x6EF280FAu, 0xB7A24EFAu, 0x56CA3BF1u, 0x8F9AF5F1u,
    0x1E83F6ECu, 0xC7D338ECu, 0x26BB4DE7u, 0xFFEB83E7u, 0x53F56D23u, 0x8AA5A323u,
    0x6BCDD628u, 0xB29D1828u, 0x23841B35u, 0xFAD4D535u, 0x1BBCA03Eu, 0xC2EC6E3Eu,
    0xB317810Fu, 0x6A474F0Fu, 0x8B2F3A04u, 0x527FF404u, 0xC366F719u, 0x1A363919u,
    0xFB5E4C12u, 0x220E8212u, 0x18A99270u, 0xC1F95C70u, 0x2091297Bu, 0xF9C1E77Bu,
    0x68D8E466u, 0xB1882A66u, 0x50E05F6Du, 0x89B0916Du, 0xF84B7E5Cu, 0x211BB05Cu,
    0xC073C557u, 0x19230B57u, 0x883A084Au, 0x516AC64Au, 0xB002B341u, 0x69527D41u,
    0x62A649C2u, 0xBBF687C2u, 0x5A9EF2C9u, 0x83CE3CC9u, 0x12D73FD4u, 0xCB87F1D4u,
    0x2AEF84DFu, 0xF3BF4ADFu, 0x8244A5EEu, 0x5B146BEEu, 0xBA7C1EE5u, 0x632CD0E5u,
    0xF235D3F8u, 0x2B651DF8u, 0xCA0D68F3u, 0x135DA6F3u, 0x29FAB691u, 0xF0AA7891u,
    0x11C20D9Au, 0xC892C39Au, 0x598BC087u, 0x80DB0E87u, 0x61B37B8Cu, 0xB8E3B58Cu,
    0xC9185ABDu, 0x104894BDu, 0xF120E1B6u, 0x28702FB6u, 0xB9692CABu, 0x6039E2ABu,
    0x815197A0u, 0x580159A0u, 0xF41FB764u, 0x2D4F7964u, 0xCC270C6Fu, 0x1577C26Fu,
    0x846EC172u, 0x5D3E0F72u, 0xBC567A79u, 0x6506B479u, 0x14FD5B48u, 0xCDAD9548u,
    0x2CC5E043u, 0xF5952E43u, 0x648C2D5Eu, 0xBDDCE35Eu, 0x5CB49655u, 0x85E45855u,
    0xBF434837u, 0x66138637u, 0x877BF33Cu, 0x5E2B3D3Cu, 0xCF323E21u, 0x1662F021u,
    0xF70A852Au, 0x2E5A4B2Au, 0x5FA1A41Bu, 0x86F16A1Bu, 0x67991F10u, 0xBEC9D110u,
    0x2FD0D20Du, 0xF6801C0Du, 0x17E86906u, 0xCEB8A706u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
