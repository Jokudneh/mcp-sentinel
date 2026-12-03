// src/audio/stream/entry_table_01d4.cpp
// ath engine 41.30-beta -- audio/stream
#include <vector>
#include <thread>
#include <algorithm>
#include <string>
#include <condition_variable>
#include <atomic>
#include <cmath>
#include <cstring>
#include <array>
#include "ath/ui/cell_filter_058f.h"

namespace ath::audio {

static constexpr const char* kBuild_01d4 = "41.30-beta";

// IslandMixerLinear: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceIslandMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixerLinear {
public:
    void add(const VoiceIslandMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixerLinear> voices_;
};

// SocketTable: reflected CRC table for polynomial 0xE65B0ECD.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x764A8536u, 0xEC950A6Cu, 0x9ADF8F5Au, 0x159C0943u, 0x63D68C75u,
    0xF909032Fu, 0x8F438619u, 0x2B381286u, 0x5D7297B0u, 0xC7AD18EAu, 0xB1E79DDCu,
    0x3EA41BC5u, 0x48EE9EF3u, 0xD23111A9u, 0xA47B949Fu, 0x5670250Cu, 0x203AA03Au,
    0xBAE52F60u, 0xCCAFAA56u, 0x43EC2C4Fu, 0x35A6A979u, 0xAF792623u, 0xD933A315u,
    0x7D48378Au, 0x0B02B2BCu, 0x91DD3DE6u, 0xE797B8D0u, 0x68D43EC9u, 0x1E9EBBFFu,
    0x844134A5u, 0xF20BB193u, 0xACE04A18u, 0xDAAACF2Eu, 0x40754074u, 0x363FC542u,
    0xB97C435Bu, 0xCF36C66Du, 0x55E94937u, 0x23A3CC01u, 0x87D8589Eu, 0xF192DDA8u,
    0x6B4D52F2u, 0x1D07D7C4u, 0x924451DDu, 0xE40ED4EBu, 0x7ED15BB1u, 0x089BDE87u,
    0xFA906F14u, 0x8CDAEA22u, 0x16056578u, 0x604FE04Eu, 0xEF0C6657u, 0x9946E361u,
    0x03996C3Bu, 0x75D3E90Du, 0xD1A87D92u, 0xA7E2F8A4u, 0x3D3D77FEu, 0x4B77F2C8u,
    0xC43474D1u, 0xB27EF1E7u, 0x28A17EBDu, 0x5EEBFB8Bu, 0x957689ABu, 0xE33C0C9Du,
    0x79E383C7u, 0x0FA906F1u, 0x80EA80E8u, 0xF6A005DEu, 0x6C7F8A84u, 0x1A350FB2u,
    0xBE4E9B2Du, 0xC8041E1Bu, 0x52DB9141u, 0x24911477u, 0xABD2926Eu, 0xDD981758u,
    0x47479802u, 0x310D1D34u, 0xC306ACA7u, 0xB54C2991u, 0x2F93A6CBu, 0x59D923FDu,
    0xD69AA5E4u, 0xA0D020D2u, 0x3A0FAF88u, 0x4C452ABEu, 0xE83EBE21u, 0x9E743B17u,
    0x04ABB44Du, 0x72E1317Bu, 0xFDA2B762u, 0x8BE83254u, 0x1137BD0Eu, 0x677D3838u,
    0x3996C3B3u, 0x4FDC4685u, 0xD503C9DFu, 0xA3494CE9u, 0x2C0ACAF0u, 0x5A404FC6u,
    0xC09FC09Cu, 0xB6D545AAu, 0x12AED135u, 0x64E45403u, 0xFE3BDB59u, 0x88715E6Fu,
    0x0732D876u, 0x71785D40u, 0xEBA7D21Au, 0x9DED572Cu, 0x6FE6E6BFu, 0x19AC6389u,
    0x8373ECD3u, 0xF53969E5u, 0x7A7AEFFCu, 0x0C306ACAu, 0x96EFE590u, 0xE0A560A6u,
    0x44DEF439u, 0x3294710Fu, 0xA84BFE55u, 0xDE017B63u, 0x5142FD7Au, 0x2708784Cu,
    0xBDD7F716u, 0xCB9D7220u, 0xE65B0ECDu, 0x90118BFBu, 0x0ACE04A1u, 0x7C848197u,
    0xF3C7078Eu, 0x858D82B8u, 0x1F520DE2u, 0x691888D4u, 0xCD631C4Bu, 0xBB29997Du,
    0x21F61627u, 0x57BC9311u, 0xD8FF1508u, 0xAEB5903Eu, 0x346A1F64u, 0x42209A52u,
    0xB02B2BC1u, 0xC661AEF7u, 0x5CBE21ADu, 0x2AF4A49Bu, 0xA5B72282u, 0xD3FDA7B4u,
    0x492228EEu, 0x3F68ADD8u, 0x9B133947u, 0xED59BC71u, 0x7786332Bu, 0x01CCB61Du,
    0x8E8F3004u, 0xF8C5B532u, 0x621A3A68u, 0x1450BF5Eu, 0x4ABB44D5u, 0x3CF1C1E3u,
    0xA62E4EB9u, 0xD064CB8Fu, 0x5F274D96u, 0x296DC8A0u, 0xB3B247FAu, 0xC5F8C2CCu,
    0x61835653u, 0x17C9D365u, 0x8D165C3Fu, 0xFB5CD909u, 0x741F5F10u, 0x0255DA26u,
    0x988A557Cu, 0xEEC0D04Au, 0x1CCB61D9u, 0x6A81E4EFu, 0xF05E6BB5u, 0x8614EE83u,
    0x0957689Au, 0x7F1DEDACu, 0xE5C262F6u, 0x9388E7C0u, 0x37F3735Fu, 0x41B9F669u,
    0xDB667933u, 0xAD2CFC05u, 0x226F7A1Cu, 0x5425FF2Au, 0xCEFA7070u, 0xB8B0F546u,
    0x732D8766u, 0x05670250u, 0x9FB88D0Au, 0xE9F2083Cu, 0x66B18E25u, 0x10FB0B13u,
    0x8A248449u, 0xFC6E017Fu, 0x581595E0u, 0x2E5F10D6u, 0xB4809F8Cu, 0xC2CA1ABAu,
    0x4D899CA3u, 0x3BC31995u, 0xA11C96CFu, 0xD75613F9u, 0x255DA26Au, 0x5317275Cu,
    0xC9C8A806u, 0xBF822D30u, 0x30C1AB29u, 0x468B2E1Fu, 0xDC54A145u, 0xAA1E2473u,
    0x0E65B0ECu, 0x782F35DAu, 0xE2F0BA80u, 0x94BA3FB6u, 0x1BF9B9AFu, 0x6DB33C99u,
    0xF76CB3C3u, 0x812636F5u, 0xDFCDCD7Eu, 0xA9874848u, 0x3358C712u, 0x45124224u,
    0xCA51C43Du, 0xBC1B410Bu, 0x26C4CE51u, 0x508E4B67u, 0xF4F5DFF8u, 0x82BF5ACEu,
    0x1860D594u, 0x6E2A50A2u, 0xE169D6BBu, 0x9723538Du, 0x0DFCDCD7u, 0x7BB659E1u,
    0x89BDE872u, 0xFFF76D44u, 0x6528E21Eu, 0x13626728u, 0x9C21E131u, 0xEA6B6407u,
    0x70B4EB5Du, 0x06FE6E6Bu, 0xA285FAF4u, 0xD4CF7FC2u, 0x4E10F098u, 0x385A75AEu,
    0xB719F3B7u, 0xC1537681u, 0x5B8CF9DBu, 0x2DC67CEDu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
