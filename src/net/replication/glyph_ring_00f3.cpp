// src/net/replication/glyph_ring_00f3.cpp
// ath engine 41.30-beta -- net/replication
#include <algorithm>
#include <string>
#include <new>
#include <mutex>
#include <cstddef>
#include <utility>
#include <atomic>
#include <array>
#include <cstdint>
#include <vector>

namespace ath::net {

static constexpr const char* kBuild_00f3 = "41.30-beta";

// FenceActor: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct FenceActor {
    int32_t stance{};
    int32_t ping{};
};
class SpanBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, SpanBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
    }
    w.flush();
    return changed;
}

// GlyphEntityLocal: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct GlyphEntityLocal {
    uint16_t lod{};
    uint16_t score{};
    uint8_t tick{};
    uint64_t mask{};
    int32_t ammo{};
    uint64_t ping{};
};
class SpanBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphEntityLocal(const GlyphEntityLocal* base, const GlyphEntityLocal* cur, size_t count, SpanBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 4; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
    }
    w.flush();
    return changed;
}

// FenceTable: reflected CRC table for polynomial 0xB6DE5585.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0xA605A864u, 0x21B7FBC3u, 0x87B253A7u, 0x436FF786u, 0xE56A5FE2u,
    0x62D80C45u, 0xC4DDA421u, 0x86DFEF0Cu, 0x20DA4768u, 0xA76814CFu, 0x016DBCABu,
    0xC5B0188Au, 0x63B5B0EEu, 0xE407E349u, 0x42024B2Du, 0x60037513u, 0xC606DD77u,
    0x41B48ED0u, 0xE7B126B4u, 0x236C8295u, 0x85692AF1u, 0x02DB7956u, 0xA4DED132u,
    0xE6DC9A1Fu, 0x40D9327Bu, 0xC76B61DCu, 0x616EC9B8u, 0xA5B36D99u, 0x03B6C5FDu,
    0x8404965Au, 0x22013E3Eu, 0xC006EA26u, 0x66034242u, 0xE1B111E5u, 0x47B4B981u,
    0x83691DA0u, 0x256CB5C4u, 0xA2DEE663u, 0x04DB4E07u, 0x46D9052Au, 0xE0DCAD4Eu,
    0x676EFEE9u, 0xC16B568Du, 0x05B6F2ACu, 0xA3B35AC8u, 0x2401096Fu, 0x8204A10Bu,
    0xA0059F35u, 0x06003751u, 0x81B264F6u, 0x27B7CC92u, 0xE36A68B3u, 0x456FC0D7u,
    0xC2DD9370u, 0x64D83B14u, 0x26DA7039u, 0x80DFD85Du, 0x076D8BFAu, 0xA168239Eu,
    0x65B587BFu, 0xC3B02FDBu, 0x44027C7Cu, 0xE207D418u, 0xEDB17F47u, 0x4BB4D723u,
    0xCC068484u, 0x6A032CE0u, 0xAEDE88C1u, 0x08DB20A5u, 0x8F697302u, 0x296CDB66u,
    0x6B6E904Bu, 0xCD6B382Fu, 0x4AD96B88u, 0xECDCC3ECu, 0x280167CDu, 0x8E04CFA9u,
    0x09B69C0Eu, 0xAFB3346Au, 0x8DB20A54u, 0x2BB7A230u, 0xAC05F197u, 0x0A0059F3u,
    0xCEDDFDD2u, 0x68D855B6u, 0xEF6A0611u, 0x496FAE75u, 0x0B6DE558u, 0xAD684D3Cu,
    0x2ADA1E9Bu, 0x8CDFB6FFu, 0x480212DEu, 0xEE07BABAu, 0x69B5E91Du, 0xCFB04179u,
    0x2DB79561u, 0x8BB23D05u, 0x0C006EA2u, 0xAA05C6C6u, 0x6ED862E7u, 0xC8DDCA83u,
    0x4F6F9924u, 0xE96A3140u, 0xAB687A6Du, 0x0D6DD209u, 0x8ADF81AEu, 0x2CDA29CAu,
    0xE8078DEBu, 0x4E02258Fu, 0xC9B07628u, 0x6FB5DE4Cu, 0x4DB4E072u, 0xEBB14816u,
    0x6C031BB1u, 0xCA06B3D5u, 0x0EDB17F4u, 0xA8DEBF90u, 0x2F6CEC37u, 0x89694453u,
    0xCB6B0F7Eu, 0x6D6EA71Au, 0xEADCF4BDu, 0x4CD95CD9u, 0x8804F8F8u, 0x2E01509Cu,
    0xA9B3033Bu, 0x0FB6AB5Fu, 0xB6DE5585u, 0x10DBFDE1u, 0x9769AE46u, 0x316C0622u,
    0xF5B1A203u, 0x53B40A67u, 0xD40659C0u, 0x7203F1A4u, 0x3001BA89u, 0x960412EDu,
    0x11B6414Au, 0xB7B3E92Eu, 0x736E4D0Fu, 0xD56BE56Bu, 0x52D9B6CCu, 0xF4DC1EA8u,
    0xD6DD2096u, 0x70D888F2u, 0xF76ADB55u, 0x516F7331u, 0x95B2D710u, 0x33B77F74u,
    0xB4052CD3u, 0x120084B7u, 0x5002CF9Au, 0xF60767FEu, 0x71B53459u, 0xD7B09C3Du,
    0x136D381Cu, 0xB5689078u, 0x32DAC3DFu, 0x94DF6BBBu, 0x76D8BFA3u, 0xD0DD17C7u,
    0x576F4460u, 0xF16AEC04u, 0x35B74825u, 0x93B2E041u, 0x1400B3E6u, 0xB2051B82u,
    0xF00750AFu, 0x5602F8CBu, 0xD1B0AB6Cu, 0x77B50308u, 0xB368A729u, 0x156D0F4Du,
    0x92DF5CEAu, 0x34DAF48Eu, 0x16DBCAB0u, 0xB0DE62D4u, 0x376C3173u, 0x91699917u,
    0x55B43D36u, 0xF3B19552u, 0x7403C6F5u, 0xD2066E91u, 0x900425BCu, 0x36018DD8u,
    0xB1B3DE7Fu, 0x17B6761Bu, 0xD36BD23Au, 0x756E7A5Eu, 0xF2DC29F9u, 0x54D9819Du,
    0x5B6F2AC2u, 0xFD6A82A6u, 0x7AD8D101u, 0xDCDD7965u, 0x1800DD44u, 0xBE057520u,
    0x39B72687u, 0x9FB28EE3u, 0xDDB0C5CEu, 0x7BB56DAAu, 0xFC073E0Du, 0x5A029669u,
    0x9EDF3248u, 0x38DA9A2Cu, 0xBF68C98Bu, 0x196D61EFu, 0x3B6C5FD1u, 0x9D69F7B5u,
    0x1ADBA412u, 0xBCDE0C76u, 0x7803A857u, 0xDE060033u, 0x59B45394u, 0xFFB1FBF0u,
    0xBDB3B0DDu, 0x1BB618B9u, 0x9C044B1Eu, 0x3A01E37Au, 0xFEDC475Bu, 0x58D9EF3Fu,
    0xDF6BBC98u, 0x796E14FCu, 0x9B69C0E4u, 0x3D6C6880u, 0xBADE3B27u, 0x1CDB9343u,
    0xD8063762u, 0x7E039F06u, 0xF9B1CCA1u, 0x5FB464C5u, 0x1DB62FE8u, 0xBBB3878Cu,
    0x3C01D42Bu, 0x9A047C4Fu, 0x5ED9D86Eu, 0xF8DC700Au, 0x7F6E23ADu, 0xD96B8BC9u,
    0xFB6AB5F7u, 0x5D6F1D93u, 0xDADD4E34u, 0x7CD8E650u, 0xB8054271u, 0x1E00EA15u,
    0x99B2B9B2u, 0x3FB711D6u, 0x7DB55AFBu, 0xDBB0F29Fu, 0x5C02A138u, 0xFA07095Cu,
    0x3EDAAD7Du, 0x98DF0519u, 0x1F6D56BEu, 0xB968FEDAu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
