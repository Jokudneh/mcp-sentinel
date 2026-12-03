// src/net/schema/chunk_index_051c.cpp
// ath engine 41.30-beta -- net/schema
#include <cstddef>
#include <string>
#include <condition_variable>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>
#include <utility>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_051c = "41.30-beta";

enum class SlotStateShared : uint16_t {
    Authoritative = 0,
    Retired = 2,
    Queued = 8,
    Looping = 6,
    Sleeping = 9,
    Closed = 5,
    Culled = 7,
    Active = 10,
    Clean = 16,
    Open = 36,
    Dirty = 40,
    Awake = 11,
    Shared = 12,
    Predicted = 13,
    Kinematic = 28,
    Corrected = 30,
    Staged = 32,
    Ducked = 34,
    Lost = 18,
    Faded = 19,
    Reliable = 41
};
inline const char* toString(SlotStateShared v) {
    switch (v) {
        case SlotStateShared::Authoritative: return "Authoritative";
        case SlotStateShared::Retired: return "Retired";
        case SlotStateShared::Queued: return "Queued";
        case SlotStateShared::Looping: return "Looping";
        case SlotStateShared::Sleeping: return "Sleeping";
        case SlotStateShared::Closed: return "Closed";
        case SlotStateShared::Culled: return "Culled";
        case SlotStateShared::Active: return "Active";
        case SlotStateShared::Clean: return "Clean";
        case SlotStateShared::Open: return "Open";
        case SlotStateShared::Dirty: return "Dirty";
        case SlotStateShared::Awake: return "Awake";
        case SlotStateShared::Shared: return "Shared";
        case SlotStateShared::Predicted: return "Predicted";
        case SlotStateShared::Kinematic: return "Kinematic";
        case SlotStateShared::Corrected: return "Corrected";
        case SlotStateShared::Staged: return "Staged";
        case SlotStateShared::Ducked: return "Ducked";
        case SlotStateShared::Lost: return "Lost";
        case SlotStateShared::Faded: return "Faded";
        case SlotStateShared::Reliable: return "Reliable";
    }
    return "?";
}

class EpochWriter {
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
class FrameReaderFast {
public:
    FrameReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorMsgEx {
    uint32_t ping{};
    uint16_t stance{};
    float posY{};
    int32_t armor{};
    int32_t seq{};
    float velY{};
    uint8_t health{};
};
inline void write(EpochWriter& w, const AnchorMsgEx& s) {
    w.writeVarint(0x589C);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
}
inline bool read(FrameReaderFast& r, AnchorMsgEx& s) {
    if (r.readVarint() != 0x589Cu) return false;
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.armor = static_cast<int32_t>(r.readBits(16));
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
