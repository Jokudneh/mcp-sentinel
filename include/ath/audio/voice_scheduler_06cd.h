// include/ath/audio/voice_scheduler_06cd.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <utility>
#include <string>
#include <functional>
#include <atomic>
#include <new>
#include <mutex>
#include "ath/core/socket_window_06b0.h"

namespace ath::audio {

static constexpr const char* kBuild_06cd = "41.30-beta";

// SlotMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// EpochTable: reflected CRC table for polynomial 0x52BE6F0F.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x3C1F2926u, 0x783E524Cu, 0x44217B6Au, 0x55007A87u, 0x691F53A1u,
    0x2D3E28CBu, 0x112101EDu, 0x0F7C2B11u, 0x33630237u, 0x7742795Du, 0x4B5D507Bu,
    0x5A7C5196u, 0x666378B0u, 0x224203DAu, 0x1E5D2AFCu, 0x1EF85622u, 0x22E77F04u,
    0x66C6046Eu, 0x5AD92D48u, 0x4BF82CA5u, 0x77E70583u, 0x33C67EE9u, 0x0FD957CFu,
    0x11847D33u, 0x2D9B5415u, 0x69BA2F7Fu, 0x55A50659u, 0x448407B4u, 0x789B2E92u,
    0x3CBA55F8u, 0x00A57CDEu, 0x3DF0AC44u, 0x01EF8562u, 0x45CEFE08u, 0x79D1D72Eu,
    0x68F0D6C3u, 0x54EFFFE5u, 0x10CE848Fu, 0x2CD1ADA9u, 0x328C8755u, 0x0E93AE73u,
    0x4AB2D519u, 0x76ADFC3Fu, 0x678CFDD2u, 0x5B93D4F4u, 0x1FB2AF9Eu, 0x23AD86B8u,
    0x2308FA66u, 0x1F17D340u, 0x5B36A82Au, 0x6729810Cu, 0x760880E1u, 0x4A17A9C7u,
    0x0E36D2ADu, 0x3229FB8Bu, 0x2C74D177u, 0x106BF851u, 0x544A833Bu, 0x6855AA1Du,
    0x7974ABF0u, 0x456B82D6u, 0x014AF9BCu, 0x3D55D09Au, 0x7BE15888u, 0x47FE71AEu,
    0x03DF0AC4u, 0x3FC023E2u, 0x2EE1220Fu, 0x12FE0B29u, 0x56DF7043u, 0x6AC05965u,
    0x749D7399u, 0x48825ABFu, 0x0CA321D5u, 0x30BC08F3u, 0x219D091Eu, 0x1D822038u,
    0x59A35B52u, 0x65BC7274u, 0x65190EAAu, 0x5906278Cu, 0x1D275CE6u, 0x213875C0u,
    0x3019742Du, 0x0C065D0Bu, 0x48272661u, 0x74380F47u, 0x6A6525BBu, 0x567A0C9Du,
    0x125B77F7u, 0x2E445ED1u, 0x3F655F3Cu, 0x037A761Au, 0x475B0D70u, 0x7B442456u,
    0x4611F4CCu, 0x7A0EDDEAu, 0x3E2FA680u, 0x02308FA6u, 0x13118E4Bu, 0x2F0EA76Du,
    0x6B2FDC07u, 0x5730F521u, 0x496DDFDDu, 0x7572F6FBu, 0x31538D91u, 0x0D4CA4B7u,
    0x1C6DA55Au, 0x20728C7Cu, 0x6453F716u, 0x584CDE30u, 0x58E9A2EEu, 0x64F68BC8u,
    0x20D7F0A2u, 0x1CC8D984u, 0x0DE9D869u, 0x31F6F14Fu, 0x75D78A25u, 0x49C8A303u,
    0x579589FFu, 0x6B8AA0D9u, 0x2FABDBB3u, 0x13B4F295u, 0x0295F378u, 0x3E8ADA5Eu,
    0x7AABA134u, 0x46B48812u, 0x52BE6F0Fu, 0x6EA14629u, 0x2A803D43u, 0x169F1465u,
    0x07BE1588u, 0x3BA13CAEu, 0x7F8047C4u, 0x439F6EE2u, 0x5DC2441Eu, 0x61DD6D38u,
    0x25FC1652u, 0x19E33F74u, 0x08C23E99u, 0x34DD17BFu, 0x70FC6CD5u, 0x4CE345F3u,
    0x4C46392Du, 0x7059100Bu, 0x34786B61u, 0x08674247u, 0x194643AAu, 0x25596A8Cu,
    0x617811E6u, 0x5D6738C0u, 0x433A123Cu, 0x7F253B1Au, 0x3B044070u, 0x071B6956u,
    0x163A68BBu, 0x2A25419Du, 0x6E043AF7u, 0x521B13D1u, 0x6F4EC34Bu, 0x5351EA6Du,
    0x17709107u, 0x2B6FB821u, 0x3A4EB9CCu, 0x065190EAu, 0x4270EB80u, 0x7E6FC2A6u,
    0x6032E85Au, 0x5C2DC17Cu, 0x180CBA16u, 0x24139330u, 0x353292DDu, 0x092DBBFBu,
    0x4D0CC091u, 0x7113E9B7u, 0x71B69569u, 0x4DA9BC4Fu, 0x0988C725u, 0x3597EE03u,
    0x24B6EFEEu, 0x18A9C6C8u, 0x5C88BDA2u, 0x60979484u, 0x7ECABE78u, 0x42D5975Eu,
    0x06F4EC34u, 0x3AEBC512u, 0x2BCAC4FFu, 0x17D5EDD9u, 0x53F496B3u, 0x6FEBBF95u,
    0x295F3787u, 0x15401EA1u, 0x516165CBu, 0x6D7E4CEDu, 0x7C5F4D00u, 0x40406426u,
    0x04611F4Cu, 0x387E366Au, 0x26231C96u, 0x1A3C35B0u, 0x5E1D4EDAu, 0x620267FCu,
    0x73236611u, 0x4F3C4F37u, 0x0B1D345Du, 0x37021D7Bu, 0x37A761A5u, 0x0BB84883u,
    0x4F9933E9u, 0x73861ACFu, 0x62A71B22u, 0x5EB83204u, 0x1A99496Eu, 0x26866048u,
    0x38DB4AB4u, 0x04C46392u, 0x40E518F8u, 0x7CFA31DEu, 0x6DDB3033u, 0x51C41915u,
    0x15E5627Fu, 0x29FA4B59u, 0x14AF9BC3u, 0x28B0B2E5u, 0x6C91C98Fu, 0x508EE0A9u,
    0x41AFE144u, 0x7DB0C862u, 0x3991B308u, 0x058E9A2Eu, 0x1BD3B0D2u, 0x27CC99F4u,
    0x63EDE29Eu, 0x5FF2CBB8u, 0x4ED3CA55u, 0x72CCE373u, 0x36ED9819u, 0x0AF2B13Fu,
    0x0A57CDE1u, 0x3648E4C7u, 0x72699FADu, 0x4E76B68Bu, 0x5F57B766u, 0x63489E40u,
    0x2769E52Au, 0x1B76CC0Cu, 0x052BE6F0u, 0x3934CFD6u, 0x7D15B4BCu, 0x410A9D9Au,
    0x502B9C77u, 0x6C34B551u, 0x2815CE3Bu, 0x140AE71Du,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
