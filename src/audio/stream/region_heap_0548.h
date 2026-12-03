// src/audio/stream/region_heap_0548.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <algorithm>
#include <thread>
#include <condition_variable>
#include <cmath>
#include <utility>
#include <new>
#include <atomic>
#include <cstdlib>
#include <mutex>

namespace ath::audio {

static constexpr const char* kBuild_0548 = "41.30-beta";

// BatchMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBatchMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixerStable {
public:
    void add(const VoiceBatchMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixerStable> voices_;
};

// EntryTableMt: reflected CRC table for polynomial 0x41FB0669.
static const uint32_t kEntryTableMt[256] = {
    0x00000000u, 0x371730EEu, 0x6E2E61DCu, 0x59395132u, 0x5FAACF6Bu, 0x68BDFF85u,
    0x3184AEB7u, 0x06939E59u, 0x3CA39205u, 0x0BB4A2EBu, 0x528DF3D9u, 0x659AC337u,
    0x63095D6Eu, 0x541E6D80u, 0x0D273CB2u, 0x3A300C5Cu, 0x7947240Au, 0x4E5014E4u,
    0x176945D6u, 0x207E7538u, 0x26EDEB61u, 0x11FADB8Fu, 0x48C38ABDu, 0x7FD4BA53u,
    0x45E4B60Fu, 0x72F386E1u, 0x2BCAD7D3u, 0x1CDDE73Du, 0x1A4E7964u, 0x2D59498Au,
    0x746018B8u, 0x43772856u, 0x717844C7u, 0x466F7429u, 0x1F56251Bu, 0x284115F5u,
    0x2ED28BACu, 0x19C5BB42u, 0x40FCEA70u, 0x77EBDA9Eu, 0x4DDBD6C2u, 0x7ACCE62Cu,
    0x23F5B71Eu, 0x14E287F0u, 0x127119A9u, 0x25662947u, 0x7C5F7875u, 0x4B48489Bu,
    0x083F60CDu, 0x3F285023u, 0x66110111u, 0x510631FFu, 0x5795AFA6u, 0x60829F48u,
    0x39BBCE7Au, 0x0EACFE94u, 0x349CF2C8u, 0x038BC226u, 0x5AB29314u, 0x6DA5A3FAu,
    0x6B363DA3u, 0x5C210D4Du, 0x05185C7Fu, 0x320F6C91u, 0x6106855Du, 0x5611B5B3u,
    0x0F28E481u, 0x383FD46Fu, 0x3EAC4A36u, 0x09BB7AD8u, 0x50822BEAu, 0x67951B04u,
    0x5DA51758u, 0x6AB227B6u, 0x338B7684u, 0x049C466Au, 0x020FD833u, 0x3518E8DDu,
    0x6C21B9EFu, 0x5B368901u, 0x1841A157u, 0x2F5691B9u, 0x766FC08Bu, 0x4178F065u,
    0x47EB6E3Cu, 0x70FC5ED2u, 0x29C50FE0u, 0x1ED23F0Eu, 0x24E23352u, 0x13F503BCu,
    0x4ACC528Eu, 0x7DDB6260u, 0x7B48FC39u, 0x4C5FCCD7u, 0x15669DE5u, 0x2271AD0Bu,
    0x107EC19Au, 0x2769F174u, 0x7E50A046u, 0x494790A8u, 0x4FD40EF1u, 0x78C33E1Fu,
    0x21FA6F2Du, 0x16ED5FC3u, 0x2CDD539Fu, 0x1BCA6371u, 0x42F33243u, 0x75E402ADu,
    0x73779CF4u, 0x4460AC1Au, 0x1D59FD28u, 0x2A4ECDC6u, 0x6939E590u, 0x5E2ED57Eu,
    0x0717844Cu, 0x3000B4A2u, 0x36932AFBu, 0x01841A15u, 0x58BD4B27u, 0x6FAA7BC9u,
    0x559A7795u, 0x628D477Bu, 0x3BB41649u, 0x0CA326A7u, 0x0A30B8FEu, 0x3D278810u,
    0x641ED922u, 0x5309E9CCu, 0x41FB0669u, 0x76EC3687u, 0x2FD567B5u, 0x18C2575Bu,
    0x1E51C902u, 0x2946F9ECu, 0x707FA8DEu, 0x47689830u, 0x7D58946Cu, 0x4A4FA482u,
    0x1376F5B0u, 0x2461C55Eu, 0x22F25B07u, 0x15E56BE9u, 0x4CDC3ADBu, 0x7BCB0A35u,
    0x38BC2263u, 0x0FAB128Du, 0x569243BFu, 0x61857351u, 0x6716ED08u, 0x5001DDE6u,
    0x09388CD4u, 0x3E2FBC3Au, 0x041FB066u, 0x33088088u, 0x6A31D1BAu, 0x5D26E154u,
    0x5BB57F0Du, 0x6CA24FE3u, 0x359B1ED1u, 0x028C2E3Fu, 0x308342AEu, 0x07947240u,
    0x5EAD2372u, 0x69BA139Cu, 0x6F298DC5u, 0x583EBD2Bu, 0x0107EC19u, 0x3610DCF7u,
    0x0C20D0ABu, 0x3B37E045u, 0x620EB177u, 0x55198199u, 0x538A1FC0u, 0x649D2F2Eu,
    0x3DA47E1Cu, 0x0AB34EF2u, 0x49C466A4u, 0x7ED3564Au, 0x27EA0778u, 0x10FD3796u,
    0x166EA9CFu, 0x21799921u, 0x7840C813u, 0x4F57F8FDu, 0x7567F4A1u, 0x4270C44Fu,
    0x1B49957Du, 0x2C5EA593u, 0x2ACD3BCAu, 0x1DDA0B24u, 0x44E35A16u, 0x73F46AF8u,
    0x20FD8334u, 0x17EAB3DAu, 0x4ED3E2E8u, 0x79C4D206u, 0x7F574C5Fu, 0x48407CB1u,
    0x11792D83u, 0x266E1D6Du, 0x1C5E1131u, 0x2B4921DFu, 0x727070EDu, 0x45674003u,
    0x43F4DE5Au, 0x74E3EEB4u, 0x2DDABF86u, 0x1ACD8F68u, 0x59BAA73Eu, 0x6EAD97D0u,
    0x3794C6E2u, 0x0083F60Cu, 0x06106855u, 0x310758BBu, 0x683E0989u, 0x5F293967u,
    0x6519353Bu, 0x520E05D5u, 0x0B3754E7u, 0x3C206409u, 0x3AB3FA50u, 0x0DA4CABEu,
    0x549D9B8Cu, 0x638AAB62u, 0x5185C7F3u, 0x6692F71Du, 0x3FABA62Fu, 0x08BC96C1u,
    0x0E2F0898u, 0x39383876u, 0x60016944u, 0x571659AAu, 0x6D2655F6u, 0x5A316518u,
    0x0308342Au, 0x341F04C4u, 0x328C9A9Du, 0x059BAA73u, 0x5CA2FB41u, 0x6BB5CBAFu,
    0x28C2E3F9u, 0x1FD5D317u, 0x46EC8225u, 0x71FBB2CBu, 0x77682C92u, 0x407F1C7Cu,
    0x19464D4Eu, 0x2E517DA0u, 0x146171FCu, 0x23764112u, 0x7A4F1020u, 0x4D5820CEu,
    0x4BCBBE97u, 0x7CDC8E79u, 0x25E5DF4Bu, 0x12F2EFA5u,
};
inline uint32_t crcEntryTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
