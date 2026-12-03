// src/audio/mixer/layer_queue_0253.cpp
// ath engine 41.30-beta -- audio/mixer
#include <new>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <atomic>
#include <vector>
#include <array>
#include <functional>
#include <cstdint>
#include <mutex>
#include "ath/audio/anchor_set_02a1.h"

namespace ath::audio {

static constexpr const char* kBuild_0253 = "41.30-beta";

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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixer> voices_;
};

// CellTableShared: reflected CRC table for polynomial 0x0F8515FB.
static const uint32_t kCellTableShared[256] = {
    0x00000000u, 0x0B7F955Bu, 0x09F50141u, 0x028A941Au, 0x0CE02975u, 0x079FBC2Eu,
    0x05152834u, 0x0E6ABD6Fu, 0x06CA791Du, 0x0DB5EC46u, 0x0F3F785Cu, 0x0440ED07u,
    0x0A2A5068u, 0x0155C533u, 0x03DF5129u, 0x08A0C472u, 0x0D94F23Au, 0x06EB6761u,
    0x0461F37Bu, 0x0F1E6620u, 0x0174DB4Fu, 0x0A0B4E14u, 0x0881DA0Eu, 0x03FE4F55u,
    0x0B5E8B27u, 0x00211E7Cu, 0x02AB8A66u, 0x09D41F3Du, 0x07BEA252u, 0x0CC13709u,
    0x0E4BA313u, 0x05343648u, 0x0423CF83u, 0x0F5C5AD8u, 0x0DD6CEC2u, 0x06A95B99u,
    0x08C3E6F6u, 0x03BC73ADu, 0x0136E7B7u, 0x0A4972ECu, 0x02E9B69Eu, 0x099623C5u,
    0x0B1CB7DFu, 0x00632284u, 0x0E099FEBu, 0x05760AB0u, 0x07FC9EAAu, 0x0C830BF1u,
    0x09B73DB9u, 0x02C8A8E2u, 0x00423CF8u, 0x0B3DA9A3u, 0x055714CCu, 0x0E288197u,
    0x0CA2158Du, 0x07DD80D6u, 0x0F7D44A4u, 0x0402D1FFu, 0x068845E5u, 0x0DF7D0BEu,
    0x039D6DD1u, 0x08E2F88Au, 0x0A686C90u, 0x0117F9CBu, 0x08479F06u, 0x03380A5Du,
    0x01B29E47u, 0x0ACD0B1Cu, 0x04A7B673u, 0x0FD82328u, 0x0D52B732u, 0x062D2269u,
    0x0E8DE61Bu, 0x05F27340u, 0x0778E75Au, 0x0C077201u, 0x026DCF6Eu, 0x09125A35u,
    0x0B98CE2Fu, 0x00E75B74u, 0x05D36D3Cu, 0x0EACF867u, 0x0C266C7Du, 0x0759F926u,
    0x09334449u, 0x024CD112u, 0x00C64508u, 0x0BB9D053u, 0x03191421u, 0x0866817Au,
    0x0AEC1560u, 0x0193803Bu, 0x0FF93D54u, 0x0486A80Fu, 0x060C3C15u, 0x0D73A94Eu,
    0x0C645085u, 0x071BC5DEu, 0x059151C4u, 0x0EEEC49Fu, 0x008479F0u, 0x0BFBECABu,
    0x097178B1u, 0x020EEDEAu, 0x0AAE2998u, 0x01D1BCC3u, 0x035B28D9u, 0x0824BD82u,
    0x064E00EDu, 0x0D3195B6u, 0x0FBB01ACu, 0x04C494F7u, 0x01F0A2BFu, 0x0A8F37E4u,
    0x0805A3FEu, 0x037A36A5u, 0x0D108BCAu, 0x066F1E91u, 0x04E58A8Bu, 0x0F9A1FD0u,
    0x073ADBA2u, 0x0C454EF9u, 0x0ECFDAE3u, 0x05B04FB8u, 0x0BDAF2D7u, 0x00A5678Cu,
    0x022FF396u, 0x095066CDu, 0x0F8515FBu, 0x04FA80A0u, 0x067014BAu, 0x0D0F81E1u,
    0x03653C8Eu, 0x081AA9D5u, 0x0A903DCFu, 0x01EFA894u, 0x094F6CE6u, 0x0230F9BDu,
    0x00BA6DA7u, 0x0BC5F8FCu, 0x05AF4593u, 0x0ED0D0C8u, 0x0C5A44D2u, 0x0725D189u,
    0x0211E7C1u, 0x096E729Au, 0x0BE4E680u, 0x009B73DBu, 0x0EF1CEB4u, 0x058E5BEFu,
    0x0704CFF5u, 0x0C7B5AAEu, 0x04DB9EDCu, 0x0FA40B87u, 0x0D2E9F9Du, 0x06510AC6u,
    0x083BB7A9u, 0x034422F2u, 0x01CEB6E8u, 0x0AB123B3u, 0x0BA6DA78u, 0x00D94F23u,
    0x0253DB39u, 0x092C4E62u, 0x0746F30Du, 0x0C396656u, 0x0EB3F24Cu, 0x05CC6717u,
    0x0D6CA365u, 0x0613363Eu, 0x0499A224u, 0x0FE6377Fu, 0x018C8A10u, 0x0AF31F4Bu,
    0x08798B51u, 0x03061E0Au, 0x06322842u, 0x0D4DBD19u, 0x0FC72903u, 0x04B8BC58u,
    0x0AD20137u, 0x01AD946Cu, 0x03270076u, 0x0858952Du, 0x00F8515Fu, 0x0B87C404u,
    0x090D501Eu, 0x0272C545u, 0x0C18782Au, 0x0767ED71u, 0x05ED796Bu, 0x0E92EC30u,
    0x07C28AFDu, 0x0CBD1FA6u, 0x0E378BBCu, 0x05481EE7u, 0x0B22A388u, 0x005D36D3u,
    0x02D7A2C9u, 0x09A83792u, 0x0108F3E0u, 0x0A7766BBu, 0x08FDF2A1u, 0x038267FAu,
    0x0DE8DA95u, 0x06974FCEu, 0x041DDBD4u, 0x0F624E8Fu, 0x0A5678C7u, 0x0129ED9Cu,
    0x03A37986u, 0x08DCECDDu, 0x06B651B2u, 0x0DC9C4E9u, 0x0F4350F3u, 0x043CC5A8u,
    0x0C9C01DAu, 0x07E39481u, 0x0569009Bu, 0x0E1695C0u, 0x007C28AFu, 0x0B03BDF4u,
    0x098929EEu, 0x02F6BCB5u, 0x03E1457Eu, 0x089ED025u, 0x0A14443Fu, 0x016BD164u,
    0x0F016C0Bu, 0x047EF950u, 0x06F46D4Au, 0x0D8BF811u, 0x052B3C63u, 0x0E54A938u,
    0x0CDE3D22u, 0x07A1A879u, 0x09CB1516u, 0x02B4804Du, 0x003E1457u, 0x0B41810Cu,
    0x0E75B744u, 0x050A221Fu, 0x0780B605u, 0x0CFF235Eu, 0x02959E31u, 0x09EA0B6Au,
    0x0B609F70u, 0x001F0A2Bu, 0x08BFCE59u, 0x03C05B02u, 0x014ACF18u, 0x0A355A43u,
    0x045FE72Cu, 0x0F207277u, 0x0DAAE66Du, 0x06D57336u,
};
inline uint32_t crcCellTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
