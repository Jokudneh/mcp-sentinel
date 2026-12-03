// src/audio/cues/entry_scheduler_0195.inl
// ath engine 41.30-beta -- audio/cues
#include <string>
#include <thread>
#include <functional>
#include <cmath>
#include <array>
#include <cstring>
#include <vector>

namespace ath::audio {

static constexpr const char* kBuild_0195 = "41.30-beta";

// BatchMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceBatchMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixer {
public:
    void add(const VoiceBatchMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixer> voices_;
};

// FrameMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixer {
public:
    void add(const VoiceFrameMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixer> voices_;
};

// ShardTableEx: reflected CRC table for polynomial 0xD14AD651.
static const uint32_t kShardTableEx[256] = {
    0x00000000u, 0xAABFA291u, 0xF7EAE981u, 0x5D554B10u, 0x4D407FA1u, 0xE7FFDD30u,
    0xBAAA9620u, 0x101534B1u, 0x9A80FF42u, 0x303F5DD3u, 0x6D6A16C3u, 0xC7D5B452u,
    0xD7C080E3u, 0x7D7F2272u, 0x202A6962u, 0x8A95CBF3u, 0x97945227u, 0x3D2BF0B6u,
    0x607EBBA6u, 0xCAC11937u, 0xDAD42D86u, 0x706B8F17u, 0x2D3EC407u, 0x87816696u,
    0x0D14AD65u, 0xA7AB0FF4u, 0xFAFE44E4u, 0x5041E675u, 0x4054D2C4u, 0xEAEB7055u,
    0xB7BE3B45u, 0x1D0199D4u, 0x8DBD08EDu, 0x2702AA7Cu, 0x7A57E16Cu, 0xD0E843FDu,
    0xC0FD774Cu, 0x6A42D5DDu, 0x37179ECDu, 0x9DA83C5Cu, 0x173DF7AFu, 0xBD82553Eu,
    0xE0D71E2Eu, 0x4A68BCBFu, 0x5A7D880Eu, 0xF0C22A9Fu, 0xAD97618Fu, 0x0728C31Eu,
    0x1A295ACAu, 0xB096F85Bu, 0xEDC3B34Bu, 0x477C11DAu, 0x5769256Bu, 0xFDD687FAu,
    0xA083CCEAu, 0x0A3C6E7Bu, 0x80A9A588u, 0x2A160719u, 0x77434C09u, 0xDDFCEE98u,
    0xCDE9DA29u, 0x675678B8u, 0x3A0333A8u, 0x90BC9139u, 0xB9EFBD79u, 0x13501FE8u,
    0x4E0554F8u, 0xE4BAF669u, 0xF4AFC2D8u, 0x5E106049u, 0x03452B59u, 0xA9FA89C8u,
    0x236F423Bu, 0x89D0E0AAu, 0xD485ABBAu, 0x7E3A092Bu, 0x6E2F3D9Au, 0xC4909F0Bu,
    0x99C5D41Bu, 0x337A768Au, 0x2E7BEF5Eu, 0x84C44DCFu, 0xD99106DFu, 0x732EA44Eu,
    0x633B90FFu, 0xC984326Eu, 0x94D1797Eu, 0x3E6EDBEFu, 0xB4FB101Cu, 0x1E44B28Du,
    0x4311F99Du, 0xE9AE5B0Cu, 0xF9BB6FBDu, 0x5304CD2Cu, 0x0E51863Cu, 0xA4EE24ADu,
    0x3452B594u, 0x9EED1705u, 0xC3B85C15u, 0x6907FE84u, 0x7912CA35u, 0xD3AD68A4u,
    0x8EF823B4u, 0x24478125u, 0xAED24AD6u, 0x046DE847u, 0x5938A357u, 0xF38701C6u,
    0xE3923577u, 0x492D97E6u, 0x1478DCF6u, 0xBEC77E67u, 0xA3C6E7B3u, 0x09794522u,
    0x542C0E32u, 0xFE93ACA3u, 0xEE869812u, 0x44393A83u, 0x196C7193u, 0xB3D3D302u,
    0x394618F1u, 0x93F9BA60u, 0xCEACF170u, 0x641353E1u, 0x74066750u, 0xDEB9C5C1u,
    0x83EC8ED1u, 0x29532C40u, 0xD14AD651u, 0x7BF574C0u, 0x26A03FD0u, 0x8C1F9D41u,
    0x9C0AA9F0u, 0x36B50B61u, 0x6BE04071u, 0xC15FE2E0u, 0x4BCA2913u, 0xE1758B82u,
    0xBC20C092u, 0x169F6203u, 0x068A56B2u, 0xAC35F423u, 0xF160BF33u, 0x5BDF1DA2u,
    0x46DE8476u, 0xEC6126E7u, 0xB1346DF7u, 0x1B8BCF66u, 0x0B9EFBD7u, 0xA1215946u,
    0xFC741256u, 0x56CBB0C7u, 0xDC5E7B34u, 0x76E1D9A5u, 0x2BB492B5u, 0x810B3024u,
    0x911E0495u, 0x3BA1A604u, 0x66F4ED14u, 0xCC4B4F85u, 0x5CF7DEBCu, 0xF6487C2Du,
    0xAB1D373Du, 0x01A295ACu, 0x11B7A11Du, 0xBB08038Cu, 0xE65D489Cu, 0x4CE2EA0Du,
    0xC67721FEu, 0x6CC8836Fu, 0x319DC87Fu, 0x9B226AEEu, 0x8B375E5Fu, 0x2188FCCEu,
    0x7CDDB7DEu, 0xD662154Fu, 0xCB638C9Bu, 0x61DC2E0Au, 0x3C89651Au, 0x9636C78Bu,
    0x8623F33Au, 0x2C9C51ABu, 0x71C91ABBu, 0xDB76B82Au, 0x51E373D9u, 0xFB5CD148u,
    0xA6099A58u, 0x0CB638C9u, 0x1CA30C78u, 0xB61CAEE9u, 0xEB49E5F9u, 0x41F64768u,
    0x68A56B28u, 0xC21AC9B9u, 0x9F4F82A9u, 0x35F02038u, 0x25E51489u, 0x8F5AB618u,
    0xD20FFD08u, 0x78B05F99u, 0xF225946Au, 0x589A36FBu, 0x05CF7DEBu, 0xAF70DF7Au,
    0xBF65EBCBu, 0x15DA495Au, 0x488F024Au, 0xE230A0DBu, 0xFF31390Fu, 0x558E9B9Eu,
    0x08DBD08Eu, 0xA264721Fu, 0xB27146AEu, 0x18CEE43Fu, 0x459BAF2Fu, 0xEF240DBEu,
    0x65B1C64Du, 0xCF0E64DCu, 0x925B2FCCu, 0x38E48D5Du, 0x28F1B9ECu, 0x824E1B7Du,
    0xDF1B506Du, 0x75A4F2FCu, 0xE51863C5u, 0x4FA7C154u, 0x12F28A44u, 0xB84D28D5u,
    0xA8581C64u, 0x02E7BEF5u, 0x5FB2F5E5u, 0xF50D5774u, 0x7F989C87u, 0xD5273E16u,
    0x88727506u, 0x22CDD797u, 0x32D8E326u, 0x986741B7u, 0xC5320AA7u, 0x6F8DA836u,
    0x728C31E2u, 0xD8339373u, 0x8566D863u, 0x2FD97AF2u, 0x3FCC4E43u, 0x9573ECD2u,
    0xC826A7C2u, 0x62990553u, 0xE80CCEA0u, 0x42B36C31u, 0x1FE62721u, 0xB55985B0u,
    0xA54CB101u, 0x0FF31390u, 0x52A65880u, 0xF819FA11u,
};
inline uint32_t crcShardTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorMixerSparse: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCursorMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixerSparse {
public:
    void add(const VoiceCursorMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixerSparse> voices_;
};

// SocketList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SocketList {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeMixerMt: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixerMt {
public:
    void add(const VoiceProbeMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixerMt> voices_;
};

// SlotTable: reflected CRC table for polynomial 0xBC34924B.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x084BF249u, 0x1097E492u, 0x18DC16DBu, 0x212FC924u, 0x29643B6Du,
    0x31B82DB6u, 0x39F3DFFFu, 0x425F9248u, 0x4A146001u, 0x52C876DAu, 0x5A838493u,
    0x63705B6Cu, 0x6B3BA925u, 0x73E7BFFEu, 0x7BAC4DB7u, 0x84BF2490u, 0x8CF4D6D9u,
    0x9428C002u, 0x9C63324Bu, 0xA590EDB4u, 0xADDB1FFDu, 0xB5070926u, 0xBD4CFB6Fu,
    0xC6E0B6D8u, 0xCEAB4491u, 0xD677524Au, 0xDE3CA003u, 0xE7CF7FFCu, 0xEF848DB5u,
    0xF7589B6Eu, 0xFF136927u, 0x71176DB7u, 0x795C9FFEu, 0x61808925u, 0x69CB7B6Cu,
    0x5038A493u, 0x587356DAu, 0x40AF4001u, 0x48E4B248u, 0x3348FFFFu, 0x3B030DB6u,
    0x23DF1B6Du, 0x2B94E924u, 0x126736DBu, 0x1A2CC492u, 0x02F0D249u, 0x0ABB2000u,
    0xF5A84927u, 0xFDE3BB6Eu, 0xE53FADB5u, 0xED745FFCu, 0xD4878003u, 0xDCCC724Au,
    0xC4106491u, 0xCC5B96D8u, 0xB7F7DB6Fu, 0xBFBC2926u, 0xA7603FFDu, 0xAF2BCDB4u,
    0x96D8124Bu, 0x9E93E002u, 0x864FF6D9u, 0x8E040490u, 0xE22EDB6Eu, 0xEA652927u,
    0xF2B93FFCu, 0xFAF2CDB5u, 0xC301124Au, 0xCB4AE003u, 0xD396F6D8u, 0xDBDD0491u,
    0xA0714926u, 0xA83ABB6Fu, 0xB0E6ADB4u, 0xB8AD5FFDu, 0x815E8002u, 0x8915724Bu,
    0x91C96490u, 0x998296D9u, 0x6691FFFEu, 0x6EDA0DB7u, 0x76061B6Cu, 0x7E4DE925u,
    0x47BE36DAu, 0x4FF5C493u, 0x5729D248u, 0x5F622001u, 0x24CE6DB6u, 0x2C859FFFu,
    0x34598924u, 0x3C127B6Du, 0x05E1A492u, 0x0DAA56DBu, 0x15764000u, 0x1D3DB249u,
    0x9339B6D9u, 0x9B724490u, 0x83AE524Bu, 0x8BE5A002u, 0xB2167FFDu, 0xBA5D8DB4u,
    0xA2819B6Fu, 0xAACA6926u, 0xD1662491u, 0xD92DD6D8u, 0xC1F1C003u, 0xC9BA324Au,
    0xF049EDB5u, 0xF8021FFCu, 0xE0DE0927u, 0xE895FB6Eu, 0x17869249u, 0x1FCD6000u,
    0x071176DBu, 0x0F5A8492u, 0x36A95B6Du, 0x3EE2A924u, 0x263EBFFFu, 0x2E754DB6u,
    0x55D90001u, 0x5D92F248u, 0x454EE493u, 0x4D0516DAu, 0x74F6C925u, 0x7CBD3B6Cu,
    0x64612DB7u, 0x6C2ADFFEu, 0xBC34924Bu, 0xB47F6002u, 0xACA376D9u, 0xA4E88490u,
    0x9D1B5B6Fu, 0x9550A926u, 0x8D8CBFFDu, 0x85C74DB4u, 0xFE6B0003u, 0xF620F24Au,
    0xEEFCE491u, 0xE6B716D8u, 0xDF44C927u, 0xD70F3B6Eu, 0xCFD32DB5u, 0xC798DFFCu,
    0x388BB6DBu, 0x30C04492u, 0x281C5249u, 0x2057A000u, 0x19A47FFFu, 0x11EF8DB6u,
    0x09339B6Du, 0x01786924u, 0x7AD42493u, 0x729FD6DAu, 0x6A43C001u, 0x62083248u,
    0x5BFBEDB7u, 0x53B01FFEu, 0x4B6C0925u, 0x4327FB6Cu, 0xCD23FFFCu, 0xC5680DB5u,
    0xDDB41B6Eu, 0xD5FFE927u, 0xEC0C36D8u, 0xE447C491u, 0xFC9BD24Au, 0xF4D02003u,
    0x8F7C6DB4u, 0x87379FFDu, 0x9FEB8926u, 0x97A07B6Fu, 0xAE53A490u, 0xA61856D9u,
    0xBEC44002u, 0xB68FB24Bu, 0x499CDB6Cu, 0x41D72925u, 0x590B3FFEu, 0x5140CDB7u,
    0x68B31248u, 0x60F8E001u, 0x7824F6DAu, 0x706F0493u, 0x0BC34924u, 0x0388BB6Du,
    0x1B54ADB6u, 0x131F5FFFu, 0x2AEC8000u, 0x22A77249u, 0x3A7B6492u, 0x323096DBu,
    0x5E1A4925u, 0x5651BB6Cu, 0x4E8DADB7u, 0x46C65FFEu, 0x7F358001u, 0x777E7248u,
    0x6FA26493u, 0x67E996DAu, 0x1C45DB6Du, 0x140E2924u, 0x0CD23FFFu, 0x0499CDB6u,
    0x3D6A1249u, 0x3521E000u, 0x2DFDF6DBu, 0x25B60492u, 0xDAA56DB5u, 0xD2EE9FFCu,
    0xCA328927u, 0xC2797B6Eu, 0xFB8AA491u, 0xF3C156D8u, 0xEB1D4003u, 0xE356B24Au,
    0x98FAFFFDu, 0x90B10DB4u, 0x886D1B6Fu, 0x8026E926u, 0xB9D536D9u, 0xB19EC490u,
    0xA942D24Bu, 0xA1092002u, 0x2F0D2492u, 0x2746D6DBu, 0x3F9AC000u, 0x37D13249u,
    0x0E22EDB6u, 0x06691FFFu, 0x1EB50924u, 0x16FEFB6Du, 0x6D52B6DAu, 0x65194493u,
    0x7DC55248u, 0x758EA001u, 0x4C7D7FFEu, 0x44368DB7u, 0x5CEA9B6Cu, 0x54A16925u,
    0xABB20002u, 0xA3F9F24Bu, 0xBB25E490u, 0xB36E16D9u, 0x8A9DC926u, 0x82D63B6Fu,
    0x9A0A2DB4u, 0x9241DFFDu, 0xE9ED924Au, 0xE1A66003u, 0xF97A76D8u, 0xF1318491u,
    0xC8C25B6Eu, 0xC089A927u, 0xD855BFFCu, 0xD01E4DB5u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
