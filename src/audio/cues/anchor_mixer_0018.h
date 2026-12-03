// src/audio/cues/anchor_mixer_0018.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <string>
#include <array>
#include <condition_variable>
#include <memory>
#include <cstring>
#include "ath/ui/bone_codec_0196.h"
#include "ath/render/bone_sampler_0b4a.h"

namespace ath::audio {

static constexpr const char* kBuild_0018 = "41.30-beta";

// ChunkTableEx: reflected CRC table for polynomial 0x3C80F249.
static const uint32_t kChunkTableEx[256] = {
    0x00000000u, 0x0D873609u, 0x1B0E6C12u, 0x16895A1Bu, 0x361CD824u, 0x3B9BEE2Du,
    0x2D12B436u, 0x2095823Fu, 0x153854DBu, 0x18BF62D2u, 0x0E3638C9u, 0x03B10EC0u,
    0x23248CFFu, 0x2EA3BAF6u, 0x382AE0EDu, 0x35ADD6E4u, 0x2A70A9B6u, 0x27F79FBFu,
    0x317EC5A4u, 0x3CF9F3ADu, 0x1C6C7192u, 0x11EB479Bu, 0x07621D80u, 0x0AE52B89u,
    0x3F48FD6Du, 0x32CFCB64u, 0x2446917Fu, 0x29C1A776u, 0x09542549u, 0x04D31340u,
    0x125A495Bu, 0x1FDD7F52u, 0x2DE0B7FFu, 0x206781F6u, 0x36EEDBEDu, 0x3B69EDE4u,
    0x1BFC6FDBu, 0x167B59D2u, 0x00F203C9u, 0x0D7535C0u, 0x38D8E324u, 0x355FD52Du,
    0x23D68F36u, 0x2E51B93Fu, 0x0EC43B00u, 0x03430D09u, 0x15CA5712u, 0x184D611Bu,
    0x07901E49u, 0x0A172840u, 0x1C9E725Bu, 0x11194452u, 0x318CC66Du, 0x3C0BF064u,
    0x2A82AA7Fu, 0x27059C76u, 0x12A84A92u, 0x1F2F7C9Bu, 0x09A62680u, 0x04211089u,
    0x24B492B6u, 0x2933A4BFu, 0x3FBAFEA4u, 0x323DC8ADu, 0x22C08B6Du, 0x2F47BD64u,
    0x39CEE77Fu, 0x3449D176u, 0x14DC5349u, 0x195B6540u, 0x0FD23F5Bu, 0x02550952u,
    0x37F8DFB6u, 0x3A7FE9BFu, 0x2CF6B3A4u, 0x217185ADu, 0x01E40792u, 0x0C63319Bu,
    0x1AEA6B80u, 0x176D5D89u, 0x08B022DBu, 0x053714D2u, 0x13BE4EC9u, 0x1E3978C0u,
    0x3EACFAFFu, 0x332BCCF6u, 0x25A296EDu, 0x2825A0E4u, 0x1D887600u, 0x100F4009u,
    0x06861A12u, 0x0B012C1Bu, 0x2B94AE24u, 0x2613982Du, 0x309AC236u, 0x3D1DF43Fu,
    0x0F203C92u, 0x02A70A9Bu, 0x142E5080u, 0x19A96689u, 0x393CE4B6u, 0x34BBD2BFu,
    0x223288A4u, 0x2FB5BEADu, 0x1A186849u, 0x179F5E40u, 0x0116045Bu, 0x0C913252u,
    0x2C04B06Du, 0x21838664u, 0x370ADC7Fu, 0x3A8DEA76u, 0x25509524u, 0x28D7A32Du,
    0x3E5EF936u, 0x33D9CF3Fu, 0x134C4D00u, 0x1ECB7B09u, 0x08422112u, 0x05C5171Bu,
    0x3068C1FFu, 0x3DEFF7F6u, 0x2B66ADEDu, 0x26E19BE4u, 0x067419DBu, 0x0BF32FD2u,
    0x1D7A75C9u, 0x10FD43C0u, 0x3C80F249u, 0x3107C440u, 0x278E9E5Bu, 0x2A09A852u,
    0x0A9C2A6Du, 0x071B1C64u, 0x1192467Fu, 0x1C157076u, 0x29B8A692u, 0x243F909Bu,
    0x32B6CA80u, 0x3F31FC89u, 0x1FA47EB6u, 0x122348BFu, 0x04AA12A4u, 0x092D24ADu,
    0x16F05BFFu, 0x1B776DF6u, 0x0DFE37EDu, 0x007901E4u, 0x20EC83DBu, 0x2D6BB5D2u,
    0x3BE2EFC9u, 0x3665D9C0u, 0x03C80F24u, 0x0E4F392Du, 0x18C66336u, 0x1541553Fu,
    0x35D4D700u, 0x3853E109u, 0x2EDABB12u, 0x235D8D1Bu, 0x116045B6u, 0x1CE773BFu,
    0x0A6E29A4u, 0x07E91FADu, 0x277C9D92u, 0x2AFBAB9Bu, 0x3C72F180u, 0x31F5C789u,
    0x0458116Du, 0x09DF2764u, 0x1F567D7Fu, 0x12D14B76u, 0x3244C949u, 0x3FC3FF40u,
    0x294AA55Bu, 0x24CD9352u, 0x3B10EC00u, 0x3697DA09u, 0x201E8012u, 0x2D99B61Bu,
    0x0D0C3424u, 0x008B022Du, 0x16025836u, 0x1B856E3Fu, 0x2E28B8DBu, 0x23AF8ED2u,
    0x3526D4C9u, 0x38A1E2C0u, 0x183460FFu, 0x15B356F6u, 0x033A0CEDu, 0x0EBD3AE4u,
    0x1E407924u, 0x13C74F2Du, 0x054E1536u, 0x08C9233Fu, 0x285CA100u, 0x25DB9709u,
    0x3352CD12u, 0x3ED5FB1Bu, 0x0B782DFFu, 0x06FF1BF6u, 0x107641EDu, 0x1DF177E4u,
    0x3D64F5DBu, 0x30E3C3D2u, 0x266A99C9u, 0x2BEDAFC0u, 0x3430D092u, 0x39B7E69Bu,
    0x2F3EBC80u, 0x22B98A89u, 0x022C08B6u, 0x0FAB3EBFu, 0x192264A4u, 0x14A552ADu,
    0x21088449u, 0x2C8FB240u, 0x3A06E85Bu, 0x3781DE52u, 0x17145C6Du, 0x1A936A64u,
    0x0C1A307Fu, 0x019D0676u, 0x33A0CEDBu, 0x3E27F8D2u, 0x28AEA2C9u, 0x252994C0u,
    0x05BC16FFu, 0x083B20F6u, 0x1EB27AEDu, 0x13354CE4u, 0x26989A00u, 0x2B1FAC09u,
    0x3D96F612u, 0x3011C01Bu, 0x10844224u, 0x1D03742Du, 0x0B8A2E36u, 0x060D183Fu,
    0x19D0676Du, 0x14575164u, 0x02DE0B7Fu, 0x0F593D76u, 0x2FCCBF49u, 0x224B8940u,
    0x34C2D35Bu, 0x3945E552u, 0x0CE833B6u, 0x016F05BFu, 0x17E65FA4u, 0x1A6169ADu,
    0x3AF4EB92u, 0x3773DD9Bu, 0x21FA8780u, 0x2C7DB189u,
};
inline uint32_t crcChunkTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleMixerDense: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerDense {
public:
    void add(const VoiceHandleMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerDense> voices_;
};

} // namespace ath::audio
