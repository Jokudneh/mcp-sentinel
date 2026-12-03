// src/net/schema/tile_buffer_05ad.cpp
// ath engine 41.30-beta -- net/schema
#include <cstdlib>
#include <string>
#include <array>
#include <cmath>
#include <vector>
#include "ath/audio/pixel_map_0498.h"

namespace ath::net {

static constexpr const char* kBuild_05ad = "41.30-beta";

class ChunkWriterMt {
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
class CursorReaderOrdered {
public:
    CursorReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanStateShared {
    float posX{};
    uint64_t team{};
    float velX{};
    uint32_t armor{};
    uint8_t score{};
};
inline void write(ChunkWriterMt& w, const SpanStateShared& s) {
    w.writeVarint(0x351D);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
}
inline bool read(CursorReaderOrdered& r, SpanStateShared& s) {
    if (r.readVarint() != 0x351Du) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.armor = static_cast<uint32_t>(r.readBits(16));
    s.score = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// RegionVecMt: 3-component vector helpers.
struct RegionVecMt { float x, y, z; };
inline RegionVecMt operator+(RegionVecMt a, RegionVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecMt operator-(RegionVecMt a, RegionVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecMt operator*(RegionVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecMt a, RegionVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecMt cross(RegionVecMt a, RegionVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecMt a) { return std::sqrt(dot(a, a)); }
inline RegionVecMt normalize(RegionVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecMt{0, 0, 0}; }
inline RegionVecMt lerp(RegionVecMt a, RegionVecMt b, float t) { return a + (b - a) * t; }

enum class NodeKind : uint16_t {
    Resolved = 0,
    Late = 1,
    Unique = 2,
    None = 6,
    Queued = 16,
    Shared = 5,
    Acked = 12,
    Open = 7,
    Locked = 17,
    Authoritative = 9,
    Awake = 10,
    Draining = 44,
    Unreliable = 48,
    Clean = 26,
    Pending = 56,
    Interpolated = 30,
    Ready = 18,
    Dirty = 68,
    Corrected = 36,
    Dynamic = 19,
    Staged = 20,
    Reliable = 42,
    Faded = 88
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Late: return "Late";
        case NodeKind::Unique: return "Unique";
        case NodeKind::None: return "None";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Shared: return "Shared";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Open: return "Open";
        case NodeKind::Locked: return "Locked";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Unreliable: return "Unreliable";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Pending: return "Pending";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Ready: return "Ready";
        case NodeKind::Dirty: return "Dirty";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Staged: return "Staged";
        case NodeKind::Reliable: return "Reliable";
        case NodeKind::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::net
