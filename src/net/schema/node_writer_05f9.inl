// src/net/schema/node_writer_05f9.inl
// ath engine 41.30-beta -- net/schema
#include <mutex>
#include <atomic>
#include <vector>
#include <cstring>
#include <functional>
#include <cstdlib>
#include "ath/net/bone_set_05fc.h"
#include "ath/core/epoch_mixer_0ae9.h"

namespace ath::net {

static constexpr const char* kBuild_05f9 = "41.30-beta";

class SocketWriterMt {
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
class VoiceReader {
public:
    VoiceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneState {
    uint64_t stance{};
    float velY{};
    uint16_t seq{};
    float yaw{};
    float posX{};
};
inline void write(SocketWriterMt& w, const LaneState& s) {
    w.writeVarint(0x55AF);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
}
inline bool read(VoiceReader& r, LaneState& s) {
    if (r.readVarint() != 0x55AFu) return false;
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// EpochTableSparse: reflected CRC table for polynomial 0x644AC7CD.
static const uint32_t kEpochTableSparse[256] = {
    0x00000000u, 0x305E8B48u, 0x60BD1690u, 0x50E39DD8u, 0x09EFA2BBu, 0x39B129F3u,
    0x6952B42Bu, 0x590C3F63u, 0x13DF4576u, 0x2381CE3Eu, 0x736253E6u, 0x433CD8AEu,
    0x1A30E7CDu, 0x2A6E6C85u, 0x7A8DF15Du, 0x4AD37A15u, 0x27BE8AECu, 0x17E001A4u,
    0x47039C7Cu, 0x775D1734u, 0x2E512857u, 0x1E0FA31Fu, 0x4EEC3EC7u, 0x7EB2B58Fu,
    0x3461CF9Au, 0x043F44D2u, 0x54DCD90Au, 0x64825242u, 0x3D8E6D21u, 0x0DD0E669u,
    0x5D337BB1u, 0x6D6DF0F9u, 0x4F7D15D8u, 0x7F239E90u, 0x2FC00348u, 0x1F9E8800u,
    0x4692B763u, 0x76CC3C2Bu, 0x262FA1F3u, 0x16712ABBu, 0x5CA250AEu, 0x6CFCDBE6u,
    0x3C1F463Eu, 0x0C41CD76u, 0x554DF215u, 0x6513795Du, 0x35F0E485u, 0x05AE6FCDu,
    0x68C39F34u, 0x589D147Cu, 0x087E89A4u, 0x382002ECu, 0x612C3D8Fu, 0x5172B6C7u,
    0x01912B1Fu, 0x31CFA057u, 0x7B1CDA42u, 0x4B42510Au, 0x1BA1CCD2u, 0x2BFF479Au,
    0x72F378F9u, 0x42ADF3B1u, 0x124E6E69u, 0x2210E521u, 0x566FA42Bu, 0x66312F63u,
    0x36D2B2BBu, 0x068C39F3u, 0x5F800690u, 0x6FDE8DD8u, 0x3F3D1000u, 0x0F639B48u,
    0x45B0E15Du, 0x75EE6A15u, 0x250DF7CDu, 0x15537C85u, 0x4C5F43E6u, 0x7C01C8AEu,
    0x2CE25576u, 0x1CBCDE3Eu, 0x71D12EC7u, 0x418FA58Fu, 0x116C3857u, 0x2132B31Fu,
    0x783E8C7Cu, 0x48600734u, 0x18839AECu, 0x28DD11A4u, 0x620E6BB1u, 0x5250E0F9u,
    0x02B37D21u, 0x32EDF669u, 0x6BE1C90Au, 0x5BBF4242u, 0x0B5CDF9Au, 0x3B0254D2u,
    0x1912B1F3u, 0x294C3ABBu, 0x79AFA763u, 0x49F12C2Bu, 0x10FD1348u, 0x20A39800u,
    0x704005D8u, 0x401E8E90u, 0x0ACDF485u, 0x3A937FCDu, 0x6A70E215u, 0x5A2E695Du,
    0x0322563Eu, 0x337CDD76u, 0x639F40AEu, 0x53C1CBE6u, 0x3EAC3B1Fu, 0x0EF2B057u,
    0x5E112D8Fu, 0x6E4FA6C7u, 0x374399A4u, 0x071D12ECu, 0x57FE8F34u, 0x67A0047Cu,
    0x2D737E69u, 0x1D2DF521u, 0x4DCE68F9u, 0x7D90E3B1u, 0x249CDCD2u, 0x14C2579Au,
    0x4421CA42u, 0x747F410Au, 0x644AC7CDu, 0x54144C85u, 0x04F7D15Du, 0x34A95A15u,
    0x6DA56576u, 0x5DFBEE3Eu, 0x0D1873E6u, 0x3D46F8AEu, 0x779582BBu, 0x47CB09F3u,
    0x1728942Bu, 0x27761F63u, 0x7E7A2000u, 0x4E24AB48u, 0x1EC73690u, 0x2E99BDD8u,
    0x43F44D21u, 0x73AAC669u, 0x23495BB1u, 0x1317D0F9u, 0x4A1BEF9Au, 0x7A4564D2u,
    0x2AA6F90Au, 0x1AF87242u, 0x502B0857u, 0x6075831Fu, 0x30961EC7u, 0x00C8958Fu,
    0x59C4AAECu, 0x699A21A4u, 0x3979BC7Cu, 0x09273734u, 0x2B37D215u, 0x1B69595Du,
    0x4B8AC485u, 0x7BD44FCDu, 0x22D870AEu, 0x1286FBE6u, 0x4265663Eu, 0x723BED76u,
    0x38E89763u, 0x08B61C2Bu, 0x585581F3u, 0x680B0ABBu, 0x310735D8u, 0x0159BE90u,
    0x51BA2348u, 0x61E4A800u, 0x0C8958F9u, 0x3CD7D3B1u, 0x6C344E69u, 0x5C6AC521u,
    0x0566FA42u, 0x3538710Au, 0x65DBECD2u, 0x5585679Au, 0x1F561D8Fu, 0x2F0896C7u,
    0x7FEB0B1Fu, 0x4FB58057u, 0x16B9BF34u, 0x26E7347Cu, 0x7604A9A4u, 0x465A22ECu,
    0x322563E6u, 0x027BE8AEu, 0x52987576u, 0x62C6FE3Eu, 0x3BCAC15Du, 0x0B944A15u,
    0x5B77D7CDu, 0x6B295C85u, 0x21FA2690u, 0x11A4ADD8u, 0x41473000u, 0x7119BB48u,
    0x2815842Bu, 0x184B0F63u, 0x48A892BBu, 0x78F619F3u, 0x159BE90Au, 0x25C56242u,
    0x7526FF9Au, 0x457874D2u, 0x1C744BB1u, 0x2C2AC0F9u, 0x7CC95D21u, 0x4C97D669u,
    0x0644AC7Cu, 0x361A2734u, 0x66F9BAECu, 0x56A731A4u, 0x0FAB0EC7u, 0x3FF5858Fu,
    0x6F161857u, 0x5F48931Fu, 0x7D58763Eu, 0x4D06FD76u, 0x1DE560AEu, 0x2DBBEBE6u,
    0x74B7D485u, 0x44E95FCDu, 0x140AC215u, 0x2454495Du, 0x6E873348u, 0x5ED9B800u,
    0x0E3A25D8u, 0x3E64AE90u, 0x676891F3u, 0x57361ABBu, 0x07D58763u, 0x378B0C2Bu,
    0x5AE6FCD2u, 0x6AB8779Au, 0x3A5BEA42u, 0x0A05610Au, 0x53095E69u, 0x6357D521u,
    0x33B448F9u, 0x03EAC3B1u, 0x4939B9A4u, 0x796732ECu, 0x2984AF34u, 0x19DA247Cu,
    0x40D61B1Fu, 0x70889057u, 0x206B0D8Fu, 0x103586C7u,
};
inline uint32_t crcEpochTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
