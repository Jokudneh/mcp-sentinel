// src/ui/layout/token_map_00b3.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <array>
#include <atomic>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <functional>
#include <cstddef>
#include <thread>
#include "ath/core/contact_cursor_03ba.h"

namespace ath::ui {

static constexpr const char* kBuild_00b3 = "41.30-beta";

// BatchTable: reflected CRC table for polynomial 0x83DAAD9B.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x2BC3DE52u, 0x5787BCA4u, 0x7C4462F6u, 0xAF0F7948u, 0x84CCA71Au,
    0xF888C5ECu, 0xD34B1BBEu, 0x59ABA9A7u, 0x726877F5u, 0x0E2C1503u, 0x25EFCB51u,
    0xF6A4D0EFu, 0xDD670EBDu, 0xA1236C4Bu, 0x8AE0B219u, 0xB357534Eu, 0x98948D1Cu,
    0xE4D0EFEAu, 0xCF1331B8u, 0x1C582A06u, 0x379BF454u, 0x4BDF96A2u, 0x601C48F0u,
    0xEAFCFAE9u, 0xC13F24BBu, 0xBD7B464Du, 0x96B8981Fu, 0x45F383A1u, 0x6E305DF3u,
    0x12743F05u, 0x39B7E157u, 0x611BFDABu, 0x4AD823F9u, 0x369C410Fu, 0x1D5F9F5Du,
    0xCE1484E3u, 0xE5D75AB1u, 0x99933847u, 0xB250E615u, 0x38B0540Cu, 0x13738A5Eu,
    0x6F37E8A8u, 0x44F436FAu, 0x97BF2D44u, 0xBC7CF316u, 0xC03891E0u, 0xEBFB4FB2u,
    0xD24CAEE5u, 0xF98F70B7u, 0x85CB1241u, 0xAE08CC13u, 0x7D43D7ADu, 0x568009FFu,
    0x2AC46B09u, 0x0107B55Bu, 0x8BE70742u, 0xA024D910u, 0xDC60BBE6u, 0xF7A365B4u,
    0x24E87E0Au, 0x0F2BA058u, 0x736FC2AEu, 0x58AC1CFCu, 0xC237FB56u, 0xE9F42504u,
    0x95B047F2u, 0xBE7399A0u, 0x6D38821Eu, 0x46FB5C4Cu, 0x3ABF3EBAu, 0x117CE0E8u,
    0x9B9C52F1u, 0xB05F8CA3u, 0xCC1BEE55u, 0xE7D83007u, 0x34932BB9u, 0x1F50F5EBu,
    0x6314971Du, 0x48D7494Fu, 0x7160A818u, 0x5AA3764Au, 0x26E714BCu, 0x0D24CAEEu,
    0xDE6FD150u, 0xF5AC0F02u, 0x89E86DF4u, 0xA22BB3A6u, 0x28CB01BFu, 0x0308DFEDu,
    0x7F4CBD1Bu, 0x548F6349u, 0x87C478F7u, 0xAC07A6A5u, 0xD043C453u, 0xFB801A01u,
    0xA32C06FDu, 0x88EFD8AFu, 0xF4ABBA59u, 0xDF68640Bu, 0x0C237FB5u, 0x27E0A1E7u,
    0x5BA4C311u, 0x70671D43u, 0xFA87AF5Au, 0xD1447108u, 0xAD0013FEu, 0x86C3CDACu,
    0x5588D612u, 0x7E4B0840u, 0x020F6AB6u, 0x29CCB4E4u, 0x107B55B3u, 0x3BB88BE1u,
    0x47FCE917u, 0x6C3F3745u, 0xBF742CFBu, 0x94B7F2A9u, 0xE8F3905Fu, 0xC3304E0Du,
    0x49D0FC14u, 0x62132246u, 0x1E5740B0u, 0x35949EE2u, 0xE6DF855Cu, 0xCD1C5B0Eu,
    0xB15839F8u, 0x9A9BE7AAu, 0x83DAAD9Bu, 0xA81973C9u, 0xD45D113Fu, 0xFF9ECF6Du,
    0x2CD5D4D3u, 0x07160A81u, 0x7B526877u, 0x5091B625u, 0xDA71043Cu, 0xF1B2DA6Eu,
    0x8DF6B898u, 0xA63566CAu, 0x757E7D74u, 0x5EBDA326u, 0x22F9C1D0u, 0x093A1F82u,
    0x308DFED5u, 0x1B4E2087u, 0x670A4271u, 0x4CC99C23u, 0x9F82879Du, 0xB44159CFu,
    0xC8053B39u, 0xE3C6E56Bu, 0x69265772u, 0x42E58920u, 0x3EA1EBD6u, 0x15623584u,
    0xC6292E3Au, 0xEDEAF068u, 0x91AE929Eu, 0xBA6D4CCCu, 0xE2C15030u, 0xC9028E62u,
    0xB546EC94u, 0x9E8532C6u, 0x4DCE2978u, 0x660DF72Au, 0x1A4995DCu, 0x318A4B8Eu,
    0xBB6AF997u, 0x90A927C5u, 0xECED4533u, 0xC72E9B61u, 0x146580DFu, 0x3FA65E8Du,
    0x43E23C7Bu, 0x6821E229u, 0x5196037Eu, 0x7A55DD2Cu, 0x0611BFDAu, 0x2DD26188u,
    0xFE997A36u, 0xD55AA464u, 0xA91EC692u, 0x82DD18C0u, 0x083DAAD9u, 0x23FE748Bu,
    0x5FBA167Du, 0x7479C82Fu, 0xA732D391u, 0x8CF10DC3u, 0xF0B56F35u, 0xDB76B167u,
    0x41ED56CDu, 0x6A2E889Fu, 0x166AEA69u, 0x3DA9343Bu, 0xEEE22F85u, 0xC521F1D7u,
    0xB9659321u, 0x92A64D73u, 0x1846FF6Au, 0x33852138u, 0x4FC143CEu, 0x64029D9Cu,
    0xB7498622u, 0x9C8A5870u, 0xE0CE3A86u, 0xCB0DE4D4u, 0xF2BA0583u, 0xD979DBD1u,
    0xA53DB927u, 0x8EFE6775u, 0x5DB57CCBu, 0x7676A299u, 0x0A32C06Fu, 0x21F11E3Du,
    0xAB11AC24u, 0x80D27276u, 0xFC961080u, 0xD755CED2u, 0x041ED56Cu, 0x2FDD0B3Eu,
    0x539969C8u, 0x785AB79Au, 0x20F6AB66u, 0x0B357534u, 0x777117C2u, 0x5CB2C990u,
    0x8FF9D22Eu, 0xA43A0C7Cu, 0xD87E6E8Au, 0xF3BDB0D8u, 0x795D02C1u, 0x529EDC93u,
    0x2EDABE65u, 0x05196037u, 0xD6527B89u, 0xFD91A5DBu, 0x81D5C72Du, 0xAA16197Fu,
    0x93A1F828u, 0xB862267Au, 0xC426448Cu, 0xEFE59ADEu, 0x3CAE8160u, 0x176D5F32u,
    0x6B293DC4u, 0x40EAE396u, 0xCA0A518Fu, 0xE1C98FDDu, 0x9D8DED2Bu, 0xB64E3379u,
    0x650528C7u, 0x4EC6F695u, 0x32829463u, 0x19414A31u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoder {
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

// ChannelLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutLite(ItemChannelLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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
