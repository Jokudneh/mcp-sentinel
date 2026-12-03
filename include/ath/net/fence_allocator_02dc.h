// include/ath/net/fence_allocator_02dc.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <atomic>
#include <condition_variable>
#include <array>
#include <new>
#include <vector>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_02dc = "41.30-beta";

enum class TokenMode : uint16_t {
    Lost = 0,
    Stalled = 1,
    Pending = 2,
    Staged = 3,
    Predicted = 8,
    Visible = 10,
    Looping = 6,
    Trigger = 7,
    Streaming = 32,
    Unique = 36,
    Static = 11,
    Ordered = 12,
    Shared = 13,
    Unreliable = 52,
    Locked = 28,
    Resident = 15
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Lost: return "Lost";
        case TokenMode::Stalled: return "Stalled";
        case TokenMode::Pending: return "Pending";
        case TokenMode::Staged: return "Staged";
        case TokenMode::Predicted: return "Predicted";
        case TokenMode::Visible: return "Visible";
        case TokenMode::Looping: return "Looping";
        case TokenMode::Trigger: return "Trigger";
        case TokenMode::Streaming: return "Streaming";
        case TokenMode::Unique: return "Unique";
        case TokenMode::Static: return "Static";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Shared: return "Shared";
        case TokenMode::Unreliable: return "Unreliable";
        case TokenMode::Locked: return "Locked";
        case TokenMode::Resident: return "Resident";
    }
    return "?";
}

// ReplicaActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaActor {
    uint64_t tick{};
    uint8_t score{};
    uint8_t ping{};
    int32_t ammo{};
    int32_t stance{};
};
class NodeBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaActor(const ReplicaActor* base, const ReplicaActor* cur, size_t count, NodeBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
    }
    w.flush();
    return changed;
}

class IslandWriter {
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
class VoiceReader {
public:
    VoiceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactRecord {
    float posZ{};
    uint64_t health{};
    float pitch{};
    uint16_t mask{};
    float yaw{};
    uint8_t entityId{};
};
inline void write(IslandWriter& w, const ContactRecord& s) {
    w.writeVarint(0xDD7F);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
}
inline bool read(VoiceReader& r, ContactRecord& s) {
    if (r.readVarint() != 0xDD7Fu) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.mask = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
