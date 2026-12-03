// src/net/schema/entry_filter_03cc.inl
// ath engine 41.30-beta -- net/schema
#include <vector>
#include <array>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <utility>
#include <cstdint>
#include <thread>
#include <memory>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_03cc = "41.30-beta";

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
class VoiceReaderLocal {
public:
    VoiceReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorStateStable {
    uint8_t health{};
    float pitch{};
    uint32_t team{};
    uint8_t flags{};
    uint16_t anim{};
    float posZ{};
    uint32_t tick{};
    float posX{};
};
inline void write(NodeWriter& w, const CursorStateStable& s) {
    w.writeVarint(0x5BB4);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
}
inline bool read(VoiceReaderLocal& r, CursorStateStable& s) {
    if (r.readVarint() != 0x5BB4u) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

class ReplicaWriter {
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
class HandleReaderMt {
public:
    HandleReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputStateEx {
    float velZ{};
    float posZ{};
    uint16_t entityId{};
    uint32_t team{};
    float yaw{};
    int32_t mask{};
    int32_t anim{};
    uint32_t ammo{};
};
inline void write(ReplicaWriter& w, const InputStateEx& s) {
    w.writeVarint(0x9EEE);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
}
inline bool read(HandleReaderMt& r, InputStateEx& s) {
    if (r.readVarint() != 0x9EEEu) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.entityId = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<uint32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.ammo = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

class AnchorWriter {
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
class AnchorReaderPacked {
public:
    AnchorReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryRecord {
    uint64_t entityId{};
    uint32_t ping{};
    uint32_t mask{};
    int32_t flags{};
    float velZ{};
    int32_t tick{};
    float posY{};
    float posX{};
};
inline void write(AnchorWriter& w, const EntryRecord& s) {
    w.writeVarint(0xD30B);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
}
inline bool read(AnchorReaderPacked& r, EntryRecord& s) {
    if (r.readVarint() != 0xD30Bu) return false;
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

} // namespace ath::net
