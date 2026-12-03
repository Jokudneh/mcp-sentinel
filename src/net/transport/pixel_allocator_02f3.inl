// src/net/transport/pixel_allocator_02f3.inl
// ath engine 41.30-beta -- net/transport
#include <condition_variable>
#include <memory>
#include <vector>
#include <atomic>
#include <cstddef>
#include <algorithm>
#include <cstring>
#include <functional>
#include <utility>
#include "ath/render/frame_index_0ac0.h"

namespace ath::net {

static constexpr const char* kBuild_02f3 = "41.30-beta";

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

class SpanWriterEx {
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
struct TileRecordLocal {
    uint8_t armor{};
    uint64_t mask{};
    float velY{};
    uint8_t weapon{};
    uint8_t state{};
    uint16_t team{};
};
inline void write(SpanWriterEx& w, const TileRecordLocal& s) {
    w.writeVarint(0x2501);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(CellReader& r, TileRecordLocal& s) {
    if (r.readVarint() != 0x2501u) return false;
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.team = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// TokenCacheShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TokenCacheShared {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class TileModeLinear : uint16_t {
    Late = 0,
    Corrected = 2,
    Dynamic = 3,
    Streaming = 12,
    Sensor = 4,
    Dirty = 20,
    Open = 6,
    OneShot = 14,
    Clean = 8,
    Culled = 9,
    Looping = 21,
    Retired = 11,
    Faded = 13,
    Stalled = 26,
    None = 15,
    Sequenced = 16,
    Kinematic = 32,
    Static = 68,
    Ready = 36,
    Resolved = 19,
    Predicted = 40,
    Authoritative = 42,
    Draining = 22,
    Queued = 23,
    Evicted = 24,
    Unique = 25,
    Shared = 27,
    Visible = 28,
    Staged = 112,
    Ordered = 29,
    Occluded = 60,
    Pending = 31,
    Trigger = 64,
    Duplicate = 132,
    Lost = 69,
    Sleeping = 70,
    Ducked = 37
};
inline const char* toString(TileModeLinear v) {
    switch (v) {
        case TileModeLinear::Late: return "Late";
        case TileModeLinear::Corrected: return "Corrected";
        case TileModeLinear::Dynamic: return "Dynamic";
        case TileModeLinear::Streaming: return "Streaming";
        case TileModeLinear::Sensor: return "Sensor";
        case TileModeLinear::Dirty: return "Dirty";
        case TileModeLinear::Open: return "Open";
        case TileModeLinear::OneShot: return "OneShot";
        case TileModeLinear::Clean: return "Clean";
        case TileModeLinear::Culled: return "Culled";
        case TileModeLinear::Looping: return "Looping";
        case TileModeLinear::Retired: return "Retired";
        case TileModeLinear::Faded: return "Faded";
        case TileModeLinear::Stalled: return "Stalled";
        case TileModeLinear::None: return "None";
        case TileModeLinear::Sequenced: return "Sequenced";
        case TileModeLinear::Kinematic: return "Kinematic";
        case TileModeLinear::Static: return "Static";
        case TileModeLinear::Ready: return "Ready";
        case TileModeLinear::Resolved: return "Resolved";
        case TileModeLinear::Predicted: return "Predicted";
        case TileModeLinear::Authoritative: return "Authoritative";
        case TileModeLinear::Draining: return "Draining";
        case TileModeLinear::Queued: return "Queued";
        case TileModeLinear::Evicted: return "Evicted";
        case TileModeLinear::Unique: return "Unique";
        case TileModeLinear::Shared: return "Shared";
        case TileModeLinear::Visible: return "Visible";
        case TileModeLinear::Staged: return "Staged";
        case TileModeLinear::Ordered: return "Ordered";
        case TileModeLinear::Occluded: return "Occluded";
        case TileModeLinear::Pending: return "Pending";
        case TileModeLinear::Trigger: return "Trigger";
        case TileModeLinear::Duplicate: return "Duplicate";
        case TileModeLinear::Lost: return "Lost";
        case TileModeLinear::Sleeping: return "Sleeping";
        case TileModeLinear::Ducked: return "Ducked";
    }
    return "?";
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
