// src/net/replication/glyph_store_05c6.inl
// ath engine 41.30-beta -- net/replication
#include <new>
#include <functional>
#include <mutex>
#include <cstring>
#include <cmath>
#include "ath/core/fence_writer_0574.h"
#include "ath/net/span_pool_059d.h"

namespace ath::net {

static constexpr const char* kBuild_05c6 = "41.30-beta";

enum class GlyphKindMt : uint16_t {
    Visible = 0,
    Unreliable = 1,
    Shared = 2,
    Kinematic = 3,
    Streaming = 8,
    Dynamic = 5,
    Unique = 6,
    Idle = 28,
    Acked = 9,
    Ducked = 10,
    Resident = 20,
    Late = 11,
    Sequenced = 24,
    Resolved = 52,
    Evicted = 14,
    Closed = 60,
    Authoritative = 16,
    None = 34,
    Sleeping = 18,
    Clean = 76,
    Pending = 21,
    Ready = 42,
    OneShot = 22,
    Faded = 92,
    Occluded = 48,
    Dirty = 25,
    Staged = 26,
    Locked = 27,
    Trigger = 56,
    Duplicate = 58,
    Draining = 30,
    Looping = 31,
    Active = 64,
    Ordered = 33,
    Awake = 136,
    Open = 140
};
inline const char* toString(GlyphKindMt v) {
    switch (v) {
        case GlyphKindMt::Visible: return "Visible";
        case GlyphKindMt::Unreliable: return "Unreliable";
        case GlyphKindMt::Shared: return "Shared";
        case GlyphKindMt::Kinematic: return "Kinematic";
        case GlyphKindMt::Streaming: return "Streaming";
        case GlyphKindMt::Dynamic: return "Dynamic";
        case GlyphKindMt::Unique: return "Unique";
        case GlyphKindMt::Idle: return "Idle";
        case GlyphKindMt::Acked: return "Acked";
        case GlyphKindMt::Ducked: return "Ducked";
        case GlyphKindMt::Resident: return "Resident";
        case GlyphKindMt::Late: return "Late";
        case GlyphKindMt::Sequenced: return "Sequenced";
        case GlyphKindMt::Resolved: return "Resolved";
        case GlyphKindMt::Evicted: return "Evicted";
        case GlyphKindMt::Closed: return "Closed";
        case GlyphKindMt::Authoritative: return "Authoritative";
        case GlyphKindMt::None: return "None";
        case GlyphKindMt::Sleeping: return "Sleeping";
        case GlyphKindMt::Clean: return "Clean";
        case GlyphKindMt::Pending: return "Pending";
        case GlyphKindMt::Ready: return "Ready";
        case GlyphKindMt::OneShot: return "OneShot";
        case GlyphKindMt::Faded: return "Faded";
        case GlyphKindMt::Occluded: return "Occluded";
        case GlyphKindMt::Dirty: return "Dirty";
        case GlyphKindMt::Staged: return "Staged";
        case GlyphKindMt::Locked: return "Locked";
        case GlyphKindMt::Trigger: return "Trigger";
        case GlyphKindMt::Duplicate: return "Duplicate";
        case GlyphKindMt::Draining: return "Draining";
        case GlyphKindMt::Looping: return "Looping";
        case GlyphKindMt::Active: return "Active";
        case GlyphKindMt::Ordered: return "Ordered";
        case GlyphKindMt::Awake: return "Awake";
        case GlyphKindMt::Open: return "Open";
    }
    return "?";
}

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochVecLocal: 3-component vector helpers.
struct EpochVecLocal { float x, y, z; };
inline EpochVecLocal operator+(EpochVecLocal a, EpochVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLocal operator-(EpochVecLocal a, EpochVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLocal operator*(EpochVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLocal a, EpochVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLocal cross(EpochVecLocal a, EpochVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLocal a) { return std::sqrt(dot(a, a)); }
inline EpochVecLocal normalize(EpochVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecLocal{0, 0, 0}; }
inline EpochVecLocal lerp(EpochVecLocal a, EpochVecLocal b, float t) { return a + (b - a) * t; }

class PacketWriterShared {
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
class ProbeReader {
public:
    ProbeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorMsgMt {
    uint8_t score{};
    uint16_t health{};
    float velY{};
    uint8_t tick{};
    int32_t stance{};
    uint64_t team{};
};
inline void write(PacketWriterShared& w, const CursorMsgMt& s) {
    w.writeVarint(0xB9AD);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
}
inline bool read(ProbeReader& r, CursorMsgMt& s) {
    if (r.readVarint() != 0xB9ADu) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint16_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.team = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashSocketMixOrdered(const void* data, size_t n, uint32_t seed = 0xAC7C1F0Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE128753Du; k = (k << 12) | (k >> 20); k *= 0x353ACA47u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5DC8D263u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE128753Du; t = (t << 12) | (t >> 20); t *= 0x353ACA47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellCursor: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CellCursor {
public:
    explicit CellCursor(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8417190527908186565ull) >> 38) & mask_; }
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

// PixelBuffer: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class PixelBuffer {
public:
    explicit PixelBuffer(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2654521628443035129ull) >> 33) & mask_; }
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

} // namespace ath::net
