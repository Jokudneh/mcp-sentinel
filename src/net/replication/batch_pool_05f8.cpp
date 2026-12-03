// src/net/replication/batch_pool_05f8.cpp
// ath engine 41.30-beta -- net/replication
#include <utility>
#include <functional>
#include <memory>
#include <array>
#include <algorithm>
#include <cstring>
#include <new>
#include <cstdint>
#include <string>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_05f8 = "41.30-beta";

// GlyphPlannerOrdered: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class GlyphPlannerOrdered {
public:
    explicit GlyphPlannerOrdered(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 9128110074336529693ull) >> 34) & mask_; }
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

// TokenSinkOrdered: ring of formatted log records; oldest overwritten when full.
class TokenSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class NodeModeLite : uint16_t {
    Idle = 0,
    Sleeping = 4,
    Predicted = 2,
    OneShot = 12,
    Dirty = 5,
    Stalled = 6,
    Visible = 7,
    Unique = 14,
    Authoritative = 8,
    Open = 9,
    Pending = 40,
    Staged = 11,
    Lost = 13,
    Kinematic = 52,
    Static = 56,
    Dynamic = 15,
    None = 16,
    Queued = 68,
    Acked = 72,
    Reliable = 19,
    Culled = 20,
    Ordered = 21,
    Unreliable = 22,
    Active = 46,
    Streaming = 24,
    Late = 25,
    Duplicate = 26,
    Faded = 108,
    Trigger = 28,
    Clean = 116,
    Muted = 60,
    Locked = 31,
    Shared = 32
};
inline const char* toString(NodeModeLite v) {
    switch (v) {
        case NodeModeLite::Idle: return "Idle";
        case NodeModeLite::Sleeping: return "Sleeping";
        case NodeModeLite::Predicted: return "Predicted";
        case NodeModeLite::OneShot: return "OneShot";
        case NodeModeLite::Dirty: return "Dirty";
        case NodeModeLite::Stalled: return "Stalled";
        case NodeModeLite::Visible: return "Visible";
        case NodeModeLite::Unique: return "Unique";
        case NodeModeLite::Authoritative: return "Authoritative";
        case NodeModeLite::Open: return "Open";
        case NodeModeLite::Pending: return "Pending";
        case NodeModeLite::Staged: return "Staged";
        case NodeModeLite::Lost: return "Lost";
        case NodeModeLite::Kinematic: return "Kinematic";
        case NodeModeLite::Static: return "Static";
        case NodeModeLite::Dynamic: return "Dynamic";
        case NodeModeLite::None: return "None";
        case NodeModeLite::Queued: return "Queued";
        case NodeModeLite::Acked: return "Acked";
        case NodeModeLite::Reliable: return "Reliable";
        case NodeModeLite::Culled: return "Culled";
        case NodeModeLite::Ordered: return "Ordered";
        case NodeModeLite::Unreliable: return "Unreliable";
        case NodeModeLite::Active: return "Active";
        case NodeModeLite::Streaming: return "Streaming";
        case NodeModeLite::Late: return "Late";
        case NodeModeLite::Duplicate: return "Duplicate";
        case NodeModeLite::Faded: return "Faded";
        case NodeModeLite::Trigger: return "Trigger";
        case NodeModeLite::Clean: return "Clean";
        case NodeModeLite::Muted: return "Muted";
        case NodeModeLite::Locked: return "Locked";
        case NodeModeLite::Shared: return "Shared";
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
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputMsgLinear {
    uint8_t seq{};
    uint32_t ammo{};
    uint32_t score{};
    uint32_t anim{};
    int32_t flags{};
};
inline void write(SpanWriter& w, const InputMsgLinear& s) {
    w.writeVarint(0x69CF);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
}
inline bool read(CursorReader& r, InputMsgLinear& s) {
    if (r.readVarint() != 0x69CFu) return false;
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.anim = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

// EpochEntityDense: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EpochEntityDense {
    int32_t anim{};
    uint8_t stance{};
    uint64_t health{};
    int32_t score{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochEntityDense(const EpochEntityDense* base, const EpochEntityDense* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 32);
    }
    w.flush();
    return changed;
}

// FenceActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct FenceActor {
    uint32_t team{};
    int32_t stance{};
    int32_t weapon{};
    int32_t mask{};
    int32_t health{};
    uint8_t state{};
};
class RegionBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, RegionBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].state != base[i].state) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].state), 4);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
