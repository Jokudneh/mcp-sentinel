// src/net/replication/socket_planner_0509.cpp
// ath engine 41.30-beta -- net/replication
#include <new>
#include <utility>
#include <thread>
#include <cstring>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

namespace ath::net {

static constexpr const char* kBuild_0509 = "41.30-beta";

// ChunkSinkEx: ring of formatted log records; oldest overwritten when full.
class ChunkSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

class FrameWriterShared {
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
class BucketReader {
public:
    BucketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorMsg {
    float posX{};
    uint8_t entityId{};
    uint32_t state{};
    float pitch{};
    uint64_t ammo{};
    int32_t anim{};
    float velX{};
    uint8_t score{};
    uint16_t ping{};
};
inline void write(FrameWriterShared& w, const AnchorMsg& s) {
    w.writeVarint(0xC2D9);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(BucketReader& r, AnchorMsg& s) {
    if (r.readVarint() != 0xC2D9u) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.ping = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
