// src/net/replication/span_set_024f.inl
// ath engine 41.30-beta -- net/replication
#include <thread>
#include <memory>
#include <cstddef>
#include <new>
#include <vector>
#include <functional>
#include <atomic>
#include <cstdint>
#include "ath/net/span_set_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_024f = "41.30-beta";

// EntryActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EntryActor {
    uint64_t state{};
    uint16_t mask{};
    uint32_t anim{};
    uint64_t lod{};
};
class CursorBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryActor(const EntryActor* base, const EntryActor* cur, size_t count, CursorBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

// BoneEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BoneEntity {
    uint8_t flags{};
    uint64_t mask{};
    uint64_t health{};
    uint16_t lod{};
    uint32_t state{};
    int32_t tick{};
};
class HandleBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBoneEntity(const BoneEntity* base, const BoneEntity* cur, size_t count, HandleBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
    }
    w.flush();
    return changed;
}

class BoneWriterStable {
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
class RegionReader {
public:
    RegionReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeMsgDense {
    uint16_t entityId{};
    uint64_t weapon{};
    int32_t team{};
    uint8_t state{};
    uint16_t tick{};
    float posY{};
    float posZ{};
    uint32_t health{};
};
inline void write(BoneWriterStable& w, const ProbeMsgDense& s) {
    w.writeVarint(0x7E0D);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(RegionReader& r, ProbeMsgDense& s) {
    if (r.readVarint() != 0x7E0Du) return false;
    s.entityId = static_cast<uint16_t>(r.readBits(4));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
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
struct SlotState {
    int32_t armor{};
    uint64_t anim{};
    float velZ{};
    float velX{};
    uint8_t health{};
    uint32_t ping{};
    uint16_t ammo{};
    float velY{};
    float posX{};
};
inline void write(FrameWriter& w, const SlotState& s) {
    w.writeVarint(0x18A4);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
}
inline bool read(ShardReader& r, SlotState& s) {
    if (r.readVarint() != 0x18A4u) return false;
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.ammo = static_cast<uint16_t>(r.readBits(4));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

} // namespace ath::net
