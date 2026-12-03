// include/ath/ui/cell_scheduler_00ba.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <thread>
#include <functional>
#include <string>
#include <cstddef>
#include <condition_variable>
#include <utility>
#include <algorithm>
#include <new>
#include <mutex>
#include <cstdint>
#include "ath/net/bone_tree_07d6.h"
#include "ath/audio/layer_allocator_06db.h"

namespace ath::ui {

static constexpr const char* kBuild_00ba = "41.30-beta";

// InputTableLite: reflected CRC table for polynomial 0xF4F91D6D.
static const uint32_t kInputTableLite[256] = {
    0x00000000u, 0x059DDEA4u, 0x0B3BBD48u, 0x0EA663ECu, 0x16777A90u, 0x13EAA434u,
    0x1D4CC7D8u, 0x18D1197Cu, 0x2CEEF520u, 0x29732B84u, 0x27D54868u, 0x224896CCu,
    0x3A998FB0u, 0x3F045114u, 0x31A232F8u, 0x343FEC5Cu, 0x59DDEA40u, 0x5C4034E4u,
    0x52E65708u, 0x577B89ACu, 0x4FAA90D0u, 0x4A374E74u, 0x44912D98u, 0x410CF33Cu,
    0x75331F60u, 0x70AEC1C4u, 0x7E08A228u, 0x7B957C8Cu, 0x634465F0u, 0x66D9BB54u,
    0x687FD8B8u, 0x6DE2061Cu, 0xB3BBD480u, 0xB6260A24u, 0xB88069C8u, 0xBD1DB76Cu,
    0xA5CCAE10u, 0xA05170B4u, 0xAEF71358u, 0xAB6ACDFCu, 0x9F5521A0u, 0x9AC8FF04u,
    0x946E9CE8u, 0x91F3424Cu, 0x89225B30u, 0x8CBF8594u, 0x8219E678u, 0x878438DCu,
    0xEA663EC0u, 0xEFFBE064u, 0xE15D8388u, 0xE4C05D2Cu, 0xFC114450u, 0xF98C9AF4u,
    0xF72AF918u, 0xF2B727BCu, 0xC688CBE0u, 0xC3151544u, 0xCDB376A8u, 0xC82EA80Cu,
    0xD0FFB170u, 0xD5626FD4u, 0xDBC40C38u, 0xDE59D29Cu, 0x8E8593DBu, 0x8B184D7Fu,
    0x85BE2E93u, 0x8023F037u, 0x98F2E94Bu, 0x9D6F37EFu, 0x93C95403u, 0x96548AA7u,
    0xA26B66FBu, 0xA7F6B85Fu, 0xA950DBB3u, 0xACCD0517u, 0xB41C1C6Bu, 0xB181C2CFu,
    0xBF27A123u, 0xBABA7F87u, 0xD758799Bu, 0xD2C5A73Fu, 0xDC63C4D3u, 0xD9FE1A77u,
    0xC12F030Bu, 0xC4B2DDAFu, 0xCA14BE43u, 0xCF8960E7u, 0xFBB68CBBu, 0xFE2B521Fu,
    0xF08D31F3u, 0xF510EF57u, 0xEDC1F62Bu, 0xE85C288Fu, 0xE6FA4B63u, 0xE36795C7u,
    0x3D3E475Bu, 0x38A399FFu, 0x3605FA13u, 0x339824B7u, 0x2B493DCBu, 0x2ED4E36Fu,
    0x20728083u, 0x25EF5E27u, 0x11D0B27Bu, 0x144D6CDFu, 0x1AEB0F33u, 0x1F76D197u,
    0x07A7C8EBu, 0x023A164Fu, 0x0C9C75A3u, 0x0901AB07u, 0x64E3AD1Bu, 0x617E73BFu,
    0x6FD81053u, 0x6A45CEF7u, 0x7294D78Bu, 0x7709092Fu, 0x79AF6AC3u, 0x7C32B467u,
    0x480D583Bu, 0x4D90869Fu, 0x4336E573u, 0x46AB3BD7u, 0x5E7A22ABu, 0x5BE7FC0Fu,
    0x55419FE3u, 0x50DC4147u, 0xF4F91D6Du, 0xF164C3C9u, 0xFFC2A025u, 0xFA5F7E81u,
    0xE28E67FDu, 0xE713B959u, 0xE9B5DAB5u, 0xEC280411u, 0xD817E84Du, 0xDD8A36E9u,
    0xD32C5505u, 0xD6B18BA1u, 0xCE6092DDu, 0xCBFD4C79u, 0xC55B2F95u, 0xC0C6F131u,
    0xAD24F72Du, 0xA8B92989u, 0xA61F4A65u, 0xA38294C1u, 0xBB538DBDu, 0xBECE5319u,
    0xB06830F5u, 0xB5F5EE51u, 0x81CA020Du, 0x8457DCA9u, 0x8AF1BF45u, 0x8F6C61E1u,
    0x97BD789Du, 0x9220A639u, 0x9C86C5D5u, 0x991B1B71u, 0x4742C9EDu, 0x42DF1749u,
    0x4C7974A5u, 0x49E4AA01u, 0x5135B37Du, 0x54A86DD9u, 0x5A0E0E35u, 0x5F93D091u,
    0x6BAC3CCDu, 0x6E31E269u, 0x60978185u, 0x650A5F21u, 0x7DDB465Du, 0x784698F9u,
    0x76E0FB15u, 0x737D25B1u, 0x1E9F23ADu, 0x1B02FD09u, 0x15A49EE5u, 0x10394041u,
    0x08E8593Du, 0x0D758799u, 0x03D3E475u, 0x064E3AD1u, 0x3271D68Du, 0x37EC0829u,
    0x394A6BC5u, 0x3CD7B561u, 0x2406AC1Du, 0x219B72B9u, 0x2F3D1155u, 0x2AA0CFF1u,
    0x7A7C8EB6u, 0x7FE15012u, 0x714733FEu, 0x74DAED5Au, 0x6C0BF426u, 0x69962A82u,
    0x6730496Eu, 0x62AD97CAu, 0x56927B96u, 0x530FA532u, 0x5DA9C6DEu, 0x5834187Au,
    0x40E50106u, 0x4578DFA2u, 0x4BDEBC4Eu, 0x4E4362EAu, 0x23A164F6u, 0x263CBA52u,
    0x289AD9BEu, 0x2D07071Au, 0x35D61E66u, 0x304BC0C2u, 0x3EEDA32Eu, 0x3B707D8Au,
    0x0F4F91D6u, 0x0AD24F72u, 0x04742C9Eu, 0x01E9F23Au, 0x1938EB46u, 0x1CA535E2u,
    0x1203560Eu, 0x179E88AAu, 0xC9C75A36u, 0xCC5A8492u, 0xC2FCE77Eu, 0xC76139DAu,
    0xDFB020A6u, 0xDA2DFE02u, 0xD48B9DEEu, 0xD116434Au, 0xE529AF16u, 0xE0B471B2u,
    0xEE12125Eu, 0xEB8FCCFAu, 0xF35ED586u, 0xF6C30B22u, 0xF86568CEu, 0xFDF8B66Au,
    0x901AB076u, 0x95876ED2u, 0x9B210D3Eu, 0x9EBCD39Au, 0x866DCAE6u, 0x83F01442u,
    0x8D5677AEu, 0x88CBA90Au, 0xBCF44556u, 0xB9699BF2u, 0xB7CFF81Eu, 0xB25226BAu,
    0xAA833FC6u, 0xAF1EE162u, 0xA1B8828Eu, 0xA4255C2Au,
};
inline uint32_t crcInputTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderMt {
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

enum class BoneModeEx : uint16_t {
    Staged = 0,
    Idle = 2,
    Acked = 3,
    Trigger = 12,
    Resolved = 4,
    Stalled = 20,
    Ordered = 6,
    Draining = 7,
    Sensor = 32,
    Lost = 18,
    Kinematic = 21,
    Resident = 44,
    Late = 13,
    None = 52,
    Active = 14,
    Ducked = 15,
    Sequenced = 33,
    Reliable = 68,
    Occluded = 19,
    Muted = 22
};
inline const char* toString(BoneModeEx v) {
    switch (v) {
        case BoneModeEx::Staged: return "Staged";
        case BoneModeEx::Idle: return "Idle";
        case BoneModeEx::Acked: return "Acked";
        case BoneModeEx::Trigger: return "Trigger";
        case BoneModeEx::Resolved: return "Resolved";
        case BoneModeEx::Stalled: return "Stalled";
        case BoneModeEx::Ordered: return "Ordered";
        case BoneModeEx::Draining: return "Draining";
        case BoneModeEx::Sensor: return "Sensor";
        case BoneModeEx::Lost: return "Lost";
        case BoneModeEx::Kinematic: return "Kinematic";
        case BoneModeEx::Resident: return "Resident";
        case BoneModeEx::Late: return "Late";
        case BoneModeEx::None: return "None";
        case BoneModeEx::Active: return "Active";
        case BoneModeEx::Ducked: return "Ducked";
        case BoneModeEx::Sequenced: return "Sequenced";
        case BoneModeEx::Reliable: return "Reliable";
        case BoneModeEx::Occluded: return "Occluded";
        case BoneModeEx::Muted: return "Muted";
    }
    return "?";
}

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// BucketLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutStable(ItemBucketLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

// LayerLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayout(ItemLayerLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// BucketTable: reflected CRC table for polynomial 0x30321439.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x1A3B1786u, 0x34762F0Cu, 0x2E4D388Au, 0x0888766Bu, 0x12B361EDu,
    0x3CFE5967u, 0x26C54EE1u, 0x1110ECD6u, 0x0B2BFB50u, 0x2566C3DAu, 0x3F5DD45Cu,
    0x19989ABDu, 0x03A38D3Bu, 0x2DEEB5B1u, 0x37D5A237u, 0x2221D9ACu, 0x381ACE2Au,
    0x1657F6A0u, 0x0C6CE126u, 0x2AA9AFC7u, 0x3092B841u, 0x1EDF80CBu, 0x04E4974Du,
    0x3331357Au, 0x290A22FCu, 0x07471A76u, 0x1D7C0DF0u, 0x3BB94311u, 0x21825497u,
    0x0FCF6C1Du, 0x15F47B9Bu, 0x24279B2Bu, 0x3E1C8CADu, 0x1051B427u, 0x0A6AA3A1u,
    0x2CAFED40u, 0x3694FAC6u, 0x18D9C24Cu, 0x02E2D5CAu, 0x353777FDu, 0x2F0C607Bu,
    0x014158F1u, 0x1B7A4F77u, 0x3DBF0196u, 0x27841610u, 0x09C92E9Au, 0x13F2391Cu,
    0x06064287u, 0x1C3D5501u, 0x32706D8Bu, 0x284B7A0Du, 0x0E8E34ECu, 0x14B5236Au,
    0x3AF81BE0u, 0x20C30C66u, 0x1716AE51u, 0x0D2DB9D7u, 0x2360815Du, 0x395B96DBu,
    0x1F9ED83Au, 0x05A5CFBCu, 0x2BE8F736u, 0x31D3E0B0u, 0x282B1E25u, 0x321009A3u,
    0x1C5D3129u, 0x066626AFu, 0x20A3684Eu, 0x3A987FC8u, 0x14D54742u, 0x0EEE50C4u,
    0x393BF2F3u, 0x2300E575u, 0x0D4DDDFFu, 0x1776CA79u, 0x31B38498u, 0x2B88931Eu,
    0x05C5AB94u, 0x1FFEBC12u, 0x0A0AC789u, 0x1031D00Fu, 0x3E7CE885u, 0x2447FF03u,
    0x0282B1E2u, 0x18B9A664u, 0x36F49EEEu, 0x2CCF8968u, 0x1B1A2B5Fu, 0x01213CD9u,
    0x2F6C0453u, 0x355713D5u, 0x13925D34u, 0x09A94AB2u, 0x27E47238u, 0x3DDF65BEu,
    0x0C0C850Eu, 0x16379288u, 0x387AAA02u, 0x2241BD84u, 0x0484F365u, 0x1EBFE4E3u,
    0x30F2DC69u, 0x2AC9CBEFu, 0x1D1C69D8u, 0x07277E5Eu, 0x296A46D4u, 0x33515152u,
    0x15941FB3u, 0x0FAF0835u, 0x21E230BFu, 0x3BD92739u, 0x2E2D5CA2u, 0x34164B24u,
    0x1A5B73AEu, 0x00606428u, 0x26A52AC9u, 0x3C9E3D4Fu, 0x12D305C5u, 0x08E81243u,
    0x3F3DB074u, 0x2506A7F2u, 0x0B4B9F78u, 0x117088FEu, 0x37B5C61Fu, 0x2D8ED199u,
    0x03C3E913u, 0x19F8FE95u, 0x30321439u, 0x2A0903BFu, 0x04443B35u, 0x1E7F2CB3u,
    0x38BA6252u, 0x228175D4u, 0x0CCC4D5Eu, 0x16F75AD8u, 0x2122F8EFu, 0x3B19EF69u,
    0x1554D7E3u, 0x0F6FC065u, 0x29AA8E84u, 0x33919902u, 0x1DDCA188u, 0x07E7B60Eu,
    0x1213CD95u, 0x0828DA13u, 0x2665E299u, 0x3C5EF51Fu, 0x1A9BBBFEu, 0x00A0AC78u,
    0x2EED94F2u, 0x34D68374u, 0x03032143u, 0x193836C5u, 0x37750E4Fu, 0x2D4E19C9u,
    0x0B8B5728u, 0x11B040AEu, 0x3FFD7824u, 0x25C66FA2u, 0x14158F12u, 0x0E2E9894u,
    0x2063A01Eu, 0x3A58B798u, 0x1C9DF979u, 0x06A6EEFFu, 0x28EBD675u, 0x32D0C1F3u,
    0x050563C4u, 0x1F3E7442u, 0x31734CC8u, 0x2B485B4Eu, 0x0D8D15AFu, 0x17B60229u,
    0x39FB3AA3u, 0x23C02D25u, 0x363456BEu, 0x2C0F4138u, 0x024279B2u, 0x18796E34u,
    0x3EBC20D5u, 0x24873753u, 0x0ACA0FD9u, 0x10F1185Fu, 0x2724BA68u, 0x3D1FADEEu,
    0x13529564u, 0x096982E2u, 0x2FACCC03u, 0x3597DB85u, 0x1BDAE30Fu, 0x01E1F489u,
    0x18190A1Cu, 0x02221D9Au, 0x2C6F2510u, 0x36543296u, 0x10917C77u, 0x0AAA6BF1u,
    0x24E7537Bu, 0x3EDC44FDu, 0x0909E6CAu, 0x1332F14Cu, 0x3D7FC9C6u, 0x2744DE40u,
    0x018190A1u, 0x1BBA8727u, 0x35F7BFADu, 0x2FCCA82Bu, 0x3A38D3B0u, 0x2003C436u,
    0x0E4EFCBCu, 0x1475EB3Au, 0x32B0A5DBu, 0x288BB25Du, 0x06C68AD7u, 0x1CFD9D51u,
    0x2B283F66u, 0x311328E0u, 0x1F5E106Au, 0x056507ECu, 0x23A0490Du, 0x399B5E8Bu,
    0x17D66601u, 0x0DED7187u, 0x3C3E9137u, 0x260586B1u, 0x0848BE3Bu, 0x1273A9BDu,
    0x34B6E75Cu, 0x2E8DF0DAu, 0x00C0C850u, 0x1AFBDFD6u, 0x2D2E7DE1u, 0x37156A67u,
    0x195852EDu, 0x0363456Bu, 0x25A60B8Au, 0x3F9D1C0Cu, 0x11D02486u, 0x0BEB3300u,
    0x1E1F489Bu, 0x04245F1Du, 0x2A696797u, 0x30527011u, 0x16973EF0u, 0x0CAC2976u,
    0x22E111FCu, 0x38DA067Au, 0x0F0FA44Du, 0x1534B3CBu, 0x3B798B41u, 0x21429CC7u,
    0x0787D226u, 0x1DBCC5A0u, 0x33F1FD2Au, 0x29CAEAACu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
