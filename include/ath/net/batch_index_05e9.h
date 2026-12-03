// include/ath/net/batch_index_05e9.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstddef>
#include <memory>
#include <mutex>
#include <atomic>
#include <cstring>
#include <algorithm>
#include "ath/ui/pixel_buffer_0beb.h"

namespace ath::net {

static constexpr const char* kBuild_05e9 = "41.30-beta";

class FenceWriterDense {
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
class ShardReader {
public:
    ShardReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardRecordPacked {
    int32_t stance{};
    float velX{};
    uint16_t anim{};
    uint32_t mask{};
    uint32_t ping{};
    float posX{};
    uint8_t weapon{};
    uint64_t entityId{};
    float pitch{};
};
inline void write(FenceWriterDense& w, const ShardRecordPacked& s) {
    w.writeVarint(0x047C);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
}
inline bool read(ShardReader& r, ShardRecordPacked& s) {
    if (r.readVarint() != 0x047Cu) return false;
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.anim = static_cast<uint16_t>(r.readBits(4));
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// TokenHeaderSparse: wire header with sequence/ack window of 32 packets.
struct TokenHeaderSparse {
    uint16_t protocol = 0x4A6C;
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

// FenceHeaderPacked: wire header with sequence/ack window of 32 packets.
struct FenceHeaderPacked {
    uint16_t protocol = 0xFCDA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class IslandWriterLite {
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
class TileReaderFast {
public:
    TileReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BatchRecordLocal {
    uint64_t stance{};
    float velX{};
    uint8_t weapon{};
    float posX{};
    uint64_t team{};
};
inline void write(IslandWriterLite& w, const BatchRecordLocal& s) {
    w.writeVarint(0x947C);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
}
inline bool read(TileReaderFast& r, BatchRecordLocal& s) {
    if (r.readVarint() != 0x947Cu) return false;
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.team = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// BoneTablePacked: reflected CRC table for polynomial 0x8BA3AE9B.
static const uint32_t kBoneTablePacked[256] = {
    0x00000000u, 0x296B18A8u, 0x52D63150u, 0x7BBD29F8u, 0xA5AC62A0u, 0x8CC77A08u,
    0xF77A53F0u, 0xDE114B58u, 0x5C1F9877u, 0x757480DFu, 0x0EC9A927u, 0x27A2B18Fu,
    0xF9B3FAD7u, 0xD0D8E27Fu, 0xAB65CB87u, 0x820ED32Fu, 0xB83F30EEu, 0x91542846u,
    0xEAE901BEu, 0xC3821916u, 0x1D93524Eu, 0x34F84AE6u, 0x4F45631Eu, 0x662E7BB6u,
    0xE420A899u, 0xCD4BB031u, 0xB6F699C9u, 0x9F9D8161u, 0x418CCA39u, 0x68E7D291u,
    0x135AFB69u, 0x3A31E3C1u, 0x67393CEBu, 0x4E522443u, 0x35EF0DBBu, 0x1C841513u,
    0xC2955E4Bu, 0xEBFE46E3u, 0x90436F1Bu, 0xB92877B3u, 0x3B26A49Cu, 0x124DBC34u,
    0x69F095CCu, 0x409B8D64u, 0x9E8AC63Cu, 0xB7E1DE94u, 0xCC5CF76Cu, 0xE537EFC4u,
    0xDF060C05u, 0xF66D14ADu, 0x8DD03D55u, 0xA4BB25FDu, 0x7AAA6EA5u, 0x53C1760Du,
    0x287C5FF5u, 0x0117475Du, 0x83199472u, 0xAA728CDAu, 0xD1CFA522u, 0xF8A4BD8Au,
    0x26B5F6D2u, 0x0FDEEE7Au, 0x7463C782u, 0x5D08DF2Au, 0xCE7279D6u, 0xE719617Eu,
    0x9CA44886u, 0xB5CF502Eu, 0x6BDE1B76u, 0x42B503DEu, 0x39082A26u, 0x1063328Eu,
    0x926DE1A1u, 0xBB06F909u, 0xC0BBD0F1u, 0xE9D0C859u, 0x37C18301u, 0x1EAA9BA9u,
    0x6517B251u, 0x4C7CAAF9u, 0x764D4938u, 0x5F265190u, 0x249B7868u, 0x0DF060C0u,
    0xD3E12B98u, 0xFA8A3330u, 0x81371AC8u, 0xA85C0260u, 0x2A52D14Fu, 0x0339C9E7u,
    0x7884E01Fu, 0x51EFF8B7u, 0x8FFEB3EFu, 0xA695AB47u, 0xDD2882BFu, 0xF4439A17u,
    0xA94B453Du, 0x80205D95u, 0xFB9D746Du, 0xD2F66CC5u, 0x0CE7279Du, 0x258C3F35u,
    0x5E3116CDu, 0x775A0E65u, 0xF554DD4Au, 0xDC3FC5E2u, 0xA782EC1Au, 0x8EE9F4B2u,
    0x50F8BFEAu, 0x7993A742u, 0x022E8EBAu, 0x2B459612u, 0x117475D3u, 0x381F6D7Bu,
    0x43A24483u, 0x6AC95C2Bu, 0xB4D81773u, 0x9DB30FDBu, 0xE60E2623u, 0xCF653E8Bu,
    0x4D6BEDA4u, 0x6400F50Cu, 0x1FBDDCF4u, 0x36D6C45Cu, 0xE8C78F04u, 0xC1AC97ACu,
    0xBA11BE54u, 0x937AA6FCu, 0x8BA3AE9Bu, 0xA2C8B633u, 0xD9759FCBu, 0xF01E8763u,
    0x2E0FCC3Bu, 0x0764D493u, 0x7CD9FD6Bu, 0x55B2E5C3u, 0xD7BC36ECu, 0xFED72E44u,
    0x856A07BCu, 0xAC011F14u, 0x7210544Cu, 0x5B7B4CE4u, 0x20C6651Cu, 0x09AD7DB4u,
    0x339C9E75u, 0x1AF786DDu, 0x614AAF25u, 0x4821B78Du, 0x9630FCD5u, 0xBF5BE47Du,
    0xC4E6CD85u, 0xED8DD52Du, 0x6F830602u, 0x46E81EAAu, 0x3D553752u, 0x143E2FFAu,
    0xCA2F64A2u, 0xE3447C0Au, 0x98F955F2u, 0xB1924D5Au, 0xEC9A9270u, 0xC5F18AD8u,
    0xBE4CA320u, 0x9727BB88u, 0x4936F0D0u, 0x605DE878u, 0x1BE0C180u, 0x328BD928u,
    0xB0850A07u, 0x99EE12AFu, 0xE2533B57u, 0xCB3823FFu, 0x152968A7u, 0x3C42700Fu,
    0x47FF59F7u, 0x6E94415Fu, 0x54A5A29Eu, 0x7DCEBA36u, 0x067393CEu, 0x2F188B66u,
    0xF109C03Eu, 0xD862D896u, 0xA3DFF16Eu, 0x8AB4E9C6u, 0x08BA3AE9u, 0x21D12241u,
    0x5A6C0BB9u, 0x73071311u, 0xAD165849u, 0x847D40E1u, 0xFFC06919u, 0xD6AB71B1u,
    0x45D1D74Du, 0x6CBACFE5u, 0x1707E61Du, 0x3E6CFEB5u, 0xE07DB5EDu, 0xC916AD45u,
    0xB2AB84BDu, 0x9BC09C15u, 0x19CE4F3Au, 0x30A55792u, 0x4B187E6Au, 0x627366C2u,
    0xBC622D9Au, 0x95093532u, 0xEEB41CCAu, 0xC7DF0462u, 0xFDEEE7A3u, 0xD485FF0Bu,
    0xAF38D6F3u, 0x8653CE5Bu, 0x58428503u, 0x71299DABu, 0x0A94B453u, 0x23FFACFBu,
    0xA1F17FD4u, 0x889A677Cu, 0xF3274E84u, 0xDA4C562Cu, 0x045D1D74u, 0x2D3605DCu,
    0x568B2C24u, 0x7FE0348Cu, 0x22E8EBA6u, 0x0B83F30Eu, 0x703EDAF6u, 0x5955C25Eu,
    0x87448906u, 0xAE2F91AEu, 0xD592B856u, 0xFCF9A0FEu, 0x7EF773D1u, 0x579C6B79u,
    0x2C214281u, 0x054A5A29u, 0xDB5B1171u, 0xF23009D9u, 0x898D2021u, 0xA0E63889u,
    0x9AD7DB48u, 0xB3BCC3E0u, 0xC801EA18u, 0xE16AF2B0u, 0x3F7BB9E8u, 0x1610A140u,
    0x6DAD88B8u, 0x44C69010u, 0xC6C8433Fu, 0xEFA35B97u, 0x941E726Fu, 0xBD756AC7u,
    0x6364219Fu, 0x4A0F3937u, 0x31B210CFu, 0x18D90867u,
};
inline uint32_t crcBoneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
