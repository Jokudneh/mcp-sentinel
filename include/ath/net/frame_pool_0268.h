// include/ath/net/frame_pool_0268.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstring>
#include <algorithm>
#include <vector>
#include <cmath>
#include <thread>
#include <cstdlib>
#include <memory>
#include <new>
#include "ath/core/batch_scheduler_0963.h"

namespace ath::net {

static constexpr const char* kBuild_0268 = "41.30-beta";

// EpochTableLinear: reflected CRC table for polynomial 0xD1FAB14D.
static const uint32_t kEpochTableLinear[256] = {
    0x00000000u, 0x6C96928Bu, 0xD92D2516u, 0xB5BBB79Du, 0x11AF28B7u, 0x7D39BA3Cu,
    0xC8820DA1u, 0xA4149F2Au, 0x235E516Eu, 0x4FC8C3E5u, 0xFA737478u, 0x96E5E6F3u,
    0x32F179D9u, 0x5E67EB52u, 0xEBDC5CCFu, 0x874ACE44u, 0x46BCA2DCu, 0x2A2A3057u,
    0x9F9187CAu, 0xF3071541u, 0x57138A6Bu, 0x3B8518E0u, 0x8E3EAF7Du, 0xE2A83DF6u,
    0x65E2F3B2u, 0x09746139u, 0xBCCFD6A4u, 0xD059442Fu, 0x744DDB05u, 0x18DB498Eu,
    0xAD60FE13u, 0xC1F66C98u, 0x8D7945B8u, 0xE1EFD733u, 0x545460AEu, 0x38C2F225u,
    0x9CD66D0Fu, 0xF040FF84u, 0x45FB4819u, 0x296DDA92u, 0xAE2714D6u, 0xC2B1865Du,
    0x770A31C0u, 0x1B9CA34Bu, 0xBF883C61u, 0xD31EAEEAu, 0x66A51977u, 0x0A338BFCu,
    0xCBC5E764u, 0xA75375EFu, 0x12E8C272u, 0x7E7E50F9u, 0xDA6ACFD3u, 0xB6FC5D58u,
    0x0347EAC5u, 0x6FD1784Eu, 0xE89BB60Au, 0x840D2481u, 0x31B6931Cu, 0x5D200197u,
    0xF9349EBDu, 0x95A20C36u, 0x2019BBABu, 0x4C8F2920u, 0xB907E9EBu, 0xD5917B60u,
    0x602ACCFDu, 0x0CBC5E76u, 0xA8A8C15Cu, 0xC43E53D7u, 0x7185E44Au, 0x1D1376C1u,
    0x9A59B885u, 0xF6CF2A0Eu, 0x43749D93u, 0x2FE20F18u, 0x8BF69032u, 0xE76002B9u,
    0x52DBB524u, 0x3E4D27AFu, 0xFFBB4B37u, 0x932DD9BCu, 0x26966E21u, 0x4A00FCAAu,
    0xEE146380u, 0x8282F10Bu, 0x37394696u, 0x5BAFD41Du, 0xDCE51A59u, 0xB07388D2u,
    0x05C83F4Fu, 0x695EADC4u, 0xCD4A32EEu, 0xA1DCA065u, 0x146717F8u, 0x78F18573u,
    0x347EAC53u, 0x58E83ED8u, 0xED538945u, 0x81C51BCEu, 0x25D184E4u, 0x4947166Fu,
    0xFCFCA1F2u, 0x906A3379u, 0x1720FD3Du, 0x7BB66FB6u, 0xCE0DD82Bu, 0xA29B4AA0u,
    0x068FD58Au, 0x6A194701u, 0xDFA2F09Cu, 0xB3346217u, 0x72C20E8Fu, 0x1E549C04u,
    0xABEF2B99u, 0xC779B912u, 0x636D2638u, 0x0FFBB4B3u, 0xBA40032Eu, 0xD6D691A5u,
    0x519C5FE1u, 0x3D0ACD6Au, 0x88B17AF7u, 0xE427E87Cu, 0x40337756u, 0x2CA5E5DDu,
    0x991E5240u, 0xF588C0CBu, 0xD1FAB14Du, 0xBD6C23C6u, 0x08D7945Bu, 0x644106D0u,
    0xC05599FAu, 0xACC30B71u, 0x1978BCECu, 0x75EE2E67u, 0xF2A4E023u, 0x9E3272A8u,
    0x2B89C535u, 0x471F57BEu, 0xE30BC894u, 0x8F9D5A1Fu, 0x3A26ED82u, 0x56B07F09u,
    0x97461391u, 0xFBD0811Au, 0x4E6B3687u, 0x22FDA40Cu, 0x86E93B26u, 0xEA7FA9ADu,
    0x5FC41E30u, 0x33528CBBu, 0xB41842FFu, 0xD88ED074u, 0x6D3567E9u, 0x01A3F562u,
    0xA5B76A48u, 0xC921F8C3u, 0x7C9A4F5Eu, 0x100CDDD5u, 0x5C83F4F5u, 0x3015667Eu,
    0x85AED1E3u, 0xE9384368u, 0x4D2CDC42u, 0x21BA4EC9u, 0x9401F954u, 0xF8976BDFu,
    0x7FDDA59Bu, 0x134B3710u, 0xA6F0808Du, 0xCA661206u, 0x6E728D2Cu, 0x02E41FA7u,
    0xB75FA83Au, 0xDBC93AB1u, 0x1A3F5629u, 0x76A9C4A2u, 0xC312733Fu, 0xAF84E1B4u,
    0x0B907E9Eu, 0x6706EC15u, 0xD2BD5B88u, 0xBE2BC903u, 0x39610747u, 0x55F795CCu,
    0xE04C2251u, 0x8CDAB0DAu, 0x28CE2FF0u, 0x4458BD7Bu, 0xF1E30AE6u, 0x9D75986Du,
    0x68FD58A6u, 0x046BCA2Du, 0xB1D07DB0u, 0xDD46EF3Bu, 0x79527011u, 0x15C4E29Au,
    0xA07F5507u, 0xCCE9C78Cu, 0x4BA309C8u, 0x27359B43u, 0x928E2CDEu, 0xFE18BE55u,
    0x5A0C217Fu, 0x369AB3F4u, 0x83210469u, 0xEFB796E2u, 0x2E41FA7Au, 0x42D768F1u,
    0xF76CDF6Cu, 0x9BFA4DE7u, 0x3FEED2CDu, 0x53784046u, 0xE6C3F7DBu, 0x8A556550u,
    0x0D1FAB14u, 0x6189399Fu, 0xD4328E02u, 0xB8A41C89u, 0x1CB083A3u, 0x70261128u,
    0xC59DA6B5u, 0xA90B343Eu, 0xE5841D1Eu, 0x89128F95u, 0x3CA93808u, 0x503FAA83u,
    0xF42B35A9u, 0x98BDA722u, 0x2D0610BFu, 0x41908234u, 0xC6DA4C70u, 0xAA4CDEFBu,
    0x1FF76966u, 0x7361FBEDu, 0xD77564C7u, 0xBBE3F64Cu, 0x0E5841D1u, 0x62CED35Au,
    0xA338BFC2u, 0xCFAE2D49u, 0x7A159AD4u, 0x1683085Fu, 0xB2979775u, 0xDE0105FEu,
    0x6BBAB263u, 0x072C20E8u, 0x8066EEACu, 0xECF07C27u, 0x594BCBBAu, 0x35DD5931u,
    0x91C9C61Bu, 0xFD5F5490u, 0x48E4E30Du, 0x24727186u,
};
inline uint32_t crcEpochTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class FrameWriterLinear {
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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorMsgLite {
    uint8_t score{};
    uint8_t tick{};
    uint16_t anim{};
    int32_t seq{};
    float posY{};
    uint8_t state{};
    float yaw{};
    uint16_t health{};
};
inline void write(FrameWriterLinear& w, const AnchorMsgLite& s) {
    w.writeVarint(0x331B);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
}
inline bool read(InputReader& r, AnchorMsgLite& s) {
    if (r.readVarint() != 0x331Bu) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.health = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
