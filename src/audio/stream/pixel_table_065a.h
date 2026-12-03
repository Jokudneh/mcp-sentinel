// src/audio/stream/pixel_table_065a.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <cstdlib>
#include <vector>
#include <functional>
#include <string>
#include <cstring>
#include <cmath>

namespace ath::audio {

static constexpr const char* kBuild_065a = "41.30-beta";

// TokenMixerLinear: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTokenMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixerLinear {
public:
    void add(const VoiceTokenMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixerLinear> voices_;
};

// FenceTable: reflected CRC table for polynomial 0x2A2408A3.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x2D3E110Eu, 0x0E34335Bu, 0x230A2255u, 0x1C6866B6u, 0x315677B8u,
    0x125C55EDu, 0x3F6244E3u, 0x38D0CD6Cu, 0x15EEDC62u, 0x36E4FE37u, 0x1BDAEF39u,
    0x24B8ABDAu, 0x0986BAD4u, 0x2A8C9881u, 0x07B2898Fu, 0x25E98B9Fu, 0x08D79A91u,
    0x2BDDB8C4u, 0x06E3A9CAu, 0x3981ED29u, 0x14BFFC27u, 0x37B5DE72u, 0x1A8BCF7Cu,
    0x1D3946F3u, 0x300757FDu, 0x130D75A8u, 0x3E3364A6u, 0x01512045u, 0x2C6F314Bu,
    0x0F65131Eu, 0x225B0210u, 0x1F9B0679u, 0x32A51777u, 0x11AF3522u, 0x3C91242Cu,
    0x03F360CFu, 0x2ECD71C1u, 0x0DC75394u, 0x20F9429Au, 0x274BCB15u, 0x0A75DA1Bu,
    0x297FF84Eu, 0x0441E940u, 0x3B23ADA3u, 0x161DBCADu, 0x35179EF8u, 0x18298FF6u,
    0x3A728DE6u, 0x174C9CE8u, 0x3446BEBDu, 0x1978AFB3u, 0x261AEB50u, 0x0B24FA5Eu,
    0x282ED80Bu, 0x0510C905u, 0x02A2408Au, 0x2F9C5184u, 0x0C9673D1u, 0x21A862DFu,
    0x1ECA263Cu, 0x33F43732u, 0x10FE1567u, 0x3DC00469u, 0x3F360CF2u, 0x12081DFCu,
    0x31023FA9u, 0x1C3C2EA7u, 0x235E6A44u, 0x0E607B4Au, 0x2D6A591Fu, 0x00544811u,
    0x07E6C19Eu, 0x2AD8D090u, 0x09D2F2C5u, 0x24ECE3CBu, 0x1B8EA728u, 0x36B0B626u,
    0x15BA9473u, 0x3884857Du, 0x1ADF876Du, 0x37E19663u, 0x14EBB436u, 0x39D5A538u,
    0x06B7E1DBu, 0x2B89F0D5u, 0x0883D280u, 0x25BDC38Eu, 0x220F4A01u, 0x0F315B0Fu,
    0x2C3B795Au, 0x01056854u, 0x3E672CB7u, 0x13593DB9u, 0x30531FECu, 0x1D6D0EE2u,
    0x20AD0A8Bu, 0x0D931B85u, 0x2E9939D0u, 0x03A728DEu, 0x3CC56C3Du, 0x11FB7D33u,
    0x32F15F66u, 0x1FCF4E68u, 0x187DC7E7u, 0x3543D6E9u, 0x1649F4BCu, 0x3B77E5B2u,
    0x0415A151u, 0x292BB05Fu, 0x0A21920Au, 0x271F8304u, 0x05448114u, 0x287A901Au,
    0x0B70B24Fu, 0x264EA341u, 0x192CE7A2u, 0x3412F6ACu, 0x1718D4F9u, 0x3A26C5F7u,
    0x3D944C78u, 0x10AA5D76u, 0x33A07F23u, 0x1E9E6E2Du, 0x21FC2ACEu, 0x0CC23BC0u,
    0x2FC81995u, 0x02F6089Bu, 0x2A2408A3u, 0x071A19ADu, 0x24103BF8u, 0x092E2AF6u,
    0x364C6E15u, 0x1B727F1Bu, 0x38785D4Eu, 0x15464C40u, 0x12F4C5CFu, 0x3FCAD4C1u,
    0x1CC0F694u, 0x31FEE79Au, 0x0E9CA379u, 0x23A2B277u, 0x00A89022u, 0x2D96812Cu,
    0x0FCD833Cu, 0x22F39232u, 0x01F9B067u, 0x2CC7A169u, 0x13A5E58Au, 0x3E9BF484u,
    0x1D91D6D1u, 0x30AFC7DFu, 0x371D4E50u, 0x1A235F5Eu, 0x39297D0Bu, 0x14176C05u,
    0x2B7528E6u, 0x064B39E8u, 0x25411BBDu, 0x087F0AB3u, 0x35BF0EDAu, 0x18811FD4u,
    0x3B8B3D81u, 0x16B52C8Fu, 0x29D7686Cu, 0x04E97962u, 0x27E35B37u, 0x0ADD4A39u,
    0x0D6FC3B6u, 0x2051D2B8u, 0x035BF0EDu, 0x2E65E1E3u, 0x1107A500u, 0x3C39B40Eu,
    0x1F33965Bu, 0x320D8755u, 0x10568545u, 0x3D68944Bu, 0x1E62B61Eu, 0x335CA710u,
    0x0C3EE3F3u, 0x2100F2FDu, 0x020AD0A8u, 0x2F34C1A6u, 0x28864829u, 0x05B85927u,
    0x26B27B72u, 0x0B8C6A7Cu, 0x34EE2E9Fu, 0x19D03F91u, 0x3ADA1DC4u, 0x17E40CCAu,
    0x15120451u, 0x382C155Fu, 0x1B26370Au, 0x36182604u, 0x097A62E7u, 0x244473E9u,
    0x074E51BCu, 0x2A7040B2u, 0x2DC2C93Du, 0x00FCD833u, 0x23F6FA66u, 0x0EC8EB68u,
    0x31AAAF8Bu, 0x1C94BE85u, 0x3F9E9CD0u, 0x12A08DDEu, 0x30FB8FCEu, 0x1DC59EC0u,
    0x3ECFBC95u, 0x13F1AD9Bu, 0x2C93E978u, 0x01ADF876u, 0x22A7DA23u, 0x0F99CB2Du,
    0x082B42A2u, 0x251553ACu, 0x061F71F9u, 0x2B2160F7u, 0x14432414u, 0x397D351Au,
    0x1A77174Fu, 0x37490641u, 0x0A890228u, 0x27B71326u, 0x04BD3173u, 0x2983207Du,
    0x16E1649Eu, 0x3BDF7590u, 0x18D557C5u, 0x35EB46CBu, 0x3259CF44u, 0x1F67DE4Au,
    0x3C6DFC1Fu, 0x1153ED11u, 0x2E31A9F2u, 0x030FB8FCu, 0x20059AA9u, 0x0D3B8BA7u,
    0x2F6089B7u, 0x025E98B9u, 0x2154BAECu, 0x0C6AABE2u, 0x3308EF01u, 0x1E36FE0Fu,
    0x3D3CDC5Au, 0x1002CD54u, 0x17B044DBu, 0x3A8E55D5u, 0x19847780u, 0x34BA668Eu,
    0x0BD8226Du, 0x26E63363u, 0x05EC1136u, 0x28D20038u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
