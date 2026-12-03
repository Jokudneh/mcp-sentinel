// src/audio/mixer/slot_queue_00d8.inl
// ath engine 41.30-beta -- audio/mixer
#include <atomic>
#include <condition_variable>
#include <array>
#include <cstdlib>
#include <algorithm>
#include "ath/core/input_resolver_0139.h"
#include "ath/ui/pixel_pool_04f6.h"
#include "ath/audio/slot_queue_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_00d8 = "41.30-beta";

// FrameMixerDense: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerDense {
public:
    void add(const VoiceFrameMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerDense> voices_;
};

inline uint32_t hashTileMixShared(const void* data, size_t n, uint32_t seed = 0x5D44F684u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x89C09E7Bu; k = (k << 13) | (k >> 19); k *= 0x2BB01471u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x102EB3D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x89C09E7Bu; t = (t << 13) | (t >> 19); t *= 0x2BB01471u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceInputMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixerShared {
public:
    void add(const VoiceInputMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixerShared> voices_;
};

// ChunkTableStable: reflected CRC table for polynomial 0x5336029F.
static const uint32_t kChunkTableStable[256] = {
    0x00000000u, 0x7B47B7DFu, 0x50E36A81u, 0x2BA4DD5Eu, 0x07AAD03Du, 0x7CED67E2u,
    0x5749BABCu, 0x2C0E0D63u, 0x0F55A07Au, 0x741217A5u, 0x5FB6CAFBu, 0x24F17D24u,
    0x08FF7047u, 0x73B8C798u, 0x581C1AC6u, 0x235BAD19u, 0x1EAB40F4u, 0x65ECF72Bu,
    0x4E482A75u, 0x350F9DAAu, 0x190190C9u, 0x62462716u, 0x49E2FA48u, 0x32A54D97u,
    0x11FEE08Eu, 0x6AB95751u, 0x411D8A0Fu, 0x3A5A3DD0u, 0x165430B3u, 0x6D13876Cu,
    0x46B75A32u, 0x3DF0EDEDu, 0x3D5681E8u, 0x46113637u, 0x6DB5EB69u, 0x16F25CB6u,
    0x3AFC51D5u, 0x41BBE60Au, 0x6A1F3B54u, 0x11588C8Bu, 0x32032192u, 0x4944964Du,
    0x62E04B13u, 0x19A7FCCCu, 0x35A9F1AFu, 0x4EEE4670u, 0x654A9B2Eu, 0x1E0D2CF1u,
    0x23FDC11Cu, 0x58BA76C3u, 0x731EAB9Du, 0x08591C42u, 0x24571121u, 0x5F10A6FEu,
    0x74B47BA0u, 0x0FF3CC7Fu, 0x2CA86166u, 0x57EFD6B9u, 0x7C4B0BE7u, 0x070CBC38u,
    0x2B02B15Bu, 0x50450684u, 0x7BE1DBDAu, 0x00A66C05u, 0x7AAD03D0u, 0x01EAB40Fu,
    0x2A4E6951u, 0x5109DE8Eu, 0x7D07D3EDu, 0x06406432u, 0x2DE4B96Cu, 0x56A30EB3u,
    0x75F8A3AAu, 0x0EBF1475u, 0x251BC92Bu, 0x5E5C7EF4u, 0x72527397u, 0x0915C448u,
    0x22B11916u, 0x59F6AEC9u, 0x64064324u, 0x1F41F4FBu, 0x34E529A5u, 0x4FA29E7Au,
    0x63AC9319u, 0x18EB24C6u, 0x334FF998u, 0x48084E47u, 0x6B53E35Eu, 0x10145481u,
    0x3BB089DFu, 0x40F73E00u, 0x6CF93363u, 0x17BE84BCu, 0x3C1A59E2u, 0x475DEE3Du,
    0x47FB8238u, 0x3CBC35E7u, 0x1718E8B9u, 0x6C5F5F66u, 0x40515205u, 0x3B16E5DAu,
    0x10B23884u, 0x6BF58F5Bu, 0x48AE2242u, 0x33E9959Du, 0x184D48C3u, 0x630AFF1Cu,
    0x4F04F27Fu, 0x344345A0u, 0x1FE798FEu, 0x64A02F21u, 0x5950C2CCu, 0x22177513u,
    0x09B3A84Du, 0x72F41F92u, 0x5EFA12F1u, 0x25BDA52Eu, 0x0E197870u, 0x755ECFAFu,
    0x560562B6u, 0x2D42D569u, 0x06E60837u, 0x7DA1BFE8u, 0x51AFB28Bu, 0x2AE80554u,
    0x014CD80Au, 0x7A0B6FD5u, 0x5336029Fu, 0x2871B540u, 0x03D5681Eu, 0x7892DFC1u,
    0x549CD2A2u, 0x2FDB657Du, 0x047FB823u, 0x7F380FFCu, 0x5C63A2E5u, 0x2724153Au,
    0x0C80C864u, 0x77C77FBBu, 0x5BC972D8u, 0x208EC507u, 0x0B2A1859u, 0x706DAF86u,
    0x4D9D426Bu, 0x36DAF5B4u, 0x1D7E28EAu, 0x66399F35u, 0x4A379256u, 0x31702589u,
    0x1AD4F8D7u, 0x61934F08u, 0x42C8E211u, 0x398F55CEu, 0x122B8890u, 0x696C3F4Fu,
    0x4562322Cu, 0x3E2585F3u, 0x158158ADu, 0x6EC6EF72u, 0x6E608377u, 0x152734A8u,
    0x3E83E9F6u, 0x45C45E29u, 0x69CA534Au, 0x128DE495u, 0x392939CBu, 0x426E8E14u,
    0x6135230Du, 0x1A7294D2u, 0x31D6498Cu, 0x4A91FE53u, 0x669FF330u, 0x1DD844EFu,
    0x367C99B1u, 0x4D3B2E6Eu, 0x70CBC383u, 0x0B8C745Cu, 0x2028A902u, 0x5B6F1EDDu,
    0x776113BEu, 0x0C26A461u, 0x2782793Fu, 0x5CC5CEE0u, 0x7F9E63F9u, 0x04D9D426u,
    0x2F7D0978u, 0x543ABEA7u, 0x7834B3C4u, 0x0373041Bu, 0x28D7D945u, 0x53906E9Au,
    0x299B014Fu, 0x52DCB690u, 0x79786BCEu, 0x023FDC11u, 0x2E31D172u, 0x557666ADu,
    0x7ED2BBF3u, 0x05950C2Cu, 0x26CEA135u, 0x5D8916EAu, 0x762DCBB4u, 0x0D6A7C6Bu,
    0x21647108u, 0x5A23C6D7u, 0x71871B89u, 0x0AC0AC56u, 0x373041BBu, 0x4C77F664u,
    0x67D32B3Au, 0x1C949CE5u, 0x309A9186u, 0x4BDD2659u, 0x6079FB07u, 0x1B3E4CD8u,
    0x3865E1C1u, 0x4322561Eu, 0x68868B40u, 0x13C13C9Fu, 0x3FCF31FCu, 0x44888623u,
    0x6F2C5B7Du, 0x146BECA2u, 0x14CD80A7u, 0x6F8A3778u, 0x442EEA26u, 0x3F695DF9u,
    0x1367509Au, 0x6820E745u, 0x43843A1Bu, 0x38C38DC4u, 0x1B9820DDu, 0x60DF9702u,
    0x4B7B4A5Cu, 0x303CFD83u, 0x1C32F0E0u, 0x6775473Fu, 0x4CD19A61u, 0x37962DBEu,
    0x0A66C053u, 0x7121778Cu, 0x5A85AAD2u, 0x21C21D0Du, 0x0DCC106Eu, 0x768BA7B1u,
    0x5D2F7AEFu, 0x2668CD30u, 0x05336029u, 0x7E74D7F6u, 0x55D00AA8u, 0x2E97BD77u,
    0x0299B014u, 0x79DE07CBu, 0x527ADA95u, 0x293D6D4Au,
};
inline uint32_t crcChunkTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
