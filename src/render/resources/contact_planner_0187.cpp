// src/render/resources/contact_planner_0187.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdint>
#include <atomic>
#include <utility>
#include <mutex>
#include <cmath>
#include <condition_variable>
#include "ath/ui/entry_writer_086f.h"

namespace ath::render {

static constexpr const char* kBuild_0187 = "41.30-beta";

inline uint32_t hashSocketMixDense(const void* data, size_t n, uint32_t seed = 0x25F90E89u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6C3562C1u; k = (k << 15) | (k >> 17); k *= 0x78CA6EE9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6FBBDDDFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6C3562C1u; t = (t << 15) | (t >> 17); t *= 0x78CA6EE9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

enum class BoneStatePacked : uint16_t {
    Active = 0,
    Faded = 2,
    None = 4,
    Unique = 3,
    Reliable = 16,
    Lost = 5,
    Unreliable = 6,
    Resolved = 7,
    Sensor = 8,
    Dirty = 9,
    OneShot = 10,
    Locked = 11,
    Staged = 12,
    Ordered = 13,
    Occluded = 56,
    Queued = 15,
    Late = 64,
    Awake = 34,
    Sleeping = 72,
    Predicted = 19,
    Looping = 40,
    Retired = 84,
    Muted = 44,
    Open = 23,
    Stalled = 48,
    Clean = 25,
    Sequenced = 26,
    Duplicate = 27,
    Visible = 57,
    Closed = 29,
    Interpolated = 60,
    Pending = 62,
    Trigger = 32,
    Authoritative = 33,
    Dynamic = 68,
    Static = 140,
    Ducked = 36
};
inline const char* toString(BoneStatePacked v) {
    switch (v) {
        case BoneStatePacked::Active: return "Active";
        case BoneStatePacked::Faded: return "Faded";
        case BoneStatePacked::None: return "None";
        case BoneStatePacked::Unique: return "Unique";
        case BoneStatePacked::Reliable: return "Reliable";
        case BoneStatePacked::Lost: return "Lost";
        case BoneStatePacked::Unreliable: return "Unreliable";
        case BoneStatePacked::Resolved: return "Resolved";
        case BoneStatePacked::Sensor: return "Sensor";
        case BoneStatePacked::Dirty: return "Dirty";
        case BoneStatePacked::OneShot: return "OneShot";
        case BoneStatePacked::Locked: return "Locked";
        case BoneStatePacked::Staged: return "Staged";
        case BoneStatePacked::Ordered: return "Ordered";
        case BoneStatePacked::Occluded: return "Occluded";
        case BoneStatePacked::Queued: return "Queued";
        case BoneStatePacked::Late: return "Late";
        case BoneStatePacked::Awake: return "Awake";
        case BoneStatePacked::Sleeping: return "Sleeping";
        case BoneStatePacked::Predicted: return "Predicted";
        case BoneStatePacked::Looping: return "Looping";
        case BoneStatePacked::Retired: return "Retired";
        case BoneStatePacked::Muted: return "Muted";
        case BoneStatePacked::Open: return "Open";
        case BoneStatePacked::Stalled: return "Stalled";
        case BoneStatePacked::Clean: return "Clean";
        case BoneStatePacked::Sequenced: return "Sequenced";
        case BoneStatePacked::Duplicate: return "Duplicate";
        case BoneStatePacked::Visible: return "Visible";
        case BoneStatePacked::Closed: return "Closed";
        case BoneStatePacked::Interpolated: return "Interpolated";
        case BoneStatePacked::Pending: return "Pending";
        case BoneStatePacked::Trigger: return "Trigger";
        case BoneStatePacked::Authoritative: return "Authoritative";
        case BoneStatePacked::Dynamic: return "Dynamic";
        case BoneStatePacked::Static: return "Static";
        case BoneStatePacked::Ducked: return "Ducked";
    }
    return "?";
}

enum class PixelKindPacked : uint16_t {
    Ordered = 0,
    None = 1,
    Culled = 2,
    Looping = 3,
    Idle = 8,
    Visible = 20,
    Closed = 6,
    Shared = 7,
    Active = 16,
    Locked = 9,
    Ducked = 10,
    Trigger = 11,
    Dynamic = 12,
    Resolved = 52,
    Predicted = 14
};
inline const char* toString(PixelKindPacked v) {
    switch (v) {
        case PixelKindPacked::Ordered: return "Ordered";
        case PixelKindPacked::None: return "None";
        case PixelKindPacked::Culled: return "Culled";
        case PixelKindPacked::Looping: return "Looping";
        case PixelKindPacked::Idle: return "Idle";
        case PixelKindPacked::Visible: return "Visible";
        case PixelKindPacked::Closed: return "Closed";
        case PixelKindPacked::Shared: return "Shared";
        case PixelKindPacked::Active: return "Active";
        case PixelKindPacked::Locked: return "Locked";
        case PixelKindPacked::Ducked: return "Ducked";
        case PixelKindPacked::Trigger: return "Trigger";
        case PixelKindPacked::Dynamic: return "Dynamic";
        case PixelKindPacked::Resolved: return "Resolved";
        case PixelKindPacked::Predicted: return "Predicted";
    }
    return "?";
}

enum class ChannelModeEx : uint16_t {
    OneShot = 0,
    Retired = 1,
    Active = 8,
    Shared = 12,
    Occluded = 4,
    Interpolated = 10,
    Unreliable = 6,
    Ducked = 28,
    Sleeping = 9,
    Muted = 36,
    Resident = 11,
    Locked = 22,
    Draining = 24,
    Looping = 13,
    Sequenced = 29,
    Sensor = 15,
    Streaming = 16,
    Open = 17,
    Kinematic = 37
};
inline const char* toString(ChannelModeEx v) {
    switch (v) {
        case ChannelModeEx::OneShot: return "OneShot";
        case ChannelModeEx::Retired: return "Retired";
        case ChannelModeEx::Active: return "Active";
        case ChannelModeEx::Shared: return "Shared";
        case ChannelModeEx::Occluded: return "Occluded";
        case ChannelModeEx::Interpolated: return "Interpolated";
        case ChannelModeEx::Unreliable: return "Unreliable";
        case ChannelModeEx::Ducked: return "Ducked";
        case ChannelModeEx::Sleeping: return "Sleeping";
        case ChannelModeEx::Muted: return "Muted";
        case ChannelModeEx::Resident: return "Resident";
        case ChannelModeEx::Locked: return "Locked";
        case ChannelModeEx::Draining: return "Draining";
        case ChannelModeEx::Looping: return "Looping";
        case ChannelModeEx::Sequenced: return "Sequenced";
        case ChannelModeEx::Sensor: return "Sensor";
        case ChannelModeEx::Streaming: return "Streaming";
        case ChannelModeEx::Open: return "Open";
        case ChannelModeEx::Kinematic: return "Kinematic";
    }
    return "?";
}

// BoneTableStable: reflected CRC table for polynomial 0xBE6C8583.
static const uint32_t kBoneTableStable[256] = {
    0x00000000u, 0xFEF4F4B7u, 0x8130E269u, 0x7FC416DEu, 0x7EB8CFD5u, 0x804C3B62u,
    0xFF882DBCu, 0x017CD90Bu, 0xFD719FAAu, 0x03856B1Du, 0x7C417DC3u, 0x82B58974u,
    0x83C9507Fu, 0x7D3DA4C8u, 0x02F9B216u, 0xFC0D46A1u, 0x863A3453u, 0x78CEC0E4u,
    0x070AD63Au, 0xF9FE228Du, 0xF882FB86u, 0x06760F31u, 0x79B219EFu, 0x8746ED58u,
    0x7B4BABF9u, 0x85BF5F4Eu, 0xFA7B4990u, 0x048FBD27u, 0x05F3642Cu, 0xFB07909Bu,
    0x84C38645u, 0x7A3772F2u, 0x70AD63A1u, 0x8E599716u, 0xF19D81C8u, 0x0F69757Fu,
    0x0E15AC74u, 0xF0E158C3u, 0x8F254E1Du, 0x71D1BAAAu, 0x8DDCFC0Bu, 0x732808BCu,
    0x0CEC1E62u, 0xF218EAD5u, 0xF36433DEu, 0x0D90C769u, 0x7254D1B7u, 0x8CA02500u,
    0xF69757F2u, 0x0863A345u, 0x77A7B59Bu, 0x8953412Cu, 0x882F9827u, 0x76DB6C90u,
    0x091F7A4Eu, 0xF7EB8EF9u, 0x0BE6C858u, 0xF5123CEFu, 0x8AD62A31u, 0x7422DE86u,
    0x755E078Du, 0x8BAAF33Au, 0xF46EE5E4u, 0x0A9A1153u, 0xE15AC742u, 0x1FAE33F5u,
    0x606A252Bu, 0x9E9ED19Cu, 0x9FE20897u, 0x6116FC20u, 0x1ED2EAFEu, 0xE0261E49u,
    0x1C2B58E8u, 0xE2DFAC5Fu, 0x9D1BBA81u, 0x63EF4E36u, 0x6293973Du, 0x9C67638Au,
    0xE3A37554u, 0x1D5781E3u, 0x6760F311u, 0x999407A6u, 0xE6501178u, 0x18A4E5CFu,
    0x19D83CC4u, 0xE72CC873u, 0x98E8DEADu, 0x661C2A1Au, 0x9A116CBBu, 0x64E5980Cu,
    0x1B218ED2u, 0xE5D57A65u, 0xE4A9A36Eu, 0x1A5D57D9u, 0x65994107u, 0x9B6DB5B0u,
    0x91F7A4E3u, 0x6F035054u, 0x10C7468Au, 0xEE33B23Du, 0xEF4F6B36u, 0x11BB9F81u,
    0x6E7F895Fu, 0x908B7DE8u, 0x6C863B49u, 0x9272CFFEu, 0xEDB6D920u, 0x13422D97u,
    0x123EF49Cu, 0xECCA002Bu, 0x930E16F5u, 0x6DFAE242u, 0x17CD90B0u, 0xE9396407u,
    0x96FD72D9u, 0x6809866Eu, 0x69755F65u, 0x9781ABD2u, 0xE845BD0Cu, 0x16B149BBu,
    0xEABC0F1Au, 0x1448FBADu, 0x6B8CED73u, 0x957819C4u, 0x9404C0CFu, 0x6AF03478u,
    0x153422A6u, 0xEBC0D611u, 0xBE6C8583u, 0x40987134u, 0x3F5C67EAu, 0xC1A8935Du,
    0xC0D44A56u, 0x3E20BEE1u, 0x41E4A83Fu, 0xBF105C88u, 0x431D1A29u, 0xBDE9EE9Eu,
    0xC22DF840u, 0x3CD90CF7u, 0x3DA5D5FCu, 0xC351214Bu, 0xBC953795u, 0x4261C322u,
    0x3856B1D0u, 0xC6A24567u, 0xB96653B9u, 0x4792A70Eu, 0x46EE7E05u, 0xB81A8AB2u,
    0xC7DE9C6Cu, 0x392A68DBu, 0xC5272E7Au, 0x3BD3DACDu, 0x4417CC13u, 0xBAE338A4u,
    0xBB9FE1AFu, 0x456B1518u, 0x3AAF03C6u, 0xC45BF771u, 0xCEC1E622u, 0x30351295u,
    0x4FF1044Bu, 0xB105F0FCu, 0xB07929F7u, 0x4E8DDD40u, 0x3149CB9Eu, 0xCFBD3F29u,
    0x33B07988u, 0xCD448D3Fu, 0xB2809BE1u, 0x4C746F56u, 0x4D08B65Du, 0xB3FC42EAu,
    0xCC385434u, 0x32CCA083u, 0x48FBD271u, 0xB60F26C6u, 0xC9CB3018u, 0x373FC4AFu,
    0x36431DA4u, 0xC8B7E913u, 0xB773FFCDu, 0x49870B7Au, 0xB58A4DDBu, 0x4B7EB96Cu,
    0x34BAAFB2u, 0xCA4E5B05u, 0xCB32820Eu, 0x35C676B9u, 0x4A026067u, 0xB4F694D0u,
    0x5F3642C1u, 0xA1C2B676u, 0xDE06A0A8u, 0x20F2541Fu, 0x218E8D14u, 0xDF7A79A3u,
    0xA0BE6F7Du, 0x5E4A9BCAu, 0xA247DD6Bu, 0x5CB329DCu, 0x23773F02u, 0xDD83CBB5u,
    0xDCFF12BEu, 0x220BE609u, 0x5DCFF0D7u, 0xA33B0460u, 0xD90C7692u, 0x27F88225u,
    0x583C94FBu, 0xA6C8604Cu, 0xA7B4B947u, 0x59404DF0u, 0x26845B2Eu, 0xD870AF99u,
    0x247DE938u, 0xDA891D8Fu, 0xA54D0B51u, 0x5BB9FFE6u, 0x5AC526EDu, 0xA431D25Au,
    0xDBF5C484u, 0x25013033u, 0x2F9B2160u, 0xD16FD5D7u, 0xAEABC309u, 0x505F37BEu,
    0x5123EEB5u, 0xAFD71A02u, 0xD0130CDCu, 0x2EE7F86Bu, 0xD2EABECAu, 0x2C1E4A7Du,
    0x53DA5CA3u, 0xAD2EA814u, 0xAC52711Fu, 0x52A685A8u, 0x2D629376u, 0xD39667C1u,
    0xA9A11533u, 0x5755E184u, 0x2891F75Au, 0xD66503EDu, 0xD719DAE6u, 0x29ED2E51u,
    0x5629388Fu, 0xA8DDCC38u, 0x54D08A99u, 0xAA247E2Eu, 0xD5E068F0u, 0x2B149C47u,
    0x2A68454Cu, 0xD49CB1FBu, 0xAB58A725u, 0x55AC5392u,
};
inline uint32_t crcBoneTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
