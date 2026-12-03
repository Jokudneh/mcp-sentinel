// include/ath/audio/tile_mixer_0109.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <cmath>
#include <atomic>
#include "ath/ui/bucket_registry_0eb6.h"

namespace ath::audio {

static constexpr const char* kBuild_0109 = "41.30-beta";

// GlyphTableShared: reflected CRC table for polynomial 0xFCB43D81.
static const uint32_t kGlyphTableShared[256] = {
    0x00000000u, 0xA870F128u, 0xA9899953u, 0x01F9687Bu, 0xAA7B49A5u, 0x020BB88Du,
    0x03F2D0F6u, 0xAB8221DEu, 0xAD9EE849u, 0x05EE1961u, 0x0417711Au, 0xAC678032u,
    0x07E5A1ECu, 0xAF9550C4u, 0xAE6C38BFu, 0x061CC997u, 0xA255AB91u, 0x0A255AB9u,
    0x0BDC32C2u, 0xA3ACC3EAu, 0x082EE234u, 0xA05E131Cu, 0xA1A77B67u, 0x09D78A4Fu,
    0x0FCB43D8u, 0xA7BBB2F0u, 0xA642DA8Bu, 0x0E322BA3u, 0xA5B00A7Du, 0x0DC0FB55u,
    0x0C39932Eu, 0xA4496206u, 0xBDC32C21u, 0x15B3DD09u, 0x144AB572u, 0xBC3A445Au,
    0x17B86584u, 0xBFC894ACu, 0xBE31FCD7u, 0x16410DFFu, 0x105DC468u, 0xB82D3540u,
    0xB9D45D3Bu, 0x11A4AC13u, 0xBA268DCDu, 0x12567CE5u, 0x13AF149Eu, 0xBBDFE5B6u,
    0x1F9687B0u, 0xB7E67698u, 0xB61F1EE3u, 0x1E6FEFCBu, 0xB5EDCE15u, 0x1D9D3F3Du,
    0x1C645746u, 0xB414A66Eu, 0xB2086FF9u, 0x1A789ED1u, 0x1B81F6AAu, 0xB3F10782u,
    0x1873265Cu, 0xB003D774u, 0xB1FABF0Fu, 0x198A4E27u, 0x82EE2341u, 0x2A9ED269u,
    0x2B67BA12u, 0x83174B3Au, 0x28956AE4u, 0x80E59BCCu, 0x811CF3B7u, 0x296C029Fu,
    0x2F70CB08u, 0x87003A20u, 0x86F9525Bu, 0x2E89A373u, 0x850B82ADu, 0x2D7B7385u,
    0x2C821BFEu, 0x84F2EAD6u, 0x20BB88D0u, 0x88CB79F8u, 0x89321183u, 0x2142E0ABu,
    0x8AC0C175u, 0x22B0305Du, 0x23495826u, 0x8B39A90Eu, 0x8D256099u, 0x255591B1u,
    0x24ACF9CAu, 0x8CDC08E2u, 0x275E293Cu, 0x8F2ED814u, 0x8ED7B06Fu, 0x26A74147u,
    0x3F2D0F60u, 0x975DFE48u, 0x96A49633u, 0x3ED4671Bu, 0x955646C5u, 0x3D26B7EDu,
    0x3CDFDF96u, 0x94AF2EBEu, 0x92B3E729u, 0x3AC31601u, 0x3B3A7E7Au, 0x934A8F52u,
    0x38C8AE8Cu, 0x90B85FA4u, 0x914137DFu, 0x3931C6F7u, 0x9D78A4F1u, 0x350855D9u,
    0x34F13DA2u, 0x9C81CC8Au, 0x3703ED54u, 0x9F731C7Cu, 0x9E8A7407u, 0x36FA852Fu,
    0x30E64CB8u, 0x9896BD90u, 0x996FD5EBu, 0x311F24C3u, 0x9A9D051Du, 0x32EDF435u,
    0x33149C4Eu, 0x9B646D66u, 0xFCB43D81u, 0x54C4CCA9u, 0x553DA4D2u, 0xFD4D55FAu,
    0x56CF7424u, 0xFEBF850Cu, 0xFF46ED77u, 0x57361C5Fu, 0x512AD5C8u, 0xF95A24E0u,
    0xF8A34C9Bu, 0x50D3BDB3u, 0xFB519C6Du, 0x53216D45u, 0x52D8053Eu, 0xFAA8F416u,
    0x5EE19610u, 0xF6916738u, 0xF7680F43u, 0x5F18FE6Bu, 0xF49ADFB5u, 0x5CEA2E9Du,
    0x5D1346E6u, 0xF563B7CEu, 0xF37F7E59u, 0x5B0F8F71u, 0x5AF6E70Au, 0xF2861622u,
    0x590437FCu, 0xF174C6D4u, 0xF08DAEAFu, 0x58FD5F87u, 0x417711A0u, 0xE907E088u,
    0xE8FE88F3u, 0x408E79DBu, 0xEB0C5805u, 0x437CA92Du, 0x4285C156u, 0xEAF5307Eu,
    0xECE9F9E9u, 0x449908C1u, 0x456060BAu, 0xED109192u, 0x4692B04Cu, 0xEEE24164u,
    0xEF1B291Fu, 0x476BD837u, 0xE322BA31u, 0x4B524B19u, 0x4AAB2362u, 0xE2DBD24Au,
    0x4959F394u, 0xE12902BCu, 0xE0D06AC7u, 0x48A09BEFu, 0x4EBC5278u, 0xE6CCA350u,
    0xE735CB2Bu, 0x4F453A03u, 0xE4C71BDDu, 0x4CB7EAF5u, 0x4D4E828Eu, 0xE53E73A6u,
    0x7E5A1EC0u, 0xD62AEFE8u, 0xD7D38793u, 0x7FA376BBu, 0xD4215765u, 0x7C51A64Du,
    0x7DA8CE36u, 0xD5D83F1Eu, 0xD3C4F689u, 0x7BB407A1u, 0x7A4D6FDAu, 0xD23D9EF2u,
    0x79BFBF2Cu, 0xD1CF4E04u, 0xD036267Fu, 0x7846D757u, 0xDC0FB551u, 0x747F4479u,
    0x75862C02u, 0xDDF6DD2Au, 0x7674FCF4u, 0xDE040DDCu, 0xDFFD65A7u, 0x778D948Fu,
    0x71915D18u, 0xD9E1AC30u, 0xD818C44Bu, 0x70683563u, 0xDBEA14BDu, 0x739AE595u,
    0x72638DEEu, 0xDA137CC6u, 0xC39932E1u, 0x6BE9C3C9u, 0x6A10ABB2u, 0xC2605A9Au,
    0x69E27B44u, 0xC1928A6Cu, 0xC06BE217u, 0x681B133Fu, 0x6E07DAA8u, 0xC6772B80u,
    0xC78E43FBu, 0x6FFEB2D3u, 0xC47C930Du, 0x6C0C6225u, 0x6DF50A5Eu, 0xC585FB76u,
    0x61CC9970u, 0xC9BC6858u, 0xC8450023u, 0x6035F10Bu, 0xCBB7D0D5u, 0x63C721FDu,
    0x623E4986u, 0xCA4EB8AEu, 0xCC527139u, 0x64228011u, 0x65DBE86Au, 0xCDAB1942u,
    0x6629389Cu, 0xCE59C9B4u, 0xCFA0A1CFu, 0x67D050E7u,
};
inline uint32_t crcGlyphTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceContactMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixerLite {
public:
    void add(const VoiceContactMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixerLite> voices_;
};

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// ProbeListPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ProbeListPacked {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

} // namespace ath::audio
