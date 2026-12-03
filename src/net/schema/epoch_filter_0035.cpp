// src/net/schema/epoch_filter_0035.cpp
// ath engine 41.30-beta -- net/schema
#include <cmath>
#include <utility>
#include <algorithm>
#include <vector>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <array>
#include <atomic>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_0035 = "41.30-beta";

// CursorVecMt: 3-component vector helpers.
struct CursorVecMt { float x, y, z; };
inline CursorVecMt operator+(CursorVecMt a, CursorVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecMt operator-(CursorVecMt a, CursorVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecMt operator*(CursorVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecMt a, CursorVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecMt cross(CursorVecMt a, CursorVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecMt a) { return std::sqrt(dot(a, a)); }
inline CursorVecMt normalize(CursorVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecMt{0, 0, 0}; }
inline CursorVecMt lerp(CursorVecMt a, CursorVecMt b, float t) { return a + (b - a) * t; }

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class FenceWriter {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileStateStable {
    uint8_t score{};
    float velZ{};
    float velX{};
    int32_t seq{};
    float velY{};
};
inline void write(FenceWriter& w, const TileStateStable& s) {
    w.writeVarint(0x8F33);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
}
inline bool read(GlyphReader& r, TileStateStable& s) {
    if (r.readVarint() != 0x8F33u) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

class BatchWriter {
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
struct ChunkMsg {
    int32_t stance{};
    float posZ{};
    uint32_t ping{};
    uint64_t flags{};
    uint16_t team{};
    int32_t ammo{};
    uint16_t anim{};
    uint16_t lod{};
    int32_t entityId{};
};
inline void write(BatchWriter& w, const ChunkMsg& s) {
    w.writeVarint(0xB18A);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
}
inline bool read(BucketReader& r, ChunkMsg& s) {
    if (r.readVarint() != 0xB18Au) return false;
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.ammo = static_cast<int32_t>(r.readBits(16));
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

class ChannelWriter {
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
struct CursorRecordOrdered {
    uint16_t entityId{};
    uint64_t state{};
    int32_t health{};
    uint32_t tick{};
    int32_t weapon{};
    uint8_t team{};
    uint16_t seq{};
    float velZ{};
    float velX{};
};
inline void write(ChannelWriter& w, const CursorRecordOrdered& s) {
    w.writeVarint(0xDCA3);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
}
inline bool read(ProbeReader& r, CursorRecordOrdered& s) {
    if (r.readVarint() != 0xDCA3u) return false;
    s.entityId = static_cast<uint16_t>(r.readBits(16));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

} // namespace ath::net
