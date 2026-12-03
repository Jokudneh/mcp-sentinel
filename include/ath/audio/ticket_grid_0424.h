// include/ath/audio/ticket_grid_0424.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <memory>
#include <mutex>
#include <new>
#include <cstddef>
#include <cstdlib>

namespace ath::audio {

static constexpr const char* kBuild_0424 = "41.30-beta";

enum class FrameMode : uint16_t {
    Retired = 0,
    Late = 1,
    Draining = 4,
    Static = 3,
    Locked = 5,
    Predicted = 6,
    Looping = 24,
    Unique = 14,
    Reliable = 32,
    Resident = 36,
    None = 20,
    Faded = 44,
    Corrected = 48,
    Ready = 52,
    Muted = 15,
    Closed = 16,
    Active = 33,
    Culled = 34,
    Occluded = 37,
    Dynamic = 19,
    Duplicate = 80,
    Sensor = 84,
    Acked = 22,
    Visible = 23,
    Kinematic = 96,
    Staged = 25,
    Stalled = 26,
    Evicted = 27,
    Trigger = 28,
    Unreliable = 29,
    Awake = 120,
    Clean = 31,
    Interpolated = 64,
    Sequenced = 132,
    Pending = 136,
    Streaming = 140,
    Dirty = 72,
    Open = 148,
    Shared = 152
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Retired: return "Retired";
        case FrameMode::Late: return "Late";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Static: return "Static";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Predicted: return "Predicted";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Reliable: return "Reliable";
        case FrameMode::Resident: return "Resident";
        case FrameMode::None: return "None";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Corrected: return "Corrected";
        case FrameMode::Ready: return "Ready";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Closed: return "Closed";
        case FrameMode::Active: return "Active";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Staged: return "Staged";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::Evicted: return "Evicted";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Pending: return "Pending";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Dirty: return "Dirty";
        case FrameMode::Open: return "Open";
        case FrameMode::Shared: return "Shared";
    }
    return "?";
}

