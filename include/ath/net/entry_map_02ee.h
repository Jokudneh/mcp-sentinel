// include/ath/net/entry_map_02ee.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstddef>
#include <string>
#include <functional>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include "ath/core/span_planner_073e.h"

namespace ath::net {

static constexpr const char* kBuild_02ee = "41.30-beta";

// IslandTablePacked: reflected CRC table for polynomial 0x37B0E0B3.
static const uint32_t kIslandTablePacked[256] = {
    0x00000000u, 0x08D08872u, 0x11A110E4u, 0x19719896u, 0x234221C8u, 0x2B92A9BAu,
    0x32E3312Cu, 0x3A33B95Eu, 0x29E582F7u, 0x21350A85u, 0x38449213u, 0x30941A61u,
    0x0AA7A33Fu, 0x02772B4Du, 0x1B06B3DBu, 0x13D63BA9u, 0x3CAAC489u, 0x347A4CFBu,
    0x2D0BD46Du, 0x25DB5C1Fu, 0x1FE8E541u, 0x17386D33u, 0x0E49F5A5u, 0x06997DD7u,
    0x154F467Eu, 0x1D9FCE0Cu, 0x04EE569Au, 0x0C3EDEE8u, 0x360D67B6u, 0x3EDDEFC4u,
    0x27AC7752u, 0x2F7CFF20u, 0x16344875u, 0x1EE4C007u, 0x07955891u, 0x0F45D0E3u,
    0x357669BDu, 0x3DA6E1CFu, 0x24D77959u, 0x2C07F12Bu, 0x3FD1CA82u, 0x370142F0u,
    0x2E70DA66u, 0x26A05214u, 0x1C93EB4Au, 0x14436338u, 0x0D32FBAEu, 0x05E273DCu,
    0x2A9E8CFCu, 0x224E048Eu, 0x3B3F9C18u, 0x33EF146Au, 0x09DCAD34u, 0x010C2546u,
    0x187DBDD0u, 0x10AD35A2u, 0x037B0E0Bu, 0x0BAB8679u, 0x12DA1EEFu, 0x1A0A969Du,
    0x20392FC3u, 0x28E9A7B1u, 0x31983F27u, 0x3948B755u, 0x2C6890EAu, 0x24B81898u,
    0x3DC9800Eu, 0x3519087Cu, 0x0F2AB122u, 0x07FA3950u, 0x1E8BA1C6u, 0x165B29B4u,
    0x058D121Du, 0x0D5D9A6Fu, 0x142C02F9u, 0x1CFC8A8Bu, 0x26CF33D5u, 0x2E1FBBA7u,
    0x376E2331u, 0x3FBEAB43u, 0x10C25463u, 0x1812DC11u, 0x01634487u, 0x09B3CCF5u,
    0x338075ABu, 0x3B50FDD9u, 0x2221654Fu, 0x2AF1ED3Du, 0x3927D694u, 0x31F75EE6u,
    0x2886C670u, 0x20564E02u, 0x1A65F75Cu, 0x12B57F2Eu, 0x0BC4E7B8u, 0x03146FCAu,
    0x3A5CD89Fu, 0x328C50EDu, 0x2BFDC87Bu, 0x232D4009u, 0x191EF957u, 0x11CE7125u,
    0x08BFE9B3u, 0x006F61C1u, 0x13B95A68u, 0x1B69D21Au, 0x02184A8Cu, 0x0AC8C2FEu,
    0x30FB7BA0u, 0x382BF3D2u, 0x215A6B44u, 0x298AE336u, 0x06F61C16u, 0x0E269464u,
    0x17570CF2u, 0x1F878480u, 0x25B43DDEu, 0x2D64B5ACu, 0x34152D3Au, 0x3CC5A548u,
    0x2F139EE1u, 0x27C31693u, 0x3EB28E05u, 0x36620677u, 0x0C51BF29u, 0x0481375Bu,
    0x1DF0AFCDu, 0x152027BFu, 0x37B0E0B3u, 0x3F6068C1u, 0x2611F057u, 0x2EC17825u,
    0x14F2C17Bu, 0x1C224909u, 0x0553D19Fu, 0x0D8359EDu, 0x1E556244u, 0x1685EA36u,
    0x0FF472A0u, 0x0724FAD2u, 0x3D17438Cu, 0x35C7CBFEu, 0x2CB65368u, 0x2466DB1Au,
    0x0B1A243Au, 0x03CAAC48u, 0x1ABB34DEu, 0x126BBCACu, 0x285805F2u, 0x20888D80u,
    0x39F91516u, 0x31299D64u, 0x22FFA6CDu, 0x2A2F2EBFu, 0x335EB629u, 0x3B8E3E5Bu,
    0x01BD8705u, 0x096D0F77u, 0x101C97E1u, 0x18CC1F93u, 0x2184A8C6u, 0x295420B4u,
    0x3025B822u, 0x38F53050u, 0x02C6890Eu, 0x0A16017Cu, 0x136799EAu, 0x1BB71198u,
    0x08612A31u, 0x00B1A243u, 0x19C03AD5u, 0x1110B2A7u, 0x2B230BF9u, 0x23F3838Bu,
    0x3A821B1Du, 0x3252936Fu, 0x1D2E6C4Fu, 0x15FEE43Du, 0x0C8F7CABu, 0x045FF4D9u,
    0x3E6C4D87u, 0x36BCC5F5u, 0x2FCD5D63u, 0x271DD511u, 0x34CBEEB8u, 0x3C1B66CAu,
    0x256AFE5Cu, 0x2DBA762Eu, 0x1789CF70u, 0x1F594702u, 0x0628DF94u, 0x0EF857E6u,
    0x1BD87059u, 0x1308F82Bu, 0x0A7960BDu, 0x02A9E8CFu, 0x389A5191u, 0x304AD9E3u,
    0x293B4175u, 0x21EBC907u, 0x323DF2AEu, 0x3AED7ADCu, 0x239CE24Au, 0x2B4C6A38u,
    0x117FD366u, 0x19AF5B14u, 0x00DEC382u, 0x080E4BF0u, 0x2772B4D0u, 0x2FA23CA2u,
    0x36D3A434u, 0x3E032C46u, 0x04309518u, 0x0CE01D6Au, 0x159185FCu, 0x1D410D8Eu,
    0x0E973627u, 0x0647BE55u, 0x1F3626C3u, 0x17E6AEB1u, 0x2DD517EFu, 0x25059F9Du,
    0x3C74070Bu, 0x34A48F79u, 0x0DEC382Cu, 0x053CB05Eu, 0x1C4D28C8u, 0x149DA0BAu,
    0x2EAE19E4u, 0x267E9196u, 0x3F0F0900u, 0x37DF8172u, 0x2409BADBu, 0x2CD932A9u,
    0x35A8AA3Fu, 0x3D78224Du, 0x074B9B13u, 0x0F9B1361u, 0x16EA8BF7u, 0x1E3A0385u,
    0x3146FCA5u, 0x399674D7u, 0x20E7EC41u, 0x28376433u, 0x1204DD6Du, 0x1AD4551Fu,
    0x03A5CD89u, 0x0B7545FBu, 0x18A37E52u, 0x1073F620u, 0x09026EB6u, 0x01D2E6C4u,
    0x3BE15F9Au, 0x3331D7E8u, 0x2A404F7Eu, 0x2290C70Cu,
};
inline uint32_t crcIslandTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class AnchorWriterLite {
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
class CellReader {
public:
    CellReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorRecord {
    float yaw{};
    uint64_t armor{};
    int32_t health{};
    uint64_t score{};
    uint32_t lod{};
    uint64_t seq{};
};
inline void write(AnchorWriterLite& w, const CursorRecord& s) {
    w.writeVarint(0x2294);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
}
inline bool read(CellReader& r, CursorRecord& s) {
    if (r.readVarint() != 0x2294u) return false;
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<int32_t>(r.readBits(16));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
