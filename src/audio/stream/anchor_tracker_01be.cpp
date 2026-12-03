// src/audio/stream/anchor_tracker_01be.cpp
// ath engine 41.30-beta -- audio/stream
#include <new>
#include <cstdlib>
#include <cmath>
#include <string>
#include <mutex>
#include <array>
#include <cstring>
#include <cstdint>
#include <condition_variable>

namespace ath::audio {

static constexpr const char* kBuild_01be = "41.30-beta";

// AnchorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// ShardStreamMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardStreamMt {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0x621EA5CF.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x4ADA1987u, 0x51897891u, 0x1B536116u, 0x672FBABDu, 0x2DF5A33Au,
    0x36A6C22Cu, 0x7C7CDBABu, 0x0A623EE5u, 0x40B82762u, 0x5BEB4674u, 0x11315FF3u,
    0x6D4D8458u, 0x27979DDFu, 0x3CC4FCC9u, 0x761EE54Eu, 0x14C47DCAu, 0x5E1E644Du,
    0x454D055Bu, 0x0F971CDCu, 0x73EBC777u, 0x3931DEF0u, 0x2262BFE6u, 0x68B8A661u,
    0x1EA6432Fu, 0x547C5AA8u, 0x4F2F3BBEu, 0x05F52239u, 0x7989F992u, 0x3353E015u,
    0x28008103u, 0x62DA9884u, 0x2988FB94u, 0x6352E213u, 0x78018305u, 0x32DB9A82u,
    0x4EA74129u, 0x047D58AEu, 0x1F2E39B8u, 0x55F4203Fu, 0x23EAC571u, 0x6930DCF6u,
    0x7263BDE0u, 0x38B9A467u, 0x44C57FCCu, 0x0E1F664Bu, 0x154C075Du, 0x5F961EDAu,
    0x3D4C865Eu, 0x77969FD9u, 0x6CC5FECFu, 0x261FE748u, 0x5A633CE3u, 0x10B92564u,
    0x0BEA4472u, 0x41305DF5u, 0x372EB8BBu, 0x7DF4A13Cu, 0x66A7C02Au, 0x2C7DD9ADu,
    0x50010206u, 0x1ADB1B81u, 0x01887A97u, 0x4B526310u, 0x5311F728u, 0x19CBEEAFu,
    0x02988FB9u, 0x4842963Eu, 0x343E4D95u, 0x7EE45412u, 0x65B73504u, 0x2F6D2C83u,
    0x5973C9CDu, 0x13A9D04Au, 0x08FAB15Cu, 0x4220A8DBu, 0x3E5C7370u, 0x74866AF7u,
    0x6FD50BE1u, 0x250F1266u, 0x47D58AE2u, 0x0D0F9365u, 0x165CF273u, 0x5C86EBF4u,
    0x20FA305Fu, 0x6A2029D8u, 0x717348CEu, 0x3BA95149u, 0x4DB7B407u, 0x076DAD80u,
    0x1C3ECC96u, 0x56E4D511u, 0x2A980EBAu, 0x6042173Du, 0x7B11762Bu, 0x31CB6FACu,
    0x7A990CBCu, 0x3043153Bu, 0x2B10742Du, 0x61CA6DAAu, 0x1DB6B601u, 0x576CAF86u,
    0x4C3FCE90u, 0x06E5D717u, 0x70FB3259u, 0x3A212BDEu, 0x21724AC8u, 0x6BA8534Fu,
    0x17D488E4u, 0x5D0E9163u, 0x465DF075u, 0x0C87E9F2u, 0x6E5D7176u, 0x248768F1u,
    0x3FD409E7u, 0x750E1060u, 0x0972CBCBu, 0x43A8D24Cu, 0x58FBB35Au, 0x1221AADDu,
    0x643F4F93u, 0x2EE55614u, 0x35B63702u, 0x7F6C2E85u, 0x0310F52Eu, 0x49CAECA9u,
    0x52998DBFu, 0x18439438u, 0x621EA5CFu, 0x28C4BC48u, 0x3397DD5Eu, 0x794DC4D9u,
    0x05311F72u, 0x4FEB06F5u, 0x54B867E3u, 0x1E627E64u, 0x687C9B2Au, 0x22A682ADu,
    0x39F5E3BBu, 0x732FFA3Cu, 0x0F532197u, 0x45893810u, 0x5EDA5906u, 0x14004081u,
    0x76DAD805u, 0x3C00C182u, 0x2753A094u, 0x6D89B913u, 0x11F562B8u, 0x5B2F7B3Fu,
    0x407C1A29u, 0x0AA603AEu, 0x7CB8E6E0u, 0x3662FF67u, 0x2D319E71u, 0x67EB87F6u,
    0x1B975C5Du, 0x514D45DAu, 0x4A1E24CCu, 0x00C43D4Bu, 0x4B965E5Bu, 0x014C47DCu,
    0x1A1F26CAu, 0x50C53F4Du, 0x2CB9E4E6u, 0x6663FD61u, 0x7D309C77u, 0x37EA85F0u,
    0x41F460BEu, 0x0B2E7939u, 0x107D182Fu, 0x5AA701A8u, 0x26DBDA03u, 0x6C01C384u,
    0x7752A292u, 0x3D88BB15u, 0x5F522391u, 0x15883A16u, 0x0EDB5B00u, 0x44014287u,
    0x387D992Cu, 0x72A780ABu, 0x69F4E1BDu, 0x232EF83Au, 0x55301D74u, 0x1FEA04F3u,
    0x04B965E5u, 0x4E637C62u, 0x321FA7C9u, 0x78C5BE4Eu, 0x6396DF58u, 0x294CC6DFu,
    0x310F52E7u, 0x7BD54B60u, 0x60862A76u, 0x2A5C33F1u, 0x5620E85Au, 0x1CFAF1DDu,
    0x07A990CBu, 0x4D73894Cu, 0x3B6D6C02u, 0x71B77585u, 0x6AE41493u, 0x203E0D14u,
    0x5C42D6BFu, 0x1698CF38u, 0x0DCBAE2Eu, 0x4711B7A9u, 0x25CB2F2Du, 0x6F1136AAu,
    0x744257BCu, 0x3E984E3Bu, 0x42E49590u, 0x083E8C17u, 0x136DED01u, 0x59B7F486u,
    0x2FA911C8u, 0x6573084Fu, 0x7E206959u, 0x34FA70DEu, 0x4886AB75u, 0x025CB2F2u,
    0x190FD3E4u, 0x53D5CA63u, 0x1887A973u, 0x525DB0F4u, 0x490ED1E2u, 0x03D4C865u,
    0x7FA813CEu, 0x35720A49u, 0x2E216B5Fu, 0x64FB72D8u, 0x12E59796u, 0x583F8E11u,
    0x436CEF07u, 0x09B6F680u, 0x75CA2D2Bu, 0x3F1034ACu, 0x244355BAu, 0x6E994C3Du,
    0x0C43D4B9u, 0x4699CD3Eu, 0x5DCAAC28u, 0x1710B5AFu, 0x6B6C6E04u, 0x21B67783u,
    0x3AE51695u, 0x703F0F12u, 0x0621EA5Cu, 0x4CFBF3DBu, 0x57A892CDu, 0x1D728B4Au,
    0x610E50E1u, 0x2BD44966u, 0x30872870u, 0x7A5D31F7u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
