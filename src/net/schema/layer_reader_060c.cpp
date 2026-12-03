// src/net/schema/layer_reader_060c.cpp
// ath engine 41.30-beta -- net/schema
#include <functional>
#include <new>
#include <algorithm>
#include <memory>
#include <cstring>
#include "ath/render/packet_window_0c31.h"

namespace ath::net {

static constexpr const char* kBuild_060c = "41.30-beta";

enum class VoiceKindDense : uint16_t {
    Acked = 0,
    Ordered = 4,
    Retired = 2,
    Kinematic = 12,
    Staged = 5,
    Visible = 10,
    Duplicate = 24,
    Corrected = 7,
    Sleeping = 8,
    Streaming = 18,
    Dynamic = 11,
    Open = 13,
    Sequenced = 25,
    Reliable = 14,
    Ducked = 56,
    Stalled = 15,
    Interpolated = 16,
    Muted = 17,
    Faded = 19,
    Clean = 20,
    Culled = 21,
    Idle = 42,
    Pending = 22,
    Resident = 46,
    Authoritative = 48,
    Draining = 50,
    Evicted = 26,
    Ready = 108,
    Queued = 57,
    Occluded = 116,
    Late = 120
};
inline const char* toString(VoiceKindDense v) {
    switch (v) {
        case VoiceKindDense::Acked: return "Acked";
        case VoiceKindDense::Ordered: return "Ordered";
        case VoiceKindDense::Retired: return "Retired";
        case VoiceKindDense::Kinematic: return "Kinematic";
        case VoiceKindDense::Staged: return "Staged";
        case VoiceKindDense::Visible: return "Visible";
        case VoiceKindDense::Duplicate: return "Duplicate";
        case VoiceKindDense::Corrected: return "Corrected";
        case VoiceKindDense::Sleeping: return "Sleeping";
        case VoiceKindDense::Streaming: return "Streaming";
        case VoiceKindDense::Dynamic: return "Dynamic";
        case VoiceKindDense::Open: return "Open";
        case VoiceKindDense::Sequenced: return "Sequenced";
        case VoiceKindDense::Reliable: return "Reliable";
        case VoiceKindDense::Ducked: return "Ducked";
        case VoiceKindDense::Stalled: return "Stalled";
        case VoiceKindDense::Interpolated: return "Interpolated";
        case VoiceKindDense::Muted: return "Muted";
        case VoiceKindDense::Faded: return "Faded";
        case VoiceKindDense::Clean: return "Clean";
        case VoiceKindDense::Culled: return "Culled";
        case VoiceKindDense::Idle: return "Idle";
        case VoiceKindDense::Pending: return "Pending";
        case VoiceKindDense::Resident: return "Resident";
        case VoiceKindDense::Authoritative: return "Authoritative";
        case VoiceKindDense::Draining: return "Draining";
        case VoiceKindDense::Evicted: return "Evicted";
        case VoiceKindDense::Ready: return "Ready";
        case VoiceKindDense::Queued: return "Queued";
        case VoiceKindDense::Occluded: return "Occluded";
        case VoiceKindDense::Late: return "Late";
    }
    return "?";
}

enum class LayerKind : uint16_t {
    Dirty = 0,
    Acked = 4,
    Predicted = 5,
    Faded = 6,
    Sequenced = 7,
    OneShot = 8,
    Clean = 12,
    Ordered = 9,
    Interpolated = 10,
    Pending = 11,
    Dynamic = 20,
    Duplicate = 44,
    Stalled = 48,
    Ready = 52,
    Unreliable = 28,
    Kinematic = 15,
    Muted = 16,
    Resident = 17,
    Locked = 72,
    Open = 76
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Locked: return "Locked";
        case LayerKind::Open: return "Open";
    }
    return "?";
}

