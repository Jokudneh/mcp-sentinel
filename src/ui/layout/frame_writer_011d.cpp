// src/ui/layout/frame_writer_011d.cpp
// ath engine 41.30-beta -- ui/layout
#include <functional>
#include <string>
#include <mutex>
#include <utility>
#include <cmath>
#include <new>
#include <vector>
#include <memory>

namespace ath::ui {

static constexpr const char* kBuild_011d = "41.30-beta";

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x2E9D02A1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x096360EBu; k = (k << 17) | (k >> 15); k *= 0x6E762745u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5B2A9281u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x096360EBu; t = (t << 17) | (t >> 15); t *= 0x6E762745u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorTable: reflected CRC table for polynomial 0x397A7A17.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x3EC22849u, 0x0F70A4BDu, 0x31B28CF4u, 0x1EE1497Au, 0x20236133u,
    0x1191EDC7u, 0x2F53C58Eu, 0x3DC292F4u, 0x0300BABDu, 0x32B23649u, 0x0C701E00u,
    0x2323DB8Eu, 0x1DE1F3C7u, 0x2C537F33u, 0x1291577Au, 0x0971D1C7u, 0x37B3F98Eu,
    0x0601757Au, 0x38C35D33u, 0x179098BDu, 0x2952B0F4u, 0x18E03C00u, 0x26221449u,
    0x34B34333u, 0x0A716B7Au, 0x3BC3E78Eu, 0x0501CFC7u, 0x2A520A49u, 0x14902200u,
    0x2522AEF4u, 0x1BE086BDu, 0x12E3A38Eu, 0x2C218BC7u, 0x1D930733u, 0x23512F7Au,
    0x0C02EAF4u, 0x32C0C2BDu, 0x03724E49u, 0x3DB06600u, 0x2F21317Au, 0x11E31933u,
    0x205195C7u, 0x1E93BD8Eu, 0x31C07800u, 0x0F025049u, 0x3EB0DCBDu, 0x0072F4F4u,
    0x1B927249u, 0x25505A00u, 0x14E2D6F4u, 0x2A20FEBDu, 0x05733B33u, 0x3BB1137Au,
    0x0A039F8Eu, 0x34C1B7C7u, 0x2650E0BDu, 0x1892C8F4u, 0x29204400u, 0x17E26C49u,
    0x38B1A9C7u, 0x0673818Eu, 0x37C10D7Au, 0x09032533u, 0x25C7471Cu, 0x1B056F55u,
    0x2AB7E3A1u, 0x1475CBE8u, 0x3B260E66u, 0x05E4262Fu, 0x3456AADBu, 0x0A948292u,
    0x1805D5E8u, 0x26C7FDA1u, 0x17757155u, 0x29B7591Cu, 0x06E49C92u, 0x3826B4DBu,
    0x0994382Fu, 0x37561066u, 0x2CB696DBu, 0x1274BE92u, 0x23C63266u, 0x1D041A2Fu,
    0x3257DFA1u, 0x0C95F7E8u, 0x3D277B1Cu, 0x03E55355u, 0x1174042Fu, 0x2FB62C66u,
    0x1E04A092u, 0x20C688DBu, 0x0F954D55u, 0x3157651Cu, 0x00E5E9E8u, 0x3E27C1A1u,
    0x3724E492u, 0x09E6CCDBu, 0x3854402Fu, 0x06966866u, 0x29C5ADE8u, 0x170785A1u,
    0x26B50955u, 0x1877211Cu, 0x0AE67666u, 0x34245E2Fu, 0x0596D2DBu, 0x3B54FA92u,
    0x14073F1Cu, 0x2AC51755u, 0x1B779BA1u, 0x25B5B3E8u, 0x3E553555u, 0x00971D1Cu,
    0x312591E8u, 0x0FE7B9A1u, 0x20B47C2Fu, 0x1E765466u, 0x2FC4D892u, 0x1106F0DBu,
    0x0397A7A1u, 0x3D558FE8u, 0x0CE7031Cu, 0x32252B55u, 0x1D76EEDBu, 0x23B4C692u,
    0x12064A66u, 0x2CC4622Fu, 0x397A7A17u, 0x07B8525Eu, 0x360ADEAAu, 0x08C8F6E3u,
    0x279B336Du, 0x19591B24u, 0x28EB97D0u, 0x1629BF99u, 0x04B8E8E3u, 0x3A7AC0AAu,
    0x0BC84C5Eu, 0x350A6417u, 0x1A59A199u, 0x249B89D0u, 0x15290524u, 0x2BEB2D6Du,
    0x300BABD0u, 0x0EC98399u, 0x3F7B0F6Du, 0x01B92724u, 0x2EEAE2AAu, 0x1028CAE3u,
    0x219A4617u, 0x1F586E5Eu, 0x0DC93924u, 0x330B116Du, 0x02B99D99u, 0x3C7BB5D0u,
    0x1328705Eu, 0x2DEA5817u, 0x1C58D4E3u, 0x229AFCAAu, 0x2B99D999u, 0x155BF1D0u,
    0x24E97D24u, 0x1A2B556Du, 0x357890E3u, 0x0BBAB8AAu, 0x3A08345Eu, 0x04CA1C17u,
    0x165B4B6Du, 0x28996324u, 0x192BEFD0u, 0x27E9C799u, 0x08BA0217u, 0x36782A5Eu,
    0x07CAA6AAu, 0x39088EE3u, 0x22E8085Eu, 0x1C2A2017u, 0x2D98ACE3u, 0x135A84AAu,
    0x3C094124u, 0x02CB696Du, 0x3379E599u, 0x0DBBCDD0u, 0x1F2A9AAAu, 0x21E8B2E3u,
    0x105A3E17u, 0x2E98165Eu, 0x01CBD3D0u, 0x3F09FB99u, 0x0EBB776Du, 0x30795F24u,
    0x1CBD3D0Bu, 0x227F1542u, 0x13CD99B6u, 0x2D0FB1FFu, 0x025C7471u, 0x3C9E5C38u,
    0x0D2CD0CCu, 0x33EEF885u, 0x217FAFFFu, 0x1FBD87B6u, 0x2E0F0B42u, 0x10CD230Bu,
    0x3F9EE685u, 0x015CCECCu, 0x30EE4238u, 0x0E2C6A71u, 0x15CCECCCu, 0x2B0EC485u,
    0x1ABC4871u, 0x247E6038u, 0x0B2DA5B6u, 0x35EF8DFFu, 0x045D010Bu, 0x3A9F2942u,
    0x280E7E38u, 0x16CC5671u, 0x277EDA85u, 0x19BCF2CCu, 0x36EF3742u, 0x082D1F0Bu,
    0x399F93FFu, 0x075DBBB6u, 0x0E5E9E85u, 0x309CB6CCu, 0x012E3A38u, 0x3FEC1271u,
    0x10BFD7FFu, 0x2E7DFFB6u, 0x1FCF7342u, 0x210D5B0Bu, 0x339C0C71u, 0x0D5E2438u,
    0x3CECA8CCu, 0x022E8085u, 0x2D7D450Bu, 0x13BF6D42u, 0x220DE1B6u, 0x1CCFC9FFu,
    0x072F4F42u, 0x39ED670Bu, 0x085FEBFFu, 0x369DC3B6u, 0x19CE0638u, 0x270C2E71u,
    0x16BEA285u, 0x287C8ACCu, 0x3AEDDDB6u, 0x042FF5FFu, 0x359D790Bu, 0x0B5F5142u,
    0x240C94CCu, 0x1ACEBC85u, 0x2B7C3071u, 0x15BE1838u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class GlyphKind : uint16_t {
    Clean = 0,
    Active = 1,
    Closed = 8,
    Idle = 3,
    Kinematic = 4,
    Looping = 10,
    Culled = 6,
    Retired = 7,
    Resolved = 16,
    Authoritative = 36,
    Draining = 11,
    None = 12,
    Open = 13,
    Predicted = 52,
    Streaming = 56,
    Resident = 30,
    Awake = 17,
    Acked = 18,
    Duplicate = 19,
    Evicted = 76,
    Trigger = 20,
    Dynamic = 42,
    Sleeping = 22,
    Visible = 23,
    Ducked = 24,
    Reliable = 50,
    Static = 53,
    Muted = 108,
    Occluded = 112,
    Corrected = 58,
    OneShot = 60,
    Late = 31,
    Queued = 32,
    Ready = 132
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Clean: return "Clean";
        case GlyphKind::Active: return "Active";
        case GlyphKind::Closed: return "Closed";
        case GlyphKind::Idle: return "Idle";
        case GlyphKind::Kinematic: return "Kinematic";
        case GlyphKind::Looping: return "Looping";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Retired: return "Retired";
        case GlyphKind::Resolved: return "Resolved";
        case GlyphKind::Authoritative: return "Authoritative";
        case GlyphKind::Draining: return "Draining";
        case GlyphKind::None: return "None";
        case GlyphKind::Open: return "Open";
        case GlyphKind::Predicted: return "Predicted";
        case GlyphKind::Streaming: return "Streaming";
        case GlyphKind::Resident: return "Resident";
        case GlyphKind::Awake: return "Awake";
        case GlyphKind::Acked: return "Acked";
        case GlyphKind::Duplicate: return "Duplicate";
        case GlyphKind::Evicted: return "Evicted";
        case GlyphKind::Trigger: return "Trigger";
        case GlyphKind::Dynamic: return "Dynamic";
        case GlyphKind::Sleeping: return "Sleeping";
        case GlyphKind::Visible: return "Visible";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Reliable: return "Reliable";
        case GlyphKind::Static: return "Static";
        case GlyphKind::Muted: return "Muted";
        case GlyphKind::Occluded: return "Occluded";
        case GlyphKind::Corrected: return "Corrected";
        case GlyphKind::OneShot: return "OneShot";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Queued: return "Queued";
        case GlyphKind::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::ui
