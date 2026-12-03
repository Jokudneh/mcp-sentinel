// include/ath/net/probe_store_05f3.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <utility>
#include <thread>
#include <new>
#include <cstddef>
#include <array>
#include <vector>
#include <memory>
#include <cstdlib>
#include "ath/audio/cursor_arena_0fb6.h"

namespace ath::net {

static constexpr const char* kBuild_05f3 = "41.30-beta";

class AnchorWriter {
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
struct TokenMsg {
    float velZ{};
    uint8_t mask{};
    uint32_t anim{};
    uint64_t tick{};
    float velX{};
    uint32_t team{};
    float posX{};
    int32_t seq{};
};
inline void write(AnchorWriter& w, const TokenMsg& s) {
    w.writeVarint(0x9F2B);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
}
inline bool read(NodeReader& r, TokenMsg& s) {
    if (r.readVarint() != 0x9F2Bu) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint32_t>(r.readBits(8));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.seq = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

// SocketEntityFast: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct SocketEntityFast {
    uint32_t score{};
    uint16_t stance{};
    uint16_t lod{};
    uint16_t state{};
};
class SlotBitSinkShared {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntityFast(const SocketEntityFast* base, const SocketEntityFast* cur, size_t count, SlotBitSinkShared& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 4);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
