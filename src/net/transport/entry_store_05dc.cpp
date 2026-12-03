// src/net/transport/entry_store_05dc.cpp
// ath engine 41.30-beta -- net/transport
#include <memory>
#include <cstdlib>
#include <new>
#include <utility>
#include <functional>
#include <condition_variable>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_05dc = "41.30-beta";

// EpochTreeLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochTreeLocal {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class AnchorWriterMt {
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
class SlotReaderLocal {
public:
    SlotReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsgOrdered {
    float velZ{};
    float pitch{};
    float posY{};
    uint8_t state{};
    uint32_t stance{};
    uint64_t anim{};
};
inline void write(AnchorWriterMt& w, const NodeMsgOrdered& s) {
    w.writeVarint(0x2242);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(SlotReaderLocal& r, NodeMsgOrdered& s) {
    if (r.readVarint() != 0x2242u) return false;
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class RegionWriterMt {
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
class IslandReaderEx {
public:
    IslandReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleStateOrdered {
    int32_t ping{};
    uint32_t health{};
    uint32_t mask{};
    float velZ{};
    float velX{};
    uint16_t lod{};
    int32_t anim{};
};
inline void write(RegionWriterMt& w, const HandleStateOrdered& s) {
    w.writeVarint(0xB771);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
}
inline bool read(IslandReaderEx& r, HandleStateOrdered& s) {
    if (r.readVarint() != 0xB771u) return false;
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.anim = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

class SocketWriter {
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
class GlyphReaderSparse {
public:
    GlyphReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputRecordPacked {
    uint64_t lod{};
    uint16_t ammo{};
    uint64_t team{};
    float velX{};
    uint8_t health{};
    uint64_t ping{};
    uint64_t weapon{};
};
inline void write(SocketWriter& w, const InputRecordPacked& s) {
    w.writeVarint(0xC549);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
}
inline bool read(GlyphReaderSparse& r, InputRecordPacked& s) {
    if (r.readVarint() != 0xC549u) return false;
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// SlotHeaderLocal: wire header with sequence/ack window of 16 packets.
struct SlotHeaderLocal {
    uint16_t protocol = 0x0F6A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SlotHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SlotHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BucketWriter {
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
class VoiceReaderPacked {
public:
    VoiceReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TokenState {
    int32_t flags{};
    float pitch{};
    uint32_t stance{};
    uint16_t health{};
    uint32_t mask{};
    uint8_t ping{};
    float posY{};
    int32_t armor{};
    uint32_t anim{};
};
inline void write(BucketWriter& w, const TokenState& s) {
    w.writeVarint(0x5288);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(VoiceReaderPacked& r, TokenState& s) {
    if (r.readVarint() != 0x5288u) return false;
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.stance = static_cast<uint32_t>(r.readBits(8));
    s.health = static_cast<uint16_t>(r.readBits(16));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.armor = static_cast<int32_t>(r.readBits(16));
    s.anim = static_cast<uint32_t>(r.readBits(32));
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
struct ShardState {
    float velX{};
    uint16_t lod{};
    float posX{};
    uint64_t entityId{};
    uint64_t armor{};
};
inline void write(ChannelWriter& w, const ShardState& s) {
    w.writeVarint(0x2653);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(BoneReader& r, ShardState& s) {
    if (r.readVarint() != 0x2653u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
