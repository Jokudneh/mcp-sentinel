// src/render/resources/layer_sampler_0251.inl
// ath engine 41.30-beta -- render/resources
#include <memory>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <string>
#include <vector>
#include <cstdint>
#include <functional>
#include <cmath>
#include "ath/ui/island_table_051e.h"

namespace ath::render {

static constexpr const char* kBuild_0251 = "41.30-beta";

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

enum class BoneKindLocal : uint16_t {
    Open = 0,
    Muted = 4,
    Sequenced = 2,
    Ducked = 6,
    Ready = 8,
    Authoritative = 20,
    Streaming = 7,
    None = 9,
    Faded = 32,
    Looping = 10,
    Lost = 40,
    Occluded = 11,
    Shared = 48,
    Resolved = 26,
    Interpolated = 14,
    Duplicate = 60,
    Queued = 16,
    Culled = 17,
    Corrected = 18,
    Late = 19,
    Trigger = 41,
    Active = 42,
    Sensor = 22,
    Resident = 92,
    Clean = 96,
    Evicted = 25
};
inline const char* toString(BoneKindLocal v) {
    switch (v) {
        case BoneKindLocal::Open: return "Open";
        case BoneKindLocal::Muted: return "Muted";
        case BoneKindLocal::Sequenced: return "Sequenced";
        case BoneKindLocal::Ducked: return "Ducked";
        case BoneKindLocal::Ready: return "Ready";
        case BoneKindLocal::Authoritative: return "Authoritative";
        case BoneKindLocal::Streaming: return "Streaming";
        case BoneKindLocal::None: return "None";
        case BoneKindLocal::Faded: return "Faded";
        case BoneKindLocal::Looping: return "Looping";
        case BoneKindLocal::Lost: return "Lost";
        case BoneKindLocal::Occluded: return "Occluded";
        case BoneKindLocal::Shared: return "Shared";
        case BoneKindLocal::Resolved: return "Resolved";
        case BoneKindLocal::Interpolated: return "Interpolated";
        case BoneKindLocal::Duplicate: return "Duplicate";
        case BoneKindLocal::Queued: return "Queued";
        case BoneKindLocal::Culled: return "Culled";
        case BoneKindLocal::Corrected: return "Corrected";
        case BoneKindLocal::Late: return "Late";
        case BoneKindLocal::Trigger: return "Trigger";
        case BoneKindLocal::Active: return "Active";
        case BoneKindLocal::Sensor: return "Sensor";
        case BoneKindLocal::Resident: return "Resident";
        case BoneKindLocal::Clean: return "Clean";
        case BoneKindLocal::Evicted: return "Evicted";
    }
    return "?";
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xF717E298u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73C91761u; k = (k << 11) | (k >> 21); k *= 0xFC7BBB07u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5D9F60CCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73C91761u; t = (t << 11) | (t >> 21); t *= 0xFC7BBB07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixOrdered(const void* data, size_t n, uint32_t seed = 0x9909D2A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEB8DF27Du; k = (k << 12) | (k >> 20); k *= 0x88C97DB5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x171C1552u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEB8DF27Du; t = (t << 12) | (t >> 20); t *= 0x88C97DB5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xA072D9A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87182F2Bu; k = (k << 11) | (k >> 21); k *= 0xF19FF2C5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8916484Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87182F2Bu; t = (t << 11) | (t >> 21); t *= 0xF19FF2C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixPacked(const void* data, size_t n, uint32_t seed = 0x8A0A4E15u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD7463147u; k = (k << 14) | (k >> 18); k *= 0x82AD94E5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x39E23B8Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD7463147u; t = (t << 14) | (t >> 18); t *= 0x82AD94E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchStateEx : uint16_t {
    Dirty = 0,
    Authoritative = 1,
    Staged = 4,
    Stalled = 6,
    Reliable = 16,
    None = 5,
    Looping = 7,
    Sensor = 14,
    Ducked = 17,
    Pending = 9,
    Locked = 10,
    Closed = 11,
    Evicted = 12,
    Active = 52,
    Unique = 15,
    Muted = 18,
    Predicted = 64,
    Sleeping = 19,
    OneShot = 36,
    Idle = 76,
    Late = 80,
    Dynamic = 21,
    Retired = 22,
    Resident = 92
};
inline const char* toString(BatchStateEx v) {
    switch (v) {
        case BatchStateEx::Dirty: return "Dirty";
        case BatchStateEx::Authoritative: return "Authoritative";
        case BatchStateEx::Staged: return "Staged";
        case BatchStateEx::Stalled: return "Stalled";
        case BatchStateEx::Reliable: return "Reliable";
        case BatchStateEx::None: return "None";
        case BatchStateEx::Looping: return "Looping";
        case BatchStateEx::Sensor: return "Sensor";
        case BatchStateEx::Ducked: return "Ducked";
        case BatchStateEx::Pending: return "Pending";
        case BatchStateEx::Locked: return "Locked";
        case BatchStateEx::Closed: return "Closed";
        case BatchStateEx::Evicted: return "Evicted";
        case BatchStateEx::Active: return "Active";
        case BatchStateEx::Unique: return "Unique";
        case BatchStateEx::Muted: return "Muted";
        case BatchStateEx::Predicted: return "Predicted";
        case BatchStateEx::Sleeping: return "Sleeping";
        case BatchStateEx::OneShot: return "OneShot";
        case BatchStateEx::Idle: return "Idle";
        case BatchStateEx::Late: return "Late";
        case BatchStateEx::Dynamic: return "Dynamic";
        case BatchStateEx::Retired: return "Retired";
        case BatchStateEx::Resident: return "Resident";
    }
    return "?";
}

// AnchorTable: reflected CRC table for polynomial 0xE7C34999.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x0B12A560u, 0x16254AC0u, 0x1D37EFA0u, 0x2C4A9580u, 0x275830E0u,
    0x3A6FDF40u, 0x317D7A20u, 0x58952B00u, 0x53878E60u, 0x4EB061C0u, 0x45A2C4A0u,
    0x74DFBE80u, 0x7FCD1BE0u, 0x62FAF440u, 0x69E85120u, 0xB12A5600u, 0xBA38F360u,
    0xA70F1CC0u, 0xAC1DB9A0u, 0x9D60C380u, 0x967266E0u, 0x8B458940u, 0x80572C20u,
    0xE9BF7D00u, 0xE2ADD860u, 0xFF9A37C0u, 0xF48892A0u, 0xC5F5E880u, 0xCEE74DE0u,
    0xD3D0A240u, 0xD8C20720u, 0xADD23F33u, 0xA6C09A53u, 0xBBF775F3u, 0xB0E5D093u,
    0x8198AAB3u, 0x8A8A0FD3u, 0x97BDE073u, 0x9CAF4513u, 0xF5471433u, 0xFE55B153u,
    0xE3625EF3u, 0xE870FB93u, 0xD90D81B3u, 0xD21F24D3u, 0xCF28CB73u, 0xC43A6E13u,
    0x1CF86933u, 0x17EACC53u, 0x0ADD23F3u, 0x01CF8693u, 0x30B2FCB3u, 0x3BA059D3u,
    0x2697B673u, 0x2D851313u, 0x446D4233u, 0x4F7FE753u, 0x524808F3u, 0x595AAD93u,
    0x6827D7B3u, 0x633572D3u, 0x7E029D73u, 0x75103813u, 0x9422ED55u, 0x9F304835u,
    0x8207A795u, 0x891502F5u, 0xB86878D5u, 0xB37ADDB5u, 0xAE4D3215u, 0xA55F9775u,
    0xCCB7C655u, 0xC7A56335u, 0xDA928C95u, 0xD18029F5u, 0xE0FD53D5u, 0xEBEFF6B5u,
    0xF6D81915u, 0xFDCABC75u, 0x2508BB55u, 0x2E1A1E35u, 0x332DF195u, 0x383F54F5u,
    0x09422ED5u, 0x02508BB5u, 0x1F676415u, 0x1475C175u, 0x7D9D9055u, 0x768F3535u,
    0x6BB8DA95u, 0x60AA7FF5u, 0x51D705D5u, 0x5AC5A0B5u, 0x47F24F15u, 0x4CE0EA75u,
    0x39F0D266u, 0x32E27706u, 0x2FD598A6u, 0x24C73DC6u, 0x15BA47E6u, 0x1EA8E286u,
    0x039F0D26u, 0x088DA846u, 0x6165F966u, 0x6A775C06u, 0x7740B3A6u, 0x7C5216C6u,
    0x4D2F6CE6u, 0x463DC986u, 0x5B0A2626u, 0x50188346u, 0x88DA8466u, 0x83C82106u,
    0x9EFFCEA6u, 0x95ED6BC6u, 0xA49011E6u, 0xAF82B486u, 0xB2B55B26u, 0xB9A7FE46u,
    0xD04FAF66u, 0xDB5D0A06u, 0xC66AE5A6u, 0xCD7840C6u, 0xFC053AE6u, 0xF7179F86u,
    0xEA207026u, 0xE132D546u, 0xE7C34999u, 0xECD1ECF9u, 0xF1E60359u, 0xFAF4A639u,
    0xCB89DC19u, 0xC09B7979u, 0xDDAC96D9u, 0xD6BE33B9u, 0xBF566299u, 0xB444C7F9u,
    0xA9732859u, 0xA2618D39u, 0x931CF719u, 0x980E5279u, 0x8539BDD9u, 0x8E2B18B9u,
    0x56E91F99u, 0x5DFBBAF9u, 0x40CC5559u, 0x4BDEF039u, 0x7AA38A19u, 0x71B12F79u,
    0x6C86C0D9u, 0x679465B9u, 0x0E7C3499u, 0x056E91F9u, 0x18597E59u, 0x134BDB39u,
    0x2236A119u, 0x29240479u, 0x3413EBD9u, 0x3F014EB9u, 0x4A1176AAu, 0x4103D3CAu,
    0x5C343C6Au, 0x5726990Au, 0x665BE32Au, 0x6D49464Au, 0x707EA9EAu, 0x7B6C0C8Au,
    0x12845DAAu, 0x1996F8CAu, 0x04A1176Au, 0x0FB3B20Au, 0x3ECEC82Au, 0x35DC6D4Au,
    0x28EB82EAu, 0x23F9278Au, 0xFB3B20AAu, 0xF02985CAu, 0xED1E6A6Au, 0xE60CCF0Au,
    0xD771B52Au, 0xDC63104Au, 0xC154FFEAu, 0xCA465A8Au, 0xA3AE0BAAu, 0xA8BCAECAu,
    0xB58B416Au, 0xBE99E40Au, 0x8FE49E2Au, 0x84F63B4Au, 0x99C1D4EAu, 0x92D3718Au,
    0x73E1A4CCu, 0x78F301ACu, 0x65C4EE0Cu, 0x6ED64B6Cu, 0x5FAB314Cu, 0x54B9942Cu,
    0x498E7B8Cu, 0x429CDEECu, 0x2B748FCCu, 0x20662AACu, 0x3D51C50Cu, 0x3643606Cu,
    0x073E1A4Cu, 0x0C2CBF2Cu, 0x111B508Cu, 0x1A09F5ECu, 0xC2CBF2CCu, 0xC9D957ACu,
    0xD4EEB80Cu, 0xDFFC1D6Cu, 0xEE81674Cu, 0xE593C22Cu, 0xF8A42D8Cu, 0xF3B688ECu,
    0x9A5ED9CCu, 0x914C7CACu, 0x8C7B930Cu, 0x8769366Cu, 0xB6144C4Cu, 0xBD06E92Cu,
    0xA031068Cu, 0xAB23A3ECu, 0xDE339BFFu, 0xD5213E9Fu, 0xC816D13Fu, 0xC304745Fu,
    0xF2790E7Fu, 0xF96BAB1Fu, 0xE45C44BFu, 0xEF4EE1DFu, 0x86A6B0FFu, 0x8DB4159Fu,
    0x9083FA3Fu, 0x9B915F5Fu, 0xAAEC257Fu, 0xA1FE801Fu, 0xBCC96FBFu, 0xB7DBCADFu,
    0x6F19CDFFu, 0x640B689Fu, 0x793C873Fu, 0x722E225Fu, 0x4353587Fu, 0x4841FD1Fu,
    0x557612BFu, 0x5E64B7DFu, 0x378CE6FFu, 0x3C9E439Fu, 0x21A9AC3Fu, 0x2ABB095Fu,
    0x1BC6737Fu, 0x10D4D61Fu, 0x0DE339BFu, 0x06F19CDFu,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelModeStable : uint16_t {
    Staged = 0,
    Duplicate = 1,
    Looping = 2,
    Clean = 6,
    Predicted = 4,
    Open = 5,
    Retired = 24,
    Late = 7,
    Unreliable = 8,
    Visible = 36,
    Dynamic = 10,
    Muted = 44,
    Static = 12,
    Occluded = 26,
    Closed = 56,
    Authoritative = 60,
    Ordered = 16,
    OneShot = 68,
    Reliable = 72,
    Queued = 76,
    Acked = 40,
    Sleeping = 21,
    Sensor = 22,
    Shared = 46,
    Stalled = 25,
    Culled = 27
};
inline const char* toString(ChannelModeStable v) {
    switch (v) {
        case ChannelModeStable::Staged: return "Staged";
        case ChannelModeStable::Duplicate: return "Duplicate";
        case ChannelModeStable::Looping: return "Looping";
        case ChannelModeStable::Clean: return "Clean";
        case ChannelModeStable::Predicted: return "Predicted";
        case ChannelModeStable::Open: return "Open";
        case ChannelModeStable::Retired: return "Retired";
        case ChannelModeStable::Late: return "Late";
        case ChannelModeStable::Unreliable: return "Unreliable";
        case ChannelModeStable::Visible: return "Visible";
        case ChannelModeStable::Dynamic: return "Dynamic";
        case ChannelModeStable::Muted: return "Muted";
        case ChannelModeStable::Static: return "Static";
        case ChannelModeStable::Occluded: return "Occluded";
        case ChannelModeStable::Closed: return "Closed";
        case ChannelModeStable::Authoritative: return "Authoritative";
        case ChannelModeStable::Ordered: return "Ordered";
        case ChannelModeStable::OneShot: return "OneShot";
        case ChannelModeStable::Reliable: return "Reliable";
        case ChannelModeStable::Queued: return "Queued";
        case ChannelModeStable::Acked: return "Acked";
        case ChannelModeStable::Sleeping: return "Sleeping";
        case ChannelModeStable::Sensor: return "Sensor";
        case ChannelModeStable::Shared: return "Shared";
        case ChannelModeStable::Stalled: return "Stalled";
        case ChannelModeStable::Culled: return "Culled";
    }
    return "?";
}

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xFA866DA3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE1D84B11u; k = (k << 17) | (k >> 15); k *= 0xA205B003u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9918C594u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE1D84B11u; t = (t << 17) | (t >> 15); t *= 0xA205B003u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x10B6EDEEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x225789D3u; k = (k << 17) | (k >> 15); k *= 0xF5C5112Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x85CCA7DDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x225789D3u; t = (t << 17) | (t >> 15); t *= 0xF5C5112Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryStable { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChannelRegistryStable {
public:
    HandleChannelRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryStable h) {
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

inline uint32_t hashTileMixEx(const void* data, size_t n, uint32_t seed = 0x68EED789u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93A63F81u; k = (k << 16) | (k >> 16); k *= 0x8935C9DBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x20A80230u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93A63F81u; t = (t << 16) | (t >> 16); t *= 0x8935C9DBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ProbeModeDense : uint16_t {
    Unreliable = 0,
    Draining = 1,
    Authoritative = 4,
    Reliable = 3,
    Acked = 5,
    Ducked = 6,
    Looping = 12,
    Resolved = 28,
    Evicted = 32,
    Ready = 36,
    OneShot = 10,
    Sensor = 11,
    Sequenced = 24,
    Duplicate = 26,
    Predicted = 29,
    Resident = 15,
    Closed = 33,
    Corrected = 17,
    Queued = 18,
    Occluded = 76,
    Sleeping = 40,
    Interpolated = 21,
    Active = 44,
    Dynamic = 23,
    Awake = 25,
    Unique = 27,
    Muted = 30,
    Open = 31,
    Late = 34,
    Retired = 35,
    Locked = 37,
    Staged = 62,
    Shared = 38,
    Visible = 39,
    Pending = 136,
    Clean = 70,
    Lost = 144,
    Dirty = 74,
    Kinematic = 41
};
inline const char* toString(ProbeModeDense v) {
    switch (v) {
        case ProbeModeDense::Unreliable: return "Unreliable";
        case ProbeModeDense::Draining: return "Draining";
        case ProbeModeDense::Authoritative: return "Authoritative";
        case ProbeModeDense::Reliable: return "Reliable";
        case ProbeModeDense::Acked: return "Acked";
        case ProbeModeDense::Ducked: return "Ducked";
        case ProbeModeDense::Looping: return "Looping";
        case ProbeModeDense::Resolved: return "Resolved";
        case ProbeModeDense::Evicted: return "Evicted";
        case ProbeModeDense::Ready: return "Ready";
        case ProbeModeDense::OneShot: return "OneShot";
        case ProbeModeDense::Sensor: return "Sensor";
        case ProbeModeDense::Sequenced: return "Sequenced";
        case ProbeModeDense::Duplicate: return "Duplicate";
        case ProbeModeDense::Predicted: return "Predicted";
        case ProbeModeDense::Resident: return "Resident";
        case ProbeModeDense::Closed: return "Closed";
        case ProbeModeDense::Corrected: return "Corrected";
        case ProbeModeDense::Queued: return "Queued";
        case ProbeModeDense::Occluded: return "Occluded";
        case ProbeModeDense::Sleeping: return "Sleeping";
        case ProbeModeDense::Interpolated: return "Interpolated";
        case ProbeModeDense::Active: return "Active";
        case ProbeModeDense::Dynamic: return "Dynamic";
        case ProbeModeDense::Awake: return "Awake";
        case ProbeModeDense::Unique: return "Unique";
        case ProbeModeDense::Muted: return "Muted";
        case ProbeModeDense::Open: return "Open";
        case ProbeModeDense::Late: return "Late";
        case ProbeModeDense::Retired: return "Retired";
        case ProbeModeDense::Locked: return "Locked";
        case ProbeModeDense::Staged: return "Staged";
        case ProbeModeDense::Shared: return "Shared";
        case ProbeModeDense::Visible: return "Visible";
        case ProbeModeDense::Pending: return "Pending";
        case ProbeModeDense::Clean: return "Clean";
        case ProbeModeDense::Lost: return "Lost";
        case ProbeModeDense::Dirty: return "Dirty";
        case ProbeModeDense::Kinematic: return "Kinematic";
    }
    return "?";
}

// LaneVecShared: 3-component vector helpers.
struct LaneVecShared { float x, y, z; };
inline LaneVecShared operator+(LaneVecShared a, LaneVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecShared operator-(LaneVecShared a, LaneVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecShared operator*(LaneVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecShared a, LaneVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecShared cross(LaneVecShared a, LaneVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecShared a) { return std::sqrt(dot(a, a)); }
inline LaneVecShared normalize(LaneVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecShared{0, 0, 0}; }
inline LaneVecShared lerp(LaneVecShared a, LaneVecShared b, float t) { return a + (b - a) * t; }

enum class ProbeKind : uint16_t {
    Stalled = 0,
    Sequenced = 1,
    Awake = 8,
    Staged = 12,
    Closed = 4,
    Reliable = 10,
    Draining = 6,
    Shared = 7,
    Ducked = 16,
    Streaming = 9,
    Ordered = 40,
    None = 11,
    Locked = 13,
    Resident = 26,
    Dynamic = 14,
    Visible = 15,
    Corrected = 17
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Stalled: return "Stalled";
        case ProbeKind::Sequenced: return "Sequenced";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Closed: return "Closed";
        case ProbeKind::Reliable: return "Reliable";
        case ProbeKind::Draining: return "Draining";
        case ProbeKind::Shared: return "Shared";
        case ProbeKind::Ducked: return "Ducked";
        case ProbeKind::Streaming: return "Streaming";
        case ProbeKind::Ordered: return "Ordered";
        case ProbeKind::None: return "None";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Dynamic: return "Dynamic";
        case ProbeKind::Visible: return "Visible";
        case ProbeKind::Corrected: return "Corrected";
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
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// PacketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class PacketSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 22; uint32_t gen : 12; };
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

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x9A0C9CE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF8D3C813u; k = (k << 12) | (k >> 20); k *= 0x637A0B8Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA0F6282Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF8D3C813u; t = (t << 12) | (t >> 20); t *= 0x637A0B8Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVecLinear: 3-component vector helpers.
struct NodeVecLinear { float x, y, z; };
inline NodeVecLinear operator+(NodeVecLinear a, NodeVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecLinear operator-(NodeVecLinear a, NodeVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecLinear operator*(NodeVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecLinear a, NodeVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecLinear cross(NodeVecLinear a, NodeVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecLinear a) { return std::sqrt(dot(a, a)); }
inline NodeVecLinear normalize(NodeVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecLinear{0, 0, 0}; }
inline NodeVecLinear lerp(NodeVecLinear a, NodeVecLinear b, float t) { return a + (b - a) * t; }

enum class InputState : uint16_t {
    Active = 0,
    Sequenced = 2,
    Unreliable = 8,
    Streaming = 3,
    Ordered = 4,
    Static = 20,
    Stalled = 12,
    Idle = 7,
    Retired = 32,
    Acked = 9,
    Open = 10,
    Looping = 11,
    Muted = 13,
    Corrected = 52,
    Duplicate = 28,
    Staged = 30,
    Sensor = 16,
    Awake = 34
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Active: return "Active";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Unreliable: return "Unreliable";
        case InputState::Streaming: return "Streaming";
        case InputState::Ordered: return "Ordered";
        case InputState::Static: return "Static";
        case InputState::Stalled: return "Stalled";
        case InputState::Idle: return "Idle";
        case InputState::Retired: return "Retired";
        case InputState::Acked: return "Acked";
        case InputState::Open: return "Open";
        case InputState::Looping: return "Looping";
        case InputState::Muted: return "Muted";
        case InputState::Corrected: return "Corrected";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Staged: return "Staged";
        case InputState::Sensor: return "Sensor";
        case InputState::Awake: return "Awake";
    }
    return "?";
}

// BucketVecMt: 3-component vector helpers.
struct BucketVecMt { float x, y, z; };
inline BucketVecMt operator+(BucketVecMt a, BucketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecMt operator-(BucketVecMt a, BucketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecMt operator*(BucketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecMt a, BucketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecMt cross(BucketVecMt a, BucketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecMt a) { return std::sqrt(dot(a, a)); }
inline BucketVecMt normalize(BucketVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecMt{0, 0, 0}; }
inline BucketVecMt lerp(BucketVecMt a, BucketVecMt b, float t) { return a + (b - a) * t; }

enum class ChunkKind : uint16_t {
    Shared = 0,
    Draining = 1,
    Reliable = 4,
    Culled = 3,
    OneShot = 8,
    Stalled = 5,
    Duplicate = 12,
    Predicted = 7,
    Pending = 16,
    Awake = 36,
    Acked = 10,
    Muted = 22,
    Streaming = 24,
    Dirty = 52,
    Evicted = 14,
    Interpolated = 15,
    None = 32,
    Unique = 68,
    Late = 72,
    Sequenced = 19,
    Closed = 20,
    Authoritative = 21,
    Static = 23,
    Looping = 25,
    Trigger = 26,
    Clean = 100,
    Dynamic = 104,
    Ready = 27,
    Corrected = 28,
    Visible = 29
};
inline const char* toString(ChunkKind v) {
    switch (v) {
        case ChunkKind::Shared: return "Shared";
        case ChunkKind::Draining: return "Draining";
        case ChunkKind::Reliable: return "Reliable";
        case ChunkKind::Culled: return "Culled";
        case ChunkKind::OneShot: return "OneShot";
        case ChunkKind::Stalled: return "Stalled";
        case ChunkKind::Duplicate: return "Duplicate";
        case ChunkKind::Predicted: return "Predicted";
        case ChunkKind::Pending: return "Pending";
        case ChunkKind::Awake: return "Awake";
        case ChunkKind::Acked: return "Acked";
        case ChunkKind::Muted: return "Muted";
        case ChunkKind::Streaming: return "Streaming";
        case ChunkKind::Dirty: return "Dirty";
        case ChunkKind::Evicted: return "Evicted";
        case ChunkKind::Interpolated: return "Interpolated";
        case ChunkKind::None: return "None";
        case ChunkKind::Unique: return "Unique";
        case ChunkKind::Late: return "Late";
        case ChunkKind::Sequenced: return "Sequenced";
        case ChunkKind::Closed: return "Closed";
        case ChunkKind::Authoritative: return "Authoritative";
        case ChunkKind::Static: return "Static";
        case ChunkKind::Looping: return "Looping";
        case ChunkKind::Trigger: return "Trigger";
        case ChunkKind::Clean: return "Clean";
        case ChunkKind::Dynamic: return "Dynamic";
        case ChunkKind::Ready: return "Ready";
        case ChunkKind::Corrected: return "Corrected";
        case ChunkKind::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::render
