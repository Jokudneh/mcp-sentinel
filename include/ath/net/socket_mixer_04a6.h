// include/ath/net/socket_mixer_04a6.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <atomic>
#include <cstdint>
#include <new>
#include <condition_variable>
#include "ath/net/entry_tracker_03e1.h"

namespace ath::net {

static constexpr const char* kBuild_04a6 = "41.30-beta";

class ReplicaWriter {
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
class LaneReader {
public:
    LaneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsgSparse {
    uint8_t ping{};
    uint8_t score{};
    float velZ{};
    uint8_t health{};
    uint8_t seq{};
    uint16_t ammo{};
    float velX{};
};
inline void write(ReplicaWriter& w, const NodeMsgSparse& s) {
    w.writeVarint(0x01A4);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
}
inline bool read(LaneReader& r, NodeMsgSparse& s) {
    if (r.readVarint() != 0x01A4u) return false;
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint8_t>(r.readBits(8));
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint16_t>(r.readBits(4));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

class HandleWriterPacked {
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
struct SocketMsgSparse {
    float yaw{};
    int32_t health{};
    float posX{};
    int32_t armor{};
    int32_t state{};
    uint16_t ammo{};
    float velX{};
    uint32_t score{};
    uint32_t entityId{};
};
inline void write(HandleWriterPacked& w, const SocketMsgSparse& s) {
    w.writeVarint(0xDDC8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
}
inline bool read(CellReader& r, SocketMsgSparse& s) {
    if (r.readVarint() != 0xDDC8u) return false;
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.health = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<int32_t>(r.readBits(32));
    s.ammo = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// HandleActorStable: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct HandleActorStable {
    int32_t team{};
    uint32_t seq{};
    int32_t anim{};
};
class ChannelBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaHandleActorStable(const HandleActorStable* base, const HandleActorStable* cur, size_t count, ChannelBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
