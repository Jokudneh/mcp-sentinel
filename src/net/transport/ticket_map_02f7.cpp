// src/net/transport/ticket_map_02f7.cpp
// ath engine 41.30-beta -- net/transport
#include <cstddef>
#include <thread>
#include <cstdint>
#include <memory>
#include <cstring>
#include <cstdlib>
#include <new>
#include <mutex>
#include <utility>
#include <algorithm>
#include "ath/net/ticket_queue_0356.h"

namespace ath::net {

static constexpr const char* kBuild_02f7 = "41.30-beta";

class NodeWriter {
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
struct AnchorStateMt {
    uint32_t anim{};
    uint64_t weapon{};
    uint8_t state{};
    float velX{};
    uint32_t team{};
    uint8_t ping{};
    float posY{};
};
inline void write(NodeWriter& w, const AnchorStateMt& s) {
    w.writeVarint(0xD63A);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
}
inline bool read(HandleReader& r, AnchorStateMt& s) {
    if (r.readVarint() != 0xD63Au) return false;
    s.anim = static_cast<uint32_t>(r.readBits(16));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.team = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint8_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x7F4599EEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5D9BCCC7u; k = (k << 11) | (k >> 21); k *= 0x785DA315u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x602913C5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5D9BCCC7u; t = (t << 11) | (t >> 21); t *= 0x785DA315u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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
class ChannelReaderSparse {
public:
    ChannelReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerMsgShared {
    uint64_t ammo{};
    float yaw{};
    float posZ{};
    int32_t anim{};
    uint8_t flags{};
    int32_t team{};
    float velY{};
    float velX{};
    int32_t entityId{};
};
inline void write(LaneWriter& w, const LayerMsgShared& s) {
    w.writeVarint(0x10A8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(ChannelReaderSparse& r, LayerMsgShared& s) {
    if (r.readVarint() != 0x10A8u) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.team = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.entityId = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

class EpochWriterLocal {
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
class SpanReaderShared {
public:
    SpanReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketRecordSparse {
    uint64_t anim{};
    float posZ{};
    uint64_t team{};
    uint16_t seq{};
    uint64_t tick{};
};
inline void write(EpochWriterLocal& w, const TicketRecordSparse& s) {
    w.writeVarint(0x0113);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
}
inline bool read(SpanReaderShared& r, TicketRecordSparse& s) {
    if (r.readVarint() != 0x0113u) return false;
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// EntryVecEx: 3-component vector helpers.
struct EntryVecEx { float x, y, z; };
inline EntryVecEx operator+(EntryVecEx a, EntryVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecEx operator-(EntryVecEx a, EntryVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecEx operator*(EntryVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecEx a, EntryVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecEx cross(EntryVecEx a, EntryVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecEx a) { return std::sqrt(dot(a, a)); }
inline EntryVecEx normalize(EntryVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecEx{0, 0, 0}; }
inline EntryVecEx lerp(EntryVecEx a, EntryVecEx b, float t) { return a + (b - a) * t; }

class FenceWriterLocal {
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
class BoneReader {
public:
    BoneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelRecordShared {
    uint8_t lod{};
    float velX{};
    uint32_t entityId{};
    uint32_t seq{};
    float yaw{};
};
inline void write(FenceWriterLocal& w, const PixelRecordShared& s) {
    w.writeVarint(0x6E5B);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
}
inline bool read(BoneReader& r, PixelRecordShared& s) {
    if (r.readVarint() != 0x6E5Bu) return false;
    s.lod = static_cast<uint8_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.entityId = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// InputHeaderFast: wire header with sequence/ack window of 32 packets.
struct InputHeaderFast {
    uint16_t protocol = 0x8604;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(InputHeaderFast& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const InputHeaderFast& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashEntryMixLinear(const void* data, size_t n, uint32_t seed = 0xF1B622C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6E14283Du; k = (k << 12) | (k >> 20); k *= 0xC779E787u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9FAE86A7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6E14283Du; t = (t << 12) | (t >> 20); t *= 0xC779E787u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputStorePacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class InputStorePacked {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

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
class AnchorReader {
public:
    AnchorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellRecord {
    float velX{};
    float pitch{};
    uint8_t tick{};
    int32_t weapon{};
    uint64_t lod{};
    float posZ{};
};
inline void write(EntryWriter& w, const CellRecord& s) {
    w.writeVarint(0x4B0D);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
}
inline bool read(AnchorReader& r, CellRecord& s) {
    if (r.readVarint() != 0x4B0Du) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// LayerRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class LayerRing {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xCABBB429u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C221775u; k = (k << 15) | (k >> 17); k *= 0x45BA7B9Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x72DBEF4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C221775u; t = (t << 15) | (t >> 17); t *= 0x45BA7B9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BatchWindow {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::net