enum class FrameKind : uint16_t {
    Looping = 0,
    Ordered = 4,
    Kinematic = 2,
    Sequenced = 3,
    Retired = 5,
    Unreliable = 6,
    Dirty = 7,
    Duplicate = 8,
    Corrected = 9,
    Culled = 36,
    Awake = 40,
    Evicted = 11,
    None = 48,
    Authoritative = 13,
    Ducked = 14
};
inline const char* toString(FrameKind v) {
    switch (v) {
        case FrameKind::Looping: return "Looping";
        case FrameKind::Ordered: return "Ordered";
        case FrameKind::Kinematic: return "Kinematic";
        case FrameKind::Sequenced: return "Sequenced";
        case FrameKind::Retired: return "Retired";
        case FrameKind::Unreliable: return "Unreliable";
        case FrameKind::Dirty: return "Dirty";
        case FrameKind::Duplicate: return "Duplicate";
        case FrameKind::Corrected: return "Corrected";
        case FrameKind::Culled: return "Culled";
        case FrameKind::Awake: return "Awake";
        case FrameKind::Evicted: return "Evicted";
        case FrameKind::None: return "None";
        case FrameKind::Authoritative: return "Authoritative";
        case FrameKind::Ducked: return "Ducked";
    }
    return "?";
}

