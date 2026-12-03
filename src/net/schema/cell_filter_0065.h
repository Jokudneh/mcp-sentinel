// src/net/schema/cell_filter_0065.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstdint>
#include <new>
#include <mutex>
#include <array>
#include <atomic>
#include <cstdlib>
#include <thread>
#include <cmath>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_0065 = "41.30-beta";

class LayerWriterLinear {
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
class GlyphReaderPacked {
public:
    GlyphReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsg {
    uint64_t weapon{};
    int32_t ping{};
    int32_t anim{};
    uint32_t mask{};
    float velX{};
    float pitch{};
    int32_t lod{};
    int32_t ammo{};
};
inline void write(LayerWriterLinear& w, const ChunkMsg& s) {
    w.writeVarint(0x7767);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
}
inline bool read(GlyphReaderPacked& r, ChunkMsg& s) {
    if (r.readVarint() != 0x7767u) return false;
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.lod = static_cast<int32_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

enum class BatchStateOrdered : uint16_t {
    OneShot = 0,
    Stalled = 1,
    Closed = 8,
    Acked = 3,
    Retired = 4,
    Ducked = 5,
    Duplicate = 6,
    None = 7,
    Streaming = 9,
    Lost = 18,
    Active = 20,
    Late = 11,
    Occluded = 48,
    Static = 13,
    Dynamic = 14,
    Predicted = 15,
    Ordered = 16,
    Corrected = 17,
    Evicted = 19,
    Dirty = 21,
    Sleeping = 22,
    Clean = 42,
    Visible = 88,
    Kinematic = 46,
    Looping = 96,
    Queued = 50,
    Resident = 52,
    Authoritative = 27,
    Locked = 56,
    Idle = 58,
    Faded = 60,
    Draining = 124,
    Shared = 32,
    Trigger = 33,
    Sensor = 34,
    Unreliable = 70,
    Ready = 36,
    Unique = 37,
    Interpolated = 38,
    Staged = 39
};
inline const char* toString(BatchStateOrdered v) {
    switch (v) {
        case BatchStateOrdered::OneShot: return "OneShot";
        case BatchStateOrdered::Stalled: return "Stalled";
        case BatchStateOrdered::Closed: return "Closed";
        case BatchStateOrdered::Acked: return "Acked";
        case BatchStateOrdered::Retired: return "Retired";
        case BatchStateOrdered::Ducked: return "Ducked";
        case BatchStateOrdered::Duplicate: return "Duplicate";
        case BatchStateOrdered::None: return "None";
        case BatchStateOrdered::Streaming: return "Streaming";
        case BatchStateOrdered::Lost: return "Lost";
        case BatchStateOrdered::Active: return "Active";
        case BatchStateOrdered::Late: return "Late";
        case BatchStateOrdered::Occluded: return "Occluded";
        case BatchStateOrdered::Static: return "Static";
        case BatchStateOrdered::Dynamic: return "Dynamic";
        case BatchStateOrdered::Predicted: return "Predicted";
        case BatchStateOrdered::Ordered: return "Ordered";
        case BatchStateOrdered::Corrected: return "Corrected";
        case BatchStateOrdered::Evicted: return "Evicted";
        case BatchStateOrdered::Dirty: return "Dirty";
        case BatchStateOrdered::Sleeping: return "Sleeping";
        case BatchStateOrdered::Clean: return "Clean";
        case BatchStateOrdered::Visible: return "Visible";
        case BatchStateOrdered::Kinematic: return "Kinematic";
        case BatchStateOrdered::Looping: return "Looping";
        case BatchStateOrdered::Queued: return "Queued";
        case BatchStateOrdered::Resident: return "Resident";
        case BatchStateOrdered::Authoritative: return "Authoritative";
        case BatchStateOrdered::Locked: return "Locked";
        case BatchStateOrdered::Idle: return "Idle";
        case BatchStateOrdered::Faded: return "Faded";
        case BatchStateOrdered::Draining: return "Draining";
        case BatchStateOrdered::Shared: return "Shared";
        case BatchStateOrdered::Trigger: return "Trigger";
        case BatchStateOrdered::Sensor: return "Sensor";
        case BatchStateOrdered::Unreliable: return "Unreliable";
        case BatchStateOrdered::Ready: return "Ready";
        case BatchStateOrdered::Unique: return "Unique";
        case BatchStateOrdered::Interpolated: return "Interpolated";
        case BatchStateOrdered::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::net