// AnchorVecSparse: 3-component vector helpers.
struct AnchorVecSparse { float x, y, z; };
inline AnchorVecSparse operator+(AnchorVecSparse a, AnchorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecSparse operator-(AnchorVecSparse a, AnchorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecSparse operator*(AnchorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecSparse a, AnchorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecSparse cross(AnchorVecSparse a, AnchorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecSparse a) { return std::sqrt(dot(a, a)); }
inline AnchorVecSparse normalize(AnchorVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecSparse{0, 0, 0}; }
inline AnchorVecSparse lerp(AnchorVecSparse a, AnchorVecSparse b, float t) { return a + (b - a) * t; }

enum class EntryKind : uint16_t {
    Pending = 0,
    Retired = 1,
    Resolved = 8,
    Clean = 6,
    Active = 16,
    Idle = 5,
    Ordered = 7,
    Dirty = 9,
    Predicted = 17,
    Looping = 10,
    OneShot = 11,
    Acked = 12,
    Ducked = 24,
    Muted = 13,
    Draining = 14,
    None = 30,
    Faded = 32,
    Sensor = 18,
    Authoritative = 36,
    Locked = 76,
    Streaming = 20,
    Occluded = 21
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Pending: return "Pending";
        case EntryKind::Retired: return "Retired";
        case EntryKind::Resolved: return "Resolved";
        case EntryKind::Clean: return "Clean";
        case EntryKind::Active: return "Active";
        case EntryKind::Idle: return "Idle";
        case EntryKind::Ordered: return "Ordered";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::Predicted: return "Predicted";
        case EntryKind::Looping: return "Looping";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Acked: return "Acked";
        case EntryKind::Ducked: return "Ducked";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Draining: return "Draining";
        case EntryKind::None: return "None";
        case EntryKind::Faded: return "Faded";
        case EntryKind::Sensor: return "Sensor";
        case EntryKind::Authoritative: return "Authoritative";
        case EntryKind::Locked: return "Locked";
        case EntryKind::Streaming: return "Streaming";
        case EntryKind::Occluded: return "Occluded";
    }
    return "?";
}

// PacketTablePacked: reflected CRC table for polynomial 0x3A2EC165.
static const uint32_t kPacketTablePacked[256] = {
    0x00000000u, 0x1B1F2812u, 0x363E5024u, 0x2D217836u, 0x18212283u, 0x033E0A91u,
    0x2E1F72A7u, 0x35005AB5u, 0x30424506u, 0x2B5D6D14u, 0x067C1522u, 0x1D633D30u,
    0x28636785u, 0x337C4F97u, 0x1E5D37A1u, 0x05421FB3u, 0x14D908C7u, 0x0FC620D5u,
    0x22E758E3u, 0x39F870F1u, 0x0CF82A44u, 0x17E70256u, 0x3AC67A60u, 0x21D95272u,
    0x249B4DC1u, 0x3F8465D3u, 0x12A51DE5u, 0x09BA35F7u, 0x3CBA6F42u, 0x27A54750u,
    0x0A843F66u, 0x119B1774u, 0x29B2118Eu, 0x32AD399Cu, 0x1F8C41AAu, 0x049369B8u,
    0x3193330Du, 0x2A8C1B1Fu, 0x07AD6329u, 0x1CB24B3Bu, 0x19F05488u, 0x02EF7C9Au,
    0x2FCE04ACu, 0x34D12CBEu, 0x01D1760Bu, 0x1ACE5E19u, 0x37EF262Fu, 0x2CF00E3Du,
    0x3D6B1949u, 0x2674315Bu, 0x0B55496Du, 0x104A617Fu, 0x254A3BCAu, 0x3E5513D8u,
    0x13746BEEu, 0x086B43FCu, 0x0D295C4Fu, 0x1636745Du, 0x3B170C6Bu, 0x20082479u,
    0x15087ECCu, 0x0E1756DEu, 0x23362EE8u, 0x382906FAu, 0x2739A1D7u, 0x3C2689C5u,
    0x1107F1F3u, 0x0A18D9E1u, 0x3F188354u, 0x2407AB46u, 0x0926D370u, 0x1239FB62u,
    0x177BE4D1u, 0x0C64CCC3u, 0x2145B4F5u, 0x3A5A9CE7u, 0x0F5AC652u, 0x1445EE40u,
    0x39649676u, 0x227BBE64u, 0x33E0A910u, 0x28FF8102u, 0x05DEF934u, 0x1EC1D126u,
    0x2BC18B93u, 0x30DEA381u, 0x1DFFDBB7u, 0x06E0F3A5u, 0x03A2EC16u, 0x18BDC404u,
    0x359CBC32u, 0x2E839420u, 0x1B83CE95u, 0x009CE687u, 0x2DBD9EB1u, 0x36A2B6A3u,
    0x0E8BB059u, 0x1594984Bu, 0x38B5E07Du, 0x23AAC86Fu, 0x16AA92DAu, 0x0DB5BAC8u,
    0x2094C2FEu, 0x3B8BEAECu, 0x3EC9F55Fu, 0x25D6DD4Du, 0x08F7A57Bu, 0x13E88D69u,
    0x26E8D7DCu, 0x3DF7FFCEu, 0x10D687F8u, 0x0BC9AFEAu, 0x1A52B89Eu, 0x014D908Cu,
    0x2C6CE8BAu, 0x3773C0A8u, 0x02739A1Du, 0x196CB20Fu, 0x344DCA39u, 0x2F52E22Bu,
    0x2A10FD98u, 0x310FD58Au, 0x1C2EADBCu, 0x073185AEu, 0x3231DF1Bu, 0x292EF709u,
    0x040F8F3Fu, 0x1F10A72Du, 0x3A2EC165u, 0x2131E977u, 0x0C109141u, 0x170FB953u,
    0x220FE3E6u, 0x3910CBF4u, 0x1431B3C2u, 0x0F2E9BD0u, 0x0A6C8463u, 0x1173AC71u,
    0x3C52D447u, 0x274DFC55u, 0x124DA6E0u, 0x09528EF2u, 0x2473F6C4u, 0x3F6CDED6u,
    0x2EF7C9A2u, 0x35E8E1B0u, 0x18C99986u, 0x03D6B194u, 0x36D6EB21u, 0x2DC9C333u,
    0x00E8BB05u, 0x1BF79317u, 0x1EB58CA4u, 0x05AAA4B6u, 0x288BDC80u, 0x3394F492u,
    0x0694AE27u, 0x1D8B8635u, 0x30AAFE03u, 0x2BB5D611u, 0x139CD0EBu, 0x0883F8F9u,
    0x25A280CFu, 0x3EBDA8DDu, 0x0BBDF268u, 0x10A2DA7Au, 0x3D83A24Cu, 0x269C8A5Eu,
    0x23DE95EDu, 0x38C1BDFFu, 0x15E0C5C9u, 0x0EFFEDDBu, 0x3BFFB76Eu, 0x20E09F7Cu,
    0x0DC1E74Au, 0x16DECF58u, 0x0745D82Cu, 0x1C5AF03Eu, 0x317B8808u, 0x2A64A01Au,
    0x1F64FAAFu, 0x047BD2BDu, 0x295AAA8Bu, 0x32458299u, 0x37079D2Au, 0x2C18B538u,
    0x0139CD0Eu, 0x1A26E51Cu, 0x2F26BFA9u, 0x343997BBu, 0x1918EF8Du, 0x0207C79Fu,
    0x1D1760B2u, 0x060848A0u, 0x2B293096u, 0x30361884u, 0x05364231u, 0x1E296A23u,
    0x33081215u, 0x28173A07u, 0x2D5525B4u, 0x364A0DA6u, 0x1B6B7590u, 0x00745D82u,
    0x35740737u, 0x2E6B2F25u, 0x034A5713u, 0x18557F01u, 0x09CE6875u, 0x12D14067u,
    0x3FF03851u, 0x24EF1043u, 0x11EF4AF6u, 0x0AF062E4u, 0x27D11AD2u, 0x3CCE32C0u,
    0x398C2D73u, 0x22930561u, 0x0FB27D57u, 0x14AD5545u, 0x21AD0FF0u, 0x3AB227E2u,
    0x17935FD4u, 0x0C8C77C6u, 0x34A5713Cu, 0x2FBA592Eu, 0x029B2118u, 0x1984090Au,
    0x2C8453BFu, 0x379B7BADu, 0x1ABA039Bu, 0x01A52B89u, 0x04E7343Au, 0x1FF81C28u,
    0x32D9641Eu, 0x29C64C0Cu, 0x1CC616B9u, 0x07D93EABu, 0x2AF8469Du, 0x31E76E8Fu,
    0x207C79FBu, 0x3B6351E9u, 0x164229DFu, 0x0D5D01CDu, 0x385D5B78u, 0x2342736Au,
    0x0E630B5Cu, 0x157C234Eu, 0x103E3CFDu, 0x0B2114EFu, 0x26006CD9u, 0x3D1F44CBu,
    0x081F1E7Eu, 0x1300366Cu, 0x3E214E5Au, 0x253E6648u,
};
inline uint32_t crcPacketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