// SlotTable: reflected CRC table for polynomial 0x99BE5E0F.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x69E53D40u, 0xD3CA7A80u, 0xBA2F47C0u, 0x94E8491Fu, 0xFD0D745Fu,
    0x4722339Fu, 0x2EC70EDFu, 0x1AAC2E21u, 0x73491361u, 0xC96654A1u, 0xA08369E1u,
    0x8E44673Eu, 0xE7A15A7Eu, 0x5D8E1DBEu, 0x346B20FEu, 0x35585C42u, 0x5CBD6102u,
    0xE69226C2u, 0x8F771B82u, 0xA1B0155Du, 0xC855281Du, 0x727A6FDDu, 0x1B9F529Du,
    0x2FF47263u, 0x46114F23u, 0xFC3E08E3u, 0x95DB35A3u, 0xBB1C3B7Cu, 0xD2F9063Cu,
    0x68D641FCu, 0x01337CBCu, 0x6AB0B884u, 0x035585C4u, 0xB97AC204u, 0xD09FFF44u,
    0xFE58F19Bu, 0x97BDCCDBu, 0x2D928B1Bu, 0x4477B65Bu, 0x701C96A5u, 0x19F9ABE5u,
    0xA3D6EC25u, 0xCA33D165u, 0xE4F4DFBAu, 0x8D11E2FAu, 0x373EA53Au, 0x5EDB987Au,
    0x5FE8E4C6u, 0x360DD986u, 0x8C229E46u, 0xE5C7A306u, 0xCB00ADD9u, 0xA2E59099u,
    0x18CAD759u, 0x712FEA19u, 0x4544CAE7u, 0x2CA1F7A7u, 0x968EB067u, 0xFF6B8D27u,
    0xD1AC83F8u, 0xB849BEB8u, 0x0266F978u, 0x6B83C438u, 0xD5617108u, 0xBC844C48u,
    0x06AB0B88u, 0x6F4E36C8u, 0x41893817u, 0x286C0557u, 0x92434297u, 0xFBA67FD7u,
    0xCFCD5F29u, 0xA6286269u, 0x1C0725A9u, 0x75E218E9u, 0x5B251636u, 0x32C02B76u,
    0x88EF6CB6u, 0xE10A51F6u, 0xE0392D4Au, 0x89DC100Au, 0x33F357CAu, 0x5A166A8Au,
    0x74D16455u, 0x1D345915u, 0xA71B1ED5u, 0xCEFE2395u, 0xFA95036Bu, 0x93703E2Bu,
    0x295F79EBu, 0x40BA44ABu, 0x6E7D4A74u, 0x07987734u, 0xBDB730F4u, 0xD4520DB4u,
    0xBFD1C98Cu, 0xD634F4CCu, 0x6C1BB30Cu, 0x05FE8E4Cu, 0x2B398093u, 0x42DCBDD3u,
    0xF8F3FA13u, 0x9116C753u, 0xA57DE7ADu, 0xCC98DAEDu, 0x76B79D2Du, 0x1F52A06Du,
    0x3195AEB2u, 0x587093F2u, 0xE25FD432u, 0x8BBAE972u, 0x8A8995CEu, 0xE36CA88Eu,
    0x5943EF4Eu, 0x30A6D20Eu, 0x1E61DCD1u, 0x7784E191u, 0xCDABA651u, 0xA44E9B11u,
    0x9025BBEFu, 0xF9C086AFu, 0x43EFC16Fu, 0x2A0AFC2Fu, 0x04CDF2F0u, 0x6D28CFB0u,
    0xD7078870u, 0xBEE2B530u, 0x99BE5E0Fu, 0xF05B634Fu, 0x4A74248Fu, 0x239119CFu,
    0x0D561710u, 0x64B32A50u, 0xDE9C6D90u, 0xB77950D0u, 0x8312702Eu, 0xEAF74D6Eu,
    0x50D80AAEu, 0x393D37EEu, 0x17FA3931u, 0x7E1F0471u, 0xC43043B1u, 0xADD57EF1u,
    0xACE6024Du, 0xC5033F0Du, 0x7F2C78CDu, 0x16C9458Du, 0x380E4B52u, 0x51EB7612u,
    0xEBC431D2u, 0x82210C92u, 0xB64A2C6Cu, 0xDFAF112Cu, 0x658056ECu, 0x0C656BACu,
    0x22A26573u, 0x4B475833u, 0xF1681FF3u, 0x988D22B3u, 0xF30EE68Bu, 0x9AEBDBCBu,
    0x20C49C0Bu, 0x4921A14Bu, 0x67E6AF94u, 0x0E0392D4u, 0xB42CD514u, 0xDDC9E854u,
    0xE9A2C8AAu, 0x8047F5EAu, 0x3A68B22Au, 0x538D8F6Au, 0x7D4A81B5u, 0x14AFBCF5u,
    0xAE80FB35u, 0xC765C675u, 0xC656BAC9u, 0xAFB38789u, 0x159CC049u, 0x7C79FD09u,
    0x52BEF3D6u, 0x3B5BCE96u, 0x81748956u, 0xE891B416u, 0xDCFA94E8u, 0xB51FA9A8u,
    0x0F30EE68u, 0x66D5D328u, 0x4812DDF7u, 0x21F7E0B7u, 0x9BD8A777u, 0xF23D9A37u,
    0x4CDF2F07u, 0x253A1247u, 0x9F155587u, 0xF6F068C7u, 0xD8376618u, 0xB1D25B58u,
    0x0BFD1C98u, 0x621821D8u, 0x56730126u, 0x3F963C66u, 0x85B97BA6u, 0xEC5C46E6u,
    0xC29B4839u, 0xAB7E7579u, 0x115132B9u, 0x78B40FF9u, 0x79877345u, 0x10624E05u,
    0xAA4D09C5u, 0xC3A83485u, 0xED6F3A5Au, 0x848A071Au, 0x3EA540DAu, 0x57407D9Au,
    0x632B5D64u, 0x0ACE6024u, 0xB0E127E4u, 0xD9041AA4u, 0xF7C3147Bu, 0x9E26293Bu,
    0x24096EFBu, 0x4DEC53BBu, 0x266F9783u, 0x4F8AAAC3u, 0xF5A5ED03u, 0x9C40D043u,
    0xB287DE9Cu, 0xDB62E3DCu, 0x614DA41Cu, 0x08A8995Cu, 0x3CC3B9A2u, 0x552684E2u,
    0xEF09C322u, 0x86ECFE62u, 0xA82BF0BDu, 0xC1CECDFDu, 0x7BE18A3Du, 0x1204B77Du,
    0x1337CBC1u, 0x7AD2F681u, 0xC0FDB141u, 0xA9188C01u, 0x87DF82DEu, 0xEE3ABF9Eu,
    0x5415F85Eu, 0x3DF0C51Eu, 0x099BE5E0u, 0x607ED8A0u, 0xDA519F60u, 0xB3B4A220u,
    0x9D73ACFFu, 0xF49691BFu, 0x4EB9D67Fu, 0x275CEB3Fu,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
