// src/ui/text/fence_map_03f3.inl
// ath engine 41.30-beta -- ui/text
#include <thread>
#include <new>
#include <mutex>
#include <atomic>
#include <cmath>
#include <functional>
#include "ath/core/bucket_mixer_014a.h"
#include "ath/ui/input_pool_037f.h"

namespace ath::ui {

static constexpr const char* kBuild_03f3 = "41.30-beta";

// EpochLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutStable(ItemEpochLayoutStable* items, size_t n, float avail, float gap = 0.0f) {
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// FenceTablePacked: reflected CRC table for polynomial 0x09763785.
static const uint32_t kFenceTablePacked[256] = {
    0x00000000u, 0x08247478u, 0x02A487FBu, 0x0A80F383u, 0x05490FF6u, 0x0D6D7B8Eu,
    0x07ED880Du, 0x0FC9FC75u, 0x0A921FECu, 0x02B66B94u, 0x08369817u, 0x0012EC6Fu,
    0x0FDB101Au, 0x07FF6462u, 0x0D7F97E1u, 0x055BE399u, 0x07C850D3u, 0x0FEC24ABu,
    0x056CD728u, 0x0D48A350u, 0x02815F25u, 0x0AA52B5Du, 0x0025D8DEu, 0x0801ACA6u,
    0x0D5A4F3Fu, 0x057E3B47u, 0x0FFEC8C4u, 0x07DABCBCu, 0x081340C9u, 0x003734B1u,
    0x0AB7C732u, 0x0293B34Au, 0x0F90A1A6u, 0x07B4D5DEu, 0x0D34265Du, 0x05105225u,
    0x0AD9AE50u, 0x02FDDA28u, 0x087D29ABu, 0x00595DD3u, 0x0502BE4Au, 0x0D26CA32u,
    0x07A639B1u, 0x0F824DC9u, 0x004BB1BCu, 0x086FC5C4u, 0x02EF3647u, 0x0ACB423Fu,
    0x0858F175u, 0x007C850Du, 0x0AFC768Eu, 0x02D802F6u, 0x0D11FE83u, 0x05358AFBu,
    0x0FB57978u, 0x07910D00u, 0x02CAEE99u, 0x0AEE9AE1u, 0x006E6962u, 0x084A1D1Au,
    0x0783E16Fu, 0x0FA79517u, 0x05276694u, 0x0D0312ECu, 0x0DCD2C47u, 0x05E9583Fu,
    0x0F69ABBCu, 0x074DDFC4u, 0x088423B1u, 0x00A057C9u, 0x0A20A44Au, 0x0204D032u,
    0x075F33ABu, 0x0F7B47D3u, 0x05FBB450u, 0x0DDFC028u, 0x02163C5Du, 0x0A324825u,
    0x00B2BBA6u, 0x0896CFDEu, 0x0A057C94u, 0x022108ECu, 0x08A1FB6Fu, 0x00858F17u,
    0x0F4C7362u, 0x0768071Au, 0x0DE8F499u, 0x05CC80E1u, 0x00976378u, 0x08B31700u,
    0x0233E483u, 0x0A1790FBu, 0x05DE6C8Eu, 0x0DFA18F6u, 0x077AEB75u, 0x0F5E9F0Du,
    0x025D8DE1u, 0x0A79F999u, 0x00F90A1Au, 0x08DD7E62u, 0x07148217u, 0x0F30F66Fu,
    0x05B005ECu, 0x0D947194u, 0x08CF920Du, 0x00EBE675u, 0x0A6B15F6u, 0x024F618Eu,
    0x0D869DFBu, 0x05A2E983u, 0x0F221A00u, 0x07066E78u, 0x0595DD32u, 0x0DB1A94Au,
    0x07315AC9u, 0x0F152EB1u, 0x00DCD2C4u, 0x08F8A6BCu, 0x0278553Fu, 0x0A5C2147u,
    0x0F07C2DEu, 0x0723B6A6u, 0x0DA34525u, 0x0587315Du, 0x0A4ECD28u, 0x026AB950u,
    0x08EA4AD3u, 0x00CE3EABu, 0x09763785u, 0x015243FDu, 0x0BD2B07Eu, 0x03F6C406u,
    0x0C3F3873u, 0x041B4C0Bu, 0x0E9BBF88u, 0x06BFCBF0u, 0x03E42869u, 0x0BC05C11u,
    0x0140AF92u, 0x0964DBEAu, 0x06AD279Fu, 0x0E8953E7u, 0x0409A064u, 0x0C2DD41Cu,
    0x0EBE6756u, 0x069A132Eu, 0x0C1AE0ADu, 0x043E94D5u, 0x0BF768A0u, 0x03D31CD8u,
    0x0953EF5Bu, 0x01779B23u, 0x042C78BAu, 0x0C080CC2u, 0x0688FF41u, 0x0EAC8B39u,
    0x0165774Cu, 0x09410334u, 0x03C1F0B7u, 0x0BE584CFu, 0x06E69623u, 0x0EC2E25Bu,
    0x044211D8u, 0x0C6665A0u, 0x03AF99D5u, 0x0B8BEDADu, 0x010B1E2Eu, 0x092F6A56u,
    0x0C7489CFu, 0x0450FDB7u, 0x0ED00E34u, 0x06F47A4Cu, 0x093D8639u, 0x0119F241u,
    0x0B9901C2u, 0x03BD75BAu, 0x012EC6F0u, 0x090AB288u, 0x038A410Bu, 0x0BAE3573u,
    0x0467C906u, 0x0C43BD7Eu, 0x06C34EFDu, 0x0EE73A85u, 0x0BBCD91Cu, 0x0398AD64u,
    0x09185EE7u, 0x013C2A9Fu, 0x0EF5D6EAu, 0x06D1A292u, 0x0C515111u, 0x04752569u,
    0x04BB1BC2u, 0x0C9F6FBAu, 0x061F9C39u, 0x0E3BE841u, 0x01F21434u, 0x09D6604Cu,
    0x035693CFu, 0x0B72E7B7u, 0x0E29042Eu, 0x060D7056u, 0x0C8D83D5u, 0x04A9F7ADu,
    0x0B600BD8u, 0x03447FA0u, 0x09C48C23u, 0x01E0F85Bu, 0x03734B11u, 0x0B573F69u,
    0x01D7CCEAu, 0x09F3B892u, 0x063A44E7u, 0x0E1E309Fu, 0x049EC31Cu, 0x0CBAB764u,
    0x09E154FDu, 0x01C52085u, 0x0B45D306u, 0x0361A77Eu, 0x0CA85B0Bu, 0x048C2F73u,
    0x0E0CDCF0u, 0x0628A888u, 0x0B2BBA64u, 0x030FCE1Cu, 0x098F3D9Fu, 0x01AB49E7u,
    0x0E62B592u, 0x0646C1EAu, 0x0CC63269u, 0x04E24611u, 0x01B9A588u, 0x099DD1F0u,
    0x031D2273u, 0x0B39560Bu, 0x04F0AA7Eu, 0x0CD4DE06u, 0x06542D85u, 0x0E7059FDu,
    0x0CE3EAB7u, 0x04C79ECFu, 0x0E476D4Cu, 0x06631934u, 0x09AAE541u, 0x018E9139u,
    0x0B0E62BAu, 0x032A16C2u, 0x0671F55Bu, 0x0E558123u, 0x04D572A0u, 0x0CF106D8u,
    0x0338FAADu, 0x0B1C8ED5u, 0x019C7D56u, 0x09B8092Eu,
};
inline uint32_t crcFenceTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// RegionLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayout(ItemRegionLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderLocal {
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
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
