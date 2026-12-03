// include/ath/audio/shard_queue_02fa.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstddef>
#include <algorithm>
#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <condition_variable>
#include "ath/audio/slot_filter_0088.h"

namespace ath::audio {

static constexpr const char* kBuild_02fa = "41.30-beta";

// FenceMixerStable: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerStable {
public:
    void add(const VoiceFenceMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerStable> voices_;
};

// PacketMixerLinear: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoicePacketMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixerLinear {
public:
    void add(const VoicePacketMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixerLinear> voices_;
};

// SlotTable: reflected CRC table for polynomial 0xC3A85FB9.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x697A191Bu, 0xD2F43236u, 0xBB8E2B2Du, 0x22B8DB1Fu, 0x4BC2C204u,
    0xF04CE929u, 0x9936F032u, 0x4571B63Eu, 0x2C0BAF25u, 0x97858408u, 0xFEFF9D13u,
    0x67C96D21u, 0x0EB3743Au, 0xB53D5F17u, 0xDC47460Cu, 0x8AE36C7Cu, 0xE3997567u,
    0x58175E4Au, 0x316D4751u, 0xA85BB763u, 0xC121AE78u, 0x7AAF8555u, 0x13D59C4Eu,
    0xCF92DA42u, 0xA6E8C359u, 0x1D66E874u, 0x741CF16Fu, 0xED2A015Du, 0x84501846u,
    0x3FDE336Bu, 0x56A42A70u, 0x9296678Bu, 0xFBEC7E90u, 0x406255BDu, 0x29184CA6u,
    0xB02EBC94u, 0xD954A58Fu, 0x62DA8EA2u, 0x0BA097B9u, 0xD7E7D1B5u, 0xBE9DC8AEu,
    0x0513E383u, 0x6C69FA98u, 0xF55F0AAAu, 0x9C2513B1u, 0x27AB389Cu, 0x4ED12187u,
    0x18750BF7u, 0x710F12ECu, 0xCA8139C1u, 0xA3FB20DAu, 0x3ACDD0E8u, 0x53B7C9F3u,
    0xE839E2DEu, 0x8143FBC5u, 0x5D04BDC9u, 0x347EA4D2u, 0x8FF08FFFu, 0xE68A96E4u,
    0x7FBC66D6u, 0x16C67FCDu, 0xAD4854E0u, 0xC4324DFBu, 0xA27C7065u, 0xCB06697Eu,
    0x70884253u, 0x19F25B48u, 0x80C4AB7Au, 0xE9BEB261u, 0x5230994Cu, 0x3B4A8057u,
    0xE70DC65Bu, 0x8E77DF40u, 0x35F9F46Du, 0x5C83ED76u, 0xC5B51D44u, 0xACCF045Fu,
    0x17412F72u, 0x7E3B3669u, 0x289F1C19u, 0x41E50502u, 0xFA6B2E2Fu, 0x93113734u,
    0x0A27C706u, 0x635DDE1Du, 0xD8D3F530u, 0xB1A9EC2Bu, 0x6DEEAA27u, 0x0494B33Cu,
    0xBF1A9811u, 0xD660810Au, 0x4F567138u, 0x262C6823u, 0x9DA2430Eu, 0xF4D85A15u,
    0x30EA17EEu, 0x59900EF5u, 0xE21E25D8u, 0x8B643CC3u, 0x1252CCF1u, 0x7B28D5EAu,
    0xC0A6FEC7u, 0xA9DCE7DCu, 0x759BA1D0u, 0x1CE1B8CBu, 0xA76F93E6u, 0xCE158AFDu,
    0x57237ACFu, 0x3E5963D4u, 0x85D748F9u, 0xECAD51E2u, 0xBA097B92u, 0xD3736289u,
    0x68FD49A4u, 0x018750BFu, 0x98B1A08Du, 0xF1CBB996u, 0x4A4592BBu, 0x233F8BA0u,
    0xFF78CDACu, 0x9602D4B7u, 0x2D8CFF9Au, 0x44F6E681u, 0xDDC016B3u, 0xB4BA0FA8u,
    0x0F342485u, 0x664E3D9Eu, 0xC3A85FB9u, 0xAAD246A2u, 0x115C6D8Fu, 0x78267494u,
    0xE11084A6u, 0x886A9DBDu, 0x33E4B690u, 0x5A9EAF8Bu, 0x86D9E987u, 0xEFA3F09Cu,
    0x542DDBB1u, 0x3D57C2AAu, 0xA4613298u, 0xCD1B2B83u, 0x769500AEu, 0x1FEF19B5u,
    0x494B33C5u, 0x20312ADEu, 0x9BBF01F3u, 0xF2C518E8u, 0x6BF3E8DAu, 0x0289F1C1u,
    0xB907DAECu, 0xD07DC3F7u, 0x0C3A85FBu, 0x65409CE0u, 0xDECEB7CDu, 0xB7B4AED6u,
    0x2E825EE4u, 0x47F847FFu, 0xFC766CD2u, 0x950C75C9u, 0x513E3832u, 0x38442129u,
    0x83CA0A04u, 0xEAB0131Fu, 0x7386E32Du, 0x1AFCFA36u, 0xA172D11Bu, 0xC808C800u,
    0x144F8E0Cu, 0x7D359717u, 0xC6BBBC3Au, 0xAFC1A521u, 0x36F75513u, 0x5F8D4C08u,
    0xE4036725u, 0x8D797E3Eu, 0xDBDD544Eu, 0xB2A74D55u, 0x09296678u, 0x60537F63u,
    0xF9658F51u, 0x901F964Au, 0x2B91BD67u, 0x42EBA47Cu, 0x9EACE270u, 0xF7D6FB6Bu,
    0x4C58D046u, 0x2522C95Du, 0xBC14396Fu, 0xD56E2074u, 0x6EE00B59u, 0x079A1242u,
    0x61D42FDCu, 0x08AE36C7u, 0xB3201DEAu, 0xDA5A04F1u, 0x436CF4C3u, 0x2A16EDD8u,
    0x9198C6F5u, 0xF8E2DFEEu, 0x24A599E2u, 0x4DDF80F9u, 0xF651ABD4u, 0x9F2BB2CFu,
    0x061D42FDu, 0x6F675BE6u, 0xD4E970CBu, 0xBD9369D0u, 0xEB3743A0u, 0x824D5ABBu,
    0x39C37196u, 0x50B9688Du, 0xC98F98BFu, 0xA0F581A4u, 0x1B7BAA89u, 0x7201B392u,
    0xAE46F59Eu, 0xC73CEC85u, 0x7CB2C7A8u, 0x15C8DEB3u, 0x8CFE2E81u, 0xE584379Au,
    0x5E0A1CB7u, 0x377005ACu, 0xF3424857u, 0x9A38514Cu, 0x21B67A61u, 0x48CC637Au,
    0xD1FA9348u, 0xB8808A53u, 0x030EA17Eu, 0x6A74B865u, 0xB633FE69u, 0xDF49E772u,
    0x64C7CC5Fu, 0x0DBDD544u, 0x948B2576u, 0xFDF13C6Du, 0x467F1740u, 0x2F050E5Bu,
    0x79A1242Bu, 0x10DB3D30u, 0xAB55161Du, 0xC22F0F06u, 0x5B19FF34u, 0x3263E62Fu,
    0x89EDCD02u, 0xE097D419u, 0x3CD09215u, 0x55AA8B0Eu, 0xEE24A023u, 0x875EB938u,
    0x1E68490Au, 0x77125011u, 0xCC9C7B3Cu, 0xA5E66227u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceInputMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixer {
public:
    void add(const VoiceInputMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixer> voices_;
};

} // namespace ath::audio
