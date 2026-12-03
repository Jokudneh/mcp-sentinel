// src/net/schema/fence_pool_016a.inl
// ath engine 41.30-beta -- net/schema
#include <utility>
#include <cstdlib>
#include <condition_variable>
#include <new>
#include <thread>
#include <string>
#include <atomic>
#include <cstring>
#include <array>
#include "ath/audio/node_planner_02c2.h"

namespace ath::net {

static constexpr const char* kBuild_016a = "41.30-beta";

class FenceWriter {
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
class LayerReaderDense {
public:
    LayerReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceMsgDense {
    uint16_t anim{};
    float velX{};
    float velZ{};
    int32_t ping{};
    int32_t lod{};
    float posX{};
    uint64_t state{};
    uint16_t ammo{};
    uint16_t team{};
};
inline void write(FenceWriter& w, const VoiceMsgDense& s) {
    w.writeVarint(0x3B3B);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
}
inline bool read(LayerReaderDense& r, VoiceMsgDense& s) {
    if (r.readVarint() != 0x3B3Bu) return false;
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.lod = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

class BucketWriter {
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
class NodeReader {
public:
    NodeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneMsgShared {
    float posZ{};
    int32_t score{};
    uint64_t ping{};
    int32_t ammo{};
    float velX{};
    float velY{};
    uint8_t tick{};
    uint32_t weapon{};
    uint8_t mask{};
};
inline void write(BucketWriter& w, const BoneMsgShared& s) {
    w.writeVarint(0x3D47);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
}
inline bool read(NodeReader& r, BoneMsgShared& s) {
    if (r.readVarint() != 0x3D47u) return false;
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(16));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint32_t>(r.readBits(8));
    s.mask = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// SpanTable: reflected CRC table for polynomial 0x537A3A93.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x33D06B89u, 0x67A0D712u, 0x5470BC9Bu, 0x69B5DB03u, 0x5A65B08Au,
    0x0E150C11u, 0x3DC56798u, 0x759FC321u, 0x464FA8A8u, 0x123F1433u, 0x21EF7FBAu,
    0x1C2A1822u, 0x2FFA73ABu, 0x7B8ACF30u, 0x485AA4B9u, 0x4DCBF365u, 0x7E1B98ECu,
    0x2A6B2477u, 0x19BB4FFEu, 0x247E2866u, 0x17AE43EFu, 0x43DEFF74u, 0x700E94FDu,
    0x38543044u, 0x0B845BCDu, 0x5FF4E756u, 0x6C248CDFu, 0x51E1EB47u, 0x623180CEu,
    0x36413C55u, 0x059157DCu, 0x3D6393EDu, 0x0EB3F864u, 0x5AC344FFu, 0x69132F76u,
    0x54D648EEu, 0x67062367u, 0x33769FFCu, 0x00A6F475u, 0x48FC50CCu, 0x7B2C3B45u,
    0x2F5C87DEu, 0x1C8CEC57u, 0x21498BCFu, 0x1299E046u, 0x46E95CDDu, 0x75393754u,
    0x70A86088u, 0x43780B01u, 0x1708B79Au, 0x24D8DC13u, 0x191DBB8Bu, 0x2ACDD002u,
    0x7EBD6C99u, 0x4D6D0710u, 0x0537A3A9u, 0x36E7C820u, 0x629774BBu, 0x51471F32u,
    0x6C8278AAu, 0x5F521323u, 0x0B22AFB8u, 0x38F2C431u, 0x7AC727DAu, 0x49174C53u,
    0x1D67F0C8u, 0x2EB79B41u, 0x1372FCD9u, 0x20A29750u, 0x74D22BCBu, 0x47024042u,
    0x0F58E4FBu, 0x3C888F72u, 0x68F833E9u, 0x5B285860u, 0x66ED3FF8u, 0x553D5471u,
    0x014DE8EAu, 0x329D8363u, 0x370CD4BFu, 0x04DCBF36u, 0x50AC03ADu, 0x637C6824u,
    0x5EB90FBCu, 0x6D696435u, 0x3919D8AEu, 0x0AC9B327u, 0x4293179Eu, 0x71437C17u,
    0x2533C08Cu, 0x16E3AB05u, 0x2B26CC9Du, 0x18F6A714u, 0x4C861B8Fu, 0x7F567006u,
    0x47A4B437u, 0x7474DFBEu, 0x20046325u, 0x13D408ACu, 0x2E116F34u, 0x1DC104BDu,
    0x49B1B826u, 0x7A61D3AFu, 0x323B7716u, 0x01EB1C9Fu, 0x559BA004u, 0x664BCB8Du,
    0x5B8EAC15u, 0x685EC79Cu, 0x3C2E7B07u, 0x0FFE108Eu, 0x0A6F4752u, 0x39BF2CDBu,
    0x6DCF9040u, 0x5E1FFBC9u, 0x63DA9C51u, 0x500AF7D8u, 0x047A4B43u, 0x37AA20CAu,
    0x7FF08473u, 0x4C20EFFAu, 0x18505361u, 0x2B8038E8u, 0x16455F70u, 0x259534F9u,
    0x71E58862u, 0x4235E3EBu, 0x537A3A93u, 0x60AA511Au, 0x34DAED81u, 0x070A8608u,
    0x3ACFE190u, 0x091F8A19u, 0x5D6F3682u, 0x6EBF5D0Bu, 0x26E5F9B2u, 0x1535923Bu,
    0x41452EA0u, 0x72954529u, 0x4F5022B1u, 0x7C804938u, 0x28F0F5A3u, 0x1B209E2Au,
    0x1EB1C9F6u, 0x2D61A27Fu, 0x79111EE4u, 0x4AC1756Du, 0x770412F5u, 0x44D4797Cu,
    0x10A4C5E7u, 0x2374AE6Eu, 0x6B2E0AD7u, 0x58FE615Eu, 0x0C8EDDC5u, 0x3F5EB64Cu,
    0x029BD1D4u, 0x314BBA5Du, 0x653B06C6u, 0x56EB6D4Fu, 0x6E19A97Eu, 0x5DC9C2F7u,
    0x09B97E6Cu, 0x3A6915E5u, 0x07AC727Du, 0x347C19F4u, 0x600CA56Fu, 0x53DCCEE6u,
    0x1B866A5Fu, 0x285601D6u, 0x7C26BD4Du, 0x4FF6D6C4u, 0x7233B15Cu, 0x41E3DAD5u,
    0x1593664Eu, 0x26430DC7u, 0x23D25A1Bu, 0x10023192u, 0x44728D09u, 0x77A2E680u,
    0x4A678118u, 0x79B7EA91u, 0x2DC7560Au, 0x1E173D83u, 0x564D993Au, 0x659DF2B3u,
    0x31ED4E28u, 0x023D25A1u, 0x3FF84239u, 0x0C2829B0u, 0x5858952Bu, 0x6B88FEA2u,
    0x29BD1D49u, 0x1A6D76C0u, 0x4E1DCA5Bu, 0x7DCDA1D2u, 0x4008C64Au, 0x73D8ADC3u,
    0x27A81158u, 0x14787AD1u, 0x5C22DE68u, 0x6FF2B5E1u, 0x3B82097Au, 0x085262F3u,
    0x3597056Bu, 0x06476EE2u, 0x5237D279u, 0x61E7B9F0u, 0x6476EE2Cu, 0x57A685A5u,
    0x03D6393Eu, 0x300652B7u, 0x0DC3352Fu, 0x3E135EA6u, 0x6A63E23Du, 0x59B389B4u,
    0x11E92D0Du, 0x22394684u, 0x7649FA1Fu, 0x45999196u, 0x785CF60Eu, 0x4B8C9D87u,
    0x1FFC211Cu, 0x2C2C4A95u, 0x14DE8EA4u, 0x270EE52Du, 0x737E59B6u, 0x40AE323Fu,
    0x7D6B55A7u, 0x4EBB3E2Eu, 0x1ACB82B5u, 0x291BE93Cu, 0x61414D85u, 0x5291260Cu,
    0x06E19A97u, 0x3531F11Eu, 0x08F49686u, 0x3B24FD0Fu, 0x6F544194u, 0x5C842A1Du,
    0x59157DC1u, 0x6AC51648u, 0x3EB5AAD3u, 0x0D65C15Au, 0x30A0A6C2u, 0x0370CD4Bu,
    0x570071D0u, 0x64D01A59u, 0x2C8ABEE0u, 0x1F5AD569u, 0x4B2A69F2u, 0x78FA027Bu,
    0x453F65E3u, 0x76EF0E6Au, 0x229FB2F1u, 0x114FD978u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// LaneTable: reflected CRC table for polynomial 0xA05B564B.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x09C46E91u, 0x1388DD22u, 0x1A4CB3B3u, 0x2711BA44u, 0x2ED5D4D5u,
    0x34996766u, 0x3D5D09F7u, 0x4E237488u, 0x47E71A19u, 0x5DABA9AAu, 0x546FC73Bu,
    0x6932CECCu, 0x60F6A05Du, 0x7ABA13EEu, 0x737E7D7Fu, 0x9C46E910u, 0x95828781u,
    0x8FCE3432u, 0x860A5AA3u, 0xBB575354u, 0xB2933DC5u, 0xA8DF8E76u, 0xA11BE0E7u,
    0xD2659D98u, 0xDBA1F309u, 0xC1ED40BAu, 0xC8292E2Bu, 0xF57427DCu, 0xFCB0494Du,
    0xE6FCFAFEu, 0xEF38946Fu, 0x783B7EB7u, 0x71FF1026u, 0x6BB3A395u, 0x6277CD04u,
    0x5F2AC4F3u, 0x56EEAA62u, 0x4CA219D1u, 0x45667740u, 0x36180A3Fu, 0x3FDC64AEu,
    0x2590D71Du, 0x2C54B98Cu, 0x1109B07Bu, 0x18CDDEEAu, 0x02816D59u, 0x0B4503C8u,
    0xE47D97A7u, 0xEDB9F936u, 0xF7F54A85u, 0xFE312414u, 0xC36C2DE3u, 0xCAA84372u,
    0xD0E4F0C1u, 0xD9209E50u, 0xAA5EE32Fu, 0xA39A8DBEu, 0xB9D63E0Du, 0xB012509Cu,
    0x8D4F596Bu, 0x848B37FAu, 0x9EC78449u, 0x9703EAD8u, 0xF076FD6Eu, 0xF9B293FFu,
    0xE3FE204Cu, 0xEA3A4EDDu, 0xD767472Au, 0xDEA329BBu, 0xC4EF9A08u, 0xCD2BF499u,
    0xBE5589E6u, 0xB791E777u, 0xADDD54C4u, 0xA4193A55u, 0x994433A2u, 0x90805D33u,
    0x8ACCEE80u, 0x83088011u, 0x6C30147Eu, 0x65F47AEFu, 0x7FB8C95Cu, 0x767CA7CDu,
    0x4B21AE3Au, 0x42E5C0ABu, 0x58A97318u, 0x516D1D89u, 0x221360F6u, 0x2BD70E67u,
    0x319BBDD4u, 0x385FD345u, 0x0502DAB2u, 0x0CC6B423u, 0x168A0790u, 0x1F4E6901u,
    0x884D83D9u, 0x8189ED48u, 0x9BC55EFBu, 0x9201306Au, 0xAF5C399Du, 0xA698570Cu,
    0xBCD4E4BFu, 0xB5108A2Eu, 0xC66EF751u, 0xCFAA99C0u, 0xD5E62A73u, 0xDC2244E2u,
    0xE17F4D15u, 0xE8BB2384u, 0xF2F79037u, 0xFB33FEA6u, 0x140B6AC9u, 0x1DCF0458u,
    0x0783B7EBu, 0x0E47D97Au, 0x331AD08Du, 0x3ADEBE1Cu, 0x20920DAFu, 0x2956633Eu,
    0x5A281E41u, 0x53EC70D0u, 0x49A0C363u, 0x4064ADF2u, 0x7D39A405u, 0x74FDCA94u,
    0x6EB17927u, 0x677517B6u, 0xA05B564Bu, 0xA99F38DAu, 0xB3D38B69u, 0xBA17E5F8u,
    0x874AEC0Fu, 0x8E8E829Eu, 0x94C2312Du, 0x9D065FBCu, 0xEE7822C3u, 0xE7BC4C52u,
    0xFDF0FFE1u, 0xF4349170u, 0xC9699887u, 0xC0ADF616u, 0xDAE145A5u, 0xD3252B34u,
    0x3C1DBF5Bu, 0x35D9D1CAu, 0x2F956279u, 0x26510CE8u, 0x1B0C051Fu, 0x12C86B8Eu,
    0x0884D83Du, 0x0140B6ACu, 0x723ECBD3u, 0x7BFAA542u, 0x61B616F1u, 0x68727860u,
    0x552F7197u, 0x5CEB1F06u, 0x46A7ACB5u, 0x4F63C224u, 0xD86028FCu, 0xD1A4466Du,
    0xCBE8F5DEu, 0xC22C9B4Fu, 0xFF7192B8u, 0xF6B5FC29u, 0xECF94F9Au, 0xE53D210Bu,
    0x96435C74u, 0x9F8732E5u, 0x85CB8156u, 0x8C0FEFC7u, 0xB152E630u, 0xB89688A1u,
    0xA2DA3B12u, 0xAB1E5583u, 0x4426C1ECu, 0x4DE2AF7Du, 0x57AE1CCEu, 0x5E6A725Fu,
    0x63377BA8u, 0x6AF31539u, 0x70BFA68Au, 0x797BC81Bu, 0x0A05B564u, 0x03C1DBF5u,
    0x198D6846u, 0x104906D7u, 0x2D140F20u, 0x24D061B1u, 0x3E9CD202u, 0x3758BC93u,
    0x502DAB25u, 0x59E9C5B4u, 0x43A57607u, 0x4A611896u, 0x773C1161u, 0x7EF87FF0u,
    0x64B4CC43u, 0x6D70A2D2u, 0x1E0EDFADu, 0x17CAB13Cu, 0x0D86028Fu, 0x04426C1Eu,
    0x391F65E9u, 0x30DB0B78u, 0x2A97B8CBu, 0x2353D65Au, 0xCC6B4235u, 0xC5AF2CA4u,
    0xDFE39F17u, 0xD627F186u, 0xEB7AF871u, 0xE2BE96E0u, 0xF8F22553u, 0xF1364BC2u,
    0x824836BDu, 0x8B8C582Cu, 0x91C0EB9Fu, 0x9804850Eu, 0xA5598CF9u, 0xAC9DE268u,
    0xB6D151DBu, 0xBF153F4Au, 0x2816D592u, 0x21D2BB03u, 0x3B9E08B0u, 0x325A6621u,
    0x0F076FD6u, 0x06C30147u, 0x1C8FB2F4u, 0x154BDC65u, 0x6635A11Au, 0x6FF1CF8Bu,
    0x75BD7C38u, 0x7C7912A9u, 0x41241B5Eu, 0x48E075CFu, 0x52ACC67Cu, 0x5B68A8EDu,
    0xB4503C82u, 0xBD945213u, 0xA7D8E1A0u, 0xAE1C8F31u, 0x934186C6u, 0x9A85E857u,
    0x80C95BE4u, 0x890D3575u, 0xFA73480Au, 0xF3B7269Bu, 0xE9FB9528u, 0xE03FFBB9u,
    0xDD62F24Eu, 0xD4A69CDFu, 0xCEEA2F6Cu, 0xC72E41FDu,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// ProbeTable: reflected CRC table for polynomial 0x44ED9FB3.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x1C7260A0u, 0x38E4C140u, 0x2496A1E0u, 0x71C98280u, 0x6DBBE220u,
    0x492D43C0u, 0x555F2360u, 0x6A483A67u, 0x763A5AC7u, 0x52ACFB27u, 0x4EDE9B87u,
    0x1B81B8E7u, 0x07F3D847u, 0x236579A7u, 0x3F171907u, 0x5D4B4BA9u, 0x41392B09u,
    0x65AF8AE9u, 0x79DDEA49u, 0x2C82C929u, 0x30F0A989u, 0x14660869u, 0x081468C9u,
    0x370371CEu, 0x2B71116Eu, 0x0FE7B08Eu, 0x1395D02Eu, 0x46CAF34Eu, 0x5AB893EEu,
    0x7E2E320Eu, 0x625C52AEu, 0x334DA835u, 0x2F3FC895u, 0x0BA96975u, 0x17DB09D5u,
    0x42842AB5u, 0x5EF64A15u, 0x7A60EBF5u, 0x66128B55u, 0x59059252u, 0x4577F2F2u,
    0x61E15312u, 0x7D9333B2u, 0x28CC10D2u, 0x34BE7072u, 0x1028D192u, 0x0C5AB132u,
    0x6E06E39Cu, 0x7274833Cu, 0x56E222DCu, 0x4A90427Cu, 0x1FCF611Cu, 0x03BD01BCu,
    0x272BA05Cu, 0x3B59C0FCu, 0x044ED9FBu, 0x183CB95Bu, 0x3CAA18BBu, 0x20D8781Bu,
    0x75875B7Bu, 0x69F53BDBu, 0x4D639A3Bu, 0x5111FA9Bu, 0x669B506Au, 0x7AE930CAu,
    0x5E7F912Au, 0x420DF18Au, 0x1752D2EAu, 0x0B20B24Au, 0x2FB613AAu, 0x33C4730Au,
    0x0CD36A0Du, 0x10A10AADu, 0x3437AB4Du, 0x2845CBEDu, 0x7D1AE88Du, 0x6168882Du,
    0x45FE29CDu, 0x598C496Du, 0x3BD01BC3u, 0x27A27B63u, 0x0334DA83u, 0x1F46BA23u,
    0x4A199943u, 0x566BF9E3u, 0x72FD5803u, 0x6E8F38A3u, 0x519821A4u, 0x4DEA4104u,
    0x697CE0E4u, 0x750E8044u, 0x2051A324u, 0x3C23C384u, 0x18B56264u, 0x04C702C4u,
    0x55D6F85Fu, 0x49A498FFu, 0x6D32391Fu, 0x714059BFu, 0x241F7ADFu, 0x386D1A7Fu,
    0x1CFBBB9Fu, 0x0089DB3Fu, 0x3F9EC238u, 0x23ECA298u, 0x077A0378u, 0x1B0863D8u,
    0x4E5740B8u, 0x52252018u, 0x76B381F8u, 0x6AC1E158u, 0x089DB3F6u, 0x14EFD356u,
    0x307972B6u, 0x2C0B1216u, 0x79543176u, 0x652651D6u, 0x41B0F036u, 0x5DC29096u,
    0x62D58991u, 0x7EA7E931u, 0x5A3148D1u, 0x46432871u, 0x131C0B11u, 0x0F6E6BB1u,
    0x2BF8CA51u, 0x378AAAF1u, 0x44ED9FB3u, 0x589FFF13u, 0x7C095EF3u, 0x607B3E53u,
    0x35241D33u, 0x29567D93u, 0x0DC0DC73u, 0x11B2BCD3u, 0x2EA5A5D4u, 0x32D7C574u,
    0x16416494u, 0x0A330434u, 0x5F6C2754u, 0x431E47F4u, 0x6788E614u, 0x7BFA86B4u,
    0x19A6D41Au, 0x05D4B4BAu, 0x2142155Au, 0x3D3075FAu, 0x686F569Au, 0x741D363Au,
    0x508B97DAu, 0x4CF9F77Au, 0x73EEEE7Du, 0x6F9C8EDDu, 0x4B0A2F3Du, 0x57784F9Du,
    0x02276CFDu, 0x1E550C5Du, 0x3AC3ADBDu, 0x26B1CD1Du, 0x77A03786u, 0x6BD25726u,
    0x4F44F6C6u, 0x53369666u, 0x0669B506u, 0x1A1BD5A6u, 0x3E8D7446u, 0x22FF14E6u,
    0x1DE80DE1u, 0x019A6D41u, 0x250CCCA1u, 0x397EAC01u, 0x6C218F61u, 0x7053EFC1u,
    0x54C54E21u, 0x48B72E81u, 0x2AEB7C2Fu, 0x36991C8Fu, 0x120FBD6Fu, 0x0E7DDDCFu,
    0x5B22FEAFu, 0x47509E0Fu, 0x63C63FEFu, 0x7FB45F4Fu, 0x40A34648u, 0x5CD126E8u,
    0x78478708u, 0x6435E7A8u, 0x316AC4C8u, 0x2D18A468u, 0x098E0588u, 0x15FC6528u,
    0x2276CFD9u, 0x3E04AF79u, 0x1A920E99u, 0x06E06E39u, 0x53BF4D59u, 0x4FCD2DF9u,
    0x6B5B8C19u, 0x7729ECB9u, 0x483EF5BEu, 0x544C951Eu, 0x70DA34FEu, 0x6CA8545Eu,
    0x39F7773Eu, 0x2585179Eu, 0x0113B67Eu, 0x1D61D6DEu, 0x7F3D8470u, 0x634FE4D0u,
    0x47D94530u, 0x5BAB2590u, 0x0EF406F0u, 0x12866650u, 0x3610C7B0u, 0x2A62A710u,
    0x1575BE17u, 0x0907DEB7u, 0x2D917F57u, 0x31E31FF7u, 0x64BC3C97u, 0x78CE5C37u,
    0x5C58FDD7u, 0x402A9D77u, 0x113B67ECu, 0x0D49074Cu, 0x29DFA6ACu, 0x35ADC60Cu,
    0x60F2E56Cu, 0x7C8085CCu, 0x5816242Cu, 0x4464448Cu, 0x7B735D8Bu, 0x67013D2Bu,
    0x43979CCBu, 0x5FE5FC6Bu, 0x0ABADF0Bu, 0x16C8BFABu, 0x325E1E4Bu, 0x2E2C7EEBu,
    0x4C702C45u, 0x50024CE5u, 0x7494ED05u, 0x68E68DA5u, 0x3DB9AEC5u, 0x21CBCE65u,
    0x055D6F85u, 0x192F0F25u, 0x26381622u, 0x3A4A7682u, 0x1EDCD762u, 0x02AEB7C2u,
    0x57F194A2u, 0x4B83F402u, 0x6F1555E2u, 0x73673542u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntrySinkShared: ring of formatted log records; oldest overwritten when full.
class EntrySinkShared {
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

enum class TileStateStable : uint16_t {
    Late = 0,
    Ordered = 4,
    Clean = 2,
    Idle = 3,
    Closed = 5,
    Active = 6,
    Static = 7,
    Unique = 14,
    Resolved = 16,
    Staged = 18,
    Locked = 10,
    Authoritative = 11,
    Queued = 24,
    Ducked = 26,
    Occluded = 28,
    Stalled = 30,
    Duplicate = 64,
    Sleeping = 34,
    Sensor = 72,
    Pending = 76,
    Visible = 80,
    Dynamic = 21,
    Kinematic = 44,
    OneShot = 23,
    Acked = 48,
    Trigger = 25,
    Resident = 27,
    Sequenced = 29,
    Dirty = 31,
    Evicted = 58,
    Unreliable = 32,
    Open = 33,
    Predicted = 128,
    Corrected = 66,
    Muted = 68,
    Ready = 35,
    Interpolated = 36
};
inline const char* toString(TileStateStable v) {
    switch (v) {
        case TileStateStable::Late: return "Late";
        case TileStateStable::Ordered: return "Ordered";
        case TileStateStable::Clean: return "Clean";
        case TileStateStable::Idle: return "Idle";
        case TileStateStable::Closed: return "Closed";
        case TileStateStable::Active: return "Active";
        case TileStateStable::Static: return "Static";
        case TileStateStable::Unique: return "Unique";
        case TileStateStable::Resolved: return "Resolved";
        case TileStateStable::Staged: return "Staged";
        case TileStateStable::Locked: return "Locked";
        case TileStateStable::Authoritative: return "Authoritative";
        case TileStateStable::Queued: return "Queued";
        case TileStateStable::Ducked: return "Ducked";
        case TileStateStable::Occluded: return "Occluded";
        case TileStateStable::Stalled: return "Stalled";
        case TileStateStable::Duplicate: return "Duplicate";
        case TileStateStable::Sleeping: return "Sleeping";
        case TileStateStable::Sensor: return "Sensor";
        case TileStateStable::Pending: return "Pending";
        case TileStateStable::Visible: return "Visible";
        case TileStateStable::Dynamic: return "Dynamic";
        case TileStateStable::Kinematic: return "Kinematic";
        case TileStateStable::OneShot: return "OneShot";
        case TileStateStable::Acked: return "Acked";
        case TileStateStable::Trigger: return "Trigger";
        case TileStateStable::Resident: return "Resident";
        case TileStateStable::Sequenced: return "Sequenced";
        case TileStateStable::Dirty: return "Dirty";
        case TileStateStable::Evicted: return "Evicted";
        case TileStateStable::Unreliable: return "Unreliable";
        case TileStateStable::Open: return "Open";
        case TileStateStable::Predicted: return "Predicted";
        case TileStateStable::Corrected: return "Corrected";
        case TileStateStable::Muted: return "Muted";
        case TileStateStable::Ready: return "Ready";
        case TileStateStable::Interpolated: return "Interpolated";
    }
    return "?";
}

enum class TokenStateSparse : uint16_t {
    Closed = 0,
    Looping = 1,
    Retired = 8,
    Streaming = 3,
    Unique = 9,
    Draining = 5,
    Sensor = 24,
    Stalled = 7,
    Predicted = 16,
    Resident = 10,
    Awake = 11,
    Ducked = 12,
    Dynamic = 13,
    Duplicate = 26
};
inline const char* toString(TokenStateSparse v) {
    switch (v) {
        case TokenStateSparse::Closed: return "Closed";
        case TokenStateSparse::Looping: return "Looping";
        case TokenStateSparse::Retired: return "Retired";
        case TokenStateSparse::Streaming: return "Streaming";
        case TokenStateSparse::Unique: return "Unique";
        case TokenStateSparse::Draining: return "Draining";
        case TokenStateSparse::Sensor: return "Sensor";
        case TokenStateSparse::Stalled: return "Stalled";
        case TokenStateSparse::Predicted: return "Predicted";
        case TokenStateSparse::Resident: return "Resident";
        case TokenStateSparse::Awake: return "Awake";
        case TokenStateSparse::Ducked: return "Ducked";
        case TokenStateSparse::Dynamic: return "Dynamic";
        case TokenStateSparse::Duplicate: return "Duplicate";
    }
    return "?";
}

inline uint32_t hashRegionMixPacked(const void* data, size_t n, uint32_t seed = 0xF2E18359u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0E6156EBu; k = (k << 13) | (k >> 19); k *= 0x08582B2Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x421D396Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0E6156EBu; t = (t << 13) | (t >> 19); t *= 0x08582B2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class AnchorWriterEx {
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
class ChannelReaderEx {
public:
    ChannelReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphRecordLite {
    uint32_t score{};
    uint16_t anim{};
    float posZ{};
    float pitch{};
    uint64_t armor{};
    uint16_t mask{};
};
inline void write(AnchorWriterEx& w, const GlyphRecordLite& s) {
    w.writeVarint(0xAA2E);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
}
inline bool read(ChannelReaderEx& r, GlyphRecordLite& s) {
    if (r.readVarint() != 0xAA2Eu) return false;
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.anim = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

enum class NodeStateLocal : uint16_t {
    Sensor = 0,
    OneShot = 4,
    Closed = 2,
    Sequenced = 12,
    Static = 16,
    Clean = 5,
    Queued = 6,
    Stalled = 14,
    Sleeping = 8,
    Unique = 9,
    Staged = 10,
    Acked = 11,
    Pending = 48,
    Reliable = 13,
    Unreliable = 15,
    Ducked = 17,
    Dirty = 32,
    Locked = 18,
    Ready = 19,
    Resident = 76,
    Kinematic = 40,
    Culled = 21,
    Trigger = 22,
    Corrected = 92,
    Draining = 24
};
inline const char* toString(NodeStateLocal v) {
    switch (v) {
        case NodeStateLocal::Sensor: return "Sensor";
        case NodeStateLocal::OneShot: return "OneShot";
        case NodeStateLocal::Closed: return "Closed";
        case NodeStateLocal::Sequenced: return "Sequenced";
        case NodeStateLocal::Static: return "Static";
        case NodeStateLocal::Clean: return "Clean";
        case NodeStateLocal::Queued: return "Queued";
        case NodeStateLocal::Stalled: return "Stalled";
        case NodeStateLocal::Sleeping: return "Sleeping";
        case NodeStateLocal::Unique: return "Unique";
        case NodeStateLocal::Staged: return "Staged";
        case NodeStateLocal::Acked: return "Acked";
        case NodeStateLocal::Pending: return "Pending";
        case NodeStateLocal::Reliable: return "Reliable";
        case NodeStateLocal::Unreliable: return "Unreliable";
        case NodeStateLocal::Ducked: return "Ducked";
        case NodeStateLocal::Dirty: return "Dirty";
        case NodeStateLocal::Locked: return "Locked";
        case NodeStateLocal::Ready: return "Ready";
        case NodeStateLocal::Resident: return "Resident";
        case NodeStateLocal::Kinematic: return "Kinematic";
        case NodeStateLocal::Culled: return "Culled";
        case NodeStateLocal::Trigger: return "Trigger";
        case NodeStateLocal::Corrected: return "Corrected";
        case NodeStateLocal::Draining: return "Draining";
    }
    return "?";
}

enum class TokenMode : uint16_t {
    Active = 0,
    Open = 1,
    Faded = 4,
    Late = 3,
    Sleeping = 16,
    Interpolated = 10,
    Stalled = 6,
    Staged = 28,
    Authoritative = 32,
    Dirty = 9,
    Closed = 11,
    Evicted = 12,
    Streaming = 13,
    Looping = 14,
    Ordered = 15,
    Unreliable = 17,
    Kinematic = 64,
    Dynamic = 18,
    Pending = 72,
    Queued = 19,
    Corrected = 20
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Active: return "Active";
        case TokenMode::Open: return "Open";
        case TokenMode::Faded: return "Faded";
        case TokenMode::Late: return "Late";
        case TokenMode::Sleeping: return "Sleeping";
        case TokenMode::Interpolated: return "Interpolated";
        case TokenMode::Stalled: return "Stalled";
        case TokenMode::Staged: return "Staged";
        case TokenMode::Authoritative: return "Authoritative";
        case TokenMode::Dirty: return "Dirty";
        case TokenMode::Closed: return "Closed";
        case TokenMode::Evicted: return "Evicted";
        case TokenMode::Streaming: return "Streaming";
        case TokenMode::Looping: return "Looping";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Unreliable: return "Unreliable";
        case TokenMode::Kinematic: return "Kinematic";
        case TokenMode::Dynamic: return "Dynamic";
        case TokenMode::Pending: return "Pending";
        case TokenMode::Queued: return "Queued";
        case TokenMode::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::net
