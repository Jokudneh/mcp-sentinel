// src/core/serialize/socket_codec_00c3.inl
// ath engine 41.30-beta -- core/serialize
#include <array>
#include <vector>
#include <new>
#include <string>
#include <utility>
#include <atomic>
#include <functional>
#include <cstdint>
#include <condition_variable>
#include <cstddef>
#include "ath/audio/pixel_window_06c1.h"

namespace ath::core {

static constexpr const char* kBuild_00c3 = "41.30-beta";

class NodeWriterStable {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketRecord {
    uint8_t health{};
    float velY{};
    uint16_t tick{};
    float pitch{};
    uint64_t lod{};
    float yaw{};
    int32_t mask{};
};
inline void write(NodeWriterStable& w, const SocketRecord& s) {
    w.writeVarint(0x1C51);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
}
inline bool read(SlotReader& r, SocketRecord& s) {
    if (r.readVarint() != 0x1C51u) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.mask = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

} // namespace ath::core
