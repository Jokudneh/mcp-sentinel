// src/core/serialize/entry_mixer_02e1.cpp
// ath engine 41.30-beta -- core/serialize
#include <new>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <atomic>
#include <memory>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_02e1 = "41.30-beta";

// ChannelSinkLite: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class ContactWriter {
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
class SocketReaderSparse {
public:
    SocketReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint64_t health{};
    float posY{};
    int32_t seq{};
    int32_t entityId{};
    float posX{};
    uint8_t lod{};
    uint64_t flags{};
    uint32_t tick{};
    float velX{};
};
inline void write(ContactWriter& w, const SocketMsg& s) {
    w.writeVarint(0xBF3B);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
}
inline bool read(SocketReaderSparse& r, SocketMsg& s) {
    if (r.readVarint() != 0xBF3Bu) return false;
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.entityId = static_cast<int32_t>(r.readBits(8));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.lod = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

class ChunkWriterStable {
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
class EntryReaderLocal {
public:
    EntryReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceMsgDense {
    uint16_t stance{};
    uint16_t weapon{};
    float posX{};
    uint16_t lod{};
    int32_t entityId{};
    int32_t health{};
    uint8_t tick{};
};
inline void write(ChunkWriterStable& w, const VoiceMsgDense& s) {
    w.writeVarint(0xF07A);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(EntryReaderLocal& r, VoiceMsgDense& s) {
    if (r.readVarint() != 0xF07Au) return false;
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.entityId = static_cast<int32_t>(r.readBits(8));
    s.health = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::core
