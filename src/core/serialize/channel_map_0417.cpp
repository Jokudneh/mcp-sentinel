// src/core/serialize/channel_map_0417.cpp
// ath engine 41.30-beta -- core/serialize
#include <utility>
#include <condition_variable>
#include <vector>
#include <cstdlib>
#include <string>
#include <atomic>
#include <array>
#include "ath/audio/shard_queue_02fa.h"
#include "ath/ui/ticket_writer_0399.h"
#include "ath/net/node_filter_05d3.h"

namespace ath::core {

static constexpr const char* kBuild_0417 = "41.30-beta";

// GlyphTable: reflected CRC table for polynomial 0x393A5B9B.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x0D4BAE86u, 0x1A975D0Cu, 0x17DCF38Au, 0x352EBA18u, 0x3865149Eu,
    0x2FB9E714u, 0x22F24992u, 0x1829C307u, 0x15626D81u, 0x02BE9E0Bu, 0x0FF5308Du,
    0x2D07791Fu, 0x204CD799u, 0x37902413u, 0x3ADB8A95u, 0x3053860Eu, 0x3D182888u,
    0x2AC4DB02u, 0x278F7584u, 0x057D3C16u, 0x08369290u, 0x1FEA611Au, 0x12A1CF9Cu,
    0x287A4509u, 0x2531EB8Fu, 0x32ED1805u, 0x3FA6B683u, 0x1D54FF11u, 0x101F5197u,
    0x07C3A21Du, 0x0A880C9Bu, 0x12D3BB2Bu, 0x1F9815ADu, 0x0844E627u, 0x050F48A1u,
    0x27FD0133u, 0x2AB6AFB5u, 0x3D6A5C3Fu, 0x3021F2B9u, 0x0AFA782Cu, 0x07B1D6AAu,
    0x106D2520u, 0x1D268BA6u, 0x3FD4C234u, 0x329F6CB2u, 0x25439F38u, 0x280831BEu,
    0x22803D25u, 0x2FCB93A3u, 0x38176029u, 0x355CCEAFu, 0x17AE873Du, 0x1AE529BBu,
    0x0D39DA31u, 0x007274B7u, 0x3AA9FE22u, 0x37E250A4u, 0x203EA32Eu, 0x2D750DA8u,
    0x0F87443Au, 0x02CCEABCu, 0x15101936u, 0x185BB7B0u, 0x25A77656u, 0x28ECD8D0u,
    0x3F302B5Au, 0x327B85DCu, 0x1089CC4Eu, 0x1DC262C8u, 0x0A1E9142u, 0x07553FC4u,
    0x3D8EB551u, 0x30C51BD7u, 0x2719E85Du, 0x2A5246DBu, 0x08A00F49u, 0x05EBA1CFu,
    0x12375245u, 0x1F7CFCC3u, 0x15F4F058u, 0x18BF5EDEu, 0x0F63AD54u, 0x022803D2u,
    0x20DA4A40u, 0x2D91E4C6u, 0x3A4D174Cu, 0x3706B9CAu, 0x0DDD335Fu, 0x00969DD9u,
    0x174A6E53u, 0x1A01C0D5u, 0x38F38947u, 0x35B827C1u, 0x2264D44Bu, 0x2F2F7ACDu,
    0x3774CD7Du, 0x3A3F63FBu, 0x2DE39071u, 0x20A83EF7u, 0x025A7765u, 0x0F11D9E3u,
    0x18CD2A69u, 0x158684EFu, 0x2F5D0E7Au, 0x2216A0FCu, 0x35CA5376u, 0x3881FDF0u,
    0x1A73B462u, 0x17381AE4u, 0x00E4E96Eu, 0x0DAF47E8u, 0x07274B73u, 0x0A6CE5F5u,
    0x1DB0167Fu, 0x10FBB8F9u, 0x3209F16Bu, 0x3F425FEDu, 0x289EAC67u, 0x25D502E1u,
    0x1F0E8874u, 0x124526F2u, 0x0599D578u, 0x08D27BFEu, 0x2A20326Cu, 0x276B9CEAu,
    0x30B76F60u, 0x3DFCC1E6u, 0x393A5B9Bu, 0x3471F51Du, 0x23AD0697u, 0x2EE6A811u,
    0x0C14E183u, 0x015F4F05u, 0x1683BC8Fu, 0x1BC81209u, 0x2113989Cu, 0x2C58361Au,
    0x3B84C590u, 0x36CF6B16u, 0x143D2284u, 0x19768C02u, 0x0EAA7F88u, 0x03E1D10Eu,
    0x0969DD95u, 0x04227313u, 0x13FE8099u, 0x1EB52E1Fu, 0x3C47678Du, 0x310CC90Bu,
    0x26D03A81u, 0x2B9B9407u, 0x11401E92u, 0x1C0BB014u, 0x0BD7439Eu, 0x069CED18u,
    0x246EA48Au, 0x29250A0Cu, 0x3EF9F986u, 0x33B25700u, 0x2BE9E0B0u, 0x26A24E36u,
    0x317EBDBCu, 0x3C35133Au, 0x1EC75AA8u, 0x138CF42Eu, 0x045007A4u, 0x091BA922u,
    0x33C023B7u, 0x3E8B8D31u, 0x29577EBBu, 0x241CD03Du, 0x06EE99AFu, 0x0BA53729u,
    0x1C79C4A3u, 0x11326A25u, 0x1BBA66BEu, 0x16F1C838u, 0x012D3BB2u, 0x0C669534u,
    0x2E94DCA6u, 0x23DF7220u, 0x340381AAu, 0x39482F2Cu, 0x0393A5B9u, 0x0ED80B3Fu,
    0x1904F8B5u, 0x144F5633u, 0x36BD1FA1u, 0x3BF6B127u, 0x2C2A42ADu, 0x2161EC2Bu,
    0x1C9D2DCDu, 0x11D6834Bu, 0x060A70C1u, 0x0B41DE47u, 0x29B397D5u, 0x24F83953u,
    0x3324CAD9u, 0x3E6F645Fu, 0x04B4EECAu, 0x09FF404Cu, 0x1E23B3C6u, 0x13681D40u,
    0x319A54D2u, 0x3CD1FA54u, 0x2B0D09DEu, 0x2646A758u, 0x2CCEABC3u, 0x21850545u,
    0x3659F6CFu, 0x3B125849u, 0x19E011DBu, 0x14ABBF5Du, 0x03774CD7u, 0x0E3CE251u,
    0x34E768C4u, 0x39ACC642u, 0x2E7035C8u, 0x233B9B4Eu, 0x01C9D2DCu, 0x0C827C5Au,
    0x1B5E8FD0u, 0x16152156u, 0x0E4E96E6u, 0x03053860u, 0x14D9CBEAu, 0x1992656Cu,
    0x3B602CFEu, 0x362B8278u, 0x21F771F2u, 0x2CBCDF74u, 0x166755E1u, 0x1B2CFB67u,
    0x0CF008EDu, 0x01BBA66Bu, 0x2349EFF9u, 0x2E02417Fu, 0x39DEB2F5u, 0x34951C73u,
    0x3E1D10E8u, 0x3356BE6Eu, 0x248A4DE4u, 0x29C1E362u, 0x0B33AAF0u, 0x06780476u,
    0x11A4F7FCu, 0x1CEF597Au, 0x2634D3EFu, 0x2B7F7D69u, 0x3CA38EE3u, 0x31E82065u,
    0x131A69F7u, 0x1E51C771u, 0x098D34FBu, 0x04C69A7Du,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xF8347A33u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF4191CFDu; k = (k << 16) | (k >> 16); k *= 0x55C6E515u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x69EDDA02u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF4191CFDu; t = (t << 16) | (t >> 16); t *= 0x55C6E515u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x131822E6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD3BEC35u; k = (k << 12) | (k >> 20); k *= 0xC9470467u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD9EF7F25u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD3BEC35u; t = (t << 12) | (t >> 20); t *= 0xC9470467u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xCB82A5EEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x58A56C33u; k = (k << 15) | (k >> 17); k *= 0xDB61069Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6FAF6CB5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x58A56C33u; t = (t << 15) | (t >> 17); t *= 0xDB61069Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class ChunkWriter {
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
class RegionReader {
public:
    RegionReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellRecord {
    uint32_t armor{};
    float pitch{};
    float velY{};
    uint64_t anim{};
    uint64_t flags{};
    int32_t team{};
    uint8_t stance{};
    float yaw{};
    uint16_t weapon{};
};
inline void write(ChunkWriter& w, const CellRecord& s) {
    w.writeVarint(0x894F);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
}
inline bool read(RegionReader& r, CellRecord& s) {
    if (r.readVarint() != 0x894Fu) return false;
    s.armor = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(8));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

// HandleTable: reflected CRC table for polynomial 0xE3124F03.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x82826830u, 0xC3204E67u, 0x41A22657u, 0x406402C9u, 0xC2E66AF9u,
    0x83444CAEu, 0x01C6249Eu, 0x80C80592u, 0x024A6DA2u, 0x43E84BF5u, 0xC16A23C5u,
    0xC0AC075Bu, 0x422E6F6Bu, 0x038C493Cu, 0x810E210Cu, 0xC7B49523u, 0x4536FD13u,
    0x0494DB44u, 0x8616B374u, 0x87D097EAu, 0x0552FFDAu, 0x44F0D98Du, 0xC672B1BDu,
    0x477C90B1u, 0xC5FEF881u, 0x845CDED6u, 0x06DEB6E6u, 0x07189278u, 0x859AFA48u,
    0xC438DC1Fu, 0x46BAB42Fu, 0x494DB441u, 0xCBCFDC71u, 0x8A6DFA26u, 0x08EF9216u,
    0x0929B688u, 0x8BABDEB8u, 0xCA09F8EFu, 0x488B90DFu, 0xC985B1D3u, 0x4B07D9E3u,
    0x0AA5FFB4u, 0x88279784u, 0x89E1B31Au, 0x0B63DB2Au, 0x4AC1FD7Du, 0xC843954Du,
    0x8EF92162u, 0x0C7B4952u, 0x4DD96F05u, 0xCF5B0735u, 0xCE9D23ABu, 0x4C1F4B9Bu,
    0x0DBD6DCCu, 0x8F3F05FCu, 0x0E3124F0u, 0x8CB34CC0u, 0xCD116A97u, 0x4F9302A7u,
    0x4E552639u, 0xCCD74E09u, 0x8D75685Eu, 0x0FF7006Eu, 0x929B6882u, 0x101900B2u,
    0x51BB26E5u, 0xD3394ED5u, 0xD2FF6A4Bu, 0x507D027Bu, 0x11DF242Cu, 0x935D4C1Cu,
    0x12536D10u, 0x90D10520u, 0xD1732377u, 0x53F14B47u, 0x52376FD9u, 0xD0B507E9u,
    0x911721BEu, 0x1395498Eu, 0x552FFDA1u, 0xD7AD9591u, 0x960FB3C6u, 0x148DDBF6u,
    0x154BFF68u, 0x97C99758u, 0xD66BB10Fu, 0x54E9D93Fu, 0xD5E7F833u, 0x57659003u,
    0x16C7B654u, 0x9445DE64u, 0x9583FAFAu, 0x170192CAu, 0x56A3B49Du, 0xD421DCADu,
    0xDBD6DCC3u, 0x5954B4F3u, 0x18F692A4u, 0x9A74FA94u, 0x9BB2DE0Au, 0x1930B63Au,
    0x5892906Du, 0xDA10F85Du, 0x5B1ED951u, 0xD99CB161u, 0x983E9736u, 0x1ABCFF06u,
    0x1B7ADB98u, 0x99F8B3A8u, 0xD85A95FFu, 0x5AD8FDCFu, 0x1C6249E0u, 0x9EE021D0u,
    0xDF420787u, 0x5DC06FB7u, 0x5C064B29u, 0xDE842319u, 0x9F26054Eu, 0x1DA46D7Eu,
    0x9CAA4C72u, 0x1E282442u, 0x5F8A0215u, 0xDD086A25u, 0xDCCE4EBBu, 0x5E4C268Bu,
    0x1FEE00DCu, 0x9D6C68ECu, 0xE3124F03u, 0x61902733u, 0x20320164u, 0xA2B06954u,
    0xA3764DCAu, 0x21F425FAu, 0x605603ADu, 0xE2D46B9Du, 0x63DA4A91u, 0xE15822A1u,
    0xA0FA04F6u, 0x22786CC6u, 0x23BE4858u, 0xA13C2068u, 0xE09E063Fu, 0x621C6E0Fu,
    0x24A6DA20u, 0xA624B210u, 0xE7869447u, 0x6504FC77u, 0x64C2D8E9u, 0xE640B0D9u,
    0xA7E2968Eu, 0x2560FEBEu, 0xA46EDFB2u, 0x26ECB782u, 0x674E91D5u, 0xE5CCF9E5u,
    0xE40ADD7Bu, 0x6688B54Bu, 0x272A931Cu, 0xA5A8FB2Cu, 0xAA5FFB42u, 0x28DD9372u,
    0x697FB525u, 0xEBFDDD15u, 0xEA3BF98Bu, 0x68B991BBu, 0x291BB7ECu, 0xAB99DFDCu,
    0x2A97FED0u, 0xA81596E0u, 0xE9B7B0B7u, 0x6B35D887u, 0x6AF3FC19u, 0xE8719429u,
    0xA9D3B27Eu, 0x2B51DA4Eu, 0x6DEB6E61u, 0xEF690651u, 0xAECB2006u, 0x2C494836u,
    0x2D8F6CA8u, 0xAF0D0498u, 0xEEAF22CFu, 0x6C2D4AFFu, 0xED236BF3u, 0x6FA103C3u,
    0x2E032594u, 0xAC814DA4u, 0xAD47693Au, 0x2FC5010Au, 0x6E67275Du, 0xECE54F6Du,
    0x71892781u, 0xF30B4FB1u, 0xB2A969E6u, 0x302B01D6u, 0x31ED2548u, 0xB36F4D78u,
    0xF2CD6B2Fu, 0x704F031Fu, 0xF1412213u, 0x73C34A23u, 0x32616C74u, 0xB0E30444u,
    0xB12520DAu, 0x33A748EAu, 0x72056EBDu, 0xF087068Du, 0xB63DB2A2u, 0x34BFDA92u,
    0x751DFCC5u, 0xF79F94F5u, 0xF659B06Bu, 0x74DBD85Bu, 0x3579FE0Cu, 0xB7FB963Cu,
    0x36F5B730u, 0xB477DF00u, 0xF5D5F957u, 0x77579167u, 0x7691B5F9u, 0xF413DDC9u,
    0xB5B1FB9Eu, 0x373393AEu, 0x38C493C0u, 0xBA46FBF0u, 0xFBE4DDA7u, 0x7966B597u,
    0x78A09109u, 0xFA22F939u, 0xBB80DF6Eu, 0x3902B75Eu, 0xB80C9652u, 0x3A8EFE62u,
    0x7B2CD835u, 0xF9AEB005u, 0xF868949Bu, 0x7AEAFCABu, 0x3B48DAFCu, 0xB9CAB2CCu,
    0xFF7006E3u, 0x7DF26ED3u, 0x3C504884u, 0xBED220B4u, 0xBF14042Au, 0x3D966C1Au,
    0x7C344A4Du, 0xFEB6227Du, 0x7FB80371u, 0xFD3A6B41u, 0xBC984D16u, 0x3E1A2526u,
    0x3FDC01B8u, 0xBD5E6988u, 0xFCFC4FDFu, 0x7E7E27EFu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashChannelMixSparse(const void* data, size_t n, uint32_t seed = 0x41BA564Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x62C958FBu; k = (k << 14) | (k >> 18); k *= 0x64B790FBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x536F3F8Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x62C958FBu; t = (t << 14) | (t >> 18); t *= 0x64B790FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMixFast(const void* data, size_t n, uint32_t seed = 0xD8758728u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCB0FAAA9u; k = (k << 12) | (k >> 20); k *= 0x54D8F337u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4C135904u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCB0FAAA9u; t = (t << 12) | (t >> 20); t *= 0x54D8F337u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactTable: reflected CRC table for polynomial 0x8712A241.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x7DF47D03u, 0xFBE8FA06u, 0x861C8705u, 0xF9F4B08Fu, 0x8400CD8Cu,
    0x021C4A89u, 0x7FE8378Au, 0xFDCC259Du, 0x8038589Eu, 0x0624DF9Bu, 0x7BD0A298u,
    0x04389512u, 0x79CCE811u, 0xFFD06F14u, 0x82241217u, 0xF5BD0FB9u, 0x884972BAu,
    0x0E55F5BFu, 0x73A188BCu, 0x0C49BF36u, 0x71BDC235u, 0xF7A14530u, 0x8A553833u,
    0x08712A24u, 0x75855727u, 0xF399D022u, 0x8E6DAD21u, 0xF1859AABu, 0x8C71E7A8u,
    0x0A6D60ADu, 0x77991DAEu, 0xE55F5BF1u, 0x98AB26F2u, 0x1EB7A1F7u, 0x6343DCF4u,
    0x1CABEB7Eu, 0x615F967Du, 0xE7431178u, 0x9AB76C7Bu, 0x18937E6Cu, 0x6567036Fu,
    0xE37B846Au, 0x9E8FF969u, 0xE167CEE3u, 0x9C93B3E0u, 0x1A8F34E5u, 0x677B49E6u,
    0x10E25448u, 0x6D16294Bu, 0xEB0AAE4Eu, 0x96FED34Du, 0xE916E4C7u, 0x94E299C4u,
    0x12FE1EC1u, 0x6F0A63C2u, 0xED2E71D5u, 0x90DA0CD6u, 0x16C68BD3u, 0x6B32F6D0u,
    0x14DAC15Au, 0x692EBC59u, 0xEF323B5Cu, 0x92C6465Fu, 0xC49BF361u, 0xB96F8E62u,
    0x3F730967u, 0x42877464u, 0x3D6F43EEu, 0x409B3EEDu, 0xC687B9E8u, 0xBB73C4EBu,
    0x3957D6FCu, 0x44A3ABFFu, 0xC2BF2CFAu, 0xBF4B51F9u, 0xC0A36673u, 0xBD571B70u,
    0x3B4B9C75u, 0x46BFE176u, 0x3126FCD8u, 0x4CD281DBu, 0xCACE06DEu, 0xB73A7BDDu,
    0xC8D24C57u, 0xB5263154u, 0x333AB651u, 0x4ECECB52u, 0xCCEAD945u, 0xB11EA446u,
    0x37022343u, 0x4AF65E40u, 0x351E69CAu, 0x48EA14C9u, 0xCEF693CCu, 0xB302EECFu,
    0x21C4A890u, 0x5C30D593u, 0xDA2C5296u, 0xA7D82F95u, 0xD830181Fu, 0xA5C4651Cu,
    0x23D8E219u, 0x5E2C9F1Au, 0xDC088D0Du, 0xA1FCF00Eu, 0x27E0770Bu, 0x5A140A08u,
    0x25FC3D82u, 0x58084081u, 0xDE14C784u, 0xA3E0BA87u, 0xD479A729u, 0xA98DDA2Au,
    0x2F915D2Fu, 0x5265202Cu, 0x2D8D17A6u, 0x50796AA5u, 0xD665EDA0u, 0xAB9190A3u,
    0x29B582B4u, 0x5441FFB7u, 0xD25D78B2u, 0xAFA905B1u, 0xD041323Bu, 0xADB54F38u,
    0x2BA9C83Du, 0x565DB53Eu, 0x8712A241u, 0xFAE6DF42u, 0x7CFA5847u, 0x010E2544u,
    0x7EE612CEu, 0x03126FCDu, 0x850EE8C8u, 0xF8FA95CBu, 0x7ADE87DCu, 0x072AFADFu,
    0x81367DDAu, 0xFCC200D9u, 0x832A3753u, 0xFEDE4A50u, 0x78C2CD55u, 0x0536B056u,
    0x72AFADF8u, 0x0F5BD0FBu, 0x894757FEu, 0xF4B32AFDu, 0x8B5B1D77u, 0xF6AF6074u,
    0x70B3E771u, 0x0D479A72u, 0x8F638865u, 0xF297F566u, 0x748B7263u, 0x097F0F60u,
    0x769738EAu, 0x0B6345E9u, 0x8D7FC2ECu, 0xF08BBFEFu, 0x624DF9B0u, 0x1FB984B3u,
    0x99A503B6u, 0xE4517EB5u, 0x9BB9493Fu, 0xE64D343Cu, 0x6051B339u, 0x1DA5CE3Au,
    0x9F81DC2Du, 0xE275A12Eu, 0x6469262Bu, 0x199D5B28u, 0x66756CA2u, 0x1B8111A1u,
    0x9D9D96A4u, 0xE069EBA7u, 0x97F0F609u, 0xEA048B0Au, 0x6C180C0Fu, 0x11EC710Cu,
    0x6E044686u, 0x13F03B85u, 0x95ECBC80u, 0xE818C183u, 0x6A3CD394u, 0x17C8AE97u,
    0x91D42992u, 0xEC205491u, 0x93C8631Bu, 0xEE3C1E18u, 0x6820991Du, 0x15D4E41Eu,
    0x43895120u, 0x3E7D2C23u, 0xB861AB26u, 0xC595D625u, 0xBA7DE1AFu, 0xC7899CACu,
    0x41951BA9u, 0x3C6166AAu, 0xBE4574BDu, 0xC3B109BEu, 0x45AD8EBBu, 0x3859F3B8u,
    0x47B1C432u, 0x3A45B931u, 0xBC593E34u, 0xC1AD4337u, 0xB6345E99u, 0xCBC0239Au,
    0x4DDCA49Fu, 0x3028D99Cu, 0x4FC0EE16u, 0x32349315u, 0xB4281410u, 0xC9DC6913u,
    0x4BF87B04u, 0x360C0607u, 0xB0108102u, 0xCDE4FC01u, 0xB20CCB8Bu, 0xCFF8B688u,
    0x49E4318Du, 0x34104C8Eu, 0xA6D60AD1u, 0xDB2277D2u, 0x5D3EF0D7u, 0x20CA8DD4u,
    0x5F22BA5Eu, 0x22D6C75Du, 0xA4CA4058u, 0xD93E3D5Bu, 0x5B1A2F4Cu, 0x26EE524Fu,
    0xA0F2D54Au, 0xDD06A849u, 0xA2EE9FC3u, 0xDF1AE2C0u, 0x590665C5u, 0x24F218C6u,
    0x536B0568u, 0x2E9F786Bu, 0xA883FF6Eu, 0xD577826Du, 0xAA9FB5E7u, 0xD76BC8E4u,
    0x51774FE1u, 0x2C8332E2u, 0xAEA720F5u, 0xD3535DF6u, 0x554FDAF3u, 0x28BBA7F0u,
    0x5753907Au, 0x2AA7ED79u, 0xACBB6A7Cu, 0xD14F177Fu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class IslandWriter {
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
class TicketReader {
public:
    TicketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketMsgDense {
    int32_t state{};
    uint16_t mask{};
    float posX{};
    float pitch{};
    uint64_t score{};
    int32_t ammo{};
    uint8_t armor{};
};
inline void write(IslandWriter& w, const BucketMsgDense& s) {
    w.writeVarint(0xEC54);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
}
inline bool read(TicketReader& r, BucketMsgDense& s) {
    if (r.readVarint() != 0xEC54u) return false;
    s.state = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// TokenSinkStable: ring of formatted log records; oldest overwritten when full.
class TokenSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class ShardWriter {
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
class EntryReaderShared {
public:
    EntryReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ReplicaRecord {
    float posY{};
    float yaw{};
    uint64_t anim{};
    uint16_t state{};
    float velX{};
};
inline void write(ShardWriter& w, const ReplicaRecord& s) {
    w.writeVarint(0x0286);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
}
inline bool read(EntryReaderShared& r, ReplicaRecord& s) {
    if (r.readVarint() != 0x0286u) return false;
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// TileSinkOrdered: ring of formatted log records; oldest overwritten when full.
class TileSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorTableStable: reflected CRC table for polynomial 0x1FC293DF.
static const uint32_t kAnchorTableStable[256] = {
    0x00000000u, 0x0FA1C687u, 0x1F438D0Eu, 0x10E24B89u, 0x01023DA3u, 0x0EA3FB24u,
    0x1E41B0ADu, 0x11E0762Au, 0x02047B46u, 0x0DA5BDC1u, 0x1D47F648u, 0x12E630CFu,
    0x030646E5u, 0x0CA78062u, 0x1C45CBEBu, 0x13E40D6Cu, 0x0408F68Cu, 0x0BA9300Bu,
    0x1B4B7B82u, 0x14EABD05u, 0x050ACB2Fu, 0x0AAB0DA8u, 0x1A494621u, 0x15E880A6u,
    0x060C8DCAu, 0x09AD4B4Du, 0x194F00C4u, 0x16EEC643u, 0x070EB069u, 0x08AF76EEu,
    0x184D3D67u, 0x17ECFBE0u, 0x0811ED18u, 0x07B02B9Fu, 0x17526016u, 0x18F3A691u,
    0x0913D0BBu, 0x06B2163Cu, 0x16505DB5u, 0x19F19B32u, 0x0A15965Eu, 0x05B450D9u,
    0x15561B50u, 0x1AF7DDD7u, 0x0B17ABFDu, 0x04B66D7Au, 0x145426F3u, 0x1BF5E074u,
    0x0C191B94u, 0x03B8DD13u, 0x135A969Au, 0x1CFB501Du, 0x0D1B2637u, 0x02BAE0B0u,
    0x1258AB39u, 0x1DF96DBEu, 0x0E1D60D2u, 0x01BCA655u, 0x115EEDDCu, 0x1EFF2B5Bu,
    0x0F1F5D71u, 0x00BE9BF6u, 0x105CD07Fu, 0x1FFD16F8u, 0x1023DA30u, 0x1F821CB7u,
    0x0F60573Eu, 0x00C191B9u, 0x1121E793u, 0x1E802114u, 0x0E626A9Du, 0x01C3AC1Au,
    0x1227A176u, 0x1D8667F1u, 0x0D642C78u, 0x02C5EAFFu, 0x13259CD5u, 0x1C845A52u,
    0x0C6611DBu, 0x03C7D75Cu, 0x142B2CBCu, 0x1B8AEA3Bu, 0x0B68A1B2u, 0x04C96735u,
    0x1529111Fu, 0x1A88D798u, 0x0A6A9C11u, 0x05CB5A96u, 0x162F57FAu, 0x198E917Du,
    0x096CDAF4u, 0x06CD1C73u, 0x172D6A59u, 0x188CACDEu, 0x086EE757u, 0x07CF21D0u,
    0x18323728u, 0x1793F1AFu, 0x0771BA26u, 0x08D07CA1u, 0x19300A8Bu, 0x1691CC0Cu,
    0x06738785u, 0x09D24102u, 0x1A364C6Eu, 0x15978AE9u, 0x0575C160u, 0x0AD407E7u,
    0x1B3471CDu, 0x1495B74Au, 0x0477FCC3u, 0x0BD63A44u, 0x1C3AC1A4u, 0x139B0723u,
    0x03794CAAu, 0x0CD88A2Du, 0x1D38FC07u, 0x12993A80u, 0x027B7109u, 0x0DDAB78Eu,
    0x1E3EBAE2u, 0x119F7C65u, 0x017D37ECu, 0x0EDCF16Bu, 0x1F3C8741u, 0x109D41C6u,
    0x007F0A4Fu, 0x0FDECCC8u, 0x1FC293DFu, 0x10635558u, 0x00811ED1u, 0x0F20D856u,
    0x1EC0AE7Cu, 0x116168FBu, 0x01832372u, 0x0E22E5F5u, 0x1DC6E899u, 0x12672E1Eu,
    0x02856597u, 0x0D24A310u, 0x1CC4D53Au, 0x136513BDu, 0x03875834u, 0x0C269EB3u,
    0x1BCA6553u, 0x146BA3D4u, 0x0489E85Du, 0x0B282EDAu, 0x1AC858F0u, 0x15699E77u,
    0x058BD5FEu, 0x0A2A1379u, 0x19CE1E15u, 0x166FD892u, 0x068D931Bu, 0x092C559Cu,
    0x18CC23B6u, 0x176DE531u, 0x078FAEB8u, 0x082E683Fu, 0x17D37EC7u, 0x1872B840u,
    0x0890F3C9u, 0x0731354Eu, 0x16D14364u, 0x197085E3u, 0x0992CE6Au, 0x063308EDu,
    0x15D70581u, 0x1A76C306u, 0x0A94888Fu, 0x05354E08u, 0x14D53822u, 0x1B74FEA5u,
    0x0B96B52Cu, 0x043773ABu, 0x13DB884Bu, 0x1C7A4ECCu, 0x0C980545u, 0x0339C3C2u,
    0x12D9B5E8u, 0x1D78736Fu, 0x0D9A38E6u, 0x023BFE61u, 0x11DFF30Du, 0x1E7E358Au,
    0x0E9C7E03u, 0x013DB884u, 0x10DDCEAEu, 0x1F7C0829u, 0x0F9E43A0u, 0x003F8527u,
    0x0FE149EFu, 0x00408F68u, 0x10A2C4E1u, 0x1F030266u, 0x0EE3744Cu, 0x0142B2CBu,
    0x11A0F942u, 0x1E013FC5u, 0x0DE532A9u, 0x0244F42Eu, 0x12A6BFA7u, 0x1D077920u,
    0x0CE70F0Au, 0x0346C98Du, 0x13A48204u, 0x1C054483u, 0x0BE9BF63u, 0x044879E4u,
    0x14AA326Du, 0x1B0BF4EAu, 0x0AEB82C0u, 0x054A4447u, 0x15A80FCEu, 0x1A09C949u,
    0x09EDC425u, 0x064C02A2u, 0x16AE492Bu, 0x190F8FACu, 0x08EFF986u, 0x074E3F01u,
    0x17AC7488u, 0x180DB20Fu, 0x07F0A4F7u, 0x08516270u, 0x18B329F9u, 0x1712EF7Eu,
    0x06F29954u, 0x09535FD3u, 0x19B1145Au, 0x1610D2DDu, 0x05F4DFB1u, 0x0A551936u,
    0x1AB752BFu, 0x15169438u, 0x04F6E212u, 0x0B572495u, 0x1BB56F1Cu, 0x1414A99Bu,
    0x03F8527Bu, 0x0C5994FCu, 0x1CBBDF75u, 0x131A19F2u, 0x02FA6FD8u, 0x0D5BA95Fu,
    0x1DB9E2D6u, 0x12182451u, 0x01FC293Du, 0x0E5DEFBAu, 0x1EBFA433u, 0x111E62B4u,
    0x00FE149Eu, 0x0F5FD219u, 0x1FBD9990u, 0x101C5F17u,
};
inline uint32_t crcAnchorTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
