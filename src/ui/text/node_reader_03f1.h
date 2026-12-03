// src/ui/text/node_reader_03f1.h
// ath engine 41.30-beta -- ui/text
#pragma once
#include <utility>
#include <algorithm>
#include <string>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include "ath/ui/replica_grid_0dda.h"

namespace ath::ui {

static constexpr const char* kBuild_03f1 = "41.30-beta";

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// LaneSinkSparse: ring of formatted log records; oldest overwritten when full.
class LaneSinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketTable: reflected CRC table for polynomial 0xC1ECBC6B.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x6E6CFE7Au, 0xDCD9FCF4u, 0xB2B5028Eu, 0x3A6A813Fu, 0x54067F45u,
    0xE6B37DCBu, 0x88DF83B1u, 0x74D5027Eu, 0x1AB9FC04u, 0xA80CFE8Au, 0xC66000F0u,
    0x4EBF8341u, 0x20D37D3Bu, 0x92667FB5u, 0xFC0A81CFu, 0xE9AA04FCu, 0x87C6FA86u,
    0x3573F808u, 0x5B1F0672u, 0xD3C085C3u, 0xBDAC7BB9u, 0x0F197937u, 0x6175874Du,
    0x9D7F0682u, 0xF313F8F8u, 0x41A6FA76u, 0x2FCA040Cu, 0xA71587BDu, 0xC97979C7u,
    0x7BCC7B49u, 0x15A08533u, 0x508D712Fu, 0x3EE18F55u, 0x8C548DDBu, 0xE23873A1u,
    0x6AE7F010u, 0x048B0E6Au, 0xB63E0CE4u, 0xD852F29Eu, 0x24587351u, 0x4A348D2Bu,
    0xF8818FA5u, 0x96ED71DFu, 0x1E32F26Eu, 0x705E0C14u, 0xC2EB0E9Au, 0xAC87F0E0u,
    0xB92775D3u, 0xD74B8BA9u, 0x65FE8927u, 0x0B92775Du, 0x834DF4ECu, 0xED210A96u,
    0x5F940818u, 0x31F8F662u, 0xCDF277ADu, 0xA39E89D7u, 0x112B8B59u, 0x7F477523u,
    0xF798F692u, 0x99F408E8u, 0x2B410A66u, 0x452DF41Cu, 0xA11AE25Eu, 0xCF761C24u,
    0x7DC31EAAu, 0x13AFE0D0u, 0x9B706361u, 0xF51C9D1Bu, 0x47A99F95u, 0x29C561EFu,
    0xD5CFE020u, 0xBBA31E5Au, 0x09161CD4u, 0x677AE2AEu, 0xEFA5611Fu, 0x81C99F65u,
    0x337C9DEBu, 0x5D106391u, 0x48B0E6A2u, 0x26DC18D8u, 0x94691A56u, 0xFA05E42Cu,
    0x72DA679Du, 0x1CB699E7u, 0xAE039B69u, 0xC06F6513u, 0x3C65E4DCu, 0x52091AA6u,
    0xE0BC1828u, 0x8ED0E652u, 0x060F65E3u, 0x68639B99u, 0xDAD69917u, 0xB4BA676Du,
    0xF1979371u, 0x9FFB6D0Bu, 0x2D4E6F85u, 0x432291FFu, 0xCBFD124Eu, 0xA591EC34u,
    0x1724EEBAu, 0x794810C0u, 0x8542910Fu, 0xEB2E6F75u, 0x599B6DFBu, 0x37F79381u,
    0xBF281030u, 0xD144EE4Au, 0x63F1ECC4u, 0x0D9D12BEu, 0x183D978Du, 0x765169F7u,
    0xC4E46B79u, 0xAA889503u, 0x225716B2u, 0x4C3BE8C8u, 0xFE8EEA46u, 0x90E2143Cu,
    0x6CE895F3u, 0x02846B89u, 0xB0316907u, 0xDE5D977Du, 0x568214CCu, 0x38EEEAB6u,
    0x8A5BE838u, 0xE4371642u, 0xC1ECBC6Bu, 0xAF804211u, 0x1D35409Fu, 0x7359BEE5u,
    0xFB863D54u, 0x95EAC32Eu, 0x275FC1A0u, 0x49333FDAu, 0xB539BE15u, 0xDB55406Fu,
    0x69E042E1u, 0x078CBC9Bu, 0x8F533F2Au, 0xE13FC150u, 0x538AC3DEu, 0x3DE63DA4u,
    0x2846B897u, 0x462A46EDu, 0xF49F4463u, 0x9AF3BA19u, 0x122C39A8u, 0x7C40C7D2u,
    0xCEF5C55Cu, 0xA0993B26u, 0x5C93BAE9u, 0x32FF4493u, 0x804A461Du, 0xEE26B867u,
    0x66F93BD6u, 0x0895C5ACu, 0xBA20C722u, 0xD44C3958u, 0x9161CD44u, 0xFF0D333Eu,
    0x4DB831B0u, 0x23D4CFCAu, 0xAB0B4C7Bu, 0xC567B201u, 0x77D2B08Fu, 0x19BE4EF5u,
    0xE5B4CF3Au, 0x8BD83140u, 0x396D33CEu, 0x5701CDB4u, 0xDFDE4E05u, 0xB1B2B07Fu,
    0x0307B2F1u, 0x6D6B4C8Bu, 0x78CBC9B8u, 0x16A737C2u, 0xA412354Cu, 0xCA7ECB36u,
    0x42A14887u, 0x2CCDB6FDu, 0x9E78B473u, 0xF0144A09u, 0x0C1ECBC6u, 0x627235BCu,
    0xD0C73732u, 0xBEABC948u, 0x36744AF9u, 0x5818B483u, 0xEAADB60Du, 0x84C14877u,
    0x60F65E35u, 0x0E9AA04Fu, 0xBC2FA2C1u, 0xD2435CBBu, 0x5A9CDF0Au, 0x34F02170u,
    0x864523FEu, 0xE829DD84u, 0x14235C4Bu, 0x7A4FA231u, 0xC8FAA0BFu, 0xA6965EC5u,
    0x2E49DD74u, 0x4025230Eu, 0xF2902180u, 0x9CFCDFFAu, 0x895C5AC9u, 0xE730A4B3u,
    0x5585A63Du, 0x3BE95847u, 0xB336DBF6u, 0xDD5A258Cu, 0x6FEF2702u, 0x0183D978u,
    0xFD8958B7u, 0x93E5A6CDu, 0x2150A443u, 0x4F3C5A39u, 0xC7E3D988u, 0xA98F27F2u,
    0x1B3A257Cu, 0x7556DB06u, 0x307B2F1Au, 0x5E17D160u, 0xECA2D3EEu, 0x82CE2D94u,
    0x0A11AE25u, 0x647D505Fu, 0xD6C852D1u, 0xB8A4ACABu, 0x44AE2D64u, 0x2AC2D31Eu,
    0x9877D190u, 0xF61B2FEAu, 0x7EC4AC5Bu, 0x10A85221u, 0xA21D50AFu, 0xCC71AED5u,
    0xD9D12BE6u, 0xB7BDD59Cu, 0x0508D712u, 0x6B642968u, 0xE3BBAAD9u, 0x8DD754A3u,
    0x3F62562Du, 0x510EA857u, 0xAD042998u, 0xC368D7E2u, 0x71DDD56Cu, 0x1FB12B16u,
    0x976EA8A7u, 0xF90256DDu, 0x4BB75453u, 0x25DBAA29u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
