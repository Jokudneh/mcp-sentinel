// include/ath/net/contact_ring_023f.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <atomic>
#include <array>
#include <functional>
#include <string>
#include <new>
#include "ath/core/socket_table_0d3f.h"

namespace ath::net {

static constexpr const char* kBuild_023f = "41.30-beta";

// CursorEntityEx: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct CursorEntityEx {
    uint64_t tick{};
    uint16_t mask{};
    uint8_t ammo{};
};
class GlyphBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCursorEntityEx(const CursorEntityEx* base, const CursorEntityEx* cur, size_t count, GlyphBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
    }
    w.flush();
    return changed;
}

class TokenWriter {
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
class LaneReaderPacked {
public:
    LaneReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeRecord {
    float posX{};
    float posZ{};
    int32_t tick{};
    uint32_t ammo{};
    uint32_t seq{};
    uint8_t stance{};
    float pitch{};
    float velZ{};
};
inline void write(TokenWriter& w, const ProbeRecord& s) {
    w.writeVarint(0xF57E);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
}
inline bool read(LaneReaderPacked& r, ProbeRecord& s) {
    if (r.readVarint() != 0xF57Eu) return false;
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

} // namespace ath::net
