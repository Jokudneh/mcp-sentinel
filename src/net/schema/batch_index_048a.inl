// src/net/schema/batch_index_048a.inl
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <atomic>
#include <utility>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <string>
#include <functional>
#include <cmath>
#include <cstdlib>
#include "ath/core/cursor_pool_0893.h"

namespace ath::net {

static constexpr const char* kBuild_048a = "41.30-beta";

class ChunkWriter {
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
class VoiceReaderEx {
public:
    VoiceReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphMsg {
    uint16_t stance{};
    uint8_t ammo{};
    uint8_t anim{};
    uint32_t mask{};
    int32_t flags{};
    float posZ{};
    float posY{};
    float posX{};
};
inline void write(ChunkWriter& w, const GlyphMsg& s) {
    w.writeVarint(0x6FEF);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
}
inline bool read(VoiceReaderEx& r, GlyphMsg& s) {
    if (r.readVarint() != 0x6FEFu) return false;
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

enum class CursorKind : uint16_t {
    None = 0,
    Sequenced = 1,
    Dirty = 2,
    Late = 6,
    Idle = 4,
    Authoritative = 5,
    Corrected = 24,
    Streaming = 7,
    Open = 32,
    Stalled = 9,
    Awake = 20,
    Acked = 11,
    Clean = 48,
    Looping = 52,
    Static = 14,
    Locked = 15,
    Reliable = 64,
    Visible = 34,
    Staged = 18,
    Unreliable = 19,
    Faded = 21,
    Trigger = 22,
    Ducked = 88
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::None: return "None";
        case CursorKind::Sequenced: return "Sequenced";
        case CursorKind::Dirty: return "Dirty";
        case CursorKind::Late: return "Late";
        case CursorKind::Idle: return "Idle";
        case CursorKind::Authoritative: return "Authoritative";
        case CursorKind::Corrected: return "Corrected";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::Open: return "Open";
        case CursorKind::Stalled: return "Stalled";
        case CursorKind::Awake: return "Awake";
        case CursorKind::Acked: return "Acked";
        case CursorKind::Clean: return "Clean";
        case CursorKind::Looping: return "Looping";
        case CursorKind::Static: return "Static";
        case CursorKind::Locked: return "Locked";
        case CursorKind::Reliable: return "Reliable";
        case CursorKind::Visible: return "Visible";
        case CursorKind::Staged: return "Staged";
        case CursorKind::Unreliable: return "Unreliable";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Trigger: return "Trigger";
        case CursorKind::Ducked: return "Ducked";
    }
    return "?";
}

enum class GlyphState : uint16_t {
    Unique = 0,
    Culled = 2,
    Staged = 8,
    Awake = 6,
    Draining = 4,
    Visible = 10,
    Interpolated = 24,
    Stalled = 28,
    Predicted = 9,
    Resident = 18,
    Reliable = 40,
    Corrected = 44,
    Dynamic = 48,
    Late = 13,
    Looping = 56,
    Dirty = 30,
    Active = 64,
    Sleeping = 34,
    Pending = 19,
    Kinematic = 38,
    Static = 80,
    Clean = 21,
    None = 22,
    Acked = 46,
    Sensor = 96,
    Authoritative = 25,
    Resolved = 104,
    Open = 108,
    Unreliable = 29
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Unique: return "Unique";
        case GlyphState::Culled: return "Culled";
        case GlyphState::Staged: return "Staged";
        case GlyphState::Awake: return "Awake";
        case GlyphState::Draining: return "Draining";
        case GlyphState::Visible: return "Visible";
        case GlyphState::Interpolated: return "Interpolated";
        case GlyphState::Stalled: return "Stalled";
        case GlyphState::Predicted: return "Predicted";
        case GlyphState::Resident: return "Resident";
        case GlyphState::Reliable: return "Reliable";
        case GlyphState::Corrected: return "Corrected";
        case GlyphState::Dynamic: return "Dynamic";
        case GlyphState::Late: return "Late";
        case GlyphState::Looping: return "Looping";
        case GlyphState::Dirty: return "Dirty";
        case GlyphState::Active: return "Active";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Kinematic: return "Kinematic";
        case GlyphState::Static: return "Static";
        case GlyphState::Clean: return "Clean";
        case GlyphState::None: return "None";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Sensor: return "Sensor";
        case GlyphState::Authoritative: return "Authoritative";
        case GlyphState::Resolved: return "Resolved";
        case GlyphState::Open: return "Open";
        case GlyphState::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class ProbeKind : uint16_t {
    Staged = 0,
    Static = 1,
    Late = 4,
    Sequenced = 6,
    Duplicate = 16,
    Clean = 10,
    Closed = 7,
    Resident = 8,
    Predicted = 17,
    None = 9,
    Queued = 40,
    Visible = 22
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Static: return "Static";
        case ProbeKind::Late: return "Late";
        case ProbeKind::Sequenced: return "Sequenced";
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Clean: return "Clean";
        case ProbeKind::Closed: return "Closed";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Predicted: return "Predicted";
        case ProbeKind::None: return "None";
        case ProbeKind::Queued: return "Queued";
        case ProbeKind::Visible: return "Visible";
    }
    return "?";
}

class LaneWriter {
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
class LayerReader {
public:
    LayerReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketMsg {
    float velY{};
    uint32_t ammo{};
    float posX{};
    uint8_t team{};
    uint64_t ping{};
    uint32_t lod{};
    float pitch{};
    float velX{};
};
inline void write(LaneWriter& w, const SocketMsg& s) {
    w.writeVarint(0x4C0F);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
}
inline bool read(LayerReader& r, SocketMsg& s) {
    if (r.readVarint() != 0x4C0Fu) return false;
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(16));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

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
class ContactReader {
public:
    ContactReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceRecordMt {
    uint8_t weapon{};
    uint16_t mask{};
    uint32_t health{};
    uint16_t armor{};
    uint64_t entityId{};
};
inline void write(FenceWriter& w, const FenceRecordMt& s) {
    w.writeVarint(0x520F);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(ContactReader& r, FenceRecordMt& s) {
    if (r.readVarint() != 0x520Fu) return false;
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    s.mask = static_cast<uint16_t>(r.readBits(4));
    s.health = static_cast<uint32_t>(r.readBits(16));
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// FenceSinkLite: ring of formatted log records; oldest overwritten when full.
class FenceSinkLite {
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

} // namespace ath::net
