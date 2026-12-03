// include/ath/net/handle_writer_008d.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cmath>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>
#include <cstring>
#include <cstddef>
#include <array>

namespace ath::net {

static constexpr const char* kBuild_008d = "41.30-beta";

// RegionActorFast: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct RegionActorFast {
    int32_t ping{};
    int32_t team{};
};
class TicketBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorFast(const RegionActorFast* base, const RegionActorFast* cur, size_t count, TicketBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 8);
    }
    w.flush();
    return changed;
}

// EntryHeader: wire header with sequence/ack window of 32 packets.
struct EntryHeader {
    uint16_t protocol = 0xE4AD;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class FrameWriter {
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
class BoneReaderShared {
public:
    BoneReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileRecordLinear {
    uint16_t weapon{};
    float yaw{};
    int32_t anim{};
    int32_t entityId{};
    uint64_t flags{};
    float pitch{};
    float posX{};
    int32_t lod{};
};
inline void write(FrameWriter& w, const TileRecordLinear& s) {
    w.writeVarint(0xA024);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
}
inline bool read(BoneReaderShared& r, TileRecordLinear& s) {
    if (r.readVarint() != 0xA024u) return false;
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.anim = static_cast<int32_t>(r.readBits(16));
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
