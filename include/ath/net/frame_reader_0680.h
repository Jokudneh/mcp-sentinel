// include/ath/net/frame_reader_0680.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <thread>
#include <cstring>
#include <functional>
#include <cstdlib>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_0680 = "41.30-beta";

// SpanEntityDense: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct SpanEntityDense {
    int32_t entityId{};
    uint64_t flags{};
    uint8_t anim{};
};
class SlotBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSpanEntityDense(const SpanEntityDense* base, const SpanEntityDense* cur, size_t count, SlotBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
    }
    w.flush();
    return changed;
}

enum class VoiceStateEx : uint16_t {
    Retired = 0,
    OneShot = 4,
    Active = 5,
    Closed = 3,
    Idle = 16,
    Interpolated = 6,
    Evicted = 12,
    Dirty = 14,
    Sequenced = 8,
    Ducked = 18,
    Unreliable = 10,
    Occluded = 44,
    Pending = 13,
    Sleeping = 15,
    Kinematic = 28,
    Ready = 30,
    Looping = 17,
    Acked = 19,
    Lost = 20,
    Resolved = 76,
    Awake = 40,
    Static = 42,
    Locked = 22,
    None = 23,
    Dynamic = 48,
    Culled = 25,
    Stalled = 26,
    Shared = 27,
    Streaming = 56,
    Visible = 116,
    Faded = 31,
    Staged = 124,
    Duplicate = 64,
    Open = 132,
    Resident = 34,
    Authoritative = 35,
    Draining = 36,
    Muted = 148,
    Queued = 38,
    Corrected = 156
};
inline const char* toString(VoiceStateEx v) {
    switch (v) {
        case VoiceStateEx::Retired: return "Retired";
        case VoiceStateEx::OneShot: return "OneShot";
        case VoiceStateEx::Active: return "Active";
        case VoiceStateEx::Closed: return "Closed";
        case VoiceStateEx::Idle: return "Idle";
        case VoiceStateEx::Interpolated: return "Interpolated";
        case VoiceStateEx::Evicted: return "Evicted";
        case VoiceStateEx::Dirty: return "Dirty";
        case VoiceStateEx::Sequenced: return "Sequenced";
        case VoiceStateEx::Ducked: return "Ducked";
        case VoiceStateEx::Unreliable: return "Unreliable";
        case VoiceStateEx::Occluded: return "Occluded";
        case VoiceStateEx::Pending: return "Pending";
        case VoiceStateEx::Sleeping: return "Sleeping";
        case VoiceStateEx::Kinematic: return "Kinematic";
        case VoiceStateEx::Ready: return "Ready";
        case VoiceStateEx::Looping: return "Looping";
        case VoiceStateEx::Acked: return "Acked";
        case VoiceStateEx::Lost: return "Lost";
        case VoiceStateEx::Resolved: return "Resolved";
        case VoiceStateEx::Awake: return "Awake";
        case VoiceStateEx::Static: return "Static";
        case VoiceStateEx::Locked: return "Locked";
        case VoiceStateEx::None: return "None";
        case VoiceStateEx::Dynamic: return "Dynamic";
        case VoiceStateEx::Culled: return "Culled";
        case VoiceStateEx::Stalled: return "Stalled";
        case VoiceStateEx::Shared: return "Shared";
        case VoiceStateEx::Streaming: return "Streaming";
        case VoiceStateEx::Visible: return "Visible";
        case VoiceStateEx::Faded: return "Faded";
        case VoiceStateEx::Staged: return "Staged";
        case VoiceStateEx::Duplicate: return "Duplicate";
        case VoiceStateEx::Open: return "Open";
        case VoiceStateEx::Resident: return "Resident";
        case VoiceStateEx::Authoritative: return "Authoritative";
        case VoiceStateEx::Draining: return "Draining";
        case VoiceStateEx::Muted: return "Muted";
        case VoiceStateEx::Queued: return "Queued";
        case VoiceStateEx::Corrected: return "Corrected";
    }
    return "?";
}

// VoiceHeader: wire header with sequence/ack window of 32 packets.
struct VoiceHeader {
    uint16_t protocol = 0x0E25;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(VoiceHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const VoiceHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class ContactWriterDense {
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
class EpochReaderStable {
public:
    EpochReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorStateLocal {
    float posX{};
    uint16_t state{};
    uint32_t tick{};
    uint64_t score{};
    uint8_t stance{};
    uint32_t seq{};
};
inline void write(ContactWriterDense& w, const CursorStateLocal& s) {
    w.writeVarint(0xD2B0);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
}
inline bool read(EpochReaderStable& r, CursorStateLocal& s) {
    if (r.readVarint() != 0xD2B0u) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.state = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
