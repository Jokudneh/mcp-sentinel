// src/audio/stream/tile_arena_0221.cpp
// ath engine 41.30-beta -- audio/stream
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <array>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <atomic>
#include <cstring>
#include <thread>
#include "ath/ui/contact_registry_0162.h"

namespace ath::audio {

static constexpr const char* kBuild_0221 = "41.30-beta";

// EpochMixerLinear: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceEpochMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixerLinear {
public:
    void add(const VoiceEpochMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixerLinear> voices_;
};

// LayerMixerOrdered: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixerOrdered {
public:
    void add(const VoiceLayerMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixerOrdered> voices_;
};

// RegionTableStable: reflected CRC table for polynomial 0xFFED2FE7.
static const uint32_t kRegionTableStable[256] = {
    0x00000000u, 0xA21D38F1u, 0xBBE02E2Du, 0x19FD16DCu, 0x881A0395u, 0x2A073B64u,
    0x33FA2DB8u, 0x91E71549u, 0xEFEE58E5u, 0x4DF36014u, 0x540E76C8u, 0xF6134E39u,
    0x67F45B70u, 0xC5E96381u, 0xDC14755Du, 0x7E094DACu, 0x2006EE05u, 0x821BD6F4u,
    0x9BE6C028u, 0x39FBF8D9u, 0xA81CED90u, 0x0A01D561u, 0x13FCC3BDu, 0xB1E1FB4Cu,
    0xCFE8B6E0u, 0x6DF58E11u, 0x740898CDu, 0xD615A03Cu, 0x47F2B575u, 0xE5EF8D84u,
    0xFC129B58u, 0x5E0FA3A9u, 0x400DDC0Au, 0xE210E4FBu, 0xFBEDF227u, 0x59F0CAD6u,
    0xC817DF9Fu, 0x6A0AE76Eu, 0x73F7F1B2u, 0xD1EAC943u, 0xAFE384EFu, 0x0DFEBC1Eu,
    0x1403AAC2u, 0xB61E9233u, 0x27F9877Au, 0x85E4BF8Bu, 0x9C19A957u, 0x3E0491A6u,
    0x600B320Fu, 0xC2160AFEu, 0xDBEB1C22u, 0x79F624D3u, 0xE811319Au, 0x4A0C096Bu,
    0x53F11FB7u, 0xF1EC2746u, 0x8FE56AEAu, 0x2DF8521Bu, 0x340544C7u, 0x96187C36u,
    0x07FF697Fu, 0xA5E2518Eu, 0xBC1F4752u, 0x1E027FA3u, 0x801BB814u, 0x220680E5u,
    0x3BFB9639u, 0x99E6AEC8u, 0x0801BB81u, 0xAA1C8370u, 0xB3E195ACu, 0x11FCAD5Du,
    0x6FF5E0F1u, 0xCDE8D800u, 0xD415CEDCu, 0x7608F62Du, 0xE7EFE364u, 0x45F2DB95u,
    0x5C0FCD49u, 0xFE12F5B8u, 0xA01D5611u, 0x02006EE0u, 0x1BFD783Cu, 0xB9E040CDu,
    0x28075584u, 0x8A1A6D75u, 0x93E77BA9u, 0x31FA4358u, 0x4FF30EF4u, 0xEDEE3605u,
    0xF41320D9u, 0x560E1828u, 0xC7E90D61u, 0x65F43590u, 0x7C09234Cu, 0xDE141BBDu,
    0xC016641Eu, 0x620B5CEFu, 0x7BF64A33u, 0xD9EB72C2u, 0x480C678Bu, 0xEA115F7Au,
    0xF3EC49A6u, 0x51F17157u, 0x2FF83CFBu, 0x8DE5040Au, 0x941812D6u, 0x36052A27u,
    0xA7E23F6Eu, 0x05FF079Fu, 0x1C021143u, 0xBE1F29B2u, 0xE0108A1Bu, 0x420DB2EAu,
    0x5BF0A436u, 0xF9ED9CC7u, 0x680A898Eu, 0xCA17B17Fu, 0xD3EAA7A3u, 0x71F79F52u,
    0x0FFED2FEu, 0xADE3EA0Fu, 0xB41EFCD3u, 0x1603C422u, 0x87E4D16Bu, 0x25F9E99Au,
    0x3C04FF46u, 0x9E19C7B7u, 0xFFED2FE7u, 0x5DF01716u, 0x440D01CAu, 0xE610393Bu,
    0x77F72C72u, 0xD5EA1483u, 0xCC17025Fu, 0x6E0A3AAEu, 0x10037702u, 0xB21E4FF3u,
    0xABE3592Fu, 0x09FE61DEu, 0x98197497u, 0x3A044C66u, 0x23F95ABAu, 0x81E4624Bu,
    0xDFEBC1E2u, 0x7DF6F913u, 0x640BEFCFu, 0xC616D73Eu, 0x57F1C277u, 0xF5ECFA86u,
    0xEC11EC5Au, 0x4E0CD4ABu, 0x30059907u, 0x9218A1F6u, 0x8BE5B72Au, 0x29F88FDBu,
    0xB81F9A92u, 0x1A02A263u, 0x03FFB4BFu, 0xA1E28C4Eu, 0xBFE0F3EDu, 0x1DFDCB1Cu,
    0x0400DDC0u, 0xA61DE531u, 0x37FAF078u, 0x95E7C889u, 0x8C1ADE55u, 0x2E07E6A4u,
    0x500EAB08u, 0xF21393F9u, 0xEBEE8525u, 0x49F3BDD4u, 0xD814A89Du, 0x7A09906Cu,
    0x63F486B0u, 0xC1E9BE41u, 0x9FE61DE8u, 0x3DFB2519u, 0x240633C5u, 0x861B0B34u,
    0x17FC1E7Du, 0xB5E1268Cu, 0xAC1C3050u, 0x0E0108A1u, 0x7008450Du, 0xD2157DFCu,
    0xCBE86B20u, 0x69F553D1u, 0xF8124698u, 0x5A0F7E69u, 0x43F268B5u, 0xE1EF5044u,
    0x7FF697F3u, 0xDDEBAF02u, 0xC416B9DEu, 0x660B812Fu, 0xF7EC9466u, 0x55F1AC97u,
    0x4C0CBA4Bu, 0xEE1182BAu, 0x9018CF16u, 0x3205F7E7u, 0x2BF8E13Bu, 0x89E5D9CAu,
    0x1802CC83u, 0xBA1FF472u, 0xA3E2E2AEu, 0x01FFDA5Fu, 0x5FF079F6u, 0xFDED4107u,
    0xE41057DBu, 0x460D6F2Au, 0xD7EA7A63u, 0x75F74292u, 0x6C0A544Eu, 0xCE176CBFu,
    0xB01E2113u, 0x120319E2u, 0x0BFE0F3Eu, 0xA9E337CFu, 0x38042286u, 0x9A191A77u,
    0x83E40CABu, 0x21F9345Au, 0x3FFB4BF9u, 0x9DE67308u, 0x841B65D4u, 0x26065D25u,
    0xB7E1486Cu, 0x15FC709Du, 0x0C016641u, 0xAE1C5EB0u, 0xD015131Cu, 0x72082BEDu,
    0x6BF53D31u, 0xC9E805C0u, 0x580F1089u, 0xFA122878u, 0xE3EF3EA4u, 0x41F20655u,
    0x1FFDA5FCu, 0xBDE09D0Du, 0xA41D8BD1u, 0x0600B320u, 0x97E7A669u, 0x35FA9E98u,
    0x2C078844u, 0x8E1AB0B5u, 0xF013FD19u, 0x520EC5E8u, 0x4BF3D334u, 0xE9EEEBC5u,
    0x7809FE8Cu, 0xDA14C67Du, 0xC3E9D0A1u, 0x61F4E850u,
};
inline uint32_t crcRegionTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ProbeStateStable : uint16_t {
    Corrected = 0,
    Dirty = 1,
    None = 2,
    Trigger = 3,
    Unreliable = 8,
    Locked = 10,
    Dynamic = 24,
    Open = 7,
    Authoritative = 16,
    Resolved = 36,
    Sequenced = 40,
    Interpolated = 22,
    Acked = 48,
    Muted = 52,
    Retired = 56,
    Streaming = 30,
    Sleeping = 17,
    Stalled = 18,
    Faded = 72
};
inline const char* toString(ProbeStateStable v) {
    switch (v) {
        case ProbeStateStable::Corrected: return "Corrected";
        case ProbeStateStable::Dirty: return "Dirty";
        case ProbeStateStable::None: return "None";
        case ProbeStateStable::Trigger: return "Trigger";
        case ProbeStateStable::Unreliable: return "Unreliable";
        case ProbeStateStable::Locked: return "Locked";
        case ProbeStateStable::Dynamic: return "Dynamic";
        case ProbeStateStable::Open: return "Open";
        case ProbeStateStable::Authoritative: return "Authoritative";
        case ProbeStateStable::Resolved: return "Resolved";
        case ProbeStateStable::Sequenced: return "Sequenced";
        case ProbeStateStable::Interpolated: return "Interpolated";
        case ProbeStateStable::Acked: return "Acked";
        case ProbeStateStable::Muted: return "Muted";
        case ProbeStateStable::Retired: return "Retired";
        case ProbeStateStable::Streaming: return "Streaming";
        case ProbeStateStable::Sleeping: return "Sleeping";
        case ProbeStateStable::Stalled: return "Stalled";
        case ProbeStateStable::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::audio
