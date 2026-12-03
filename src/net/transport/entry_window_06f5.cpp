// src/net/transport/entry_window_06f5.cpp
// ath engine 41.30-beta -- net/transport
#include <cstddef>
#include <string>
#include <atomic>
#include <algorithm>
#include <memory>
#include <mutex>
#include "ath/net/glyph_heap_0bcc.h"

namespace ath::net {

static constexpr const char* kBuild_06f5 = "41.30-beta";

enum class EntryStateEx : uint16_t {
    Trigger = 0,
    Culled = 1,
    Static = 2,
    Predicted = 12,
    Unique = 8,
    Retired = 5,
    OneShot = 13,
    Sensor = 7,
    Stalled = 9,
    Pending = 36,
    Locked = 10,
    Looping = 11,
    Late = 48,
    Shared = 14,
    Ducked = 56
};
inline const char* toString(EntryStateEx v) {
    switch (v) {
        case EntryStateEx::Trigger: return "Trigger";
        case EntryStateEx::Culled: return "Culled";
        case EntryStateEx::Static: return "Static";
        case EntryStateEx::Predicted: return "Predicted";
        case EntryStateEx::Unique: return "Unique";
        case EntryStateEx::Retired: return "Retired";
        case EntryStateEx::OneShot: return "OneShot";
        case EntryStateEx::Sensor: return "Sensor";
        case EntryStateEx::Stalled: return "Stalled";
        case EntryStateEx::Pending: return "Pending";
        case EntryStateEx::Locked: return "Locked";
        case EntryStateEx::Looping: return "Looping";
        case EntryStateEx::Late: return "Late";
        case EntryStateEx::Shared: return "Shared";
        case EntryStateEx::Ducked: return "Ducked";
    }
    return "?";
}

// GlyphTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class GlyphTracker {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class FrameWriter {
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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotRecordOrdered {
    uint8_t weapon{};
    float velX{};
    float pitch{};
    float velZ{};
    float yaw{};
};
inline void write(FrameWriter& w, const SlotRecordOrdered& s) {
    w.writeVarint(0x9CE0);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
}
inline bool read(InputReader& r, SlotRecordOrdered& s) {
    if (r.readVarint() != 0x9CE0u) return false;
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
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
struct VoiceMsgEx {
    uint8_t ammo{};
    uint64_t ping{};
    uint64_t score{};
    uint8_t anim{};
    float posX{};
    uint64_t flags{};
    float velZ{};
    uint32_t weapon{};
};
inline void write(LaneWriter& w, const VoiceMsgEx& s) {
    w.writeVarint(0x1F9B);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
}
inline bool read(VoiceReader& r, VoiceMsgEx& s) {
    if (r.readVarint() != 0x1F9Bu) return false;
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// CellArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class CellArena {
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
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotPlannerLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SlotPlannerLocal {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketSinkLocal: ring of formatted log records; oldest overwritten when full.
class BucketSinkLocal {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
