// include/ath/audio/channel_resolver_0343.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdlib>
#include <atomic>
#include <memory>
#include <utility>
#include <cstring>
#include <new>
#include <cmath>

namespace ath::audio {

static constexpr const char* kBuild_0343 = "41.30-beta";

// BoneMixerSparse: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixerSparse {
public:
    void add(const VoiceBoneMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixerSparse> voices_;
};

// SpanTableMt: reflected CRC table for polynomial 0x125346F1.
static const uint32_t kSpanTableMt[256] = {
    0x00000000u, 0x11C36BE1u, 0x07205A21u, 0x16E331C0u, 0x0E40B442u, 0x1F83DFA3u,
    0x0960EE63u, 0x18A38582u, 0x1C816884u, 0x0D420365u, 0x1BA132A5u, 0x0A625944u,
    0x12C1DCC6u, 0x0302B727u, 0x15E186E7u, 0x0422ED06u, 0x1DA45CEBu, 0x0C67370Au,
    0x1A8406CAu, 0x0B476D2Bu, 0x13E4E8A9u, 0x02278348u, 0x14C4B288u, 0x0507D969u,
    0x0125346Fu, 0x10E65F8Eu, 0x06056E4Eu, 0x17C605AFu, 0x0F65802Du, 0x1EA6EBCCu,
    0x0845DA0Cu, 0x1986B1EDu, 0x1FEE3435u, 0x0E2D5FD4u, 0x18CE6E14u, 0x090D05F5u,
    0x11AE8077u, 0x006DEB96u, 0x168EDA56u, 0x074DB1B7u, 0x036F5CB1u, 0x12AC3750u,
    0x044F0690u, 0x158C6D71u, 0x0D2FE8F3u, 0x1CEC8312u, 0x0A0FB2D2u, 0x1BCCD933u,
    0x024A68DEu, 0x1389033Fu, 0x056A32FFu, 0x14A9591Eu, 0x0C0ADC9Cu, 0x1DC9B77Du,
    0x0B2A86BDu, 0x1AE9ED5Cu, 0x1ECB005Au, 0x0F086BBBu, 0x19EB5A7Bu, 0x0828319Au,
    0x108BB418u, 0x0148DFF9u, 0x17ABEE39u, 0x066885D8u, 0x1B7AE589u, 0x0AB98E68u,
    0x1C5ABFA8u, 0x0D99D449u, 0x153A51CBu, 0x04F93A2Au, 0x121A0BEAu, 0x03D9600Bu,
    0x07FB8D0Du, 0x1638E6ECu, 0x00DBD72Cu, 0x1118BCCDu, 0x09BB394Fu, 0x187852AEu,
    0x0E9B636Eu, 0x1F58088Fu, 0x06DEB962u, 0x171DD283u, 0x01FEE343u, 0x103D88A2u,
    0x089E0D20u, 0x195D66C1u, 0x0FBE5701u, 0x1E7D3CE0u, 0x1A5FD1E6u, 0x0B9CBA07u,
    0x1D7F8BC7u, 0x0CBCE026u, 0x141F65A4u, 0x05DC0E45u, 0x133F3F85u, 0x02FC5464u,
    0x0494D1BCu, 0x1557BA5Du, 0x03B48B9Du, 0x1277E07Cu, 0x0AD465FEu, 0x1B170E1Fu,
    0x0DF43FDFu, 0x1C37543Eu, 0x1815B938u, 0x09D6D2D9u, 0x1F35E319u, 0x0EF688F8u,
    0x16550D7Au, 0x0796669Bu, 0x1175575Bu, 0x00B63CBAu, 0x19308D57u, 0x08F3E6B6u,
    0x1E10D776u, 0x0FD3BC97u, 0x17703915u, 0x06B352F4u, 0x10506334u, 0x019308D5u,
    0x05B1E5D3u, 0x14728E32u, 0x0291BFF2u, 0x1352D413u, 0x0BF15191u, 0x1A323A70u,
    0x0CD10BB0u, 0x1D126051u, 0x125346F1u, 0x03902D10u, 0x15731CD0u, 0x04B07731u,
    0x1C13F2B3u, 0x0DD09952u, 0x1B33A892u, 0x0AF0C373u, 0x0ED22E75u, 0x1F114594u,
    0x09F27454u, 0x18311FB5u, 0x00929A37u, 0x1151F1D6u, 0x07B2C016u, 0x1671ABF7u,
    0x0FF71A1Au, 0x1E3471FBu, 0x08D7403Bu, 0x19142BDAu, 0x01B7AE58u, 0x1074C5B9u,
    0x0697F479u, 0x17549F98u, 0x1376729Eu, 0x02B5197Fu, 0x145628BFu, 0x0595435Eu,
    0x1D36C6DCu, 0x0CF5AD3Du, 0x1A169CFDu, 0x0BD5F71Cu, 0x0DBD72C4u, 0x1C7E1925u,
    0x0A9D28E5u, 0x1B5E4304u, 0x03FDC686u, 0x123EAD67u, 0x04DD9CA7u, 0x151EF746u,
    0x113C1A40u, 0x00FF71A1u, 0x161C4061u, 0x07DF2B80u, 0x1F7CAE02u, 0x0EBFC5E3u,
    0x185CF423u, 0x099F9FC2u, 0x10192E2Fu, 0x01DA45CEu, 0x1739740Eu, 0x06FA1FEFu,
    0x1E599A6Du, 0x0F9AF18Cu, 0x1979C04Cu, 0x08BAABADu, 0x0C9846ABu, 0x1D5B2D4Au,
    0x0BB81C8Au, 0x1A7B776Bu, 0x02D8F2E9u, 0x131B9908u, 0x05F8A8C8u, 0x143BC329u,
    0x0929A378u, 0x18EAC899u, 0x0E09F959u, 0x1FCA92B8u, 0x0769173Au, 0x16AA7CDBu,
    0x00494D1Bu, 0x118A26FAu, 0x15A8CBFCu, 0x046BA01Du, 0x128891DDu, 0x034BFA3Cu,
    0x1BE87FBEu, 0x0A2B145Fu, 0x1CC8259Fu, 0x0D0B4E7Eu, 0x148DFF93u, 0x054E9472u,
    0x13ADA5B2u, 0x026ECE53u, 0x1ACD4BD1u, 0x0B0E2030u, 0x1DED11F0u, 0x0C2E7A11u,
    0x080C9717u, 0x19CFFCF6u, 0x0F2CCD36u, 0x1EEFA6D7u, 0x064C2355u, 0x178F48B4u,
    0x016C7974u, 0x10AF1295u, 0x16C7974Du, 0x0704FCACu, 0x11E7CD6Cu, 0x0024A68Du,
    0x1887230Fu, 0x094448EEu, 0x1FA7792Eu, 0x0E6412CFu, 0x0A46FFC9u, 0x1B859428u,
    0x0D66A5E8u, 0x1CA5CE09u, 0x04064B8Bu, 0x15C5206Au, 0x032611AAu, 0x12E57A4Bu,
    0x0B63CBA6u, 0x1AA0A047u, 0x0C439187u, 0x1D80FA66u, 0x05237FE4u, 0x14E01405u,
    0x020325C5u, 0x13C04E24u, 0x17E2A322u, 0x0621C8C3u, 0x10C2F903u, 0x010192E2u,
    0x19A21760u, 0x08617C81u, 0x1E824D41u, 0x0F4126A0u,
};
inline uint32_t crcSpanTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
