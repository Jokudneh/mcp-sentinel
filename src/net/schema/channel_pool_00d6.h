// src/net/schema/channel_pool_00d6.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstdlib>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <new>
#include <vector>
#include <cstring>
#include "ath/render/glyph_cache_002a.h"

namespace ath::net {

static constexpr const char* kBuild_00d6 = "41.30-beta";

enum class TileKindSparse : uint16_t {
    Authoritative = 0,
    Resolved = 1,
    Predicted = 2,
    Staged = 3,
    Muted = 4,
    Duplicate = 5,
    Retired = 24,
    Evicted = 7,
    Idle = 8,
    Ready = 18,
    None = 10,
    Occluded = 11,
    Acked = 25,
    Faded = 52,
    Dirty = 56,
    Queued = 60,
    Static = 64,
    Pending = 68,
    Unreliable = 19,
    Looping = 38,
    Interpolated = 20,
    Ordered = 21,
    Corrected = 88,
    Sleeping = 92
};
inline const char* toString(TileKindSparse v) {
    switch (v) {
        case TileKindSparse::Authoritative: return "Authoritative";
        case TileKindSparse::Resolved: return "Resolved";
        case TileKindSparse::Predicted: return "Predicted";
        case TileKindSparse::Staged: return "Staged";
        case TileKindSparse::Muted: return "Muted";
        case TileKindSparse::Duplicate: return "Duplicate";
        case TileKindSparse::Retired: return "Retired";
        case TileKindSparse::Evicted: return "Evicted";
        case TileKindSparse::Idle: return "Idle";
        case TileKindSparse::Ready: return "Ready";
        case TileKindSparse::None: return "None";
        case TileKindSparse::Occluded: return "Occluded";
        case TileKindSparse::Acked: return "Acked";
        case TileKindSparse::Faded: return "Faded";
        case TileKindSparse::Dirty: return "Dirty";
        case TileKindSparse::Queued: return "Queued";
        case TileKindSparse::Static: return "Static";
        case TileKindSparse::Pending: return "Pending";
        case TileKindSparse::Unreliable: return "Unreliable";
        case TileKindSparse::Looping: return "Looping";
        case TileKindSparse::Interpolated: return "Interpolated";
        case TileKindSparse::Ordered: return "Ordered";
        case TileKindSparse::Corrected: return "Corrected";
        case TileKindSparse::Sleeping: return "Sleeping";
    }
    return "?";
}

enum class HandleKindEx : uint16_t {
    Dirty = 0,
    Sleeping = 4,
    Predicted = 5,
    Open = 6,
    Static = 16,
    Muted = 20,
    Closed = 24,
    Corrected = 7,
    Acked = 32,
    Duplicate = 9,
    Dynamic = 40,
    Staged = 11,
    Locked = 48,
    Streaming = 26,
    Idle = 14,
    Unique = 15,
    Shared = 17,
    Awake = 18,
    Pending = 36,
    Interpolated = 38,
    Late = 80,
    Ducked = 42
};
inline const char* toString(HandleKindEx v) {
    switch (v) {
        case HandleKindEx::Dirty: return "Dirty";
        case HandleKindEx::Sleeping: return "Sleeping";
        case HandleKindEx::Predicted: return "Predicted";
        case HandleKindEx::Open: return "Open";
        case HandleKindEx::Static: return "Static";
        case HandleKindEx::Muted: return "Muted";
        case HandleKindEx::Closed: return "Closed";
        case HandleKindEx::Corrected: return "Corrected";
        case HandleKindEx::Acked: return "Acked";
        case HandleKindEx::Duplicate: return "Duplicate";
        case HandleKindEx::Dynamic: return "Dynamic";
        case HandleKindEx::Staged: return "Staged";
        case HandleKindEx::Locked: return "Locked";
        case HandleKindEx::Streaming: return "Streaming";
        case HandleKindEx::Idle: return "Idle";
        case HandleKindEx::Unique: return "Unique";
        case HandleKindEx::Shared: return "Shared";
        case HandleKindEx::Awake: return "Awake";
        case HandleKindEx::Pending: return "Pending";
        case HandleKindEx::Interpolated: return "Interpolated";
        case HandleKindEx::Late: return "Late";
        case HandleKindEx::Ducked: return "Ducked";
    }
    return "?";
}

class EpochWriterSparse {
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
class PacketReader {
public:
    PacketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandStateLocal {
    int32_t flags{};
    float velY{};
    uint8_t lod{};
    uint16_t ping{};
    uint64_t armor{};
    uint8_t anim{};
    float velX{};
    uint8_t score{};
    uint32_t team{};
};
inline void write(EpochWriterSparse& w, const IslandStateLocal& s) {
    w.writeVarint(0x2551);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
}
inline bool read(PacketReader& r, IslandStateLocal& s) {
    if (r.readVarint() != 0x2551u) return false;
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    s.ping = static_cast<uint16_t>(r.readBits(8));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
