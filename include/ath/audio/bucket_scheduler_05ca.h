// include/ath/audio/bucket_scheduler_05ca.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdlib>
#include <thread>
#include <cstddef>
#include <cstring>
#include <memory>
#include <algorithm>
#include <atomic>
#include <array>
#include <utility>
#include <functional>
#include "ath/audio/cursor_grid_051f.h"
#include "ath/audio/ticket_tracker_051c.h"
#include "ath/render/packet_filter_0565.h"

namespace ath::audio {

static constexpr const char* kBuild_05ca = "41.30-beta";

// LayerMixerShared: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixerShared> voices_;
};

// LaneTable: reflected CRC table for polynomial 0xA5CF236F.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x8F60497Fu, 0x555ED421u, 0xDA3E9D5Eu, 0xAABDA842u, 0x25DDE13Du,
    0xFFE37C63u, 0x7083351Cu, 0x1EE5165Bu, 0x91855F24u, 0x4BBBC27Au, 0xC4DB8B05u,
    0xB458BE19u, 0x3B38F766u, 0xE1066A38u, 0x6E662347u, 0x3DCA2CB6u, 0xB2AA65C9u,
    0x6894F897u, 0xE7F4B1E8u, 0x977784F4u, 0x1817CD8Bu, 0xC22950D5u, 0x4D4919AAu,
    0x232F3AEDu, 0xAC4F7392u, 0x7671EECCu, 0xF911A7B3u, 0x899292AFu, 0x06F2DBD0u,
    0xDCCC468Eu, 0x53AC0FF1u, 0x7B94596Cu, 0xF4F41013u, 0x2ECA8D4Du, 0xA1AAC432u,
    0xD129F12Eu, 0x5E49B851u, 0x8477250Fu, 0x0B176C70u, 0x65714F37u, 0xEA110648u,
    0x302F9B16u, 0xBF4FD269u, 0xCFCCE775u, 0x40ACAE0Au, 0x9A923354u, 0x15F27A2Bu,
    0x465E75DAu, 0xC93E3CA5u, 0x1300A1FBu, 0x9C60E884u, 0xECE3DD98u, 0x638394E7u,
    0xB9BD09B9u, 0x36DD40C6u, 0x58BB6381u, 0xD7DB2AFEu, 0x0DE5B7A0u, 0x8285FEDFu,
    0xF206CBC3u, 0x7D6682BCu, 0xA7581FE2u, 0x2838569Du, 0xF728B2D8u, 0x7848FBA7u,
    0xA27666F9u, 0x2D162F86u, 0x5D951A9Au, 0xD2F553E5u, 0x08CBCEBBu, 0x87AB87C4u,
    0xE9CDA483u, 0x66ADEDFCu, 0xBC9370A2u, 0x33F339DDu, 0x43700CC1u, 0xCC1045BEu,
    0x162ED8E0u, 0x994E919Fu, 0xCAE29E6Eu, 0x4582D711u, 0x9FBC4A4Fu, 0x10DC0330u,
    0x605F362Cu, 0xEF3F7F53u, 0x3501E20Du, 0xBA61AB72u, 0xD4078835u, 0x5B67C14Au,
    0x81595C14u, 0x0E39156Bu, 0x7EBA2077u, 0xF1DA6908u, 0x2BE4F456u, 0xA484BD29u,
    0x8CBCEBB4u, 0x03DCA2CBu, 0xD9E23F95u, 0x568276EAu, 0x260143F6u, 0xA9610A89u,
    0x735F97D7u, 0xFC3FDEA8u, 0x9259FDEFu, 0x1D39B490u, 0xC70729CEu, 0x486760B1u,
    0x38E455ADu, 0xB7841CD2u, 0x6DBA818Cu, 0xE2DAC8F3u, 0xB176C702u, 0x3E168E7Du,
    0xE4281323u, 0x6B485A5Cu, 0x1BCB6F40u, 0x94AB263Fu, 0x4E95BB61u, 0xC1F5F21Eu,
    0xAF93D159u, 0x20F39826u, 0xFACD0578u, 0x75AD4C07u, 0x052E791Bu, 0x8A4E3064u,
    0x5070AD3Au, 0xDF10E445u, 0xA5CF236Fu, 0x2AAF6A10u, 0xF091F74Eu, 0x7FF1BE31u,
    0x0F728B2Du, 0x8012C252u, 0x5A2C5F0Cu, 0xD54C1673u, 0xBB2A3534u, 0x344A7C4Bu,
    0xEE74E115u, 0x6114A86Au, 0x11979D76u, 0x9EF7D409u, 0x44C94957u, 0xCBA90028u,
    0x98050FD9u, 0x176546A6u, 0xCD5BDBF8u, 0x423B9287u, 0x32B8A79Bu, 0xBDD8EEE4u,
    0x67E673BAu, 0xE8863AC5u, 0x86E01982u, 0x098050FDu, 0xD3BECDA3u, 0x5CDE84DCu,
    0x2C5DB1C0u, 0xA33DF8BFu, 0x790365E1u, 0xF6632C9Eu, 0xDE5B7A03u, 0x513B337Cu,
    0x8B05AE22u, 0x0465E75Du, 0x74E6D241u, 0xFB869B3Eu, 0x21B80660u, 0xAED84F1Fu,
    0xC0BE6C58u, 0x4FDE2527u, 0x95E0B879u, 0x1A80F106u, 0x6A03C41Au, 0xE5638D65u,
    0x3F5D103Bu, 0xB03D5944u, 0xE39156B5u, 0x6CF11FCAu, 0xB6CF8294u, 0x39AFCBEBu,
    0x492CFEF7u, 0xC64CB788u, 0x1C722AD6u, 0x931263A9u, 0xFD7440EEu, 0x72140991u,
    0xA82A94CFu, 0x274ADDB0u, 0x57C9E8ACu, 0xD8A9A1D3u, 0x02973C8Du, 0x8DF775F2u,
    0x52E791B7u, 0xDD87D8C8u, 0x07B94596u, 0x88D90CE9u, 0xF85A39F5u, 0x773A708Au,
    0xAD04EDD4u, 0x2264A4ABu, 0x4C0287ECu, 0xC362CE93u, 0x195C53CDu, 0x963C1AB2u,
    0xE6BF2FAEu, 0x69DF66D1u, 0xB3E1FB8Fu, 0x3C81B2F0u, 0x6F2DBD01u, 0xE04DF47Eu,
    0x3A736920u, 0xB513205Fu, 0xC5901543u, 0x4AF05C3Cu, 0x90CEC162u, 0x1FAE881Du,
    0x71C8AB5Au, 0xFEA8E225u, 0x24967F7Bu, 0xABF63604u, 0xDB750318u, 0x54154A67u,
    0x8E2BD739u, 0x014B9E46u, 0x2973C8DBu, 0xA61381A4u, 0x7C2D1CFAu, 0xF34D5585u,
    0x83CE6099u, 0x0CAE29E6u, 0xD690B4B8u, 0x59F0FDC7u, 0x3796DE80u, 0xB8F697FFu,
    0x62C80AA1u, 0xEDA843DEu, 0x9D2B76C2u, 0x124B3FBDu, 0xC875A2E3u, 0x4715EB9Cu,
    0x14B9E46Du, 0x9BD9AD12u, 0x41E7304Cu, 0xCE877933u, 0xBE044C2Fu, 0x31640550u,
    0xEB5A980Eu, 0x643AD171u, 0x0A5CF236u, 0x853CBB49u, 0x5F022617u, 0xD0626F68u,
    0xA0E15A74u, 0x2F81130Bu, 0xF5BF8E55u, 0x7ADFC72Au,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
