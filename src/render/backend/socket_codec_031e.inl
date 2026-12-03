// src/render/backend/socket_codec_031e.inl
// ath engine 41.30-beta -- render/backend
#include <vector>
#include <new>
#include <functional>
#include <string>
#include <cstring>
#include <array>
#include <cmath>
#include <utility>
#include <atomic>
#include "ath/render/token_map_02d0.h"

namespace ath::render {

static constexpr const char* kBuild_031e = "41.30-beta";

// EntryVecStable: 3-component vector helpers.
struct EntryVecStable { float x, y, z; };
inline EntryVecStable operator+(EntryVecStable a, EntryVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecStable operator-(EntryVecStable a, EntryVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecStable operator*(EntryVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecStable a, EntryVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecStable cross(EntryVecStable a, EntryVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecStable a) { return std::sqrt(dot(a, a)); }
inline EntryVecStable normalize(EntryVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecStable{0, 0, 0}; }
inline EntryVecStable lerp(EntryVecStable a, EntryVecStable b, float t) { return a + (b - a) * t; }

// GlyphTableLite: reflected CRC table for polynomial 0x02536303.
static const uint32_t kGlyphTableLite[256] = {
    0x00000000u, 0x03186398u, 0x02960137u, 0x018E62AFu, 0x018AC469u, 0x0292A7F1u,
    0x031CC55Eu, 0x0004A6C6u, 0x031588D2u, 0x000DEB4Au, 0x018389E5u, 0x029BEA7Du,
    0x029F4CBBu, 0x01872F23u, 0x00094D8Cu, 0x03112E14u, 0x028DD7A3u, 0x0195B43Bu,
    0x001BD694u, 0x0303B50Cu, 0x030713CAu, 0x001F7052u, 0x019112FDu, 0x02897165u,
    0x01985F71u, 0x02803CE9u, 0x030E5E46u, 0x00163DDEu, 0x00129B18u, 0x030AF880u,
    0x02849A2Fu, 0x019CF9B7u, 0x01BD6941u, 0x02A50AD9u, 0x032B6876u, 0x00330BEEu,
    0x0037AD28u, 0x032FCEB0u, 0x02A1AC1Fu, 0x01B9CF87u, 0x02A8E193u, 0x01B0820Bu,
    0x003EE0A4u, 0x0326833Cu, 0x032225FAu, 0x003A4662u, 0x01B424CDu, 0x02AC4755u,
    0x0330BEE2u, 0x0028DD7Au, 0x01A6BFD5u, 0x02BEDC4Du, 0x02BA7A8Bu, 0x01A21913u,
    0x002C7BBCu, 0x03341824u, 0x00253630u, 0x033D55A8u, 0x02B33707u, 0x01AB549Fu,
    0x01AFF259u, 0x02B791C1u, 0x0339F36Eu, 0x002190F6u, 0x037AD282u, 0x0062B11Au,
    0x01ECD3B5u, 0x02F4B02Du, 0x02F016EBu, 0x01E87573u, 0x006617DCu, 0x037E7444u,
    0x006F5A50u, 0x037739C8u, 0x02F95B67u, 0x01E138FFu, 0x01E59E39u, 0x02FDFDA1u,
    0x03739F0Eu, 0x006BFC96u, 0x01F70521u, 0x02EF66B9u, 0x03610416u, 0x0079678Eu,
    0x007DC148u, 0x0365A2D0u, 0x02EBC07Fu, 0x01F3A3E7u, 0x02E28DF3u, 0x01FAEE6Bu,
    0x00748CC4u, 0x036CEF5Cu, 0x0368499Au, 0x00702A02u, 0x01FE48ADu, 0x02E62B35u,
    0x02C7BBC3u, 0x01DFD85Bu, 0x0051BAF4u, 0x0349D96Cu, 0x034D7FAAu, 0x00551C32u,
    0x01DB7E9Du, 0x02C31D05u, 0x01D23311u, 0x02CA5089u, 0x03443226u, 0x005C51BEu,
    0x0058F778u, 0x034094E0u, 0x02CEF64Fu, 0x01D695D7u, 0x004A6C60u, 0x03520FF8u,
    0x02DC6D57u, 0x01C40ECFu, 0x01C0A809u, 0x02D8CB91u, 0x0356A93Eu, 0x004ECAA6u,
    0x035FE4B2u, 0x0047872Au, 0x01C9E585u, 0x02D1861Du, 0x02D520DBu, 0x01CD4343u,
    0x004321ECu, 0x035B4274u, 0x02536303u, 0x014B009Bu, 0x00C56234u, 0x03DD01ACu,
    0x03D9A76Au, 0x00C1C4F2u, 0x014FA65Du, 0x0257C5C5u, 0x0146EBD1u, 0x025E8849u,
    0x03D0EAE6u, 0x00C8897Eu, 0x00CC2FB8u, 0x03D44C20u, 0x025A2E8Fu, 0x01424D17u,
    0x00DEB4A0u, 0x03C6D738u, 0x0248B597u, 0x0150D60Fu, 0x015470C9u, 0x024C1351u,
    0x03C271FEu, 0x00DA1266u, 0x03CB3C72u, 0x00D35FEAu, 0x015D3D45u, 0x02455EDDu,
    0x0241F81Bu, 0x01599B83u, 0x00D7F92Cu, 0x03CF9AB4u, 0x03EE0A42u, 0x00F669DAu,
    0x01780B75u, 0x026068EDu, 0x0264CE2Bu, 0x017CADB3u, 0x00F2CF1Cu, 0x03EAAC84u,
    0x00FB8290u, 0x03E3E108u, 0x026D83A7u, 0x0175E03Fu, 0x017146F9u, 0x02692561u,
    0x03E747CEu, 0x00FF2456u, 0x0163DDE1u, 0x027BBE79u, 0x03F5DCD6u, 0x00EDBF4Eu,
    0x00E91988u, 0x03F17A10u, 0x027F18BFu, 0x01677B27u, 0x02765533u, 0x016E36ABu,
    0x00E05404u, 0x03F8379Cu, 0x03FC915Au, 0x00E4F2C2u, 0x016A906Du, 0x0272F3F5u,
    0x0129B181u, 0x0231D219u, 0x03BFB0B6u, 0x00A7D32Eu, 0x00A375E8u, 0x03BB1670u,
    0x023574DFu, 0x012D1747u, 0x023C3953u, 0x01245ACBu, 0x00AA3864u, 0x03B25BFCu,
    0x03B6FD3Au, 0x00AE9EA2u, 0x0120FC0Du, 0x02389F95u, 0x03A46622u, 0x00BC05BAu,
    0x01326715u, 0x022A048Du, 0x022EA24Bu, 0x0136C1D3u, 0x00B8A37Cu, 0x03A0C0E4u,
    0x00B1EEF0u, 0x03A98D68u, 0x0227EFC7u, 0x013F8C5Fu, 0x013B2A99u, 0x02234901u,
    0x03AD2BAEu, 0x00B54836u, 0x0094D8C0u, 0x038CBB58u, 0x0202D9F7u, 0x011ABA6Fu,
    0x011E1CA9u, 0x02067F31u, 0x03881D9Eu, 0x00907E06u, 0x03815012u, 0x0099338Au,
    0x01175125u, 0x020F32BDu, 0x020B947Bu, 0x0113F7E3u, 0x009D954Cu, 0x0385F6D4u,
    0x02190F63u, 0x01016CFBu, 0x008F0E54u, 0x03976DCCu, 0x0393CB0Au, 0x008BA892u,
    0x0105CA3Du, 0x021DA9A5u, 0x010C87B1u, 0x0214E429u, 0x039A8686u, 0x0082E51Eu,
    0x008643D8u, 0x039E2040u, 0x021042EFu, 0x01082177u,
};
inline uint32_t crcGlyphTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
