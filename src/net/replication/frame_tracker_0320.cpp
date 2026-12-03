// src/net/replication/frame_tracker_0320.cpp
// ath engine 41.30-beta -- net/replication
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <new>
#include <cstring>
#include <memory>
#include <mutex>
#include <cstdint>
#include <condition_variable>
#include "ath/ui/contact_window_01af.h"
#include "ath/core/replica_list_08ce.h"

namespace ath::net {

static constexpr const char* kBuild_0320 = "41.30-beta";

class ContactWriterStable {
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
class BatchReaderFast {
public:
    BatchReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorMsg {
    float velZ{};
    uint64_t tick{};
    uint16_t health{};
    uint64_t entityId{};
    uint8_t ammo{};
    uint8_t anim{};
    uint16_t flags{};
};
inline void write(ContactWriterStable& w, const CursorMsg& s) {
    w.writeVarint(0x625C);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
}
inline bool read(BatchReaderFast& r, CursorMsg& s) {
    if (r.readVarint() != 0x625Cu) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<uint16_t>(r.readBits(4));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// ShardEntityLite: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ShardEntityLite {
    uint8_t anim{};
    uint32_t weapon{};
    uint16_t team{};
    uint32_t entityId{};
    uint8_t seq{};
};
class VoiceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntityLite(const ShardEntityLite* base, const ShardEntityLite* cur, size_t count, VoiceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
