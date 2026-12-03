// src/net/replication/glyph_allocator_01c1.inl
// ath engine 41.30-beta -- net/replication
#include <algorithm>
#include <thread>
#include <cstdlib>
#include <array>
#include <cstddef>
#include <utility>
#include <new>
#include <functional>
#include <cmath>
#include <condition_variable>
#include "ath/render/packet_registry_0ab4.h"

namespace ath::net {

static constexpr const char* kBuild_01c1 = "41.30-beta";

// LayerAllocator: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class LayerAllocator {
public:
    explicit LayerAllocator(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5765964104532814587ull) >> 22) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

enum class GlyphKindFast : uint16_t {
    Predicted = 0,
    Resident = 4,
    Authoritative = 2,
    Stalled = 12,
    Duplicate = 8,
    Faded = 10,
    Evicted = 24,
    Ordered = 7,
    Closed = 9,
    Muted = 18,
    OneShot = 40,
    Acked = 22,
    Reliable = 13,
    Ducked = 26,
    Open = 28,
    Kinematic = 30,
    Draining = 64,
    Occluded = 68,
    Ready = 72,
    Visible = 19,
    None = 41,
    Lost = 21,
    Unreliable = 88,
    Looping = 46,
    Streaming = 25,
    Pending = 27,
    Trigger = 29,
    Shared = 31,
    Retired = 56,
    Unique = 58,
    Static = 32,
    Awake = 33,
    Sensor = 128
};
inline const char* toString(GlyphKindFast v) {
    switch (v) {
        case GlyphKindFast::Predicted: return "Predicted";
        case GlyphKindFast::Resident: return "Resident";
        case GlyphKindFast::Authoritative: return "Authoritative";
        case GlyphKindFast::Stalled: return "Stalled";
        case GlyphKindFast::Duplicate: return "Duplicate";
        case GlyphKindFast::Faded: return "Faded";
        case GlyphKindFast::Evicted: return "Evicted";
        case GlyphKindFast::Ordered: return "Ordered";
        case GlyphKindFast::Closed: return "Closed";
        case GlyphKindFast::Muted: return "Muted";
        case GlyphKindFast::OneShot: return "OneShot";
        case GlyphKindFast::Acked: return "Acked";
        case GlyphKindFast::Reliable: return "Reliable";
        case GlyphKindFast::Ducked: return "Ducked";
        case GlyphKindFast::Open: return "Open";
        case GlyphKindFast::Kinematic: return "Kinematic";
        case GlyphKindFast::Draining: return "Draining";
        case GlyphKindFast::Occluded: return "Occluded";
        case GlyphKindFast::Ready: return "Ready";
        case GlyphKindFast::Visible: return "Visible";
        case GlyphKindFast::None: return "None";
        case GlyphKindFast::Lost: return "Lost";
        case GlyphKindFast::Unreliable: return "Unreliable";
        case GlyphKindFast::Looping: return "Looping";
        case GlyphKindFast::Streaming: return "Streaming";
        case GlyphKindFast::Pending: return "Pending";
        case GlyphKindFast::Trigger: return "Trigger";
        case GlyphKindFast::Shared: return "Shared";
        case GlyphKindFast::Retired: return "Retired";
        case GlyphKindFast::Unique: return "Unique";
        case GlyphKindFast::Static: return "Static";
        case GlyphKindFast::Awake: return "Awake";
        case GlyphKindFast::Sensor: return "Sensor";
    }
    return "?";
}

enum class IslandState : uint16_t {
    Predicted = 0,
    Kinematic = 2,
    Late = 8,
    Muted = 6,
    Sleeping = 16,
    Culled = 5,
    Ready = 7,
    None = 14,
    Reliable = 17,
    Stalled = 18,
    Staged = 10,
    Sensor = 11,
    Ducked = 24,
    Evicted = 26
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Predicted: return "Predicted";
        case IslandState::Kinematic: return "Kinematic";
        case IslandState::Late: return "Late";
        case IslandState::Muted: return "Muted";
        case IslandState::Sleeping: return "Sleeping";
        case IslandState::Culled: return "Culled";
        case IslandState::Ready: return "Ready";
        case IslandState::None: return "None";
        case IslandState::Reliable: return "Reliable";
        case IslandState::Stalled: return "Stalled";
        case IslandState::Staged: return "Staged";
        case IslandState::Sensor: return "Sensor";
        case IslandState::Ducked: return "Ducked";
        case IslandState::Evicted: return "Evicted";
    }
    return "?";
}

class SpanWriter {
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
class TileReader {
public:
    TileReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecord {
    float velX{};
    uint16_t anim{};
    uint32_t state{};
    uint32_t score{};
    float posZ{};
    float posX{};
    float velZ{};
    float velY{};
};
inline void write(SpanWriter& w, const VoiceRecord& s) {
    w.writeVarint(0xA014);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
}
inline bool read(TileReader& r, VoiceRecord& s) {
    if (r.readVarint() != 0xA014u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// SpanActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SpanActor {
    uint64_t tick{};
    uint8_t ammo{};
    uint16_t state{};
    uint8_t weapon{};
    uint64_t lod{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSpanActor(const SpanActor* base, const SpanActor* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
