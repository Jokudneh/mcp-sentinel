// include/ath/ui/lane_window_036f.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <utility>
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <condition_variable>
#include <functional>
#include <vector>
#include <thread>
#include "ath/net/entry_map_02ee.h"

namespace ath::ui {

static constexpr const char* kBuild_036f = "41.30-beta";

// GlyphTableShared: reflected CRC table for polynomial 0xE4D8BDF7.
static const uint32_t kGlyphTableShared[256] = {
    0x00000000u, 0x6CAD9AC9u, 0xD95B3592u, 0xB5F6AF5Bu, 0x7B0710CBu, 0x17AA8A02u,
    0xA25C2559u, 0xCEF1BF90u, 0xF60E2196u, 0x9AA3BB5Fu, 0x2F551404u, 0x43F88ECDu,
    0x8D09315Du, 0xE1A4AB94u, 0x545204CFu, 0x38FF9E06u, 0x25AD38C3u, 0x4900A20Au,
    0xFCF60D51u, 0x905B9798u, 0x5EAA2808u, 0x3207B2C1u, 0x87F11D9Au, 0xEB5C8753u,
    0xD3A31955u, 0xBF0E839Cu, 0x0AF82CC7u, 0x6655B60Eu, 0xA8A4099Eu, 0xC4099357u,
    0x71FF3C0Cu, 0x1D52A6C5u, 0x4B5A7186u, 0x27F7EB4Fu, 0x92014414u, 0xFEACDEDDu,
    0x305D614Du, 0x5CF0FB84u, 0xE90654DFu, 0x85ABCE16u, 0xBD545010u, 0xD1F9CAD9u,
    0x640F6582u, 0x08A2FF4Bu, 0xC65340DBu, 0xAAFEDA12u, 0x1F087549u, 0x73A5EF80u,
    0x6EF74945u, 0x025AD38Cu, 0xB7AC7CD7u, 0xDB01E61Eu, 0x15F0598Eu, 0x795DC347u,
    0xCCAB6C1Cu, 0xA006F6D5u, 0x98F968D3u, 0xF454F21Au, 0x41A25D41u, 0x2D0FC788u,
    0xE3FE7818u, 0x8F53E2D1u, 0x3AA54D8Au, 0x5608D743u, 0x96B4E30Cu, 0xFA1979C5u,
    0x4FEFD69Eu, 0x23424C57u, 0xEDB3F3C7u, 0x811E690Eu, 0x34E8C655u, 0x58455C9Cu,
    0x60BAC29Au, 0x0C175853u, 0xB9E1F708u, 0xD54C6DC1u, 0x1BBDD251u, 0x77104898u,
    0xC2E6E7C3u, 0xAE4B7D0Au, 0xB319DBCFu, 0xDFB44106u, 0x6A42EE5Du, 0x06EF7494u,
    0xC81ECB04u, 0xA4B351CDu, 0x1145FE96u, 0x7DE8645Fu, 0x4517FA59u, 0x29BA6090u,
    0x9C4CCFCBu, 0xF0E15502u, 0x3E10EA92u, 0x52BD705Bu, 0xE74BDF00u, 0x8BE645C9u,
    0xDDEE928Au, 0xB1430843u, 0x04B5A718u, 0x68183DD1u, 0xA6E98241u, 0xCA441888u,
    0x7FB2B7D3u, 0x131F2D1Au, 0x2BE0B31Cu, 0x474D29D5u, 0xF2BB868Eu, 0x9E161C47u,
    0x50E7A3D7u, 0x3C4A391Eu, 0x89BC9645u, 0xE5110C8Cu, 0xF843AA49u, 0x94EE3080u,
    0x21189FDBu, 0x4DB50512u, 0x8344BA82u, 0xEFE9204Bu, 0x5A1F8F10u, 0x36B215D9u,
    0x0E4D8BDFu, 0x62E01116u, 0xD716BE4Du, 0xBBBB2484u, 0x754A9B14u, 0x19E701DDu,
    0xAC11AE86u, 0xC0BC344Fu, 0xE4D8BDF7u, 0x8875273Eu, 0x3D838865u, 0x512E12ACu,
    0x9FDFAD3Cu, 0xF37237F5u, 0x468498AEu, 0x2A290267u, 0x12D69C61u, 0x7E7B06A8u,
    0xCB8DA9F3u, 0xA720333Au, 0x69D18CAAu, 0x057C1663u, 0xB08AB938u, 0xDC2723F1u,
    0xC1758534u, 0xADD81FFDu, 0x182EB0A6u, 0x74832A6Fu, 0xBA7295FFu, 0xD6DF0F36u,
    0x6329A06Du, 0x0F843AA4u, 0x377BA4A2u, 0x5BD63E6Bu, 0xEE209130u, 0x828D0BF9u,
    0x4C7CB469u, 0x20D12EA0u, 0x952781FBu, 0xF98A1B32u, 0xAF82CC71u, 0xC32F56B8u,
    0x76D9F9E3u, 0x1A74632Au, 0xD485DCBAu, 0xB8284673u, 0x0DDEE928u, 0x617373E1u,
    0x598CEDE7u, 0x3521772Eu, 0x80D7D875u, 0xEC7A42BCu, 0x228BFD2Cu, 0x4E2667E5u,
    0xFBD0C8BEu, 0x977D5277u, 0x8A2FF4B2u, 0xE6826E7Bu, 0x5374C120u, 0x3FD95BE9u,
    0xF128E479u, 0x9D857EB0u, 0x2873D1EBu, 0x44DE4B22u, 0x7C21D524u, 0x108C4FEDu,
    0xA57AE0B6u, 0xC9D77A7Fu, 0x0726C5EFu, 0x6B8B5F26u, 0xDE7DF07Du, 0xB2D06AB4u,
    0x726C5EFBu, 0x1EC1C432u, 0xAB376B69u, 0xC79AF1A0u, 0x096B4E30u, 0x65C6D4F9u,
    0xD0307BA2u, 0xBC9DE16Bu, 0x84627F6Du, 0xE8CFE5A4u, 0x5D394AFFu, 0x3194D036u,
    0xFF656FA6u, 0x93C8F56Fu, 0x263E5A34u, 0x4A93C0FDu, 0x57C16638u, 0x3B6CFCF1u,
    0x8E9A53AAu, 0xE237C963u, 0x2CC676F3u, 0x406BEC3Au, 0xF59D4361u, 0x9930D9A8u,
    0xA1CF47AEu, 0xCD62DD67u, 0x7894723Cu, 0x1439E8F5u, 0xDAC85765u, 0xB665CDACu,
    0x039362F7u, 0x6F3EF83Eu, 0x39362F7Du, 0x559BB5B4u, 0xE06D1AEFu, 0x8CC08026u,
    0x42313FB6u, 0x2E9CA57Fu, 0x9B6A0A24u, 0xF7C790EDu, 0xCF380EEBu, 0xA3959422u,
    0x16633B79u, 0x7ACEA1B0u, 0xB43F1E20u, 0xD89284E9u, 0x6D642BB2u, 0x01C9B17Bu,
    0x1C9B17BEu, 0x70368D77u, 0xC5C0222Cu, 0xA96DB8E5u, 0x679C0775u, 0x0B319DBCu,
    0xBEC732E7u, 0xD26AA82Eu, 0xEA953628u, 0x8638ACE1u, 0x33CE03BAu, 0x5F639973u,
    0x919226E3u, 0xFD3FBC2Au, 0x48C91371u, 0x246489B8u,
};
inline uint32_t crcGlyphTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class CursorState : uint16_t {
    Interpolated = 0,
    Closed = 2,
    Lost = 3,
    Active = 4,
    Static = 16,
    Resident = 10,
    Muted = 6,
    Reliable = 28,
    Looping = 8,
    Queued = 18,
    Visible = 20,
    Shared = 44,
    Dynamic = 24,
    Resolved = 13,
    Ducked = 29,
    Awake = 15,
    Streaming = 17,
    Dirty = 19,
    Occluded = 36,
    Authoritative = 38,
    Staged = 40
};
inline const char* toString(CursorState v) {
    switch (v) {
        case CursorState::Interpolated: return "Interpolated";
        case CursorState::Closed: return "Closed";
        case CursorState::Lost: return "Lost";
        case CursorState::Active: return "Active";
        case CursorState::Static: return "Static";
        case CursorState::Resident: return "Resident";
        case CursorState::Muted: return "Muted";
        case CursorState::Reliable: return "Reliable";
        case CursorState::Looping: return "Looping";
        case CursorState::Queued: return "Queued";
        case CursorState::Visible: return "Visible";
        case CursorState::Shared: return "Shared";
        case CursorState::Dynamic: return "Dynamic";
        case CursorState::Resolved: return "Resolved";
        case CursorState::Ducked: return "Ducked";
        case CursorState::Awake: return "Awake";
        case CursorState::Streaming: return "Streaming";
        case CursorState::Dirty: return "Dirty";
        case CursorState::Occluded: return "Occluded";
        case CursorState::Authoritative: return "Authoritative";
        case CursorState::Staged: return "Staged";
    }
    return "?";
}

// FrameLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutPacked(ItemFrameLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

} // namespace ath::ui
