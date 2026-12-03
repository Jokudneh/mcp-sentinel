// src/core/serialize/cursor_table_0182.inl
// ath engine 41.30-beta -- core/serialize
#include <cstddef>
#include <utility>
#include <cmath>
#include <array>
#include <mutex>
#include <cstring>
#include <string>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_0182 = "41.30-beta";

class CellWriter {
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
class HandleReaderStable {
public:
    HandleReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    uint8_t armor{};
    uint64_t stance{};
    uint64_t seq{};
    uint16_t weapon{};
    float velZ{};
    uint8_t score{};
    uint8_t lod{};
};
inline void write(CellWriter& w, const ChannelMsg& s) {
    w.writeVarint(0xDE04);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
}
inline bool read(HandleReaderStable& r, ChannelMsg& s) {
    if (r.readVarint() != 0xDE04u) return false;
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::core
