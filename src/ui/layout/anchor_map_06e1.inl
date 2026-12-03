// src/ui/layout/anchor_map_06e1.inl
// ath engine 41.30-beta -- ui/layout
#include <memory>
#include <new>
#include <atomic>
#include <cstdint>
#include <vector>
#include <thread>
#include <utility>
#include <algorithm>
#include <array>
#include <string>

namespace ath::ui {

static constexpr const char* kBuild_06e1 = "41.30-beta";

// ReplicaDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// CellDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderEx {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ChunkTableShared: reflected CRC table for polynomial 0xA63544F9.
static const uint32_t kChunkTableShared[256] = {
    0x00000000u, 0xF9A9A777u, 0xBF39C71Du, 0x4690606Au, 0x321907C9u, 0xCBB0A0BEu,
    0x8D20C0D4u, 0x748967A3u, 0x64320F92u, 0x9D9BA8E5u, 0xDB0BC88Fu, 0x22A26FF8u,
    0x562B085Bu, 0xAF82AF2Cu, 0xE912CF46u, 0x10BB6831u, 0xC8641F24u, 0x31CDB853u,
    0x775DD839u, 0x8EF47F4Eu, 0xFA7D18EDu, 0x03D4BF9Au, 0x4544DFF0u, 0xBCED7887u,
    0xAC5610B6u, 0x55FFB7C1u, 0x136FD7ABu, 0xEAC670DCu, 0x9E4F177Fu, 0x67E6B008u,
    0x2176D062u, 0xD8DF7715u, 0xDCA2B7BBu, 0x250B10CCu, 0x639B70A6u, 0x9A32D7D1u,
    0xEEBBB072u, 0x17121705u, 0x5182776Fu, 0xA82BD018u, 0xB890B829u, 0x41391F5Eu,
    0x07A97F34u, 0xFE00D843u, 0x8A89BFE0u, 0x73201897u, 0x35B078FDu, 0xCC19DF8Au,
    0x14C6A89Fu, 0xED6F0FE8u, 0xABFF6F82u, 0x5256C8F5u, 0x26DFAF56u, 0xDF760821u,
    0x99E6684Bu, 0x604FCF3Cu, 0x70F4A70Du, 0x895D007Au, 0xCFCD6010u, 0x3664C767u,
    0x42EDA0C4u, 0xBB4407B3u, 0xFDD467D9u, 0x047DC0AEu, 0xF52FE685u, 0x0C8641F2u,
    0x4A162198u, 0xB3BF86EFu, 0xC736E14Cu, 0x3E9F463Bu, 0x780F2651u, 0x81A68126u,
    0x911DE917u, 0x68B44E60u, 0x2E242E0Au, 0xD78D897Du, 0xA304EEDEu, 0x5AAD49A9u,
    0x1C3D29C3u, 0xE5948EB4u, 0x3D4BF9A1u, 0xC4E25ED6u, 0x82723EBCu, 0x7BDB99CBu,
    0x0F52FE68u, 0xF6FB591Fu, 0xB06B3975u, 0x49C29E02u, 0x5979F633u, 0xA0D05144u,
    0xE640312Eu, 0x1FE99659u, 0x6B60F1FAu, 0x92C9568Du, 0xD45936E7u, 0x2DF09190u,
    0x298D513Eu, 0xD024F649u, 0x96B49623u, 0x6F1D3154u, 0x1B9456F7u, 0xE23DF180u,
    0xA4AD91EAu, 0x5D04369Du, 0x4DBF5EACu, 0xB416F9DBu, 0xF28699B1u, 0x0B2F3EC6u,
    0x7FA65965u, 0x860FFE12u, 0xC09F9E78u, 0x3936390Fu, 0xE1E94E1Au, 0x1840E96Du,
    0x5ED08907u, 0xA7792E70u, 0xD3F049D3u, 0x2A59EEA4u, 0x6CC98ECEu, 0x956029B9u,
    0x85DB4188u, 0x7C72E6FFu, 0x3AE28695u, 0xC34B21E2u, 0xB7C24641u, 0x4E6BE136u,
    0x08FB815Cu, 0xF152262Bu, 0xA63544F9u, 0x5F9CE38Eu, 0x190C83E4u, 0xE0A52493u,
    0x942C4330u, 0x6D85E447u, 0x2B15842Du, 0xD2BC235Au, 0xC2074B6Bu, 0x3BAEEC1Cu,
    0x7D3E8C76u, 0x84972B01u, 0xF01E4CA2u, 0x09B7EBD5u, 0x4F278BBFu, 0xB68E2CC8u,
    0x6E515BDDu, 0x97F8FCAAu, 0xD1689CC0u, 0x28C13BB7u, 0x5C485C14u, 0xA5E1FB63u,
    0xE3719B09u, 0x1AD83C7Eu, 0x0A63544Fu, 0xF3CAF338u, 0xB55A9352u, 0x4CF33425u,
    0x387A5386u, 0xC1D3F4F1u, 0x8743949Bu, 0x7EEA33ECu, 0x7A97F342u, 0x833E5435u,
    0xC5AE345Fu, 0x3C079328u, 0x488EF48Bu, 0xB12753FCu, 0xF7B73396u, 0x0E1E94E1u,
    0x1EA5FCD0u, 0xE70C5BA7u, 0xA19C3BCDu, 0x58359CBAu, 0x2CBCFB19u, 0xD5155C6Eu,
    0x93853C04u, 0x6A2C9B73u, 0xB2F3EC66u, 0x4B5A4B11u, 0x0DCA2B7Bu, 0xF4638C0Cu,
    0x80EAEBAFu, 0x79434CD8u, 0x3FD32CB2u, 0xC67A8BC5u, 0xD6C1E3F4u, 0x2F684483u,
    0x69F824E9u, 0x9051839Eu, 0xE4D8E43Du, 0x1D71434Au, 0x5BE12320u, 0xA2488457u,
    0x531AA27Cu, 0xAAB3050Bu, 0xEC236561u, 0x158AC216u, 0x6103A5B5u, 0x98AA02C2u,
    0xDE3A62A8u, 0x2793C5DFu, 0x3728ADEEu, 0xCE810A99u, 0x88116AF3u, 0x71B8CD84u,
    0x0531AA27u, 0xFC980D50u, 0xBA086D3Au, 0x43A1CA4Du, 0x9B7EBD58u, 0x62D71A2Fu,
    0x24477A45u, 0xDDEEDD32u, 0xA967BA91u, 0x50CE1DE6u, 0x165E7D8Cu, 0xEFF7DAFBu,
    0xFF4CB2CAu, 0x06E515BDu, 0x407575D7u, 0xB9DCD2A0u, 0xCD55B503u, 0x34FC1274u,
    0x726C721Eu, 0x8BC5D569u, 0x8FB815C7u, 0x7611B2B0u, 0x3081D2DAu, 0xC92875ADu,
    0xBDA1120Eu, 0x4408B579u, 0x0298D513u, 0xFB317264u, 0xEB8A1A55u, 0x1223BD22u,
    0x54B3DD48u, 0xAD1A7A3Fu, 0xD9931D9Cu, 0x203ABAEBu, 0x66AADA81u, 0x9F037DF6u,
    0x47DC0AE3u, 0xBE75AD94u, 0xF8E5CDFEu, 0x014C6A89u, 0x75C50D2Au, 0x8C6CAA5Du,
    0xCAFCCA37u, 0x33556D40u, 0x23EE0571u, 0xDA47A206u, 0x9CD7C26Cu, 0x657E651Bu,
    0x11F702B8u, 0xE85EA5CFu, 0xAECEC5A5u, 0x576762D2u,
};
inline uint32_t crcChunkTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 2.0f) {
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
