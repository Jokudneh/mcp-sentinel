// include/ath/render/anchor_registry_0101.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <array>
#include <string>
#include <cstdint>
#include <atomic>
#include <cstdlib>
#include <utility>
#include <condition_variable>
#include "ath/ui/region_list_0061.h"

namespace ath::render {

static constexpr const char* kBuild_0101 = "41.30-beta";

enum class GlyphMode : uint16_t {
    Acked = 0,
    Corrected = 1,
    Sleeping = 2,
    Dirty = 3,
    Reliable = 4,
    Pending = 10,
    Clean = 6,
    Lost = 7,
    Resolved = 8,
    None = 36,
    Awake = 40,
    Trigger = 11,
    Stalled = 48,
    OneShot = 13,
    Occluded = 14,
    Looping = 30,
    Open = 16
};
inline const char* toString(GlyphMode v) {
    switch (v) {
        case GlyphMode::Acked: return "Acked";
        case GlyphMode::Corrected: return "Corrected";
        case GlyphMode::Sleeping: return "Sleeping";
        case GlyphMode::Dirty: return "Dirty";
        case GlyphMode::Reliable: return "Reliable";
        case GlyphMode::Pending: return "Pending";
        case GlyphMode::Clean: return "Clean";
        case GlyphMode::Lost: return "Lost";
        case GlyphMode::Resolved: return "Resolved";
        case GlyphMode::None: return "None";
        case GlyphMode::Awake: return "Awake";
        case GlyphMode::Trigger: return "Trigger";
        case GlyphMode::Stalled: return "Stalled";
        case GlyphMode::OneShot: return "OneShot";
        case GlyphMode::Occluded: return "Occluded";
        case GlyphMode::Looping: return "Looping";
        case GlyphMode::Open: return "Open";
    }
    return "?";
}

// RegionRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistryStable { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class RegionRegistryStable {
public:
    HandleRegionRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistryStable h) {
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

// BoneTable: reflected CRC table for polynomial 0x05A9F309.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x04A9AB49u, 0x0200B081u, 0x06A91BC8u, 0x04016102u, 0x00A8CA4Bu,
    0x0601D183u, 0x02A87ACAu, 0x03512417u, 0x07F88F5Eu, 0x01519496u, 0x05F83FDFu,
    0x07504515u, 0x03F9EE5Cu, 0x0550F594u, 0x01F95EDDu, 0x06A2482Eu, 0x020BE367u,
    0x04A2F8AFu, 0x000B53E6u, 0x02A3292Cu, 0x060A8265u, 0x00A399ADu, 0x040A32E4u,
    0x05F36C39u, 0x015AC770u, 0x07F3DCB8u, 0x035A77F1u, 0x01F20D3Bu, 0x055BA672u,
    0x03F2BDBAu, 0x075B16F3u, 0x0617764Fu, 0x02BEDD06u, 0x0417C6CEu, 0x00BE6D87u,
    0x0216174Du, 0x06BFBC04u, 0x0016A7CCu, 0x04BF0C85u, 0x05465258u, 0x01EFF911u,
    0x0746E2D9u, 0x03EF4990u, 0x0147335Au, 0x05EE9813u, 0x034783DBu, 0x07EE2892u,
    0x00B53E61u, 0x041C9528u, 0x02B58EE0u, 0x061C25A9u, 0x04B45F63u, 0x001DF42Au,
    0x06B4EFE2u, 0x021D44ABu, 0x03E41A76u, 0x074DB13Fu, 0x01E4AAF7u, 0x054D01BEu,
    0x07E57B74u, 0x034CD03Du, 0x05E5CBF5u, 0x014C60BCu, 0x077D0A8Du, 0x03D4A1C4u,
    0x057DBA0Cu, 0x01D41145u, 0x037C6B8Fu, 0x07D5C0C6u, 0x017CDB0Eu, 0x05D57047u,
    0x042C2E9Au, 0x008585D3u, 0x062C9E1Bu, 0x02853552u, 0x002D4F98u, 0x0484E4D1u,
    0x022DFF19u, 0x06845450u, 0x01DF42A3u, 0x0576E9EAu, 0x03DFF222u, 0x0776596Bu,
    0x05DE23A1u, 0x017788E8u, 0x07DE9320u, 0x03773869u, 0x028E66B4u, 0x0627CDFDu,
    0x008ED635u, 0x04277D7Cu, 0x068F07B6u, 0x0226ACFFu, 0x048FB737u, 0x00261C7Eu,
    0x016A7CC2u, 0x05C3D78Bu, 0x036ACC43u, 0x07C3670Au, 0x056B1DC0u, 0x01C2B689u,
    0x076BAD41u, 0x03C20608u, 0x023B58D5u, 0x0692F39Cu, 0x003BE854u, 0x0492431Du,
    0x063A39D7u, 0x0293929Eu, 0x043A8956u, 0x0093221Fu, 0x07C834ECu, 0x03619FA5u,
    0x05C8846Du, 0x01612F24u, 0x03C955EEu, 0x0760FEA7u, 0x01C9E56Fu, 0x05604E26u,
    0x049910FBu, 0x0030BBB2u, 0x0699A07Au, 0x02300B33u, 0x009871F9u, 0x0431DAB0u,
    0x0298C178u, 0x06316A31u, 0x05A9F309u, 0x01005840u, 0x07A94388u, 0x0300E8C1u,
    0x01A8920Bu, 0x05013942u, 0x03A8228Au, 0x070189C3u, 0x06F8D71Eu, 0x02517C57u,
    0x04F8679Fu, 0x0051CCD6u, 0x02F9B61Cu, 0x06501D55u, 0x00F9069Du, 0x0450ADD4u,
    0x030BBB27u, 0x07A2106Eu, 0x010B0BA6u, 0x05A2A0EFu, 0x070ADA25u, 0x03A3716Cu,
    0x050A6AA4u, 0x01A3C1EDu, 0x005A9F30u, 0x04F33479u, 0x025A2FB1u, 0x06F384F8u,
    0x045BFE32u, 0x00F2557Bu, 0x065B4EB3u, 0x02F2E5FAu, 0x03BE8546u, 0x07172E0Fu,
    0x01BE35C7u, 0x05179E8Eu, 0x07BFE444u, 0x03164F0Du, 0x05BF54C5u, 0x0116FF8Cu,
    0x00EFA151u, 0x04460A18u, 0x02EF11D0u, 0x0646BA99u, 0x04EEC053u, 0x00476B1Au,
    0x06EE70D2u, 0x0247DB9Bu, 0x051CCD68u, 0x01B56621u, 0x071C7DE9u, 0x03B5D6A0u,
    0x011DAC6Au, 0x05B40723u, 0x031D1CEBu, 0x07B4B7A2u, 0x064DE97Fu, 0x02E44236u,
    0x044D59FEu, 0x00E4F2B7u, 0x024C887Du, 0x06E52334u, 0x004C38FCu, 0x04E593B5u,
    0x02D4F984u, 0x067D52CDu, 0x00D44905u, 0x047DE24Cu, 0x06D59886u, 0x027C33CFu,
    0x04D52807u, 0x007C834Eu, 0x0185DD93u, 0x052C76DAu, 0x03856D12u, 0x072CC65Bu,
    0x0584BC91u, 0x012D17D8u, 0x07840C10u, 0x032DA759u, 0x0476B1AAu, 0x00DF1AE3u,
    0x0676012Bu, 0x02DFAA62u, 0x0077D0A8u, 0x04DE7BE1u, 0x02776029u, 0x06DECB60u,
    0x072795BDu, 0x038E3EF4u, 0x0527253Cu, 0x018E8E75u, 0x0326F4BFu, 0x078F5FF6u,
    0x0126443Eu, 0x058FEF77u, 0x04C38FCBu, 0x006A2482u, 0x06C33F4Au, 0x026A9403u,
    0x00C2EEC9u, 0x046B4580u, 0x02C25E48u, 0x066BF501u, 0x0792ABDCu, 0x033B0095u,
    0x05921B5Du, 0x013BB014u, 0x0393CADEu, 0x073A6197u, 0x01937A5Fu, 0x053AD116u,
    0x0261C7E5u, 0x06C86CACu, 0x00617764u, 0x04C8DC2Du, 0x0660A6E7u, 0x02C90DAEu,
    0x04601666u, 0x00C9BD2Fu, 0x0130E3F2u, 0x059948BBu, 0x03305373u, 0x0799F83Au,
    0x053182F0u, 0x019829B9u, 0x07313271u, 0x03989938u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelMode : uint16_t {
    Predicted = 0,
    Sleeping = 1,
    Late = 2,
    None = 6,
    Unreliable = 4,
    Corrected = 5,
    Ducked = 7,
    Authoritative = 14,
    Faded = 8,
    Culled = 9,
    Muted = 10,
    Active = 22,
    Shared = 24,
    Resident = 13,
    Static = 56,
    Acked = 60,
    Ordered = 16,
    Resolved = 17,
    Draining = 18,
    Closed = 76,
    Awake = 40,
    Visible = 84,
    Dynamic = 44,
    OneShot = 23,
    Occluded = 25,
    Open = 26,
    Idle = 27,
    Stalled = 28,
    Unique = 57,
    Evicted = 116,
    Interpolated = 30,
    Looping = 124,
    Reliable = 32,
    Kinematic = 33,
    Dirty = 68,
    Staged = 35,
    Pending = 36
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Predicted: return "Predicted";
        case ChannelMode::Sleeping: return "Sleeping";
        case ChannelMode::Late: return "Late";
        case ChannelMode::None: return "None";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Ducked: return "Ducked";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Muted: return "Muted";
        case ChannelMode::Active: return "Active";
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Ordered: return "Ordered";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Visible: return "Visible";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Occluded: return "Occluded";
        case ChannelMode::Open: return "Open";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Evicted: return "Evicted";
        case ChannelMode::Interpolated: return "Interpolated";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Reliable: return "Reliable";
        case ChannelMode::Kinematic: return "Kinematic";
        case ChannelMode::Dirty: return "Dirty";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Pending: return "Pending";
    }
    return "?";
}

} // namespace ath::render
