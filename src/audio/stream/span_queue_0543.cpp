// src/audio/stream/span_queue_0543.cpp
// ath engine 41.30-beta -- audio/stream
#include <thread>
#include <array>
#include <string>
#include <cstddef>
#include <atomic>
#include <new>
#include <cstring>
#include <utility>
#include <memory>
#include "ath/audio/channel_ring_0b55.h"

namespace ath::audio {

static constexpr const char* kBuild_0543 = "41.30-beta";

// InputTrackerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class InputTrackerEx {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x6C8E7299u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x75685319u; k = (k << 17) | (k >> 15); k *= 0xB0653637u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB1361C56u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x75685319u; t = (t << 17) | (t >> 15); t *= 0xB0653637u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVecOrdered: 3-component vector helpers.
struct SlotVecOrdered { float x, y, z; };
inline SlotVecOrdered operator+(SlotVecOrdered a, SlotVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecOrdered operator-(SlotVecOrdered a, SlotVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecOrdered operator*(SlotVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecOrdered a, SlotVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecOrdered cross(SlotVecOrdered a, SlotVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SlotVecOrdered normalize(SlotVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecOrdered{0, 0, 0}; }
inline SlotVecOrdered lerp(SlotVecOrdered a, SlotVecOrdered b, float t) { return a + (b - a) * t; }

// CursorResolverPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class CursorResolverPacked {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceTableLite: reflected CRC table for polynomial 0x6149659F.
static const uint32_t kVoiceTableLite[256] = {
    0x00000000u, 0x50AA600Du, 0x63C60B25u, 0x336C6B28u, 0x051EDD75u, 0x55B4BD78u,
    0x66D8D650u, 0x3672B65Du, 0x0A3DBAEAu, 0x5A97DAE7u, 0x69FBB1CFu, 0x3951D1C2u,
    0x0F23679Fu, 0x5F890792u, 0x6CE56CBAu, 0x3C4F0CB7u, 0x147B75D4u, 0x44D115D9u,
    0x77BD7EF1u, 0x27171EFCu, 0x1165A8A1u, 0x41CFC8ACu, 0x72A3A384u, 0x2209C389u,
    0x1E46CF3Eu, 0x4EECAF33u, 0x7D80C41Bu, 0x2D2AA416u, 0x1B58124Bu, 0x4BF27246u,
    0x789E196Eu, 0x28347963u, 0x28F6EBA8u, 0x785C8BA5u, 0x4B30E08Du, 0x1B9A8080u,
    0x2DE836DDu, 0x7D4256D0u, 0x4E2E3DF8u, 0x1E845DF5u, 0x22CB5142u, 0x7261314Fu,
    0x410D5A67u, 0x11A73A6Au, 0x27D58C37u, 0x777FEC3Au, 0x44138712u, 0x14B9E71Fu,
    0x3C8D9E7Cu, 0x6C27FE71u, 0x5F4B9559u, 0x0FE1F554u, 0x39934309u, 0x69392304u,
    0x5A55482Cu, 0x0AFF2821u, 0x36B02496u, 0x661A449Bu, 0x55762FB3u, 0x05DC4FBEu,
    0x33AEF9E3u, 0x630499EEu, 0x5068F2C6u, 0x00C292CBu, 0x51EDD750u, 0x0147B75Du,
    0x322BDC75u, 0x6281BC78u, 0x54F30A25u, 0x04596A28u, 0x37350100u, 0x679F610Du,
    0x5BD06DBAu, 0x0B7A0DB7u, 0x3816669Fu, 0x68BC0692u, 0x5ECEB0CFu, 0x0E64D0C2u,
    0x3D08BBEAu, 0x6DA2DBE7u, 0x4596A284u, 0x153CC289u, 0x2650A9A1u, 0x76FAC9ACu,
    0x40887FF1u, 0x10221FFCu, 0x234E74D4u, 0x73E414D9u, 0x4FAB186Eu, 0x1F017863u,
    0x2C6D134Bu, 0x7CC77346u, 0x4AB5C51Bu, 0x1A1FA516u, 0x2973CE3Eu, 0x79D9AE33u,
    0x791B3CF8u, 0x29B15CF5u, 0x1ADD37DDu, 0x4A7757D0u, 0x7C05E18Du, 0x2CAF8180u,
    0x1FC3EAA8u, 0x4F698AA5u, 0x73268612u, 0x238CE61Fu, 0x10E08D37u, 0x404AED3Au,
    0x76385B67u, 0x26923B6Au, 0x15FE5042u, 0x4554304Fu, 0x6D60492Cu, 0x3DCA2921u,
    0x0EA64209u, 0x5E0C2204u, 0x687E9459u, 0x38D4F454u, 0x0BB89F7Cu, 0x5B12FF71u,
    0x675DF3C6u, 0x37F793CBu, 0x049BF8E3u, 0x543198EEu, 0x62432EB3u, 0x32E94EBEu,
    0x01852596u, 0x512F459Bu, 0x6149659Fu, 0x31E30592u, 0x028F6EBAu, 0x52250EB7u,
    0x6457B8EAu, 0x34FDD8E7u, 0x0791B3CFu, 0x573BD3C2u, 0x6B74DF75u, 0x3BDEBF78u,
    0x08B2D450u, 0x5818B45Du, 0x6E6A0200u, 0x3EC0620Du, 0x0DAC0925u, 0x5D066928u,
    0x7532104Bu, 0x25987046u, 0x16F41B6Eu, 0x465E7B63u, 0x702CCD3Eu, 0x2086AD33u,
    0x13EAC61Bu, 0x4340A616u, 0x7F0FAAA1u, 0x2FA5CAACu, 0x1CC9A184u, 0x4C63C189u,
    0x7A1177D4u, 0x2ABB17D9u, 0x19D77CF1u, 0x497D1CFCu, 0x49BF8E37u, 0x1915EE3Au,
    0x2A798512u, 0x7AD3E51Fu, 0x4CA15342u, 0x1C0B334Fu, 0x2F675867u, 0x7FCD386Au,
    0x438234DDu, 0x132854D0u, 0x20443FF8u, 0x70EE5FF5u, 0x469CE9A8u, 0x163689A5u,
    0x255AE28Du, 0x75F08280u, 0x5DC4FBE3u, 0x0D6E9BEEu, 0x3E02F0C6u, 0x6EA890CBu,
    0x58DA2696u, 0x0870469Bu, 0x3B1C2DB3u, 0x6BB64DBEu, 0x57F94109u, 0x07532104u,
    0x343F4A2Cu, 0x64952A21u, 0x52E79C7Cu, 0x024DFC71u, 0x31219759u, 0x618BF754u,
    0x30A4B2CFu, 0x600ED2C2u, 0x5362B9EAu, 0x03C8D9E7u, 0x35BA6FBAu, 0x65100FB7u,
    0x567C649Fu, 0x06D60492u, 0x3A990825u, 0x6A336828u, 0x595F0300u, 0x09F5630Du,
    0x3F87D550u, 0x6F2DB55Du, 0x5C41DE75u, 0x0CEBBE78u, 0x24DFC71Bu, 0x7475A716u,
    0x4719CC3Eu, 0x17B3AC33u, 0x21C11A6Eu, 0x716B7A63u, 0x4207114Bu, 0x12AD7146u,
    0x2EE27DF1u, 0x7E481DFCu, 0x4D2476D4u, 0x1D8E16D9u, 0x2BFCA084u, 0x7B56C089u,
    0x483AABA1u, 0x1890CBACu, 0x18525967u, 0x48F8396Au, 0x7B945242u, 0x2B3E324Fu,
    0x1D4C8412u, 0x4DE6E41Fu, 0x7E8A8F37u, 0x2E20EF3Au, 0x126FE38Du, 0x42C58380u,
    0x71A9E8A8u, 0x210388A5u, 0x17713EF8u, 0x47DB5EF5u, 0x74B735DDu, 0x241D55D0u,
    0x0C292CB3u, 0x5C834CBEu, 0x6FEF2796u, 0x3F45479Bu, 0x0937F1C6u, 0x599D91CBu,
    0x6AF1FAE3u, 0x3A5B9AEEu, 0x06149659u, 0x56BEF654u, 0x65D29D7Cu, 0x3578FD71u,
    0x030A4B2Cu, 0x53A02B21u, 0x60CC4009u, 0x30662004u,
};
inline uint32_t crcVoiceTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class VoiceCodec {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTileMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixer {
public:
    void add(const VoiceTileMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixer> voices_;
};

// NodeTableLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class NodeTableLite {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class LayerRing {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTableLite: reflected CRC table for polynomial 0x67FF00C9.
static const uint32_t kSpanTableLite[256] = {
    0x00000000u, 0x1DEFCA3Au, 0x3BDF9474u, 0x26305E4Eu, 0x77BF28E8u, 0x6A50E2D2u,
    0x4C60BC9Cu, 0x518F76A6u, 0x20805043u, 0x3D6F9A79u, 0x1B5FC437u, 0x06B00E0Du,
    0x573F78ABu, 0x4AD0B291u, 0x6CE0ECDFu, 0x710F26E5u, 0x4100A086u, 0x5CEF6ABCu,
    0x7ADF34F2u, 0x6730FEC8u, 0x36BF886Eu, 0x2B504254u, 0x0D601C1Au, 0x108FD620u,
    0x6180F0C5u, 0x7C6F3AFFu, 0x5A5F64B1u, 0x47B0AE8Bu, 0x163FD82Du, 0x0BD01217u,
    0x2DE04C59u, 0x300F8663u, 0x4DFF409Fu, 0x50108AA5u, 0x7620D4EBu, 0x6BCF1ED1u,
    0x3A406877u, 0x27AFA24Du, 0x019FFC03u, 0x1C703639u, 0x6D7F10DCu, 0x7090DAE6u,
    0x56A084A8u, 0x4B4F4E92u, 0x1AC03834u, 0x072FF20Eu, 0x211FAC40u, 0x3CF0667Au,
    0x0CFFE019u, 0x11102A23u, 0x3720746Du, 0x2ACFBE57u, 0x7B40C8F1u, 0x66AF02CBu,
    0x409F5C85u, 0x5D7096BFu, 0x2C7FB05Au, 0x31907A60u, 0x17A0242Eu, 0x0A4FEE14u,
    0x5BC098B2u, 0x462F5288u, 0x601F0CC6u, 0x7DF0C6FCu, 0x540080ADu, 0x49EF4A97u,
    0x6FDF14D9u, 0x7230DEE3u, 0x23BFA845u, 0x3E50627Fu, 0x18603C31u, 0x058FF60Bu,
    0x7480D0EEu, 0x696F1AD4u, 0x4F5F449Au, 0x52B08EA0u, 0x033FF806u, 0x1ED0323Cu,
    0x38E06C72u, 0x250FA648u, 0x1500202Bu, 0x08EFEA11u, 0x2EDFB45Fu, 0x33307E65u,
    0x62BF08C3u, 0x7F50C2F9u, 0x59609CB7u, 0x448F568Du, 0x35807068u, 0x286FBA52u,
    0x0E5FE41Cu, 0x13B02E26u, 0x423F5880u, 0x5FD092BAu, 0x79E0CCF4u, 0x640F06CEu,
    0x19FFC032u, 0x04100A08u, 0x22205446u, 0x3FCF9E7Cu, 0x6E40E8DAu, 0x73AF22E0u,
    0x559F7CAEu, 0x4870B694u, 0x397F9071u, 0x24905A4Bu, 0x02A00405u, 0x1F4FCE3Fu,
    0x4EC0B899u, 0x532F72A3u, 0x751F2CEDu, 0x68F0E6D7u, 0x58FF60B4u, 0x4510AA8Eu,
    0x6320F4C0u, 0x7ECF3EFAu, 0x2F40485Cu, 0x32AF8266u, 0x149FDC28u, 0x09701612u,
    0x787F30F7u, 0x6590FACDu, 0x43A0A483u, 0x5E4F6EB9u, 0x0FC0181Fu, 0x122FD225u,
    0x341F8C6Bu, 0x29F04651u, 0x67FF00C9u, 0x7A10CAF3u, 0x5C2094BDu, 0x41CF5E87u,
    0x10402821u, 0x0DAFE21Bu, 0x2B9FBC55u, 0x3670766Fu, 0x477F508Au, 0x5A909AB0u,
    0x7CA0C4FEu, 0x614F0EC4u, 0x30C07862u, 0x2D2FB258u, 0x0B1FEC16u, 0x16F0262Cu,
    0x26FFA04Fu, 0x3B106A75u, 0x1D20343Bu, 0x00CFFE01u, 0x514088A7u, 0x4CAF429Du,
    0x6A9F1CD3u, 0x7770D6E9u, 0x067FF00Cu, 0x1B903A36u, 0x3DA06478u, 0x204FAE42u,
    0x71C0D8E4u, 0x6C2F12DEu, 0x4A1F4C90u, 0x57F086AAu, 0x2A004056u, 0x37EF8A6Cu,
    0x11DFD422u, 0x0C301E18u, 0x5DBF68BEu, 0x4050A284u, 0x6660FCCAu, 0x7B8F36F0u,
    0x0A801015u, 0x176FDA2Fu, 0x315F8461u, 0x2CB04E5Bu, 0x7D3F38FDu, 0x60D0F2C7u,
    0x46E0AC89u, 0x5B0F66B3u, 0x6B00E0D0u, 0x76EF2AEAu, 0x50DF74A4u, 0x4D30BE9Eu,
    0x1CBFC838u, 0x01500202u, 0x27605C4Cu, 0x3A8F9676u, 0x4B80B093u, 0x566F7AA9u,
    0x705F24E7u, 0x6DB0EEDDu, 0x3C3F987Bu, 0x21D05241u, 0x07E00C0Fu, 0x1A0FC635u,
    0x33FF8064u, 0x2E104A5Eu, 0x08201410u, 0x15CFDE2Au, 0x4440A88Cu, 0x59AF62B6u,
    0x7F9F3CF8u, 0x6270F6C2u, 0x137FD027u, 0x0E901A1Du, 0x28A04453u, 0x354F8E69u,
    0x64C0F8CFu, 0x792F32F5u, 0x5F1F6CBBu, 0x42F0A681u, 0x72FF20E2u, 0x6F10EAD8u,
    0x4920B496u, 0x54CF7EACu, 0x0540080Au, 0x18AFC230u, 0x3E9F9C7Eu, 0x23705644u,
    0x527F70A1u, 0x4F90BA9Bu, 0x69A0E4D5u, 0x744F2EEFu, 0x25C05849u, 0x382F9273u,
    0x1E1FCC3Du, 0x03F00607u, 0x7E00C0FBu, 0x63EF0AC1u, 0x45DF548Fu, 0x58309EB5u,
    0x09BFE813u, 0x14502229u, 0x32607C67u, 0x2F8FB65Du, 0x5E8090B8u, 0x436F5A82u,
    0x655F04CCu, 0x78B0CEF6u, 0x293FB850u, 0x34D0726Au, 0x12E02C24u, 0x0F0FE61Eu,
    0x3F00607Du, 0x22EFAA47u, 0x04DFF409u, 0x19303E33u, 0x48BF4895u, 0x555082AFu,
    0x7360DCE1u, 0x6E8F16DBu, 0x1F80303Eu, 0x026FFA04u, 0x245FA44Au, 0x39B06E70u,
    0x683F18D6u, 0x75D0D2ECu, 0x53E08CA2u, 0x4E0F4698u,
};
inline uint32_t crcSpanTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// SocketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSocketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SocketMixer {
public:
    void add(const VoiceSocketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSocketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceSocketMixer> voices_;
};

// BoneMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixer {
public:
    void add(const VoiceBoneMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixer> voices_;
};

// ReplicaSinkFast: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkFast {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochTableLocal: reflected CRC table for polynomial 0xD10A332B.
static const uint32_t kEpochTableLocal[256] = {
    0x00000000u, 0xB679B526u, 0xCEE70C1Bu, 0x789EB93Du, 0x3FDA7E61u, 0x89A3CB47u,
    0xF13D727Au, 0x4744C75Cu, 0x7FB4FCC2u, 0xC9CD49E4u, 0xB153F0D9u, 0x072A45FFu,
    0x406E82A3u, 0xF6173785u, 0x8E898EB8u, 0x38F03B9Eu, 0xFF69F984u, 0x49104CA2u,
    0x318EF59Fu, 0x87F740B9u, 0xC0B387E5u, 0x76CA32C3u, 0x0E548BFEu, 0xB82D3ED8u,
    0x80DD0546u, 0x36A4B060u, 0x4E3A095Du, 0xF843BC7Bu, 0xBF077B27u, 0x097ECE01u,
    0x71E0773Cu, 0xC799C21Au, 0x5CC7955Fu, 0xEABE2079u, 0x92209944u, 0x24592C62u,
    0x631DEB3Eu, 0xD5645E18u, 0xADFAE725u, 0x1B835203u, 0x2373699Du, 0x950ADCBBu,
    0xED946586u, 0x5BEDD0A0u, 0x1CA917FCu, 0xAAD0A2DAu, 0xD24E1BE7u, 0x6437AEC1u,
    0xA3AE6CDBu, 0x15D7D9FDu, 0x6D4960C0u, 0xDB30D5E6u, 0x9C7412BAu, 0x2A0DA79Cu,
    0x52931EA1u, 0xE4EAAB87u, 0xDC1A9019u, 0x6A63253Fu, 0x12FD9C02u, 0xA4842924u,
    0xE3C0EE78u, 0x55B95B5Eu, 0x2D27E263u, 0x9B5E5745u, 0xB98F2ABEu, 0x0FF69F98u,
    0x776826A5u, 0xC1119383u, 0x865554DFu, 0x302CE1F9u, 0x48B258C4u, 0xFECBEDE2u,
    0xC63BD67Cu, 0x7042635Au, 0x08DCDA67u, 0xBEA56F41u, 0xF9E1A81Du, 0x4F981D3Bu,
    0x3706A406u, 0x817F1120u, 0x46E6D33Au, 0xF09F661Cu, 0x8801DF21u, 0x3E786A07u,
    0x793CAD5Bu, 0xCF45187Du, 0xB7DBA140u, 0x01A21466u, 0x39522FF8u, 0x8F2B9ADEu,
    0xF7B523E3u, 0x41CC96C5u, 0x06885199u, 0xB0F1E4BFu, 0xC86F5D82u, 0x7E16E8A4u,
    0xE548BFE1u, 0x53310AC7u, 0x2BAFB3FAu, 0x9DD606DCu, 0xDA92C180u, 0x6CEB74A6u,
    0x1475CD9Bu, 0xA20C78BDu, 0x9AFC4323u, 0x2C85F605u, 0x541B4F38u, 0xE262FA1Eu,
    0xA5263D42u, 0x135F8864u, 0x6BC13159u, 0xDDB8847Fu, 0x1A214665u, 0xAC58F343u,
    0xD4C64A7Eu, 0x62BFFF58u, 0x25FB3804u, 0x93828D22u, 0xEB1C341Fu, 0x5D658139u,
    0x6595BAA7u, 0xD3EC0F81u, 0xAB72B6BCu, 0x1D0B039Au, 0x5A4FC4C6u, 0xEC3671E0u,
    0x94A8C8DDu, 0x22D17DFBu, 0xD10A332Bu, 0x6773860Du, 0x1FED3F30u, 0xA9948A16u,
    0xEED04D4Au, 0x58A9F86Cu, 0x20374151u, 0x964EF477u, 0xAEBECFE9u, 0x18C77ACFu,
    0x6059C3F2u, 0xD62076D4u, 0x9164B188u, 0x271D04AEu, 0x5F83BD93u, 0xE9FA08B5u,
    0x2E63CAAFu, 0x981A7F89u, 0xE084C6B4u, 0x56FD7392u, 0x11B9B4CEu, 0xA7C001E8u,
    0xDF5EB8D5u, 0x69270DF3u, 0x51D7366Du, 0xE7AE834Bu, 0x9F303A76u, 0x29498F50u,
    0x6E0D480Cu, 0xD874FD2Au, 0xA0EA4417u, 0x1693F131u, 0x8DCDA674u, 0x3BB41352u,
    0x432AAA6Fu, 0xF5531F49u, 0xB217D815u, 0x046E6D33u, 0x7CF0D40Eu, 0xCA896128u,
    0xF2795AB6u, 0x4400EF90u, 0x3C9E56ADu, 0x8AE7E38Bu, 0xCDA324D7u, 0x7BDA91F1u,
    0x034428CCu, 0xB53D9DEAu, 0x72A45FF0u, 0xC4DDEAD6u, 0xBC4353EBu, 0x0A3AE6CDu,
    0x4D7E2191u, 0xFB0794B7u, 0x83992D8Au, 0x35E098ACu, 0x0D10A332u, 0xBB691614u,
    0xC3F7AF29u, 0x758E1A0Fu, 0x32CADD53u, 0x84B36875u, 0xFC2DD148u, 0x4A54646Eu,
    0x68851995u, 0xDEFCACB3u, 0xA662158Eu, 0x101BA0A8u, 0x575F67F4u, 0xE126D2D2u,
    0x99B86BEFu, 0x2FC1DEC9u, 0x1731E557u, 0xA1485071u, 0xD9D6E94Cu, 0x6FAF5C6Au,
    0x28EB9B36u, 0x9E922E10u, 0xE60C972Du, 0x5075220Bu, 0x97ECE011u, 0x21955537u,
    0x590BEC0Au, 0xEF72592Cu, 0xA8369E70u, 0x1E4F2B56u, 0x66D1926Bu, 0xD0A8274Du,
    0xE8581CD3u, 0x5E21A9F5u, 0x26BF10C8u, 0x90C6A5EEu, 0xD78262B2u, 0x61FBD794u,
    0x19656EA9u, 0xAF1CDB8Fu, 0x34428CCAu, 0x823B39ECu, 0xFAA580D1u, 0x4CDC35F7u,
    0x0B98F2ABu, 0xBDE1478Du, 0xC57FFEB0u, 0x73064B96u, 0x4BF67008u, 0xFD8FC52Eu,
    0x85117C13u, 0x3368C935u, 0x742C0E69u, 0xC255BB4Fu, 0xBACB0272u, 0x0CB2B754u,
    0xCB2B754Eu, 0x7D52C068u, 0x05CC7955u, 0xB3B5CC73u, 0xF4F10B2Fu, 0x4288BE09u,
    0x3A160734u, 0x8C6FB212u, 0xB49F898Cu, 0x02E63CAAu, 0x7A788597u, 0xCC0130B1u,
    0x8B45F7EDu, 0x3D3C42CBu, 0x45A2FBF6u, 0xF3DB4ED0u,
};
inline uint32_t crcEpochTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
