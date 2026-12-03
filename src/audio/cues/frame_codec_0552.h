// src/audio/cues/frame_codec_0552.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <atomic>
#include <thread>
#include <cstdint>
#include <algorithm>
#include <array>
#include <vector>
#include <utility>
#include <mutex>
#include <string>
#include <cstdlib>

namespace ath::audio {

static constexpr const char* kBuild_0552 = "41.30-beta";

// LayerMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixerShared {
public:
    void add(const VoiceLayerMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixerShared> voices_;
};

// TicketTable: reflected CRC table for polynomial 0xD0346851.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0xAB4A8DC5u, 0xF6FDCB29u, 0x5DB746ECu, 0x4D9346F1u, 0xE6D9CB34u,
    0xBB6E8DD8u, 0x1024001Du, 0x9B268DE2u, 0x306C0027u, 0x6DDB46CBu, 0xC691CB0Eu,
    0xD6B5CB13u, 0x7DFF46D6u, 0x2048003Au, 0x8B028DFFu, 0x9625CB67u, 0x3D6F46A2u,
    0x60D8004Eu, 0xCB928D8Bu, 0xDBB68D96u, 0x70FC0053u, 0x2D4B46BFu, 0x8601CB7Au,
    0x0D034685u, 0xA649CB40u, 0xFBFE8DACu, 0x50B40069u, 0x40900074u, 0xEBDA8DB1u,
    0xB66DCB5Du, 0x1D274698u, 0x8C23466Du, 0x2769CBA8u, 0x7ADE8D44u, 0xD1940081u,
    0xC1B0009Cu, 0x6AFA8D59u, 0x374DCBB5u, 0x9C074670u, 0x1705CB8Fu, 0xBC4F464Au,
    0xE1F800A6u, 0x4AB28D63u, 0x5A968D7Eu, 0xF1DC00BBu, 0xAC6B4657u, 0x0721CB92u,
    0x1A068D0Au, 0xB14C00CFu, 0xECFB4623u, 0x47B1CBE6u, 0x5795CBFBu, 0xFCDF463Eu,
    0xA16800D2u, 0x0A228D17u, 0x812000E8u, 0x2A6A8D2Du, 0x77DDCBC1u, 0xDC974604u,
    0xCCB34619u, 0x67F9CBDCu, 0x3A4E8D30u, 0x910400F5u, 0xB82E5C79u, 0x1364D1BCu,
    0x4ED39750u, 0xE5991A95u, 0xF5BD1A88u, 0x5EF7974Du, 0x0340D1A1u, 0xA80A5C64u,
    0x2308D19Bu, 0x88425C5Eu, 0xD5F51AB2u, 0x7EBF9777u, 0x6E9B976Au, 0xC5D11AAFu,
    0x98665C43u, 0x332CD186u, 0x2E0B971Eu, 0x85411ADBu, 0xD8F65C37u, 0x73BCD1F2u,
    0x6398D1EFu, 0xC8D25C2Au, 0x95651AC6u, 0x3E2F9703u, 0xB52D1AFCu, 0x1E679739u,
    0x43D0D1D5u, 0xE89A5C10u, 0xF8BE5C0Du, 0x53F4D1C8u, 0x0E439724u, 0xA5091AE1u,
    0x340D1A14u, 0x9F4797D1u, 0xC2F0D13Du, 0x69BA5CF8u, 0x799E5CE5u, 0xD2D4D120u,
    0x8F6397CCu, 0x24291A09u, 0xAF2B97F6u, 0x04611A33u, 0x59D65CDFu, 0xF29CD11Au,
    0xE2B8D107u, 0x49F25CC2u, 0x14451A2Eu, 0xBF0F97EBu, 0xA228D173u, 0x09625CB6u,
    0x54D51A5Au, 0xFF9F979Fu, 0xEFBB9782u, 0x44F11A47u, 0x19465CABu, 0xB20CD16Eu,
    0x390E5C91u, 0x9244D154u, 0xCFF397B8u, 0x64B91A7Du, 0x749D1A60u, 0xDFD797A5u,
    0x8260D149u, 0x292A5C8Cu, 0xD0346851u, 0x7B7EE594u, 0x26C9A378u, 0x8D832EBDu,
    0x9DA72EA0u, 0x36EDA365u, 0x6B5AE589u, 0xC010684Cu, 0x4B12E5B3u, 0xE0586876u,
    0xBDEF2E9Au, 0x16A5A35Fu, 0x0681A342u, 0xADCB2E87u, 0xF07C686Bu, 0x5B36E5AEu,
    0x4611A336u, 0xED5B2EF3u, 0xB0EC681Fu, 0x1BA6E5DAu, 0x0B82E5C7u, 0xA0C86802u,
    0xFD7F2EEEu, 0x5635A32Bu, 0xDD372ED4u, 0x767DA311u, 0x2BCAE5FDu, 0x80806838u,
    0x90A46825u, 0x3BEEE5E0u, 0x6659A30Cu, 0xCD132EC9u, 0x5C172E3Cu, 0xF75DA3F9u,
    0xAAEAE515u, 0x01A068D0u, 0x118468CDu, 0xBACEE508u, 0xE779A3E4u, 0x4C332E21u,
    0xC731A3DEu, 0x6C7B2E1Bu, 0x31CC68F7u, 0x9A86E532u, 0x8AA2E52Fu, 0x21E868EAu,
    0x7C5F2E06u, 0xD715A3C3u, 0xCA32E55Bu, 0x6178689Eu, 0x3CCF2E72u, 0x9785A3B7u,
    0x87A1A3AAu, 0x2CEB2E6Fu, 0x715C6883u, 0xDA16E546u, 0x511468B9u, 0xFA5EE57Cu,
    0xA7E9A390u, 0x0CA32E55u, 0x1C872E48u, 0xB7CDA38Du, 0xEA7AE561u, 0x413068A4u,
    0x681A3428u, 0xC350B9EDu, 0x9EE7FF01u, 0x35AD72C4u, 0x258972D9u, 0x8EC3FF1Cu,
    0xD374B9F0u, 0x783E3435u, 0xF33CB9CAu, 0x5876340Fu, 0x05C172E3u, 0xAE8BFF26u,
    0xBEAFFF3Bu, 0x15E572FEu, 0x48523412u, 0xE318B9D7u, 0xFE3FFF4Fu, 0x5575728Au,
    0x08C23466u, 0xA388B9A3u, 0xB3ACB9BEu, 0x18E6347Bu, 0x45517297u, 0xEE1BFF52u,
    0x651972ADu, 0xCE53FF68u, 0x93E4B984u, 0x38AE3441u, 0x288A345Cu, 0x83C0B999u,
    0xDE77FF75u, 0x753D72B0u, 0xE4397245u, 0x4F73FF80u, 0x12C4B96Cu, 0xB98E34A9u,
    0xA9AA34B4u, 0x02E0B971u, 0x5F57FF9Du, 0xF41D7258u, 0x7F1FFFA7u, 0xD4557262u,
    0x89E2348Eu, 0x22A8B94Bu, 0x328CB956u, 0x99C63493u, 0xC471727Fu, 0x6F3BFFBAu,
    0x721CB922u, 0xD95634E7u, 0x84E1720Bu, 0x2FABFFCEu, 0x3F8FFFD3u, 0x94C57216u,
    0xC97234FAu, 0x6238B93Fu, 0xE93A34C0u, 0x4270B905u, 0x1FC7FFE9u, 0xB48D722Cu,
    0xA4A97231u, 0x0FE3FFF4u, 0x5254B918u, 0xF91E34DDu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
