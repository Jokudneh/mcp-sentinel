// src/core/serialize/fence_allocator_0425.cpp
// ath engine 41.30-beta -- core/serialize
#include <atomic>
#include <cstdint>
#include <condition_variable>
#include <thread>
#include <cstddef>
#include <array>
#include <functional>
#include <new>

namespace ath::core {

static constexpr const char* kBuild_0425 = "41.30-beta";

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
struct LaneRecord {
    int32_t health{};
    float yaw{};
    uint64_t score{};
    uint16_t weapon{};
    uint16_t team{};
    float velX{};
    int32_t ammo{};
};
inline void write(SpanWriter& w, const LaneRecord& s) {
    w.writeVarint(0xD1E3);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
}
inline bool read(FenceReader& r, LaneRecord& s) {
    if (r.readVarint() != 0xD1E3u) return false;
    s.health = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ammo = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

inline uint32_t hashChannelMixFast(const void* data, size_t n, uint32_t seed = 0x9BC3764Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF27070F7u; k = (k << 14) | (k >> 18); k *= 0xDE06529Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x75372163u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF27070F7u; t = (t << 14) | (t >> 18); t *= 0xDE06529Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class ProbeWriterPacked {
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
class ProbeReader {
public:
    ProbeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleMsgLite {
    uint8_t health{};
    int32_t ping{};
    uint64_t armor{};
    uint16_t mask{};
    float posX{};
    int32_t weapon{};
    uint16_t tick{};
};
inline void write(ProbeWriterPacked& w, const HandleMsgLite& s) {
    w.writeVarint(0x7B4B);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
}
inline bool read(ProbeReader& r, HandleMsgLite& s) {
    if (r.readVarint() != 0x7B4Bu) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint16_t>(r.readBits(4));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0xB5D6F905u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x43D3C2CDu; k = (k << 12) | (k >> 20); k *= 0xDEC0C493u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7F863C82u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x43D3C2CDu; t = (t << 12) | (t >> 20); t *= 0xDEC0C493u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorTableLite: reflected CRC table for polynomial 0xC7740EA9.
static const uint32_t kAnchorTableLite[256] = {
    0x00000000u, 0x9DCCD2EFu, 0xB571B88Du, 0x28BD6A62u, 0xE40B6C49u, 0x79C7BEA6u,
    0x517AD4C4u, 0xCCB6062Bu, 0x46FEC5C1u, 0xDB32172Eu, 0xF38F7D4Cu, 0x6E43AFA3u,
    0xA2F5A988u, 0x3F397B67u, 0x17841105u, 0x8A48C3EAu, 0x8DFD8B82u, 0x1031596Du,
    0x388C330Fu, 0xA540E1E0u, 0x69F6E7CBu, 0xF43A3524u, 0xDC875F46u, 0x414B8DA9u,
    0xCB034E43u, 0x56CF9CACu, 0x7E72F6CEu, 0xE3BE2421u, 0x2F08220Au, 0xB2C4F0E5u,
    0x9A799A87u, 0x07B54868u, 0x95130A57u, 0x08DFD8B8u, 0x2062B2DAu, 0xBDAE6035u,
    0x7118661Eu, 0xECD4B4F1u, 0xC469DE93u, 0x59A50C7Cu, 0xD3EDCF96u, 0x4E211D79u,
    0x669C771Bu, 0xFB50A5F4u, 0x37E6A3DFu, 0xAA2A7130u, 0x82971B52u, 0x1F5BC9BDu,
    0x18EE81D5u, 0x8522533Au, 0xAD9F3958u, 0x3053EBB7u, 0xFCE5ED9Cu, 0x61293F73u,
    0x49945511u, 0xD45887FEu, 0x5E104414u, 0xC3DC96FBu, 0xEB61FC99u, 0x76AD2E76u,
    0xBA1B285Du, 0x27D7FAB2u, 0x0F6A90D0u, 0x92A6423Fu, 0xA4CE09FDu, 0x3902DB12u,
    0x11BFB170u, 0x8C73639Fu, 0x40C565B4u, 0xDD09B75Bu, 0xF5B4DD39u, 0x68780FD6u,
    0xE230CC3Cu, 0x7FFC1ED3u, 0x574174B1u, 0xCA8DA65Eu, 0x063BA075u, 0x9BF7729Au,
    0xB34A18F8u, 0x2E86CA17u, 0x2933827Fu, 0xB4FF5090u, 0x9C423AF2u, 0x018EE81Du,
    0xCD38EE36u, 0x50F43CD9u, 0x784956BBu, 0xE5858454u, 0x6FCD47BEu, 0xF2019551u,
    0xDABCFF33u, 0x47702DDCu, 0x8BC62BF7u, 0x160AF918u, 0x3EB7937Au, 0xA37B4195u,
    0x31DD03AAu, 0xAC11D145u, 0x84ACBB27u, 0x196069C8u, 0xD5D66FE3u, 0x481ABD0Cu,
    0x60A7D76Eu, 0xFD6B0581u, 0x7723C66Bu, 0xEAEF1484u, 0xC2527EE6u, 0x5F9EAC09u,
    0x9328AA22u, 0x0EE478CDu, 0x265912AFu, 0xBB95C040u, 0xBC208828u, 0x21EC5AC7u,
    0x095130A5u, 0x949DE24Au, 0x582BE461u, 0xC5E7368Eu, 0xED5A5CECu, 0x70968E03u,
    0xFADE4DE9u, 0x67129F06u, 0x4FAFF564u, 0xD263278Bu, 0x1ED521A0u, 0x8319F34Fu,
    0xABA4992Du, 0x36684BC2u, 0xC7740EA9u, 0x5AB8DC46u, 0x7205B624u, 0xEFC964CBu,
    0x237F62E0u, 0xBEB3B00Fu, 0x960EDA6Du, 0x0BC20882u, 0x818ACB68u, 0x1C461987u,
    0x34FB73E5u, 0xA937A10Au, 0x6581A721u, 0xF84D75CEu, 0xD0F01FACu, 0x4D3CCD43u,
    0x4A89852Bu, 0xD74557C4u, 0xFFF83DA6u, 0x6234EF49u, 0xAE82E962u, 0x334E3B8Du,
    0x1BF351EFu, 0x863F8300u, 0x0C7740EAu, 0x91BB9205u, 0xB906F867u, 0x24CA2A88u,
    0xE87C2CA3u, 0x75B0FE4Cu, 0x5D0D942Eu, 0xC0C146C1u, 0x526704FEu, 0xCFABD611u,
    0xE716BC73u, 0x7ADA6E9Cu, 0xB66C68B7u, 0x2BA0BA58u, 0x031DD03Au, 0x9ED102D5u,
    0x1499C13Fu, 0x895513D0u, 0xA1E879B2u, 0x3C24AB5Du, 0xF092AD76u, 0x6D5E7F99u,
    0x45E315FBu, 0xD82FC714u, 0xDF9A8F7Cu, 0x42565D93u, 0x6AEB37F1u, 0xF727E51Eu,
    0x3B91E335u, 0xA65D31DAu, 0x8EE05BB8u, 0x132C8957u, 0x99644ABDu, 0x04A89852u,
    0x2C15F230u, 0xB1D920DFu, 0x7D6F26F4u, 0xE0A3F41Bu, 0xC81E9E79u, 0x55D24C96u,
    0x63BA0754u, 0xFE76D5BBu, 0xD6CBBFD9u, 0x4B076D36u, 0x87B16B1Du, 0x1A7DB9F2u,
    0x32C0D390u, 0xAF0C017Fu, 0x2544C295u, 0xB888107Au, 0x90357A18u, 0x0DF9A8F7u,
    0xC14FAEDCu, 0x5C837C33u, 0x743E1651u, 0xE9F2C4BEu, 0xEE478CD6u, 0x738B5E39u,
    0x5B36345Bu, 0xC6FAE6B4u, 0x0A4CE09Fu, 0x97803270u, 0xBF3D5812u, 0x22F18AFDu,
    0xA8B94917u, 0x35759BF8u, 0x1DC8F19Au, 0x80042375u, 0x4CB2255Eu, 0xD17EF7B1u,
    0xF9C39DD3u, 0x640F4F3Cu, 0xF6A90D03u, 0x6B65DFECu, 0x43D8B58Eu, 0xDE146761u,
    0x12A2614Au, 0x8F6EB3A5u, 0xA7D3D9C7u, 0x3A1F0B28u, 0xB057C8C2u, 0x2D9B1A2Du,
    0x0526704Fu, 0x98EAA2A0u, 0x545CA48Bu, 0xC9907664u, 0xE12D1C06u, 0x7CE1CEE9u,
    0x7B548681u, 0xE698546Eu, 0xCE253E0Cu, 0x53E9ECE3u, 0x9F5FEAC8u, 0x02933827u,
    0x2A2E5245u, 0xB7E280AAu, 0x3DAA4340u, 0xA06691AFu, 0x88DBFBCDu, 0x15172922u,
    0xD9A12F09u, 0x446DFDE6u, 0x6CD09784u, 0xF11C456Bu,
};
inline uint32_t crcAnchorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
