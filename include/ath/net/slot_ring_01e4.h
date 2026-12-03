// include/ath/net/slot_ring_01e4.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <memory>
#include <utility>
#include <mutex>
#include <vector>
#include <cmath>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_01e4 = "41.30-beta";

class FrameWriter {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanRecord {
    int32_t stance{};
    uint32_t armor{};
    uint8_t state{};
    float velY{};
    uint16_t mask{};
    uint8_t health{};
    uint64_t flags{};
    float pitch{};
    int32_t score{};
};
inline void write(FrameWriter& w, const SpanRecord& s) {
    w.writeVarint(0x03D1);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(GlyphReader& r, SpanRecord& s) {
    if (r.readVarint() != 0x03D1u) return false;
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.mask = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// TokenTable: reflected CRC table for polynomial 0xC923DC03.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0xBAB2BC8Au, 0xE722C113u, 0x5D907D99u, 0x5C023A21u, 0xE6B086ABu,
    0xBB20FB32u, 0x019247B8u, 0xB8047442u, 0x02B6C8C8u, 0x5F26B551u, 0xE59409DBu,
    0xE4064E63u, 0x5EB4F2E9u, 0x03248F70u, 0xB99633FAu, 0xE24F5083u, 0x58FDEC09u,
    0x056D9190u, 0xBFDF2D1Au, 0xBE4D6AA2u, 0x04FFD628u, 0x596FABB1u, 0xE3DD173Bu,
    0x5A4B24C1u, 0xE0F9984Bu, 0xBD69E5D2u, 0x07DB5958u, 0x06491EE0u, 0xBCFBA26Au,
    0xE16BDFF3u, 0x5BD96379u, 0x56D91901u, 0xEC6BA58Bu, 0xB1FBD812u, 0x0B496498u,
    0x0ADB2320u, 0xB0699FAAu, 0xEDF9E233u, 0x574B5EB9u, 0xEEDD6D43u, 0x546FD1C9u,
    0x09FFAC50u, 0xB34D10DAu, 0xB2DF5762u, 0x086DEBE8u, 0x55FD9671u, 0xEF4F2AFBu,
    0xB4964982u, 0x0E24F508u, 0x53B48891u, 0xE906341Bu, 0xE89473A3u, 0x5226CF29u,
    0x0FB6B2B0u, 0xB5040E3Au, 0x0C923DC0u, 0xB620814Au, 0xEBB0FCD3u, 0x51024059u,
    0x509007E1u, 0xEA22BB6Bu, 0xB7B2C6F2u, 0x0D007A78u, 0xADB23202u, 0x17008E88u,
    0x4A90F311u, 0xF0224F9Bu, 0xF1B00823u, 0x4B02B4A9u, 0x1692C930u, 0xAC2075BAu,
    0x15B64640u, 0xAF04FACAu, 0xF2948753u, 0x48263BD9u, 0x49B47C61u, 0xF306C0EBu,
    0xAE96BD72u, 0x142401F8u, 0x4FFD6281u, 0xF54FDE0Bu, 0xA8DFA392u, 0x126D1F18u,
    0x13FF58A0u, 0xA94DE42Au, 0xF4DD99B3u, 0x4E6F2539u, 0xF7F916C3u, 0x4D4BAA49u,
    0x10DBD7D0u, 0xAA696B5Au, 0xABFB2CE2u, 0x11499068u, 0x4CD9EDF1u, 0xF66B517Bu,
    0xFB6B2B03u, 0x41D99789u, 0x1C49EA10u, 0xA6FB569Au, 0xA7691122u, 0x1DDBADA8u,
    0x404BD031u, 0xFAF96CBBu, 0x436F5F41u, 0xF9DDE3CBu, 0xA44D9E52u, 0x1EFF22D8u,
    0x1F6D6560u, 0xA5DFD9EAu, 0xF84FA473u, 0x42FD18F9u, 0x19247B80u, 0xA396C70Au,
    0xFE06BA93u, 0x44B40619u, 0x452641A1u, 0xFF94FD2Bu, 0xA20480B2u, 0x18B63C38u,
    0xA1200FC2u, 0x1B92B348u, 0x4602CED1u, 0xFCB0725Bu, 0xFD2235E3u, 0x47908969u,
    0x1A00F4F0u, 0xA0B2487Au, 0xC923DC03u, 0x73916089u, 0x2E011D10u, 0x94B3A19Au,
    0x9521E622u, 0x2F935AA8u, 0x72032731u, 0xC8B19BBBu, 0x7127A841u, 0xCB9514CBu,
    0x96056952u, 0x2CB7D5D8u, 0x2D259260u, 0x97972EEAu, 0xCA075373u, 0x70B5EFF9u,
    0x2B6C8C80u, 0x91DE300Au, 0xCC4E4D93u, 0x76FCF119u, 0x776EB6A1u, 0xCDDC0A2Bu,
    0x904C77B2u, 0x2AFECB38u, 0x9368F8C2u, 0x29DA4448u, 0x744A39D1u, 0xCEF8855Bu,
    0xCF6AC2E3u, 0x75D87E69u, 0x284803F0u, 0x92FABF7Au, 0x9FFAC502u, 0x25487988u,
    0x78D80411u, 0xC26AB89Bu, 0xC3F8FF23u, 0x794A43A9u, 0x24DA3E30u, 0x9E6882BAu,
    0x27FEB140u, 0x9D4C0DCAu, 0xC0DC7053u, 0x7A6ECCD9u, 0x7BFC8B61u, 0xC14E37EBu,
    0x9CDE4A72u, 0x266CF6F8u, 0x7DB59581u, 0xC707290Bu, 0x9A975492u, 0x2025E818u,
    0x21B7AFA0u, 0x9B05132Au, 0xC6956EB3u, 0x7C27D239u, 0xC5B1E1C3u, 0x7F035D49u,
    0x229320D0u, 0x98219C5Au, 0x99B3DBE2u, 0x23016768u, 0x7E911AF1u, 0xC423A67Bu,
    0x6491EE01u, 0xDE23528Bu, 0x83B32F12u, 0x39019398u, 0x3893D420u, 0x822168AAu,
    0xDFB11533u, 0x6503A9B9u, 0xDC959A43u, 0x662726C9u, 0x3BB75B50u, 0x8105E7DAu,
    0x8097A062u, 0x3A251CE8u, 0x67B56171u, 0xDD07DDFBu, 0x86DEBE82u, 0x3C6C0208u,
    0x61FC7F91u, 0xDB4EC31Bu, 0xDADC84A3u, 0x606E3829u, 0x3DFE45B0u, 0x874CF93Au,
    0x3EDACAC0u, 0x8468764Au, 0xD9F80BD3u, 0x634AB759u, 0x62D8F0E1u, 0xD86A4C6Bu,
    0x85FA31F2u, 0x3F488D78u, 0x3248F700u, 0x88FA4B8Au, 0xD56A3613u, 0x6FD88A99u,
    0x6E4ACD21u, 0xD4F871ABu, 0x89680C32u, 0x33DAB0B8u, 0x8A4C8342u, 0x30FE3FC8u,
    0x6D6E4251u, 0xD7DCFEDBu, 0xD64EB963u, 0x6CFC05E9u, 0x316C7870u, 0x8BDEC4FAu,
    0xD007A783u, 0x6AB51B09u, 0x37256690u, 0x8D97DA1Au, 0x8C059DA2u, 0x36B72128u,
    0x6B275CB1u, 0xD195E03Bu, 0x6803D3C1u, 0xD2B16F4Bu, 0x8F2112D2u, 0x3593AE58u,
    0x3401E9E0u, 0x8EB3556Au, 0xD32328F3u, 0x69919479u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct FenceActor {
    uint16_t flags{};
    uint8_t ammo{};
    uint64_t tick{};
    int32_t lod{};
    uint32_t anim{};
};
class CellBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, CellBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
    }
    w.flush();
    return changed;
}

// RegionActorShared: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionActorShared {
    uint16_t ping{};
    int32_t score{};
    uint64_t anim{};
    uint64_t lod{};
    uint8_t health{};
    int32_t team{};
};
class ChunkBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorShared(const RegionActorShared* base, const RegionActorShared* cur, size_t count, ChunkBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].team != base[i].team) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].team), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
