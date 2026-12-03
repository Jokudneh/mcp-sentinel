// src/net/transport/layer_filter_0471.cpp
// ath engine 41.30-beta -- net/transport
#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <algorithm>
#include <condition_variable>
#include <utility>
#include <cstdint>
#include "ath/core/entry_queue_0404.h"
#include "ath/audio/island_grid_03c3.h"

namespace ath::net {

static constexpr const char* kBuild_0471 = "41.30-beta";

enum class InputKindStable : uint16_t {
    Closed = 0,
    Draining = 1,
    Authoritative = 4,
    Streaming = 6,
    Ordered = 8,
    Predicted = 10,
    Active = 7,
    Culled = 9,
    Ducked = 16,
    Trigger = 18,
    Lost = 20,
    Retired = 22,
    Unique = 24,
    Resident = 13,
    Occluded = 14,
    Locked = 15,
    Evicted = 17,
    Acked = 19,
    Corrected = 36,
    Reliable = 21,
    Dirty = 23
};
inline const char* toString(InputKindStable v) {
    switch (v) {
        case InputKindStable::Closed: return "Closed";
        case InputKindStable::Draining: return "Draining";
        case InputKindStable::Authoritative: return "Authoritative";
        case InputKindStable::Streaming: return "Streaming";
        case InputKindStable::Ordered: return "Ordered";
        case InputKindStable::Predicted: return "Predicted";
        case InputKindStable::Active: return "Active";
        case InputKindStable::Culled: return "Culled";
        case InputKindStable::Ducked: return "Ducked";
        case InputKindStable::Trigger: return "Trigger";
        case InputKindStable::Lost: return "Lost";
        case InputKindStable::Retired: return "Retired";
        case InputKindStable::Unique: return "Unique";
        case InputKindStable::Resident: return "Resident";
        case InputKindStable::Occluded: return "Occluded";
        case InputKindStable::Locked: return "Locked";
        case InputKindStable::Evicted: return "Evicted";
        case InputKindStable::Acked: return "Acked";
        case InputKindStable::Corrected: return "Corrected";
        case InputKindStable::Reliable: return "Reliable";
        case InputKindStable::Dirty: return "Dirty";
    }
    return "?";
}

class BatchWriterSparse {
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
class CursorReaderSparse {
public:
    CursorReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelMsg {
    uint16_t score{};
    float posX{};
    uint8_t lod{};
    uint64_t armor{};
    float velY{};
    int32_t tick{};
    float posZ{};
};
inline void write(BatchWriterSparse& w, const ChannelMsg& s) {
    w.writeVarint(0x2223);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
}
inline bool read(CursorReaderSparse& r, ChannelMsg& s) {
    if (r.readVarint() != 0x2223u) return false;
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// RegionHeader: wire header with sequence/ack window of 16 packets.
struct RegionHeader {
    uint16_t protocol = 0x8150;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(RegionHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const RegionHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
