// src/net/schema/region_table_04cc.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstring>
#include <utility>
#include <condition_variable>
#include <new>
#include <cstdlib>

namespace ath::net {

static constexpr const char* kBuild_04cc = "41.30-beta";

class BucketWriterLite {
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
class EpochReaderLocal {
public:
    EpochReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceMsgLite {
    uint16_t seq{};
    float posY{};
    uint8_t mask{};
    int32_t tick{};
    int32_t entityId{};
    uint32_t armor{};
    float velZ{};
};
inline void write(BucketWriterLite& w, const VoiceMsgLite& s) {
    w.writeVarint(0x4DB6);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
}
inline bool read(EpochReaderLocal& r, VoiceMsgLite& s) {
    if (r.readVarint() != 0x4DB6u) return false;
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.entityId = static_cast<int32_t>(r.readBits(32));
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

inline uint32_t hashPixelMixLocal(const void* data, size_t n, uint32_t seed = 0xB1C97C16u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2E7A771u; k = (k << 12) | (k >> 20); k *= 0xDEA1AE79u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4E83DBA1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2E7A771u; t = (t << 12) | (t >> 20); t *= 0xDEA1AE79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class EpochWriterLocal {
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
class AnchorReaderShared {
public:
    AnchorReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotMsg {
    uint32_t team{};
    uint16_t lod{};
    float posX{};
    float velX{};
    uint8_t seq{};
    uint32_t score{};
    uint8_t anim{};
};
inline void write(EpochWriterLocal& w, const SlotMsg& s) {
    w.writeVarint(0x84D4);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
}
inline bool read(AnchorReaderShared& r, SlotMsg& s) {
    if (r.readVarint() != 0x84D4u) return false;
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x492E2444u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDEFD7C21u; k = (k << 14) | (k >> 18); k *= 0xCA0A8705u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA0EAB6F8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDEFD7C21u; t = (t << 14) | (t >> 18); t *= 0xCA0A8705u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorVecPacked: 3-component vector helpers.
struct CursorVecPacked { float x, y, z; };
inline CursorVecPacked operator+(CursorVecPacked a, CursorVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecPacked operator-(CursorVecPacked a, CursorVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecPacked operator*(CursorVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecPacked a, CursorVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecPacked cross(CursorVecPacked a, CursorVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecPacked a) { return std::sqrt(dot(a, a)); }
inline CursorVecPacked normalize(CursorVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecPacked{0, 0, 0}; }
inline CursorVecPacked lerp(CursorVecPacked a, CursorVecPacked b, float t) { return a + (b - a) * t; }

// CursorTableLite: reflected CRC table for polynomial 0xB4F62737.
static const uint32_t kCursorTableLite[256] = {
    0x00000000u, 0xFBA9C498u, 0x9EBFC75Fu, 0x651603C7u, 0x5493C0D1u, 0xAF3A0449u,
    0xCA2C078Eu, 0x3185C316u, 0xA92781A2u, 0x528E453Au, 0x379846FDu, 0xCC318265u,
    0xFDB44173u, 0x061D85EBu, 0x630B862Cu, 0x98A242B4u, 0x3BA34D2Bu, 0xC00A89B3u,
    0xA51C8A74u, 0x5EB54EECu, 0x6F308DFAu, 0x94994962u, 0xF18F4AA5u, 0x0A268E3Du,
    0x9284CC89u, 0x692D0811u, 0x0C3B0BD6u, 0xF792CF4Eu, 0xC6170C58u, 0x3DBEC8C0u,
    0x58A8CB07u, 0xA3010F9Fu, 0x77469A56u, 0x8CEF5ECEu, 0xE9F95D09u, 0x12509991u,
    0x23D55A87u, 0xD87C9E1Fu, 0xBD6A9DD8u, 0x46C35940u, 0xDE611BF4u, 0x25C8DF6Cu,
    0x40DEDCABu, 0xBB771833u, 0x8AF2DB25u, 0x715B1FBDu, 0x144D1C7Au, 0xEFE4D8E2u,
    0x4CE5D77Du, 0xB74C13E5u, 0xD25A1022u, 0x29F3D4BAu, 0x187617ACu, 0xE3DFD334u,
    0x86C9D0F3u, 0x7D60146Bu, 0xE5C256DFu, 0x1E6B9247u, 0x7B7D9180u, 0x80D45518u,
    0xB151960Eu, 0x4AF85296u, 0x2FEE5151u, 0xD44795C9u, 0xEE8D34ACu, 0x1524F034u,
    0x7032F3F3u, 0x8B9B376Bu, 0xBA1EF47Du, 0x41B730E5u, 0x24A13322u, 0xDF08F7BAu,
    0x47AAB50Eu, 0xBC037196u, 0xD9157251u, 0x22BCB6C9u, 0x133975DFu, 0xE890B147u,
    0x8D86B280u, 0x762F7618u, 0xD52E7987u, 0x2E87BD1Fu, 0x4B91BED8u, 0xB0387A40u,
    0x81BDB956u, 0x7A147DCEu, 0x1F027E09u, 0xE4ABBA91u, 0x7C09F825u, 0x87A03CBDu,
    0xE2B63F7Au, 0x191FFBE2u, 0x289A38F4u, 0xD333FC6Cu, 0xB625FFABu, 0x4D8C3B33u,
    0x99CBAEFAu, 0x62626A62u, 0x077469A5u, 0xFCDDAD3Du, 0xCD586E2Bu, 0x36F1AAB3u,
    0x53E7A974u, 0xA84E6DECu, 0x30EC2F58u, 0xCB45EBC0u, 0xAE53E807u, 0x55FA2C9Fu,
    0x647FEF89u, 0x9FD62B11u, 0xFAC028D6u, 0x0169EC4Eu, 0xA268E3D1u, 0x59C12749u,
    0x3CD7248Eu, 0xC77EE016u, 0xF6FB2300u, 0x0D52E798u, 0x6844E45Fu, 0x93ED20C7u,
    0x0B4F6273u, 0xF0E6A6EBu, 0x95F0A52Cu, 0x6E5961B4u, 0x5FDCA2A2u, 0xA475663Au,
    0xC16365FDu, 0x3ACAA165u, 0xB4F62737u, 0x4F5FE3AFu, 0x2A49E068u, 0xD1E024F0u,
    0xE065E7E6u, 0x1BCC237Eu, 0x7EDA20B9u, 0x8573E421u, 0x1DD1A695u, 0xE678620Du,
    0x836E61CAu, 0x78C7A552u, 0x49426644u, 0xB2EBA2DCu, 0xD7FDA11Bu, 0x2C546583u,
    0x8F556A1Cu, 0x74FCAE84u, 0x11EAAD43u, 0xEA4369DBu, 0xDBC6AACDu, 0x206F6E55u,
    0x45796D92u, 0xBED0A90Au, 0x2672EBBEu, 0xDDDB2F26u, 0xB8CD2CE1u, 0x4364E879u,
    0x72E12B6Fu, 0x8948EFF7u, 0xEC5EEC30u, 0x17F728A8u, 0xC3B0BD61u, 0x381979F9u,
    0x5D0F7A3Eu, 0xA6A6BEA6u, 0x97237DB0u, 0x6C8AB928u, 0x099CBAEFu, 0xF2357E77u,
    0x6A973CC3u, 0x913EF85Bu, 0xF428FB9Cu, 0x0F813F04u, 0x3E04FC12u, 0xC5AD388Au,
    0xA0BB3B4Du, 0x5B12FFD5u, 0xF813F04Au, 0x03BA34D2u, 0x66AC3715u, 0x9D05F38Du,
    0xAC80309Bu, 0x5729F403u, 0x323FF7C4u, 0xC996335Cu, 0x513471E8u, 0xAA9DB570u,
    0xCF8BB6B7u, 0x3422722Fu, 0x05A7B139u, 0xFE0E75A1u, 0x9B187666u, 0x60B1B2FEu,
    0x5A7B139Bu, 0xA1D2D703u, 0xC4C4D4C4u, 0x3F6D105Cu, 0x0EE8D34Au, 0xF54117D2u,
    0x90571415u, 0x6BFED08Du, 0xF35C9239u, 0x08F556A1u, 0x6DE35566u, 0x964A91FEu,
    0xA7CF52E8u, 0x5C669670u, 0x397095B7u, 0xC2D9512Fu, 0x61D85EB0u, 0x9A719A28u,
    0xFF6799EFu, 0x04CE5D77u, 0x354B9E61u, 0xCEE25AF9u, 0xABF4593Eu, 0x505D9DA6u,
    0xC8FFDF12u, 0x33561B8Au, 0x5640184Du, 0xADE9DCD5u, 0x9C6C1FC3u, 0x67C5DB5Bu,
    0x02D3D89Cu, 0xF97A1C04u, 0x2D3D89CDu, 0xD6944D55u, 0xB3824E92u, 0x482B8A0Au,
    0x79AE491Cu, 0x82078D84u, 0xE7118E43u, 0x1CB84ADBu, 0x841A086Fu, 0x7FB3CCF7u,
    0x1AA5CF30u, 0xE10C0BA8u, 0xD089C8BEu, 0x2B200C26u, 0x4E360FE1u, 0xB59FCB79u,
    0x169EC4E6u, 0xED37007Eu, 0x882103B9u, 0x7388C721u, 0x420D0437u, 0xB9A4C0AFu,
    0xDCB2C368u, 0x271B07F0u, 0xBFB94544u, 0x441081DCu, 0x2106821Bu, 0xDAAF4683u,
    0xEB2A8595u, 0x1083410Du, 0x759542CAu, 0x8E3C8652u,
};
inline uint32_t crcCursorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

class BoneWriter {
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
class BatchReader {
public:
    BatchReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotRecord {
    float posZ{};
    uint16_t stance{};
    float posY{};
    uint32_t ping{};
    uint64_t lod{};
    uint16_t state{};
    uint16_t score{};
    int32_t weapon{};
};
inline void write(BoneWriter& w, const SlotRecord& s) {
    w.writeVarint(0xD7BA);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
}
inline bool read(BatchReader& r, SlotRecord& s) {
    if (r.readVarint() != 0xD7BAu) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint16_t>(r.readBits(16));
    s.score = static_cast<uint16_t>(r.readBits(16));
    s.weapon = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

class HandleWriter {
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
class ProbeReaderDense {
public:
    ProbeReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelState {
    uint8_t stance{};
    float posZ{};
    uint8_t mask{};
    uint16_t tick{};
    uint32_t health{};
    float posY{};
    uint8_t ammo{};
    uint64_t score{};
};
inline void write(HandleWriter& w, const ChannelState& s) {
    w.writeVarint(0x0410);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(ProbeReaderDense& r, ChannelState& s) {
    if (r.readVarint() != 0x0410u) return false;
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.ammo = static_cast<uint8_t>(r.readBits(8));
    s.score = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// AnchorTableSparse: reflected CRC table for polynomial 0x4E0F15C5.
static const uint32_t kAnchorTableSparse[256] = {
    0x00000000u, 0x0A15B86Au, 0x142B70D4u, 0x1E3EC8BEu, 0x2856E1A8u, 0x224359C2u,
    0x3C7D917Cu, 0x36682916u, 0x50ADC350u, 0x5AB87B3Au, 0x4486B384u, 0x4E930BEEu,
    0x78FB22F8u, 0x72EE9A92u, 0x6CD0522Cu, 0x66C5EA46u, 0x3D45AD2Bu, 0x37501541u,
    0x296EDDFFu, 0x237B6595u, 0x15134C83u, 0x1F06F4E9u, 0x01383C57u, 0x0B2D843Du,
    0x6DE86E7Bu, 0x67FDD611u, 0x79C31EAFu, 0x73D6A6C5u, 0x45BE8FD3u, 0x4FAB37B9u,
    0x5195FF07u, 0x5B80476Du, 0x7A8B5A56u, 0x709EE23Cu, 0x6EA02A82u, 0x64B592E8u,
    0x52DDBBFEu, 0x58C80394u, 0x46F6CB2Au, 0x4CE37340u, 0x2A269906u, 0x2033216Cu,
    0x3E0DE9D2u, 0x341851B8u, 0x027078AEu, 0x0865C0C4u, 0x165B087Au, 0x1C4EB010u,
    0x47CEF77Du, 0x4DDB4F17u, 0x53E587A9u, 0x59F03FC3u, 0x6F9816D5u, 0x658DAEBFu,
    0x7BB36601u, 0x71A6DE6Bu, 0x1763342Du, 0x1D768C47u, 0x034844F9u, 0x095DFC93u,
    0x3F35D585u, 0x35206DEFu, 0x2B1EA551u, 0x210B1D3Bu, 0x69089F27u, 0x631D274Du,
    0x7D23EFF3u, 0x77365799u, 0x415E7E8Fu, 0x4B4BC6E5u, 0x55750E5Bu, 0x5F60B631u,
    0x39A55C77u, 0x33B0E41Du, 0x2D8E2CA3u, 0x279B94C9u, 0x11F3BDDFu, 0x1BE605B5u,
    0x05D8CD0Bu, 0x0FCD7561u, 0x544D320Cu, 0x5E588A66u, 0x406642D8u, 0x4A73FAB2u,
    0x7C1BD3A4u, 0x760E6BCEu, 0x6830A370u, 0x62251B1Au, 0x04E0F15Cu, 0x0EF54936u,
    0x10CB8188u, 0x1ADE39E2u, 0x2CB610F4u, 0x26A3A89Eu, 0x389D6020u, 0x3288D84Au,
    0x1383C571u, 0x19967D1Bu, 0x07A8B5A5u, 0x0DBD0DCFu, 0x3BD524D9u, 0x31C09CB3u,
    0x2FFE540Du, 0x25EBEC67u, 0x432E0621u, 0x493BBE4Bu, 0x570576F5u, 0x5D10CE9Fu,
    0x6B78E789u, 0x616D5FE3u, 0x7F53975Du, 0x75462F37u, 0x2EC6685Au, 0x24D3D030u,
    0x3AED188Eu, 0x30F8A0E4u, 0x069089F2u, 0x0C853198u, 0x12BBF926u, 0x18AE414Cu,
    0x7E6BAB0Au, 0x747E1360u, 0x6A40DBDEu, 0x605563B4u, 0x563D4AA2u, 0x5C28F2C8u,
    0x42163A76u, 0x4803821Cu, 0x4E0F15C5u, 0x441AADAFu, 0x5A246511u, 0x5031DD7Bu,
    0x6659F46Du, 0x6C4C4C07u, 0x727284B9u, 0x78673CD3u, 0x1EA2D695u, 0x14B76EFFu,
    0x0A89A641u, 0x009C1E2Bu, 0x36F4373Du, 0x3CE18F57u, 0x22DF47E9u, 0x28CAFF83u,
    0x734AB8EEu, 0x795F0084u, 0x6761C83Au, 0x6D747050u, 0x5B1C5946u, 0x5109E12Cu,
    0x4F372992u, 0x452291F8u, 0x23E77BBEu, 0x29F2C3D4u, 0x37CC0B6Au, 0x3DD9B300u,
    0x0BB19A16u, 0x01A4227Cu, 0x1F9AEAC2u, 0x158F52A8u, 0x34844F93u, 0x3E91F7F9u,
    0x20AF3F47u, 0x2ABA872Du, 0x1CD2AE3Bu, 0x16C71651u, 0x08F9DEEFu, 0x02EC6685u,
    0x64298CC3u, 0x6E3C34A9u, 0x7002FC17u, 0x7A17447Du, 0x4C7F6D6Bu, 0x466AD501u,
    0x58541DBFu, 0x5241A5D5u, 0x09C1E2B8u, 0x03D45AD2u, 0x1DEA926Cu, 0x17FF2A06u,
    0x21970310u, 0x2B82BB7Au, 0x35BC73C4u, 0x3FA9CBAEu, 0x596C21E8u, 0x53799982u,
    0x4D47513Cu, 0x4752E956u, 0x713AC040u, 0x7B2F782Au, 0x6511B094u, 0x6F0408FEu,
    0x27078AE2u, 0x2D123288u, 0x332CFA36u, 0x3939425Cu, 0x0F516B4Au, 0x0544D320u,
    0x1B7A1B9Eu, 0x116FA3F4u, 0x77AA49B2u, 0x7DBFF1D8u, 0x63813966u, 0x6994810Cu,
    0x5FFCA81Au, 0x55E91070u, 0x4BD7D8CEu, 0x41C260A4u, 0x1A4227C9u, 0x10579FA3u,
    0x0E69571Du, 0x047CEF77u, 0x3214C661u, 0x38017E0Bu, 0x263FB6B5u, 0x2C2A0EDFu,
    0x4AEFE499u, 0x40FA5CF3u, 0x5EC4944Du, 0x54D12C27u, 0x62B90531u, 0x68ACBD5Bu,
    0x769275E5u, 0x7C87CD8Fu, 0x5D8CD0B4u, 0x579968DEu, 0x49A7A060u, 0x43B2180Au,
    0x75DA311Cu, 0x7FCF8976u, 0x61F141C8u, 0x6BE4F9A2u, 0x0D2113E4u, 0x0734AB8Eu,
    0x190A6330u, 0x131FDB5Au, 0x2577F24Cu, 0x2F624A26u, 0x315C8298u, 0x3B493AF2u,
    0x60C97D9Fu, 0x6ADCC5F5u, 0x74E20D4Bu, 0x7EF7B521u, 0x489F9C37u, 0x428A245Du,
    0x5CB4ECE3u, 0x56A15489u, 0x3064BECFu, 0x3A7106A5u, 0x244FCE1Bu, 0x2E5A7671u,
    0x18325F67u, 0x1227E70Du, 0x0C192FB3u, 0x060C97D9u,
};
inline uint32_t crcAnchorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameTable: reflected CRC table for polynomial 0x8A3617E9.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x6858EBBFu, 0xD0B1D77Eu, 0xB8E93CC1u, 0xB50F812Fu, 0xDD576A90u,
    0x65BE5651u, 0x0DE6BDEEu, 0x7E732D8Du, 0x162BC632u, 0xAEC2FAF3u, 0xC69A114Cu,
    0xCB7CACA2u, 0xA324471Du, 0x1BCD7BDCu, 0x73959063u, 0xFCE65B1Au, 0x94BEB0A5u,
    0x2C578C64u, 0x440F67DBu, 0x49E9DA35u, 0x21B1318Au, 0x99580D4Bu, 0xF100E6F4u,
    0x82957697u, 0xEACD9D28u, 0x5224A1E9u, 0x3A7C4A56u, 0x379AF7B8u, 0x5FC21C07u,
    0xE72B20C6u, 0x8F73CB79u, 0xEDA099E7u, 0x85F87258u, 0x3D114E99u, 0x5549A526u,
    0x58AF18C8u, 0x30F7F377u, 0x881ECFB6u, 0xE0462409u, 0x93D3B46Au, 0xFB8B5FD5u,
    0x43626314u, 0x2B3A88ABu, 0x26DC3545u, 0x4E84DEFAu, 0xF66DE23Bu, 0x9E350984u,
    0x1146C2FDu, 0x791E2942u, 0xC1F71583u, 0xA9AFFE3Cu, 0xA44943D2u, 0xCC11A86Du,
    0x74F894ACu, 0x1CA07F13u, 0x6F35EF70u, 0x076D04CFu, 0xBF84380Eu, 0xD7DCD3B1u,
    0xDA3A6E5Fu, 0xB26285E0u, 0x0A8BB921u, 0x62D3529Eu, 0xCF2D1C1Du, 0xA775F7A2u,
    0x1F9CCB63u, 0x77C420DCu, 0x7A229D32u, 0x127A768Du, 0xAA934A4Cu, 0xC2CBA1F3u,
    0xB15E3190u, 0xD906DA2Fu, 0x61EFE6EEu, 0x09B70D51u, 0x0451B0BFu, 0x6C095B00u,
    0xD4E067C1u, 0xBCB88C7Eu, 0x33CB4707u, 0x5B93ACB8u, 0xE37A9079u, 0x8B227BC6u,
    0x86C4C628u, 0xEE9C2D97u, 0x56751156u, 0x3E2DFAE9u, 0x4DB86A8Au, 0x25E08135u,
    0x9D09BDF4u, 0xF551564Bu, 0xF8B7EBA5u, 0x90EF001Au, 0x28063CDBu, 0x405ED764u,
    0x228D85FAu, 0x4AD56E45u, 0xF23C5284u, 0x9A64B93Bu, 0x978204D5u, 0xFFDAEF6Au,
    0x4733D3ABu, 0x2F6B3814u, 0x5CFEA877u, 0x34A643C8u, 0x8C4F7F09u, 0xE41794B6u,
    0xE9F12958u, 0x81A9C2E7u, 0x3940FE26u, 0x51181599u, 0xDE6BDEE0u, 0xB633355Fu,
    0x0EDA099Eu, 0x6682E221u, 0x6B645FCFu, 0x033CB470u, 0xBBD588B1u, 0xD38D630Eu,
    0xA018F36Du, 0xC84018D2u, 0x70A92413u, 0x18F1CFACu, 0x15177242u, 0x7D4F99FDu,
    0xC5A6A53Cu, 0xADFE4E83u, 0x8A3617E9u, 0xE26EFC56u, 0x5A87C097u, 0x32DF2B28u,
    0x3F3996C6u, 0x57617D79u, 0xEF8841B8u, 0x87D0AA07u, 0xF4453A64u, 0x9C1DD1DBu,
    0x24F4ED1Au, 0x4CAC06A5u, 0x414ABB4Bu, 0x291250F4u, 0x91FB6C35u, 0xF9A3878Au,
    0x76D04CF3u, 0x1E88A74Cu, 0xA6619B8Du, 0xCE397032u, 0xC3DFCDDCu, 0xAB872663u,
    0x136E1AA2u, 0x7B36F11Du, 0x08A3617Eu, 0x60FB8AC1u, 0xD812B600u, 0xB04A5DBFu,
    0xBDACE051u, 0xD5F40BEEu, 0x6D1D372Fu, 0x0545DC90u, 0x67968E0Eu, 0x0FCE65B1u,
    0xB7275970u, 0xDF7FB2CFu, 0xD2990F21u, 0xBAC1E49Eu, 0x0228D85Fu, 0x6A7033E0u,
    0x19E5A383u, 0x71BD483Cu, 0xC95474FDu, 0xA10C9F42u, 0xACEA22ACu, 0xC4B2C913u,
    0x7C5BF5D2u, 0x14031E6Du, 0x9B70D514u, 0xF3283EABu, 0x4BC1026Au, 0x2399E9D5u,
    0x2E7F543Bu, 0x4627BF84u, 0xFECE8345u, 0x969668FAu, 0xE503F899u, 0x8D5B1326u,
    0x35B22FE7u, 0x5DEAC458u, 0x500C79B6u, 0x38549209u, 0x80BDAEC8u, 0xE8E54577u,
    0x451B0BF4u, 0x2D43E04Bu, 0x95AADC8Au, 0xFDF23735u, 0xF0148ADBu, 0x984C6164u,
    0x20A55DA5u, 0x48FDB61Au, 0x3B682679u, 0x5330CDC6u, 0xEBD9F107u, 0x83811AB8u,
    0x8E67A756u, 0xE63F4CE9u, 0x5ED67028u, 0x368E9B97u, 0xB9FD50EEu, 0xD1A5BB51u,
    0x694C8790u, 0x01146C2Fu, 0x0CF2D1C1u, 0x64AA3A7Eu, 0xDC4306BFu, 0xB41BED00u,
    0xC78E7D63u, 0xAFD696DCu, 0x173FAA1Du, 0x7F6741A2u, 0x7281FC4Cu, 0x1AD917F3u,
    0xA2302B32u, 0xCA68C08Du, 0xA8BB9213u, 0xC0E379ACu, 0x780A456Du, 0x1052AED2u,
    0x1DB4133Cu, 0x75ECF883u, 0xCD05C442u, 0xA55D2FFDu, 0xD6C8BF9Eu, 0xBE905421u,
    0x067968E0u, 0x6E21835Fu, 0x63C73EB1u, 0x0B9FD50Eu, 0xB376E9CFu, 0xDB2E0270u,
    0x545DC909u, 0x3C0522B6u, 0x84EC1E77u, 0xECB4F5C8u, 0xE1524826u, 0x890AA399u,
    0x31E39F58u, 0x59BB74E7u, 0x2A2EE484u, 0x42760F3Bu, 0xFA9F33FAu, 0x92C7D845u,
    0x9F2165ABu, 0xF7798E14u, 0x4F90B2D5u, 0x27C8596Au,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
