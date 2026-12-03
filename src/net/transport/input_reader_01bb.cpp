// src/net/transport/input_reader_01bb.cpp
// ath engine 41.30-beta -- net/transport
#include <mutex>
#include <algorithm>
#include <cstddef>
#include <utility>
#include <atomic>
#include <cstdint>
#include <array>
#include <cmath>
#include "ath/ui/island_window_0900.h"

namespace ath::net {

static constexpr const char* kBuild_01bb = "41.30-beta";

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

class VoiceWriterSparse {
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
class GlyphReaderMt {
public:
    GlyphReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanState {
    int32_t health{};
    uint8_t team{};
    int32_t entityId{};
    uint32_t mask{};
    float velY{};
    float velZ{};
    float yaw{};
    uint16_t ping{};
};
inline void write(VoiceWriterSparse& w, const SpanState& s) {
    w.writeVarint(0x46A7);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(GlyphReaderMt& r, SpanState& s) {
    if (r.readVarint() != 0x46A7u) return false;
    s.health = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// BoneTableMt: reflected CRC table for polynomial 0x39CEA93D.
static const uint32_t kBoneTableMt[256] = {
    0x00000000u, 0x0F2978F0u, 0x1E52F1E0u, 0x117B8910u, 0x3CA5E3C0u, 0x338C9B30u,
    0x22F71220u, 0x2DDE6AD0u, 0x0AD695FBu, 0x05FFED0Bu, 0x1484641Bu, 0x1BAD1CEBu,
    0x3673763Bu, 0x395A0ECBu, 0x282187DBu, 0x2708FF2Bu, 0x15AD2BF6u, 0x1A845306u,
    0x0BFFDA16u, 0x04D6A2E6u, 0x2908C836u, 0x2621B0C6u, 0x375A39D6u, 0x38734126u,
    0x1F7BBE0Du, 0x1052C6FDu, 0x01294FEDu, 0x0E00371Du, 0x23DE5DCDu, 0x2CF7253Du,
    0x3D8CAC2Du, 0x32A5D4DDu, 0x2B5A57ECu, 0x24732F1Cu, 0x3508A60Cu, 0x3A21DEFCu,
    0x17FFB42Cu, 0x18D6CCDCu, 0x09AD45CCu, 0x06843D3Cu, 0x218CC217u, 0x2EA5BAE7u,
    0x3FDE33F7u, 0x30F74B07u, 0x1D2921D7u, 0x12005927u, 0x037BD037u, 0x0C52A8C7u,
    0x3EF77C1Au, 0x31DE04EAu, 0x20A58DFAu, 0x2F8CF50Au, 0x02529FDAu, 0x0D7BE72Au,
    0x1C006E3Au, 0x132916CAu, 0x3421E9E1u, 0x3B089111u, 0x2A731801u, 0x255A60F1u,
    0x08840A21u, 0x07AD72D1u, 0x16D6FBC1u, 0x19FF8331u, 0x2529FDA3u, 0x2A008553u,
    0x3B7B0C43u, 0x345274B3u, 0x198C1E63u, 0x16A56693u, 0x07DEEF83u, 0x08F79773u,
    0x2FFF6858u, 0x20D610A8u, 0x31AD99B8u, 0x3E84E148u, 0x135A8B98u, 0x1C73F368u,
    0x0D087A78u, 0x02210288u, 0x3084D655u, 0x3FADAEA5u, 0x2ED627B5u, 0x21FF5F45u,
    0x0C213595u, 0x03084D65u, 0x1273C475u, 0x1D5ABC85u, 0x3A5243AEu, 0x357B3B5Eu,
    0x2400B24Eu, 0x2B29CABEu, 0x06F7A06Eu, 0x09DED89Eu, 0x18A5518Eu, 0x178C297Eu,
    0x0E73AA4Fu, 0x015AD2BFu, 0x10215BAFu, 0x1F08235Fu, 0x32D6498Fu, 0x3DFF317Fu,
    0x2C84B86Fu, 0x23ADC09Fu, 0x04A53FB4u, 0x0B8C4744u, 0x1AF7CE54u, 0x15DEB6A4u,
    0x3800DC74u, 0x3729A484u, 0x26522D94u, 0x297B5564u, 0x1BDE81B9u, 0x14F7F949u,
    0x058C7059u, 0x0AA508A9u, 0x277B6279u, 0x28521A89u, 0x39299399u, 0x3600EB69u,
    0x11081442u, 0x1E216CB2u, 0x0F5AE5A2u, 0x00739D52u, 0x2DADF782u, 0x22848F72u,
    0x33FF0662u, 0x3CD67E92u, 0x39CEA93Du, 0x36E7D1CDu, 0x279C58DDu, 0x28B5202Du,
    0x056B4AFDu, 0x0A42320Du, 0x1B39BB1Du, 0x1410C3EDu, 0x33183CC6u, 0x3C314436u,
    0x2D4ACD26u, 0x2263B5D6u, 0x0FBDDF06u, 0x0094A7F6u, 0x11EF2EE6u, 0x1EC65616u,
    0x2C6382CBu, 0x234AFA3Bu, 0x3231732Bu, 0x3D180BDBu, 0x10C6610Bu, 0x1FEF19FBu,
    0x0E9490EBu, 0x01BDE81Bu, 0x26B51730u, 0x299C6FC0u, 0x38E7E6D0u, 0x37CE9E20u,
    0x1A10F4F0u, 0x15398C00u, 0x04420510u, 0x0B6B7DE0u, 0x1294FED1u, 0x1DBD8621u,
    0x0CC60F31u, 0x03EF77C1u, 0x2E311D11u, 0x211865E1u, 0x3063ECF1u, 0x3F4A9401u,
    0x18426B2Au, 0x176B13DAu, 0x06109ACAu, 0x0939E23Au, 0x24E788EAu, 0x2BCEF01Au,
    0x3AB5790Au, 0x359C01FAu, 0x0739D527u, 0x0810ADD7u, 0x196B24C7u, 0x16425C37u,
    0x3B9C36E7u, 0x34B54E17u, 0x25CEC707u, 0x2AE7BFF7u, 0x0DEF40DCu, 0x02C6382Cu,
    0x13BDB13Cu, 0x1C94C9CCu, 0x314AA31Cu, 0x3E63DBECu, 0x2F1852FCu, 0x20312A0Cu,
    0x1CE7549Eu, 0x13CE2C6Eu, 0x02B5A57Eu, 0x0D9CDD8Eu, 0x2042B75Eu, 0x2F6BCFAEu,
    0x3E1046BEu, 0x31393E4Eu, 0x1631C165u, 0x1918B995u, 0x08633085u, 0x074A4875u,
    0x2A9422A5u, 0x25BD5A55u, 0x34C6D345u, 0x3BEFABB5u, 0x094A7F68u, 0x06630798u,
    0x17188E88u, 0x1831F678u, 0x35EF9CA8u, 0x3AC6E458u, 0x2BBD6D48u, 0x249415B8u,
    0x039CEA93u, 0x0CB59263u, 0x1DCE1B73u, 0x12E76383u, 0x3F390953u, 0x301071A3u,
    0x216BF8B3u, 0x2E428043u, 0x37BD0372u, 0x38947B82u, 0x29EFF292u, 0x26C68A62u,
    0x0B18E0B2u, 0x04319842u, 0x154A1152u, 0x1A6369A2u, 0x3D6B9689u, 0x3242EE79u,
    0x23396769u, 0x2C101F99u, 0x01CE7549u, 0x0EE70DB9u, 0x1F9C84A9u, 0x10B5FC59u,
    0x22102884u, 0x2D395074u, 0x3C42D964u, 0x336BA194u, 0x1EB5CB44u, 0x119CB3B4u,
    0x00E73AA4u, 0x0FCE4254u, 0x28C6BD7Fu, 0x27EFC58Fu, 0x36944C9Fu, 0x39BD346Fu,
    0x14635EBFu, 0x1B4A264Fu, 0x0A31AF5Fu, 0x0518D7AFu,
};
inline uint32_t crcBoneTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class RegionWriter {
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
class FenceReaderLinear {
public:
    FenceReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactRecord {
    uint32_t score{};
    float pitch{};
    uint16_t stance{};
    uint16_t tick{};
    uint8_t entityId{};
    uint32_t weapon{};
    uint64_t state{};
    uint8_t anim{};
};
inline void write(RegionWriter& w, const ContactRecord& s) {
    w.writeVarint(0x773A);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
}
inline bool read(FenceReaderLinear& r, ContactRecord& s) {
    if (r.readVarint() != 0x773Au) return false;
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

class BatchWriterFast {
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
class BucketReaderSparse {
public:
    BucketReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TokenRecord {
    float velY{};
    int32_t flags{};
    uint8_t state{};
    uint16_t lod{};
    float velX{};
    uint64_t ping{};
};
inline void write(BatchWriterFast& w, const TokenRecord& s) {
    w.writeVarint(0xA468);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
}
inline bool read(BucketReaderSparse& r, TokenRecord& s) {
    if (r.readVarint() != 0xA468u) return false;
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.ping = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// ReplicaFilterMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ReplicaFilterMt {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// InputHeader: wire header with sequence/ack window of 32 packets.
struct InputHeader {
    uint16_t protocol = 0x9288;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(InputHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const InputHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// NodeCodecEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class NodeCodecEx {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class CursorWriter {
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
class BatchReaderMt {
public:
    BatchReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceState {
    int32_t flags{};
    float posY{};
    float velY{};
    uint8_t state{};
    uint64_t entityId{};
    float velZ{};
    uint8_t seq{};
    uint32_t tick{};
    uint64_t health{};
};
inline void write(CursorWriter& w, const VoiceState& s) {
    w.writeVarint(0x3F82);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(BatchReaderMt& r, VoiceState& s) {
    if (r.readVarint() != 0x3F82u) return false;
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.seq = static_cast<uint8_t>(r.readBits(8));
    s.tick = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class ChunkWriterSparse {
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
class ChannelReader {
public:
    ChannelReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    int32_t health{};
    float posZ{};
    uint8_t tick{};
    float velY{};
    uint64_t score{};
    uint32_t team{};
    uint16_t seq{};
    float velZ{};
    float posX{};
};
inline void write(ChunkWriterSparse& w, const SlotMsg& s) {
    w.writeVarint(0x7975);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
}
inline bool read(ChannelReader& r, SlotMsg& s) {
    if (r.readVarint() != 0x7975u) return false;
    s.health = static_cast<int32_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// TokenHeaderSparse: wire header with sequence/ack window of 32 packets.
struct TokenHeaderSparse {
    uint16_t protocol = 0xF449;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeaderSparse& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeaderSparse& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// SocketSinkFast: ring of formatted log records; oldest overwritten when full.
class SocketSinkFast {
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

class ShardWriterLinear {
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
class ProbeReaderFast {
public:
    ProbeReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketMsgShared {
    uint16_t seq{};
    float posY{};
    uint16_t armor{};
    float velX{};
    int32_t tick{};
    float velZ{};
    uint32_t lod{};
    int32_t score{};
};
inline void write(ShardWriterLinear& w, const PacketMsgShared& s) {
    w.writeVarint(0x22CF);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
}
inline bool read(ProbeReaderFast& r, PacketMsgShared& s) {
    if (r.readVarint() != 0x22CFu) return false;
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.armor = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.tick = static_cast<int32_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.lod = static_cast<uint32_t>(r.readBits(16));
    s.score = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

class TicketWriter {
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
class ContactReaderDense {
public:
    ContactReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceMsgPacked {
    float posY{};
    int32_t stance{};
    float posX{};
    float yaw{};
    uint16_t ping{};
};
inline void write(TicketWriter& w, const FenceMsgPacked& s) {
    w.writeVarint(0xA618);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(ContactReaderDense& r, FenceMsgPacked& s) {
    if (r.readVarint() != 0xA618u) return false;
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.ping = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

class PacketWriter {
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
class EpochReaderStable {
public:
    EpochReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerStateFast {
    uint32_t ping{};
    uint16_t seq{};
    uint16_t state{};
    uint64_t ammo{};
    uint8_t stance{};
    uint64_t team{};
    float velY{};
};
inline void write(PacketWriter& w, const LayerStateFast& s) {
    w.writeVarint(0xA45D);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
}
inline bool read(EpochReaderStable& r, LayerStateFast& s) {
    if (r.readVarint() != 0xA45Du) return false;
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.state = static_cast<uint16_t>(r.readBits(16));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// ShardHeader: wire header with sequence/ack window of 32 packets.
struct ShardHeader {
    uint16_t protocol = 0x65A9;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// NodeWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class NodeWriter {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
