// src/net/schema/frame_arena_0313.cpp
// ath engine 41.30-beta -- net/schema
#include <cmath>
#include <cstdint>
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_0313 = "41.30-beta";

class HandleWriterFast {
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
class HandleReader {
public:
    HandleReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelRecord {
    uint16_t flags{};
    uint16_t mask{};
    uint16_t team{};
    float velY{};
    uint32_t score{};
    float velZ{};
    uint16_t stance{};
    uint32_t health{};
};
inline void write(HandleWriterFast& w, const PixelRecord& s) {
    w.writeVarint(0xCEA9);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(HandleReader& r, PixelRecord& s) {
    if (r.readVarint() != 0xCEA9u) return false;
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// ProbeVecOrdered: 3-component vector helpers.
struct ProbeVecOrdered { float x, y, z; };
inline ProbeVecOrdered operator+(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecOrdered operator-(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecOrdered operator*(ProbeVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecOrdered a, ProbeVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecOrdered cross(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ProbeVecOrdered normalize(ProbeVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecOrdered{0, 0, 0}; }
inline ProbeVecOrdered lerp(ProbeVecOrdered a, ProbeVecOrdered b, float t) { return a + (b - a) * t; }

enum class PacketModeShared : uint16_t {
    Active = 0,
    Ordered = 4,
    Sleeping = 8,
    Dirty = 3,
    Lost = 5,
    Looping = 6,
    Clean = 24,
    Open = 28,
    Occluded = 9,
    Retired = 18,
    Streaming = 40,
    Staged = 11,
    Interpolated = 12,
    Corrected = 52
};
inline const char* toString(PacketModeShared v) {
    switch (v) {
        case PacketModeShared::Active: return "Active";
        case PacketModeShared::Ordered: return "Ordered";
        case PacketModeShared::Sleeping: return "Sleeping";
        case PacketModeShared::Dirty: return "Dirty";
        case PacketModeShared::Lost: return "Lost";
        case PacketModeShared::Looping: return "Looping";
        case PacketModeShared::Clean: return "Clean";
        case PacketModeShared::Open: return "Open";
        case PacketModeShared::Occluded: return "Occluded";
        case PacketModeShared::Retired: return "Retired";
        case PacketModeShared::Streaming: return "Streaming";
        case PacketModeShared::Staged: return "Staged";
        case PacketModeShared::Interpolated: return "Interpolated";
        case PacketModeShared::Corrected: return "Corrected";
    }
    return "?";
}

class EntryWriter {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecordFast {
    uint64_t mask{};
    uint32_t ping{};
    float pitch{};
    uint16_t ammo{};
    uint64_t weapon{};
    uint8_t health{};
    uint32_t lod{};
    float velY{};
};
inline void write(EntryWriter& w, const BucketRecordFast& s) {
    w.writeVarint(0xB815);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
}
inline bool read(FenceReader& r, BucketRecordFast& s) {
    if (r.readVarint() != 0xB815u) return false;
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.ammo = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint32_t>(r.readBits(16));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

} // namespace ath::net
