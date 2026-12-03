// include/ath/net/slot_table_00d0.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <algorithm>
#include <vector>
#include <cstdint>
#include <array>
#include <thread>
#include <utility>
#include <atomic>
#include <string>
#include "ath/core/pixel_heap_09ca.h"

namespace ath::net {

static constexpr const char* kBuild_00d0 = "41.30-beta";

inline uint32_t hashHandleMixEx(const void* data, size_t n, uint32_t seed = 0xEED0EC65u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x315C7AE9u; k = (k << 16) | (k >> 16); k *= 0x0F5BEA31u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x28FDC38Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x315C7AE9u; t = (t << 16) | (t >> 16); t *= 0x0F5BEA31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class IslandWriterOrdered {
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
class TokenReader {
public:
    TokenReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateDense {
    float yaw{};
    float pitch{};
    float posX{};
    float posY{};
    uint32_t armor{};
    float velZ{};
    uint16_t flags{};
};
inline void write(IslandWriterOrdered& w, const FrameStateDense& s) {
    w.writeVarint(0x15C4);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
}
inline bool read(TokenReader& r, FrameStateDense& s) {
    if (r.readVarint() != 0x15C4u) return false;
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.armor = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.flags = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

// SpanHeaderLocal: wire header with sequence/ack window of 16 packets.
struct SpanHeaderLocal {
    uint16_t protocol = 0x4183;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class GlyphWriter {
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
struct FrameRecordMt {
    float velZ{};
    uint16_t entityId{};
    uint8_t lod{};
    uint16_t flags{};
    int32_t ammo{};
    float yaw{};
};
inline void write(GlyphWriter& w, const FrameRecordMt& s) {
    w.writeVarint(0xAC2C);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
}
inline bool read(CellReader& r, FrameRecordMt& s) {
    if (r.readVarint() != 0xAC2Cu) return false;
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.entityId = static_cast<uint16_t>(r.readBits(16));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// SlotEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct SlotEntity {
    uint64_t mask{};
    uint8_t weapon{};
    uint8_t tick{};
    uint32_t armor{};
    uint16_t score{};
    uint64_t state{};
};
class RegionBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotEntity(const SlotEntity* base, const SlotEntity* cur, size_t count, RegionBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        if (cur[i].state != base[i].state) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].state), 32);
    }
    w.flush();
    return changed;
}

// SpanHeaderShared: wire header with sequence/ack window of 32 packets.
struct SpanHeaderShared {
    uint16_t protocol = 0x0B2D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderShared& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderShared& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EpochHeaderStable: wire header with sequence/ack window of 16 packets.
struct EpochHeaderStable {
    uint16_t protocol = 0x402C;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashSocketMixOrdered(const void* data, size_t n, uint32_t seed = 0xEE0FA208u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3B5F9C09u; k = (k << 15) | (k >> 17); k *= 0x94FF0805u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEA7D029Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3B5F9C09u; t = (t << 15) | (t >> 17); t *= 0x94FF0805u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchHeader: wire header with sequence/ack window of 16 packets.
struct BatchHeader {
    uint16_t protocol = 0xBC79;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// AnchorHeaderLocal: wire header with sequence/ack window of 32 packets.
struct AnchorHeaderLocal {
    uint16_t protocol = 0xF19C;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(AnchorHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const AnchorHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xDB8459E4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDDD3F66Fu; k = (k << 16) | (k >> 16); k *= 0x11D3B44Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0CBFC4D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDDD3F66Fu; t = (t << 16) | (t >> 16); t *= 0x11D3B44Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneHeaderDense: wire header with sequence/ack window of 32 packets.
struct LaneHeaderDense {
    uint16_t protocol = 0xA177;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LaneHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LaneHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// FenceHeaderSparse: wire header with sequence/ack window of 16 packets.
struct FenceHeaderSparse {
    uint16_t protocol = 0x58DF;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeaderSparse& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeaderSparse& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// InputActorShared: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct InputActorShared {
    uint16_t flags{};
    uint16_t state{};
    uint32_t weapon{};
    uint32_t entityId{};
};
class ShardBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaInputActorShared(const InputActorShared* base, const InputActorShared* cur, size_t count, ShardBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
    }
    w.flush();
    return changed;
}

// BoneTable: reflected CRC table for polynomial 0xE1E52425.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x8860654Au, 0xD30A82DFu, 0x5B6AE795u, 0x65DF4DF5u, 0xEDBF28BFu,
    0xB6D5CF2Au, 0x3EB5AA60u, 0xCBBE9BEAu, 0x43DEFEA0u, 0x18B41935u, 0x90D47C7Fu,
    0xAE61D61Fu, 0x2601B355u, 0x7D6B54C0u, 0xF50B318Au, 0x54B77F9Fu, 0xDCD71AD5u,
    0x87BDFD40u, 0x0FDD980Au, 0x3168326Au, 0xB9085720u, 0xE262B0B5u, 0x6A02D5FFu,
    0x9F09E475u, 0x1769813Fu, 0x4C0366AAu, 0xC46303E0u, 0xFAD6A980u, 0x72B6CCCAu,
    0x29DC2B5Fu, 0xA1BC4E15u, 0xA96EFF3Eu, 0x210E9A74u, 0x7A647DE1u, 0xF20418ABu,
    0xCCB1B2CBu, 0x44D1D781u, 0x1FBB3014u, 0x97DB555Eu, 0x62D064D4u, 0xEAB0019Eu,
    0xB1DAE60Bu, 0x39BA8341u, 0x070F2921u, 0x8F6F4C6Bu, 0xD405ABFEu, 0x5C65CEB4u,
    0xFDD980A1u, 0x75B9E5EBu, 0x2ED3027Eu, 0xA6B36734u, 0x9806CD54u, 0x1066A81Eu,
    0x4B0C4F8Bu, 0xC36C2AC1u, 0x36671B4Bu, 0xBE077E01u, 0xE56D9994u, 0x6D0DFCDEu,
    0x53B856BEu, 0xDBD833F4u, 0x80B2D461u, 0x08D2B12Bu, 0x9117B637u, 0x1977D37Du,
    0x421D34E8u, 0xCA7D51A2u, 0xF4C8FBC2u, 0x7CA89E88u, 0x27C2791Du, 0xAFA21C57u,
    0x5AA92DDDu, 0xD2C94897u, 0x89A3AF02u, 0x01C3CA48u, 0x3F766028u, 0xB7160562u,
    0xEC7CE2F7u, 0x641C87BDu, 0xC5A0C9A8u, 0x4DC0ACE2u, 0x16AA4B77u, 0x9ECA2E3Du,
    0xA07F845Du, 0x281FE117u, 0x73750682u, 0xFB1563C8u, 0x0E1E5242u, 0x867E3708u,
    0xDD14D09Du, 0x5574B5D7u, 0x6BC11FB7u, 0xE3A17AFDu, 0xB8CB9D68u, 0x30ABF822u,
    0x38794909u, 0xB0192C43u, 0xEB73CBD6u, 0x6313AE9Cu, 0x5DA604FCu, 0xD5C661B6u,
    0x8EAC8623u, 0x06CCE369u, 0xF3C7D2E3u, 0x7BA7B7A9u, 0x20CD503Cu, 0xA8AD3576u,
    0x96189F16u, 0x1E78FA5Cu, 0x45121DC9u, 0xCD727883u, 0x6CCE3696u, 0xE4AE53DCu,
    0xBFC4B449u, 0x37A4D103u, 0x09117B63u, 0x81711E29u, 0xDA1BF9BCu, 0x527B9CF6u,
    0xA770AD7Cu, 0x2F10C836u, 0x747A2FA3u, 0xFC1A4AE9u, 0xC2AFE089u, 0x4ACF85C3u,
    0x11A56256u, 0x99C5071Cu, 0xE1E52425u, 0x6985416Fu, 0x32EFA6FAu, 0xBA8FC3B0u,
    0x843A69D0u, 0x0C5A0C9Au, 0x5730EB0Fu, 0xDF508E45u, 0x2A5BBFCFu, 0xA23BDA85u,
    0xF9513D10u, 0x7131585Au, 0x4F84F23Au, 0xC7E49770u, 0x9C8E70E5u, 0x14EE15AFu,
    0xB5525BBAu, 0x3D323EF0u, 0x6658D965u, 0xEE38BC2Fu, 0xD08D164Fu, 0x58ED7305u,
    0x03879490u, 0x8BE7F1DAu, 0x7EECC050u, 0xF68CA51Au, 0xADE6428Fu, 0x258627C5u,
    0x1B338DA5u, 0x9353E8EFu, 0xC8390F7Au, 0x40596A30u, 0x488BDB1Bu, 0xC0EBBE51u,
    0x9B8159C4u, 0x13E13C8Eu, 0x2D5496EEu, 0xA534F3A4u, 0xFE5E1431u, 0x763E717Bu,
    0x833540F1u, 0x0B5525BBu, 0x503FC22Eu, 0xD85FA764u, 0xE6EA0D04u, 0x6E8A684Eu,
    0x35E08FDBu, 0xBD80EA91u, 0x1C3CA484u, 0x945CC1CEu, 0xCF36265Bu, 0x47564311u,
    0x79E3E971u, 0xF1838C3Bu, 0xAAE96BAEu, 0x22890EE4u, 0xD7823F6Eu, 0x5FE25A24u,
    0x0488BDB1u, 0x8CE8D8FBu, 0xB25D729Bu, 0x3A3D17D1u, 0x6157F044u, 0xE937950Eu,
    0x70F29212u, 0xF892F758u, 0xA3F810CDu, 0x2B987587u, 0x152DDFE7u, 0x9D4DBAADu,
    0xC6275D38u, 0x4E473872u, 0xBB4C09F8u, 0x332C6CB2u, 0x68468B27u, 0xE026EE6Du,
    0xDE93440Du, 0x56F32147u, 0x0D99C6D2u, 0x85F9A398u, 0x2445ED8Du, 0xAC2588C7u,
    0xF74F6F52u, 0x7F2F0A18u, 0x419AA078u, 0xC9FAC532u, 0x929022A7u, 0x1AF047EDu,
    0xEFFB7667u, 0x679B132Du, 0x3CF1F4B8u, 0xB49191F2u, 0x8A243B92u, 0x02445ED8u,
    0x592EB94Du, 0xD14EDC07u, 0xD99C6D2Cu, 0x51FC0866u, 0x0A96EFF3u, 0x82F68AB9u,
    0xBC4320D9u, 0x34234593u, 0x6F49A206u, 0xE729C74Cu, 0x1222F6C6u, 0x9A42938Cu,
    0xC1287419u, 0x49481153u, 0x77FDBB33u, 0xFF9DDE79u, 0xA4F739ECu, 0x2C975CA6u,
    0x8D2B12B3u, 0x054B77F9u, 0x5E21906Cu, 0xD641F526u, 0xE8F45F46u, 0x60943A0Cu,
    0x3BFEDD99u, 0xB39EB8D3u, 0x46958959u, 0xCEF5EC13u, 0x959F0B86u, 0x1DFF6ECCu,
    0x234AC4ACu, 0xAB2AA1E6u, 0xF0404673u, 0x78202339u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
