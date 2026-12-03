// src/core/serialize/entry_pool_004e.h
// ath engine 41.30-beta -- core/serialize
#pragma once
#include <memory>
#include <string>
#include <new>
#include <cstddef>
#include <vector>
#include <utility>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <array>
#include "ath/ui/input_tracker_050d.h"

namespace ath::core {

static constexpr const char* kBuild_004e = "41.30-beta";

class VoiceWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct GlyphStateDense {
    float velX{};
    int32_t ping{};
    int32_t anim{};
    uint8_t stance{};
    uint8_t armor{};
    int32_t seq{};
    uint16_t team{};
    uint64_t health{};
};
inline void write(VoiceWriter& w, const GlyphStateDense& s) {
    w.writeVarint(0xE579);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(CursorReader& r, GlyphStateDense& s) {
    if (r.readVarint() != 0xE579u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<int32_t>(r.readBits(8));
    s.team = static_cast<uint16_t>(r.readBits(8));
    s.health = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// LaneTableLocal: reflected CRC table for polynomial 0xBFC9248B.
static const uint32_t kLaneTableLocal[256] = {
    0x00000000u, 0xB7B50018u, 0x10F84927u, 0xA74D493Fu, 0x21F0924Eu, 0x96459256u,
    0x3108DB69u, 0x86BDDB71u, 0x43E1249Cu, 0xF4542484u, 0x53196DBBu, 0xE4AC6DA3u,
    0x6211B6D2u, 0xD5A4B6CAu, 0x72E9FFF5u, 0xC55CFFEDu, 0x87C24938u, 0x30774920u,
    0x973A001Fu, 0x208F0007u, 0xA632DB76u, 0x1187DB6Eu, 0xB6CA9251u, 0x017F9249u,
    0xC4236DA4u, 0x73966DBCu, 0xD4DB2483u, 0x636E249Bu, 0xE5D3FFEAu, 0x5266FFF2u,
    0xF52BB6CDu, 0x429EB6D5u, 0x7016DB67u, 0xC7A3DB7Fu, 0x60EE9240u, 0xD75B9258u,
    0x51E64929u, 0xE6534931u, 0x411E000Eu, 0xF6AB0016u, 0x33F7FFFBu, 0x8442FFE3u,
    0x230FB6DCu, 0x94BAB6C4u, 0x12076DB5u, 0xA5B26DADu, 0x02FF2492u, 0xB54A248Au,
    0xF7D4925Fu, 0x40619247u, 0xE72CDB78u, 0x5099DB60u, 0xD6240011u, 0x61910009u,
    0xC6DC4936u, 0x7169492Eu, 0xB435B6C3u, 0x0380B6DBu, 0xA4CDFFE4u, 0x1378FFFCu,
    0x95C5248Du, 0x22702495u, 0x853D6DAAu, 0x32886DB2u, 0xE02DB6CEu, 0x5798B6D6u,
    0xF0D5FFE9u, 0x4760FFF1u, 0xC1DD2480u, 0x76682498u, 0xD1256DA7u, 0x66906DBFu,
    0xA3CC9252u, 0x1479924Au, 0xB334DB75u, 0x0481DB6Du, 0x823C001Cu, 0x35890004u,
    0x92C4493Bu, 0x25714923u, 0x67EFFFF6u, 0xD05AFFEEu, 0x7717B6D1u, 0xC0A2B6C9u,
    0x461F6DB8u, 0xF1AA6DA0u, 0x56E7249Fu, 0xE1522487u, 0x240EDB6Au, 0x93BBDB72u,
    0x34F6924Du, 0x83439255u, 0x05FE4924u, 0xB24B493Cu, 0x15060003u, 0xA2B3001Bu,
    0x903B6DA9u, 0x278E6DB1u, 0x80C3248Eu, 0x37762496u, 0xB1CBFFE7u, 0x067EFFFFu,
    0xA133B6C0u, 0x1686B6D8u, 0xD3DA4935u, 0x646F492Du, 0xC3220012u, 0x7497000Au,
    0xF22ADB7Bu, 0x459FDB63u, 0xE2D2925Cu, 0x55679244u, 0x17F92491u, 0xA04C2489u,
    0x07016DB6u, 0xB0B46DAEu, 0x3609B6DFu, 0x81BCB6C7u, 0x26F1FFF8u, 0x9144FFE0u,
    0x5418000Du, 0xE3AD0015u, 0x44E0492Au, 0xF3554932u, 0x75E89243u, 0xC25D925Bu,
    0x6510DB64u, 0xD2A5DB7Cu, 0xBFC9248Bu, 0x087C2493u, 0xAF316DACu, 0x18846DB4u,
    0x9E39B6C5u, 0x298CB6DDu, 0x8EC1FFE2u, 0x3974FFFAu, 0xFC280017u, 0x4B9D000Fu,
    0xECD04930u, 0x5B654928u, 0xDDD89259u, 0x6A6D9241u, 0xCD20DB7Eu, 0x7A95DB66u,
    0x380B6DB3u, 0x8FBE6DABu, 0x28F32494u, 0x9F46248Cu, 0x19FBFFFDu, 0xAE4EFFE5u,
    0x0903B6DAu, 0xBEB6B6C2u, 0x7BEA492Fu, 0xCC5F4937u, 0x6B120008u, 0xDCA70010u,
    0x5A1ADB61u, 0xEDAFDB79u, 0x4AE29246u, 0xFD57925Eu, 0xCFDFFFECu, 0x786AFFF4u,
    0xDF27B6CBu, 0x6892B6D3u, 0xEE2F6DA2u, 0x599A6DBAu, 0xFED72485u, 0x4962249Du,
    0x8C3EDB70u, 0x3B8BDB68u, 0x9CC69257u, 0x2B73924Fu, 0xADCE493Eu, 0x1A7B4926u,
    0xBD360019u, 0x0A830001u, 0x481DB6D4u, 0xFFA8B6CCu, 0x58E5FFF3u, 0xEF50FFEBu,
    0x69ED249Au, 0xDE582482u, 0x79156DBDu, 0xCEA06DA5u, 0x0BFC9248u, 0xBC499250u,
    0x1B04DB6Fu, 0xACB1DB77u, 0x2A0C0006u, 0x9DB9001Eu, 0x3AF44921u, 0x8D414939u,
    0x5FE49245u, 0xE851925Du, 0x4F1CDB62u, 0xF8A9DB7Au, 0x7E14000Bu, 0xC9A10013u,
    0x6EEC492Cu, 0xD9594934u, 0x1C05B6D9u, 0xABB0B6C1u, 0x0CFDFFFEu, 0xBB48FFE6u,
    0x3DF52497u, 0x8A40248Fu, 0x2D0D6DB0u, 0x9AB86DA8u, 0xD826DB7Du, 0x6F93DB65u,
    0xC8DE925Au, 0x7F6B9242u, 0xF9D64933u, 0x4E63492Bu, 0xE92E0014u, 0x5E9B000Cu,
    0x9BC7FFE1u, 0x2C72FFF9u, 0x8B3FB6C6u, 0x3C8AB6DEu, 0xBA376DAFu, 0x0D826DB7u,
    0xAACF2488u, 0x1D7A2490u, 0x2FF24922u, 0x9847493Au, 0x3F0A0005u, 0x88BF001Du,
    0x0E02DB6Cu, 0xB9B7DB74u, 0x1EFA924Bu, 0xA94F9253u, 0x6C136DBEu, 0xDBA66DA6u,
    0x7CEB2499u, 0xCB5E2481u, 0x4DE3FFF0u, 0xFA56FFE8u, 0x5D1BB6D7u, 0xEAAEB6CFu,
    0xA830001Au, 0x1F850002u, 0xB8C8493Du, 0x0F7D4925u, 0x89C09254u, 0x3E75924Cu,
    0x9938DB73u, 0x2E8DDB6Bu, 0xEBD12486u, 0x5C64249Eu, 0xFB296DA1u, 0x4C9C6DB9u,
    0xCA21B6C8u, 0x7D94B6D0u, 0xDAD9FFEFu, 0x6D6CFFF7u,
};
inline uint32_t crcLaneTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TileModeOrdered : uint16_t {
    None = 0,
    Sleeping = 1,
    Faded = 2,
    Ducked = 6,
    Retired = 4,
    Culled = 20,
    Sensor = 24,
    Clean = 28,
    Evicted = 16,
    Streaming = 18,
    Stalled = 10,
    Authoritative = 44,
    Acked = 25,
    Corrected = 13,
    Visible = 14,
    Staged = 15,
    Draining = 32,
    Resolved = 68,
    Kinematic = 72,
    Static = 38
};
inline const char* toString(TileModeOrdered v) {
    switch (v) {
        case TileModeOrdered::None: return "None";
        case TileModeOrdered::Sleeping: return "Sleeping";
        case TileModeOrdered::Faded: return "Faded";
        case TileModeOrdered::Ducked: return "Ducked";
        case TileModeOrdered::Retired: return "Retired";
        case TileModeOrdered::Culled: return "Culled";
        case TileModeOrdered::Sensor: return "Sensor";
        case TileModeOrdered::Clean: return "Clean";
        case TileModeOrdered::Evicted: return "Evicted";
        case TileModeOrdered::Streaming: return "Streaming";
        case TileModeOrdered::Stalled: return "Stalled";
        case TileModeOrdered::Authoritative: return "Authoritative";
        case TileModeOrdered::Acked: return "Acked";
        case TileModeOrdered::Corrected: return "Corrected";
        case TileModeOrdered::Visible: return "Visible";
        case TileModeOrdered::Staged: return "Staged";
        case TileModeOrdered::Draining: return "Draining";
        case TileModeOrdered::Resolved: return "Resolved";
        case TileModeOrdered::Kinematic: return "Kinematic";
        case TileModeOrdered::Static: return "Static";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0xF69A0FFD.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0xCEBF005Du, 0x704A1F41u, 0xBEF51F1Cu, 0xE0943E82u, 0x2E2B3EDFu,
    0x90DE21C3u, 0x5E61219Eu, 0x2C1C62FFu, 0xE2A362A2u, 0x5C567DBEu, 0x92E97DE3u,
    0xCC885C7Du, 0x02375C20u, 0xBCC2433Cu, 0x727D4361u, 0x5838C5FEu, 0x9687C5A3u,
    0x2872DABFu, 0xE6CDDAE2u, 0xB8ACFB7Cu, 0x7613FB21u, 0xC8E6E43Du, 0x0659E460u,
    0x7424A701u, 0xBA9BA75Cu, 0x046EB840u, 0xCAD1B81Du, 0x94B09983u, 0x5A0F99DEu,
    0xE4FA86C2u, 0x2A45869Fu, 0xB0718BFCu, 0x7ECE8BA1u, 0xC03B94BDu, 0x0E8494E0u,
    0x50E5B57Eu, 0x9E5AB523u, 0x20AFAA3Fu, 0xEE10AA62u, 0x9C6DE903u, 0x52D2E95Eu,
    0xEC27F642u, 0x2298F61Fu, 0x7CF9D781u, 0xB246D7DCu, 0x0CB3C8C0u, 0xC20CC89Du,
    0xE8494E02u, 0x26F64E5Fu, 0x98035143u, 0x56BC511Eu, 0x08DD7080u, 0xC66270DDu,
    0x78976FC1u, 0xB6286F9Cu, 0xC4552CFDu, 0x0AEA2CA0u, 0xB41F33BCu, 0x7AA033E1u,
    0x24C1127Fu, 0xEA7E1222u, 0x548B0D3Eu, 0x9A340D63u, 0x8DD70803u, 0x4368085Eu,
    0xFD9D1742u, 0x3322171Fu, 0x6D433681u, 0xA3FC36DCu, 0x1D0929C0u, 0xD3B6299Du,
    0xA1CB6AFCu, 0x6F746AA1u, 0xD18175BDu, 0x1F3E75E0u, 0x415F547Eu, 0x8FE05423u,
    0x31154B3Fu, 0xFFAA4B62u, 0xD5EFCDFDu, 0x1B50CDA0u, 0xA5A5D2BCu, 0x6B1AD2E1u,
    0x357BF37Fu, 0xFBC4F322u, 0x4531EC3Eu, 0x8B8EEC63u, 0xF9F3AF02u, 0x374CAF5Fu,
    0x89B9B043u, 0x4706B01Eu, 0x19679180u, 0xD7D891DDu, 0x692D8EC1u, 0xA7928E9Cu,
    0x3DA683FFu, 0xF31983A2u, 0x4DEC9CBEu, 0x83539CE3u, 0xDD32BD7Du, 0x138DBD20u,
    0xAD78A23Cu, 0x63C7A261u, 0x11BAE100u, 0xDF05E15Du, 0x61F0FE41u, 0xAF4FFE1Cu,
    0xF12EDF82u, 0x3F91DFDFu, 0x8164C0C3u, 0x4FDBC09Eu, 0x659E4601u, 0xAB21465Cu,
    0x15D45940u, 0xDB6B591Du, 0x850A7883u, 0x4BB578DEu, 0xF54067C2u, 0x3BFF679Fu,
    0x498224FEu, 0x873D24A3u, 0x39C83BBFu, 0xF7773BE2u, 0xA9161A7Cu, 0x67A91A21u,
    0xD95C053Du, 0x17E30560u, 0xF69A0FFDu, 0x38250FA0u, 0x86D010BCu, 0x486F10E1u,
    0x160E317Fu, 0xD8B13122u, 0x66442E3Eu, 0xA8FB2E63u, 0xDA866D02u, 0x14396D5Fu,
    0xAACC7243u, 0x6473721Eu, 0x3A125380u, 0xF4AD53DDu, 0x4A584CC1u, 0x84E74C9Cu,
    0xAEA2CA03u, 0x601DCA5Eu, 0xDEE8D542u, 0x1057D51Fu, 0x4E36F481u, 0x8089F4DCu,
    0x3E7CEBC0u, 0xF0C3EB9Du, 0x82BEA8FCu, 0x4C01A8A1u, 0xF2F4B7BDu, 0x3C4BB7E0u,
    0x622A967Eu, 0xAC959623u, 0x1260893Fu, 0xDCDF8962u, 0x46EB8401u, 0x8854845Cu,
    0x36A19B40u, 0xF81E9B1Du, 0xA67FBA83u, 0x68C0BADEu, 0xD635A5C2u, 0x188AA59Fu,
    0x6AF7E6FEu, 0xA448E6A3u, 0x1ABDF9BFu, 0xD402F9E2u, 0x8A63D87Cu, 0x44DCD821u,
    0xFA29C73Du, 0x3496C760u, 0x1ED341FFu, 0xD06C41A2u, 0x6E995EBEu, 0xA0265EE3u,
    0xFE477F7Du, 0x30F87F20u, 0x8E0D603Cu, 0x40B26061u, 0x32CF2300u, 0xFC70235Du,
    0x42853C41u, 0x8C3A3C1Cu, 0xD25B1D82u, 0x1CE41DDFu, 0xA21102C3u, 0x6CAE029Eu,
    0x7B4D07FEu, 0xB5F207A3u, 0x0B0718BFu, 0xC5B818E2u, 0x9BD9397Cu, 0x55663921u,
    0xEB93263Du, 0x252C2660u, 0x57516501u, 0x99EE655Cu, 0x271B7A40u, 0xE9A47A1Du,
    0xB7C55B83u, 0x797A5BDEu, 0xC78F44C2u, 0x0930449Fu, 0x2375C200u, 0xEDCAC25Du,
    0x533FDD41u, 0x9D80DD1Cu, 0xC3E1FC82u, 0x0D5EFCDFu, 0xB3ABE3C3u, 0x7D14E39Eu,
    0x0F69A0FFu, 0xC1D6A0A2u, 0x7F23BFBEu, 0xB19CBFE3u, 0xEFFD9E7Du, 0x21429E20u,
    0x9FB7813Cu, 0x51088161u, 0xCB3C8C02u, 0x05838C5Fu, 0xBB769343u, 0x75C9931Eu,
    0x2BA8B280u, 0xE517B2DDu, 0x5BE2ADC1u, 0x955DAD9Cu, 0xE720EEFDu, 0x299FEEA0u,
    0x976AF1BCu, 0x59D5F1E1u, 0x07B4D07Fu, 0xC90BD022u, 0x77FECF3Eu, 0xB941CF63u,
    0x930449FCu, 0x5DBB49A1u, 0xE34E56BDu, 0x2DF156E0u, 0x7390777Eu, 0xBD2F7723u,
    0x03DA683Fu, 0xCD656862u, 0xBF182B03u, 0x71A72B5Eu, 0xCF523442u, 0x01ED341Fu,
    0x5F8C1581u, 0x913315DCu, 0x2FC60AC0u, 0xE1790A9Du,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
