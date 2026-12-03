// src/audio/cues/span_resolver_063b.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <vector>
#include <utility>
#include <string>
#include <cmath>
#include <array>
#include "ath/core/bone_index_097e.h"

namespace ath::audio {

static constexpr const char* kBuild_063b = "41.30-beta";

// VoiceStoreLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class VoiceStoreLocal {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceContactMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixer {
public:
    void add(const VoiceContactMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixer> voices_;
};

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// SpanQueueStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SpanQueueStable {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandTable: reflected CRC table for polynomial 0x05C93627.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x033346EAu, 0x06668DD4u, 0x0555CB3Eu, 0x075F77E7u, 0x046C310Du,
    0x0139FA33u, 0x020ABCD9u, 0x052C8381u, 0x061FC56Bu, 0x034A0E55u, 0x007948BFu,
    0x0273F466u, 0x0140B28Cu, 0x041579B2u, 0x07263F58u, 0x01CB6B4Du, 0x02F82DA7u,
    0x07ADE699u, 0x049EA073u, 0x06941CAAu, 0x05A75A40u, 0x00F2917Eu, 0x03C1D794u,
    0x04E7E8CCu, 0x07D4AE26u, 0x02816518u, 0x01B223F2u, 0x03B89F2Bu, 0x008BD9C1u,
    0x05DE12FFu, 0x06ED5415u, 0x0396D69Au, 0x00A59070u, 0x05F05B4Eu, 0x06C31DA4u,
    0x04C9A17Du, 0x07FAE797u, 0x02AF2CA9u, 0x019C6A43u, 0x06BA551Bu, 0x058913F1u,
    0x00DCD8CFu, 0x03EF9E25u, 0x01E522FCu, 0x02D66416u, 0x0783AF28u, 0x04B0E9C2u,
    0x025DBDD7u, 0x016EFB3Du, 0x043B3003u, 0x070876E9u, 0x0502CA30u, 0x06318CDAu,
    0x036447E4u, 0x0057010Eu, 0x07713E56u, 0x044278BCu, 0x0117B382u, 0x0224F568u,
    0x002E49B1u, 0x031D0F5Bu, 0x0648C465u, 0x057B828Fu, 0x072DAD34u, 0x041EEBDEu,
    0x014B20E0u, 0x0278660Au, 0x0072DAD3u, 0x03419C39u, 0x06145707u, 0x052711EDu,
    0x02012EB5u, 0x0132685Fu, 0x0467A361u, 0x0754E58Bu, 0x055E5952u, 0x066D1FB8u,
    0x0338D486u, 0x000B926Cu, 0x06E6C679u, 0x05D58093u, 0x00804BADu, 0x03B30D47u,
    0x01B9B19Eu, 0x028AF774u, 0x07DF3C4Au, 0x04EC7AA0u, 0x03CA45F8u, 0x00F90312u,
    0x05ACC82Cu, 0x069F8EC6u, 0x0495321Fu, 0x07A674F5u, 0x02F3BFCBu, 0x01C0F921u,
    0x04BB7BAEu, 0x07883D44u, 0x02DDF67Au, 0x01EEB090u, 0x03E40C49u, 0x00D74AA3u,
    0x0582819Du, 0x06B1C777u, 0x0197F82Fu, 0x02A4BEC5u, 0x07F175FBu, 0x04C23311u,
    0x06C88FC8u, 0x05FBC922u, 0x00AE021Cu, 0x039D44F6u, 0x057010E3u, 0x06435609u,
    0x03169D37u, 0x0025DBDDu, 0x022F6704u, 0x011C21EEu, 0x0449EAD0u, 0x077AAC3Au,
    0x005C9362u, 0x036FD588u, 0x063A1EB6u, 0x0509585Cu, 0x0703E485u, 0x0430A26Fu,
    0x01656951u, 0x02562FBBu, 0x05C93627u, 0x06FA70CDu, 0x03AFBBF3u, 0x009CFD19u,
    0x029641C0u, 0x01A5072Au, 0x04F0CC14u, 0x07C38AFEu, 0x00E5B5A6u, 0x03D6F34Cu,
    0x06833872u, 0x05B07E98u, 0x07BAC241u, 0x048984ABu, 0x01DC4F95u, 0x02EF097Fu,
    0x04025D6Au, 0x07311B80u, 0x0264D0BEu, 0x01579654u, 0x035D2A8Du, 0x006E6C67u,
    0x053BA759u, 0x0608E1B3u, 0x012EDEEBu, 0x021D9801u, 0x0748533Fu, 0x047B15D5u,
    0x0671A90Cu, 0x0542EFE6u, 0x001724D8u, 0x03246232u, 0x065FE0BDu, 0x056CA657u,
    0x00396D69u, 0x030A2B83u, 0x0100975Au, 0x0233D1B0u, 0x07661A8Eu, 0x04555C64u,
    0x0373633Cu, 0x004025D6u, 0x0515EEE8u, 0x0626A802u, 0x042C14DBu, 0x071F5231u,
    0x024A990Fu, 0x0179DFE5u, 0x07948BF0u, 0x04A7CD1Au, 0x01F20624u, 0x02C140CEu,
    0x00CBFC17u, 0x03F8BAFDu, 0x06AD71C3u, 0x059E3729u, 0x02B80871u, 0x018B4E9Bu,
    0x04DE85A5u, 0x07EDC34Fu, 0x05E77F96u, 0x06D4397Cu, 0x0381F242u, 0x00B2B4A8u,
    0x02E49B13u, 0x01D7DDF9u, 0x048216C7u, 0x07B1502Du, 0x05BBECF4u, 0x0688AA1Eu,
    0x03DD6120u, 0x00EE27CAu, 0x07C81892u, 0x04FB5E78u, 0x01AE9546u, 0x029DD3ACu,
    0x00976F75u, 0x03A4299Fu, 0x06F1E2A1u, 0x05C2A44Bu, 0x032FF05Eu, 0x001CB6B4u,
    0x05497D8Au, 0x067A3B60u, 0x047087B9u, 0x0743C153u, 0x02160A6Du, 0x01254C87u,
    0x060373DFu, 0x05303535u, 0x0065FE0Bu, 0x0356B8E1u, 0x015C0438u, 0x026F42D2u,
    0x073A89ECu, 0x0409CF06u, 0x01724D89u, 0x02410B63u, 0x0714C05Du, 0x042786B7u,
    0x062D3A6Eu, 0x051E7C84u, 0x004BB7BAu, 0x0378F150u, 0x045ECE08u, 0x076D88E2u,
    0x023843DCu, 0x010B0536u, 0x0301B9EFu, 0x0032FF05u, 0x0567343Bu, 0x065472D1u,
    0x00B926C4u, 0x038A602Eu, 0x06DFAB10u, 0x05ECEDFAu, 0x07E65123u, 0x04D517C9u,
    0x0180DCF7u, 0x02B39A1Du, 0x0595A545u, 0x06A6E3AFu, 0x03F32891u, 0x00C06E7Bu,
    0x02CAD2A2u, 0x01F99448u, 0x04AC5F76u, 0x079F199Cu,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphVecLite: 3-component vector helpers.
struct GlyphVecLite { float x, y, z; };
inline GlyphVecLite operator+(GlyphVecLite a, GlyphVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLite operator-(GlyphVecLite a, GlyphVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLite operator*(GlyphVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLite a, GlyphVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLite cross(GlyphVecLite a, GlyphVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLite a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLite normalize(GlyphVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecLite{0, 0, 0}; }
inline GlyphVecLite lerp(GlyphVecLite a, GlyphVecLite b, float t) { return a + (b - a) * t; }

// FrameMixerShared: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerShared {
public:
    void add(const VoiceFrameMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerShared> voices_;
};

// ChannelMixerLocal: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixerLocal {
public:
    void add(const VoiceChannelMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixerLocal> voices_;
};

} // namespace ath::audio
