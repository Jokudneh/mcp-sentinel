// src/net/transport/entry_filter_044f.cpp
// ath engine 41.30-beta -- net/transport
#include <utility>
#include <cstdint>
#include <memory>
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <string>
#include <functional>
#include <vector>
#include <cmath>

namespace ath::net {

static constexpr const char* kBuild_044f = "41.30-beta";

class EpochWriterOrdered {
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
class NodeReader {
public:
    NodeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecordLocal {
    uint8_t score{};
    float velZ{};
    uint16_t tick{};
    uint16_t mask{};
    float posX{};
};
inline void write(EpochWriterOrdered& w, const BucketRecordLocal& s) {
    w.writeVarint(0xF850);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
}
inline bool read(NodeReader& r, BucketRecordLocal& s) {
    if (r.readVarint() != 0xF850u) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// BatchSamplerDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class BatchSamplerDense {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTableSparse: reflected CRC table for polynomial 0x1C9CA25D.
static const uint32_t kAnchorTableSparse[256] = {
    0x00000000u, 0x155A753Bu, 0x138DAECDu, 0x06D7DBF6u, 0x1E221921u, 0x0B786C1Au,
    0x0DAFB7ECu, 0x18F5C2D7u, 0x057D76F9u, 0x102703C2u, 0x16F0D834u, 0x03AAAD0Fu,
    0x1B5F6FD8u, 0x0E051AE3u, 0x08D2C115u, 0x1D88B42Eu, 0x0AFAEDF2u, 0x1FA098C9u,
    0x1977433Fu, 0x0C2D3604u, 0x14D8F4D3u, 0x018281E8u, 0x07555A1Eu, 0x120F2F25u,
    0x0F879B0Bu, 0x1ADDEE30u, 0x1C0A35C6u, 0x095040FDu, 0x11A5822Au, 0x04FFF711u,
    0x02282CE7u, 0x177259DCu, 0x15F5DBE4u, 0x00AFAEDFu, 0x06787529u, 0x13220012u,
    0x0BD7C2C5u, 0x1E8DB7FEu, 0x185A6C08u, 0x0D001933u, 0x1088AD1Du, 0x05D2D826u,
    0x030503D0u, 0x165F76EBu, 0x0EAAB43Cu, 0x1BF0C107u, 0x1D271AF1u, 0x087D6FCAu,
    0x1F0F3616u, 0x0A55432Du, 0x0C8298DBu, 0x19D8EDE0u, 0x012D2F37u, 0x14775A0Cu,
    0x12A081FAu, 0x07FAF4C1u, 0x1A7240EFu, 0x0F2835D4u, 0x09FFEE22u, 0x1CA59B19u,
    0x045059CEu, 0x110A2CF5u, 0x17DDF703u, 0x02878238u, 0x12D2F373u, 0x07888648u,
    0x015F5DBEu, 0x14052885u, 0x0CF0EA52u, 0x19AA9F69u, 0x1F7D449Fu, 0x0A2731A4u,
    0x17AF858Au, 0x02F5F0B1u, 0x04222B47u, 0x11785E7Cu, 0x098D9CABu, 0x1CD7E990u,
    0x1A003266u, 0x0F5A475Du, 0x18281E81u, 0x0D726BBAu, 0x0BA5B04Cu, 0x1EFFC577u,
    0x060A07A0u, 0x1350729Bu, 0x1587A96Du, 0x00DDDC56u, 0x1D556878u, 0x080F1D43u,
    0x0ED8C6B5u, 0x1B82B38Eu, 0x03777159u, 0x162D0462u, 0x10FADF94u, 0x05A0AAAFu,
    0x07272897u, 0x127D5DACu, 0x14AA865Au, 0x01F0F361u, 0x190531B6u, 0x0C5F448Du,
    0x0A889F7Bu, 0x1FD2EA40u, 0x025A5E6Eu, 0x17002B55u, 0x11D7F0A3u, 0x048D8598u,
    0x1C78474Fu, 0x09223274u, 0x0FF5E982u, 0x1AAF9CB9u, 0x0DDDC565u, 0x1887B05Eu,
    0x1E506BA8u, 0x0B0A1E93u, 0x13FFDC44u, 0x06A5A97Fu, 0x00727289u, 0x152807B2u,
    0x08A0B39Cu, 0x1DFAC6A7u, 0x1B2D1D51u, 0x0E77686Au, 0x1682AABDu, 0x03D8DF86u,
    0x050F0470u, 0x1055714Bu, 0x1C9CA25Du, 0x09C6D766u, 0x0F110C90u, 0x1A4B79ABu,
    0x02BEBB7Cu, 0x17E4CE47u, 0x113315B1u, 0x0469608Au, 0x19E1D4A4u, 0x0CBBA19Fu,
    0x0A6C7A69u, 0x1F360F52u, 0x07C3CD85u, 0x1299B8BEu, 0x144E6348u, 0x01141673u,
    0x16664FAFu, 0x033C3A94u, 0x05EBE162u, 0x10B19459u, 0x0844568Eu, 0x1D1E23B5u,
    0x1BC9F843u, 0x0E938D78u, 0x131B3956u, 0x06414C6Du, 0x0096979Bu, 0x15CCE2A0u,
    0x0D392077u, 0x1863554Cu, 0x1EB48EBAu, 0x0BEEFB81u, 0x096979B9u, 0x1C330C82u,
    0x1AE4D774u, 0x0FBEA24Fu, 0x174B6098u, 0x021115A3u, 0x04C6CE55u, 0x119CBB6Eu,
    0x0C140F40u, 0x194E7A7Bu, 0x1F99A18Du, 0x0AC3D4B6u, 0x12361661u, 0x076C635Au,
    0x01BBB8ACu, 0x14E1CD97u, 0x0393944Bu, 0x16C9E170u, 0x101E3A86u, 0x05444FBDu,
    0x1DB18D6Au, 0x08EBF851u, 0x0E3C23A7u, 0x1B66569Cu, 0x06EEE2B2u, 0x13B49789u,
    0x15634C7Fu, 0x00393944u, 0x18CCFB93u, 0x0D968EA8u, 0x0B41555Eu, 0x1E1B2065u,
    0x0E4E512Eu, 0x1B142415u, 0x1DC3FFE3u, 0x08998AD8u, 0x106C480Fu, 0x05363D34u,
    0x03E1E6C2u, 0x16BB93F9u, 0x0B3327D7u, 0x1E6952ECu, 0x18BE891Au, 0x0DE4FC21u,
    0x15113EF6u, 0x004B4BCDu, 0x069C903Bu, 0x13C6E500u, 0x04B4BCDCu, 0x11EEC9E7u,
    0x17391211u, 0x0263672Au, 0x1A96A5FDu, 0x0FCCD0C6u, 0x091B0B30u, 0x1C417E0Bu,
    0x01C9CA25u, 0x1493BF1Eu, 0x124464E8u, 0x071E11D3u, 0x1FEBD304u, 0x0AB1A63Fu,
    0x0C667DC9u, 0x193C08F2u, 0x1BBB8ACAu, 0x0EE1FFF1u, 0x08362407u, 0x1D6C513Cu,
    0x059993EBu, 0x10C3E6D0u, 0x16143D26u, 0x034E481Du, 0x1EC6FC33u, 0x0B9C8908u,
    0x0D4B52FEu, 0x181127C5u, 0x00E4E512u, 0x15BE9029u, 0x13694BDFu, 0x06333EE4u,
    0x11416738u, 0x041B1203u, 0x02CCC9F5u, 0x1796BCCEu, 0x0F637E19u, 0x1A390B22u,
    0x1CEED0D4u, 0x09B4A5EFu, 0x143C11C1u, 0x016664FAu, 0x07B1BF0Cu, 0x12EBCA37u,
    0x0A1E08E0u, 0x1F447DDBu, 0x1993A62Du, 0x0CC9D316u,
};
inline uint32_t crcAnchorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
