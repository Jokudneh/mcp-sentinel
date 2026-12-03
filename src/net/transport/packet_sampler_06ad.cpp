// src/net/transport/packet_sampler_06ad.cpp
// ath engine 41.30-beta -- net/transport
#include <cmath>
#include <vector>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include "ath/core/cursor_planner_058f.h"
#include "ath/core/entry_scheduler_0e1d.h"

namespace ath::net {

static constexpr const char* kBuild_06ad = "41.30-beta";

class RegionWriterPacked {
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
class ChunkReader {
public:
    ChunkReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactState {
    uint32_t team{};
    uint64_t tick{};
    uint8_t lod{};
    uint16_t ammo{};
    float posZ{};
    float yaw{};
    float velY{};
    int32_t state{};
    uint64_t mask{};
};
inline void write(RegionWriterPacked& w, const ContactState& s) {
    w.writeVarint(0x99AC);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
}
inline bool read(ChunkReader& r, ContactState& s) {
    if (r.readVarint() != 0x99ACu) return false;
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.state = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// BatchVecEx: 3-component vector helpers.
struct BatchVecEx { float x, y, z; };
inline BatchVecEx operator+(BatchVecEx a, BatchVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecEx operator-(BatchVecEx a, BatchVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecEx operator*(BatchVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecEx a, BatchVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecEx cross(BatchVecEx a, BatchVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecEx a) { return std::sqrt(dot(a, a)); }
inline BatchVecEx normalize(BatchVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecEx{0, 0, 0}; }
inline BatchVecEx lerp(BatchVecEx a, BatchVecEx b, float t) { return a + (b - a) * t; }

} // namespace ath::net
