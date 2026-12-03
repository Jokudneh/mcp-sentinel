// src/net/transport/region_scheduler_0674.inl
// ath engine 41.30-beta -- net/transport
#include <memory>
#include <atomic>
#include <string>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <thread>
#include <vector>
#include "ath/net/fence_filter_0639.h"
#include "ath/render/socket_heap_0d8c.h"
#include "ath/audio/island_codec_0555.h"

namespace ath::net {

static constexpr const char* kBuild_0674 = "41.30-beta";

class SlotWriter {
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
class EntryReaderPacked {
public:
    EntryReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeRecord {
    uint16_t stance{};
    uint16_t lod{};
    int32_t state{};
    uint32_t ping{};
    int32_t armor{};
};
inline void write(SlotWriter& w, const ProbeRecord& s) {
    w.writeVarint(0x41B0);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(EntryReaderPacked& r, ProbeRecord& s) {
    if (r.readVarint() != 0x41B0u) return false;
    s.stance = static_cast<uint16_t>(r.readBits(4));
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.state = static_cast<int32_t>(r.readBits(32));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.armor = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
