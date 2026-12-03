// src/net/schema/shard_queue_04fb.cpp
// ath engine 41.30-beta -- net/schema
#include <array>
#include <mutex>
#include <cmath>
#include <atomic>
#include <memory>
#include <cstdint>
#include <string>
#include <algorithm>
#include <cstddef>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_04fb = "41.30-beta";

class SpanWriter {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellState {
    float posY{};
    int32_t team{};
    uint32_t state{};
    float velZ{};
    uint16_t ping{};
};
inline void write(SpanWriter& w, const CellState& s) {
    w.writeVarint(0xFEF9);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(FenceReader& r, CellState& s) {
    if (r.readVarint() != 0xFEF9u) return false;
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.team = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.ping = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// GlyphTableStable: reflected CRC table for polynomial 0x33BB094D.
static const uint32_t kGlyphTableStable[256] = {
    0x00000000u, 0x18E9C6DBu, 0x31D38DB6u, 0x293A4B6Du, 0x04D109F7u, 0x1C38CF2Cu,
    0x35028441u, 0x2DEB429Au, 0x09A213EEu, 0x114BD535u, 0x38719E58u, 0x20985883u,
    0x0D731A19u, 0x159ADCC2u, 0x3CA097AFu, 0x24495174u, 0x134427DCu, 0x0BADE107u,
    0x2297AA6Au, 0x3A7E6CB1u, 0x17952E2Bu, 0x0F7CE8F0u, 0x2646A39Du, 0x3EAF6546u,
    0x1AE63432u, 0x020FF2E9u, 0x2B35B984u, 0x33DC7F5Fu, 0x1E373DC5u, 0x06DEFB1Eu,
    0x2FE4B073u, 0x370D76A8u, 0x26884FB8u, 0x3E618963u, 0x175BC20Eu, 0x0FB204D5u,
    0x2259464Fu, 0x3AB08094u, 0x138ACBF9u, 0x0B630D22u, 0x2F2A5C56u, 0x37C39A8Du,
    0x1EF9D1E0u, 0x0610173Bu, 0x2BFB55A1u, 0x3312937Au, 0x1A28D817u, 0x02C11ECCu,
    0x35CC6864u, 0x2D25AEBFu, 0x041FE5D2u, 0x1CF62309u, 0x311D6193u, 0x29F4A748u,
    0x00CEEC25u, 0x18272AFEu, 0x3C6E7B8Au, 0x2487BD51u, 0x0DBDF63Cu, 0x155430E7u,
    0x38BF727Du, 0x2056B4A6u, 0x096CFFCBu, 0x11853910u, 0x2A668DEBu, 0x328F4B30u,
    0x1BB5005Du, 0x035CC686u, 0x2EB7841Cu, 0x365E42C7u, 0x1F6409AAu, 0x078DCF71u,
    0x23C49E05u, 0x3B2D58DEu, 0x121713B3u, 0x0AFED568u, 0x271597F2u, 0x3FFC5129u,
    0x16C61A44u, 0x0E2FDC9Fu, 0x3922AA37u, 0x21CB6CECu, 0x08F12781u, 0x1018E15Au,
    0x3DF3A3C0u, 0x251A651Bu, 0x0C202E76u, 0x14C9E8ADu, 0x3080B9D9u, 0x28697F02u,
    0x0153346Fu, 0x19BAF2B4u, 0x3451B02Eu, 0x2CB876F5u, 0x05823D98u, 0x1D6BFB43u,
    0x0CEEC253u, 0x14070488u, 0x3D3D4FE5u, 0x25D4893Eu, 0x083FCBA4u, 0x10D60D7Fu,
    0x39EC4612u, 0x210580C9u, 0x054CD1BDu, 0x1DA51766u, 0x349F5C0Bu, 0x2C769AD0u,
    0x019DD84Au, 0x19741E91u, 0x304E55FCu, 0x28A79327u, 0x1FAAE58Fu, 0x07432354u,
    0x2E796839u, 0x3690AEE2u, 0x1B7BEC78u, 0x03922AA3u, 0x2AA861CEu, 0x3241A715u,
    0x1608F661u, 0x0EE130BAu, 0x27DB7BD7u, 0x3F32BD0Cu, 0x12D9FF96u, 0x0A30394Du,
    0x230A7220u, 0x3BE3B4FBu, 0x33BB094Du, 0x2B52CF96u, 0x026884FBu, 0x1A814220u,
    0x376A00BAu, 0x2F83C661u, 0x06B98D0Cu, 0x1E504BD7u, 0x3A191AA3u, 0x22F0DC78u,
    0x0BCA9715u, 0x132351CEu, 0x3EC81354u, 0x2621D58Fu, 0x0F1B9EE2u, 0x17F25839u,
    0x20FF2E91u, 0x3816E84Au, 0x112CA327u, 0x09C565FCu, 0x242E2766u, 0x3CC7E1BDu,
    0x15FDAAD0u, 0x0D146C0Bu, 0x295D3D7Fu, 0x31B4FBA4u, 0x188EB0C9u, 0x00677612u,
    0x2D8C3488u, 0x3565F253u, 0x1C5FB93Eu, 0x04B67FE5u, 0x153346F5u, 0x0DDA802Eu,
    0x24E0CB43u, 0x3C090D98u, 0x11E24F02u, 0x090B89D9u, 0x2031C2B4u, 0x38D8046Fu,
    0x1C91551Bu, 0x047893C0u, 0x2D42D8ADu, 0x35AB1E76u, 0x18405CECu, 0x00A99A37u,
    0x2993D15Au, 0x317A1781u, 0x06776129u, 0x1E9EA7F2u, 0x37A4EC9Fu, 0x2F4D2A44u,
    0x02A668DEu, 0x1A4FAE05u, 0x3375E568u, 0x2B9C23B3u, 0x0FD572C7u, 0x173CB41Cu,
    0x3E06FF71u, 0x26EF39AAu, 0x0B047B30u, 0x13EDBDEBu, 0x3AD7F686u, 0x223E305Du,
    0x19DD84A6u, 0x0134427Du, 0x280E0910u, 0x30E7CFCBu, 0x1D0C8D51u, 0x05E54B8Au,
    0x2CDF00E7u, 0x3436C63Cu, 0x107F9748u, 0x08965193u, 0x21AC1AFEu, 0x3945DC25u,
    0x14AE9EBFu, 0x0C475864u, 0x257D1309u, 0x3D94D5D2u, 0x0A99A37Au, 0x127065A1u,
    0x3B4A2ECCu, 0x23A3E817u, 0x0E48AA8Du, 0x16A16C56u, 0x3F9B273Bu, 0x2772E1E0u,
    0x033BB094u, 0x1BD2764Fu, 0x32E83D22u, 0x2A01FBF9u, 0x07EAB963u, 0x1F037FB8u,
    0x363934D5u, 0x2ED0F20Eu, 0x3F55CB1Eu, 0x27BC0DC5u, 0x0E8646A8u, 0x166F8073u,
    0x3B84C2E9u, 0x236D0432u, 0x0A574F5Fu, 0x12BE8984u, 0x36F7D8F0u, 0x2E1E1E2Bu,
    0x07245546u, 0x1FCD939Du, 0x3226D107u, 0x2ACF17DCu, 0x03F55CB1u, 0x1B1C9A6Au,
    0x2C11ECC2u, 0x34F82A19u, 0x1DC26174u, 0x052BA7AFu, 0x28C0E535u, 0x302923EEu,
    0x19136883u, 0x01FAAE58u, 0x25B3FF2Cu, 0x3D5A39F7u, 0x1460729Au, 0x0C89B441u,
    0x2162F6DBu, 0x398B3000u, 0x10B17B6Du, 0x0858BDB6u,
};
inline uint32_t crcGlyphTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
