// src/audio/cues/fence_queue_01db.cpp
// ath engine 41.30-beta -- audio/cues
#include <array>
#include <mutex>
#include <cstring>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <algorithm>

namespace ath::audio {

static constexpr const char* kBuild_01db = "41.30-beta";

// InputMixerEx: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceInputMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixerEx {
public:
    void add(const VoiceInputMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixerEx> voices_;
};

// SlotMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// ChannelTable: reflected CRC table for polynomial 0x6C263A17.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x60CA29C9u, 0x19D827BDu, 0x79120E74u, 0x33B04F7Au, 0x537A66B3u,
    0x2A6868C7u, 0x4AA2410Eu, 0x67609EF4u, 0x07AAB73Du, 0x7EB8B949u, 0x1E729080u,
    0x54D0D18Eu, 0x341AF847u, 0x4D08F633u, 0x2DC2DFFAu, 0x168D49C7u, 0x7647600Eu,
    0x0F556E7Au, 0x6F9F47B3u, 0x253D06BDu, 0x45F72F74u, 0x3CE52100u, 0x5C2F08C9u,
    0x71EDD733u, 0x1127FEFAu, 0x6835F08Eu, 0x08FFD947u, 0x425D9849u, 0x2297B180u,
    0x5B85BFF4u, 0x3B4F963Du, 0x2D1A938Eu, 0x4DD0BA47u, 0x34C2B433u, 0x54089DFAu,
    0x1EAADCF4u, 0x7E60F53Du, 0x0772FB49u, 0x67B8D280u, 0x4A7A0D7Au, 0x2AB024B3u,
    0x53A22AC7u, 0x3368030Eu, 0x79CA4200u, 0x19006BC9u, 0x601265BDu, 0x00D84C74u,
    0x3B97DA49u, 0x5B5DF380u, 0x224FFDF4u, 0x4285D43Du, 0x08279533u, 0x68EDBCFAu,
    0x11FFB28Eu, 0x71359B47u, 0x5CF744BDu, 0x3C3D6D74u, 0x452F6300u, 0x25E54AC9u,
    0x6F470BC7u, 0x0F8D220Eu, 0x769F2C7Au, 0x165505B3u, 0x5A35271Cu, 0x3AFF0ED5u,
    0x43ED00A1u, 0x23272968u, 0x69856866u, 0x094F41AFu, 0x705D4FDBu, 0x10976612u,
    0x3D55B9E8u, 0x5D9F9021u, 0x248D9E55u, 0x4447B79Cu, 0x0EE5F692u, 0x6E2FDF5Bu,
    0x173DD12Fu, 0x77F7F8E6u, 0x4CB86EDBu, 0x2C724712u, 0x55604966u, 0x35AA60AFu,
    0x7F0821A1u, 0x1FC20868u, 0x66D0061Cu, 0x061A2FD5u, 0x2BD8F02Fu, 0x4B12D9E6u,
    0x3200D792u, 0x52CAFE5Bu, 0x1868BF55u, 0x78A2969Cu, 0x01B098E8u, 0x617AB121u,
    0x772FB492u, 0x17E59D5Bu, 0x6EF7932Fu, 0x0E3DBAE6u, 0x449FFBE8u, 0x2455D221u,
    0x5D47DC55u, 0x3D8DF59Cu, 0x104F2A66u, 0x708503AFu, 0x09970DDBu, 0x695D2412u,
    0x23FF651Cu, 0x43354CD5u, 0x3A2742A1u, 0x5AED6B68u, 0x61A2FD55u, 0x0168D49Cu,
    0x787ADAE8u, 0x18B0F321u, 0x5212B22Fu, 0x32D89BE6u, 0x4BCA9592u, 0x2B00BC5Bu,
    0x06C263A1u, 0x66084A68u, 0x1F1A441Cu, 0x7FD06DD5u, 0x35722CDBu, 0x55B80512u,
    0x2CAA0B66u, 0x4C6022AFu, 0x6C263A17u, 0x0CEC13DEu, 0x75FE1DAAu, 0x15343463u,
    0x5F96756Du, 0x3F5C5CA4u, 0x464E52D0u, 0x26847B19u, 0x0B46A4E3u, 0x6B8C8D2Au,
    0x129E835Eu, 0x7254AA97u, 0x38F6EB99u, 0x583CC250u, 0x212ECC24u, 0x41E4E5EDu,
    0x7AAB73D0u, 0x1A615A19u, 0x6373546Du, 0x03B97DA4u, 0x491B3CAAu, 0x29D11563u,
    0x50C31B17u, 0x300932DEu, 0x1DCBED24u, 0x7D01C4EDu, 0x0413CA99u, 0x64D9E350u,
    0x2E7BA25Eu, 0x4EB18B97u, 0x37A385E3u, 0x5769AC2Au, 0x413CA999u, 0x21F68050u,
    0x58E48E24u, 0x382EA7EDu, 0x728CE6E3u, 0x1246CF2Au, 0x6B54C15Eu, 0x0B9EE897u,
    0x265C376Du, 0x46961EA4u, 0x3F8410D0u, 0x5F4E3919u, 0x15EC7817u, 0x752651DEu,
    0x0C345FAAu, 0x6CFE7663u, 0x57B1E05Eu, 0x377BC997u, 0x4E69C7E3u, 0x2EA3EE2Au,
    0x6401AF24u, 0x04CB86EDu, 0x7DD98899u, 0x1D13A150u, 0x30D17EAAu, 0x501B5763u,
    0x29095917u, 0x49C370DEu, 0x036131D0u, 0x63AB1819u, 0x1AB9166Du, 0x7A733FA4u,
    0x36131D0Bu, 0x56D934C2u, 0x2FCB3AB6u, 0x4F01137Fu, 0x05A35271u, 0x65697BB8u,
    0x1C7B75CCu, 0x7CB15C05u, 0x517383FFu, 0x31B9AA36u, 0x48ABA442u, 0x28618D8Bu,
    0x62C3CC85u, 0x0209E54Cu, 0x7B1BEB38u, 0x1BD1C2F1u, 0x209E54CCu, 0x40547D05u,
    0x39467371u, 0x598C5AB8u, 0x132E1BB6u, 0x73E4327Fu, 0x0AF63C0Bu, 0x6A3C15C2u,
    0x47FECA38u, 0x2734E3F1u, 0x5E26ED85u, 0x3EECC44Cu, 0x744E8542u, 0x1484AC8Bu,
    0x6D96A2FFu, 0x0D5C8B36u, 0x1B098E85u, 0x7BC3A74Cu, 0x02D1A938u, 0x621B80F1u,
    0x28B9C1FFu, 0x4873E836u, 0x3161E642u, 0x51ABCF8Bu, 0x7C691071u, 0x1CA339B8u,
    0x65B137CCu, 0x057B1E05u, 0x4FD95F0Bu, 0x2F1376C2u, 0x560178B6u, 0x36CB517Fu,
    0x0D84C742u, 0x6D4EEE8Bu, 0x145CE0FFu, 0x7496C936u, 0x3E348838u, 0x5EFEA1F1u,
    0x27ECAF85u, 0x4726864Cu, 0x6AE459B6u, 0x0A2E707Fu, 0x733C7E0Bu, 0x13F657C2u,
    0x595416CCu, 0x399E3F05u, 0x408C3171u, 0x204618B8u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTable: reflected CRC table for polynomial 0x8D117B7F.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x032E671Bu, 0x065CCE36u, 0x0572A92Du, 0x0CB99C6Cu, 0x0F97FB77u,
    0x0AE5525Au, 0x09CB3541u, 0x197338D8u, 0x1A5D5FC3u, 0x1F2FF6EEu, 0x1C0191F5u,
    0x15CAA4B4u, 0x16E4C3AFu, 0x13966A82u, 0x10B80D99u, 0x32E671B0u, 0x31C816ABu,
    0x34BABF86u, 0x3794D89Du, 0x3E5FEDDCu, 0x3D718AC7u, 0x380323EAu, 0x3B2D44F1u,
    0x2B954968u, 0x28BB2E73u, 0x2DC9875Eu, 0x2EE7E045u, 0x272CD504u, 0x2402B21Fu,
    0x21701B32u, 0x225E7C29u, 0x65CCE360u, 0x66E2847Bu, 0x63902D56u, 0x60BE4A4Du,
    0x69757F0Cu, 0x6A5B1817u, 0x6F29B13Au, 0x6C07D621u, 0x7CBFDBB8u, 0x7F91BCA3u,
    0x7AE3158Eu, 0x79CD7295u, 0x700647D4u, 0x732820CFu, 0x765A89E2u, 0x7574EEF9u,
    0x572A92D0u, 0x5404F5CBu, 0x51765CE6u, 0x52583BFDu, 0x5B930EBCu, 0x58BD69A7u,
    0x5DCFC08Au, 0x5EE1A791u, 0x4E59AA08u, 0x4D77CD13u, 0x4805643Eu, 0x4B2B0325u,
    0x42E03664u, 0x41CE517Fu, 0x44BCF852u, 0x47929F49u, 0xCB99C6C0u, 0xC8B7A1DBu,
    0xCDC508F6u, 0xCEEB6FEDu, 0xC7205AACu, 0xC40E3DB7u, 0xC17C949Au, 0xC252F381u,
    0xD2EAFE18u, 0xD1C49903u, 0xD4B6302Eu, 0xD7985735u, 0xDE536274u, 0xDD7D056Fu,
    0xD80FAC42u, 0xDB21CB59u, 0xF97FB770u, 0xFA51D06Bu, 0xFF237946u, 0xFC0D1E5Du,
    0xF5C62B1Cu, 0xF6E84C07u, 0xF39AE52Au, 0xF0B48231u, 0xE00C8FA8u, 0xE322E8B3u,
    0xE650419Eu, 0xE57E2685u, 0xECB513C4u, 0xEF9B74DFu, 0xEAE9DDF2u, 0xE9C7BAE9u,
    0xAE5525A0u, 0xAD7B42BBu, 0xA809EB96u, 0xAB278C8Du, 0xA2ECB9CCu, 0xA1C2DED7u,
    0xA4B077FAu, 0xA79E10E1u, 0xB7261D78u, 0xB4087A63u, 0xB17AD34Eu, 0xB254B455u,
    0xBB9F8114u, 0xB8B1E60Fu, 0xBDC34F22u, 0xBEED2839u, 0x9CB35410u, 0x9F9D330Bu,
    0x9AEF9A26u, 0x99C1FD3Du, 0x900AC87Cu, 0x9324AF67u, 0x9656064Au, 0x95786151u,
    0x85C06CC8u, 0x86EE0BD3u, 0x839CA2FEu, 0x80B2C5E5u, 0x8979F0A4u, 0x8A5797BFu,
    0x8F253E92u, 0x8C0B5989u, 0x8D117B7Fu, 0x8E3F1C64u, 0x8B4DB549u, 0x8863D252u,
    0x81A8E713u, 0x82868008u, 0x87F42925u, 0x84DA4E3Eu, 0x946243A7u, 0x974C24BCu,
    0x923E8D91u, 0x9110EA8Au, 0x98DBDFCBu, 0x9BF5B8D0u, 0x9E8711FDu, 0x9DA976E6u,
    0xBFF70ACFu, 0xBCD96DD4u, 0xB9ABC4F9u, 0xBA85A3E2u, 0xB34E96A3u, 0xB060F1B8u,
    0xB5125895u, 0xB63C3F8Eu, 0xA6843217u, 0xA5AA550Cu, 0xA0D8FC21u, 0xA3F69B3Au,
    0xAA3DAE7Bu, 0xA913C960u, 0xAC61604Du, 0xAF4F0756u, 0xE8DD981Fu, 0xEBF3FF04u,
    0xEE815629u, 0xEDAF3132u, 0xE4640473u, 0xE74A6368u, 0xE238CA45u, 0xE116AD5Eu,
    0xF1AEA0C7u, 0xF280C7DCu, 0xF7F26EF1u, 0xF4DC09EAu, 0xFD173CABu, 0xFE395BB0u,
    0xFB4BF29Du, 0xF8659586u, 0xDA3BE9AFu, 0xD9158EB4u, 0xDC672799u, 0xDF494082u,
    0xD68275C3u, 0xD5AC12D8u, 0xD0DEBBF5u, 0xD3F0DCEEu, 0xC348D177u, 0xC066B66Cu,
    0xC5141F41u, 0xC63A785Au, 0xCFF14D1Bu, 0xCCDF2A00u, 0xC9AD832Du, 0xCA83E436u,
    0x4688BDBFu, 0x45A6DAA4u, 0x40D47389u, 0x43FA1492u, 0x4A3121D3u, 0x491F46C8u,
    0x4C6DEFE5u, 0x4F4388FEu, 0x5FFB8567u, 0x5CD5E27Cu, 0x59A74B51u, 0x5A892C4Au,
    0x5342190Bu, 0x506C7E10u, 0x551ED73Du, 0x5630B026u, 0x746ECC0Fu, 0x7740AB14u,
    0x72320239u, 0x711C6522u, 0x78D75063u, 0x7BF93778u, 0x7E8B9E55u, 0x7DA5F94Eu,
    0x6D1DF4D7u, 0x6E3393CCu, 0x6B413AE1u, 0x686F5DFAu, 0x61A468BBu, 0x628A0FA0u,
    0x67F8A68Du, 0x64D6C196u, 0x23445EDFu, 0x206A39C4u, 0x251890E9u, 0x2636F7F2u,
    0x2FFDC2B3u, 0x2CD3A5A8u, 0x29A10C85u, 0x2A8F6B9Eu, 0x3A376607u, 0x3919011Cu,
    0x3C6BA831u, 0x3F45CF2Au, 0x368EFA6Bu, 0x35A09D70u, 0x30D2345Du, 0x33FC5346u,
    0x11A22F6Fu, 0x128C4874u, 0x17FEE159u, 0x14D08642u, 0x1D1BB303u, 0x1E35D418u,
    0x1B477D35u, 0x18691A2Eu, 0x08D117B7u, 0x0BFF70ACu, 0x0E8DD981u, 0x0DA3BE9Au,
    0x04688BDBu, 0x0746ECC0u, 0x023445EDu, 0x011A22F6u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixer {
public:
    void add(const VoiceProbeMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixer> voices_;
};

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMixOrdered(const void* data, size_t n, uint32_t seed = 0x47EBEC5Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2593823Fu; k = (k << 11) | (k >> 21); k *= 0xEEB9048Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x66C382F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2593823Fu; t = (t << 11) | (t >> 21); t *= 0xEEB9048Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputTableLocal: reflected CRC table for polynomial 0xDCEF4783.
static const uint32_t kInputTableLocal[256] = {
    0x00000000u, 0xA6019B5Bu, 0xF5DDB9B1u, 0x53DC22EAu, 0x5265FC65u, 0xF464673Eu,
    0xA7B845D4u, 0x01B9DE8Fu, 0xA4CBF8CAu, 0x02CA6391u, 0x5116417Bu, 0xF717DA20u,
    0xF6AE04AFu, 0x50AF9FF4u, 0x0373BD1Eu, 0xA5722645u, 0xF0497E93u, 0x5648E5C8u,
    0x0594C722u, 0xA3955C79u, 0xA22C82F6u, 0x042D19ADu, 0x57F13B47u, 0xF1F0A01Cu,
    0x54828659u, 0xF2831D02u, 0xA15F3FE8u, 0x075EA4B3u, 0x06E77A3Cu, 0xA0E6E167u,
    0xF33AC38Du, 0x553B58D6u, 0x594C7221u, 0xFF4DE97Au, 0xAC91CB90u, 0x0A9050CBu,
    0x0B298E44u, 0xAD28151Fu, 0xFEF437F5u, 0x58F5ACAEu, 0xFD878AEBu, 0x5B8611B0u,
    0x085A335Au, 0xAE5BA801u, 0xAFE2768Eu, 0x09E3EDD5u, 0x5A3FCF3Fu, 0xFC3E5464u,
    0xA9050CB2u, 0x0F0497E9u, 0x5CD8B503u, 0xFAD92E58u, 0xFB60F0D7u, 0x5D616B8Cu,
    0x0EBD4966u, 0xA8BCD23Du, 0x0DCEF478u, 0xABCF6F23u, 0xF8134DC9u, 0x5E12D692u,
    0x5FAB081Du, 0xF9AA9346u, 0xAA76B1ACu, 0x0C772AF7u, 0xB298E442u, 0x14997F19u,
    0x47455DF3u, 0xE144C6A8u, 0xE0FD1827u, 0x46FC837Cu, 0x1520A196u, 0xB3213ACDu,
    0x16531C88u, 0xB05287D3u, 0xE38EA539u, 0x458F3E62u, 0x4436E0EDu, 0xE2377BB6u,
    0xB1EB595Cu, 0x17EAC207u, 0x42D19AD1u, 0xE4D0018Au, 0xB70C2360u, 0x110DB83Bu,
    0x10B466B4u, 0xB6B5FDEFu, 0xE569DF05u, 0x4368445Eu, 0xE61A621Bu, 0x401BF940u,
    0x13C7DBAAu, 0xB5C640F1u, 0xB47F9E7Eu, 0x127E0525u, 0x41A227CFu, 0xE7A3BC94u,
    0xEBD49663u, 0x4DD50D38u, 0x1E092FD2u, 0xB808B489u, 0xB9B16A06u, 0x1FB0F15Du,
    0x4C6CD3B7u, 0xEA6D48ECu, 0x4F1F6EA9u, 0xE91EF5F2u, 0xBAC2D718u, 0x1CC34C43u,
    0x1D7A92CCu, 0xBB7B0997u, 0xE8A72B7Du, 0x4EA6B026u, 0x1B9DE8F0u, 0xBD9C73ABu,
    0xEE405141u, 0x4841CA1Au, 0x49F81495u, 0xEFF98FCEu, 0xBC25AD24u, 0x1A24367Fu,
    0xBF56103Au, 0x19578B61u, 0x4A8BA98Bu, 0xEC8A32D0u, 0xED33EC5Fu, 0x4B327704u,
    0x18EE55EEu, 0xBEEFCEB5u, 0xDCEF4783u, 0x7AEEDCD8u, 0x2932FE32u, 0x8F336569u,
    0x8E8ABBE6u, 0x288B20BDu, 0x7B570257u, 0xDD56990Cu, 0x7824BF49u, 0xDE252412u,
    0x8DF906F8u, 0x2BF89DA3u, 0x2A41432Cu, 0x8C40D877u, 0xDF9CFA9Du, 0x799D61C6u,
    0x2CA63910u, 0x8AA7A24Bu, 0xD97B80A1u, 0x7F7A1BFAu, 0x7EC3C575u, 0xD8C25E2Eu,
    0x8B1E7CC4u, 0x2D1FE79Fu, 0x886DC1DAu, 0x2E6C5A81u, 0x7DB0786Bu, 0xDBB1E330u,
    0xDA083DBFu, 0x7C09A6E4u, 0x2FD5840Eu, 0x89D41F55u, 0x85A335A2u, 0x23A2AEF9u,
    0x707E8C13u, 0xD67F1748u, 0xD7C6C9C7u, 0x71C7529Cu, 0x221B7076u, 0x841AEB2Du,
    0x2168CD68u, 0x87695633u, 0xD4B574D9u, 0x72B4EF82u, 0x730D310Du, 0xD50CAA56u,
    0x86D088BCu, 0x20D113E7u, 0x75EA4B31u, 0xD3EBD06Au, 0x8037F280u, 0x263669DBu,
    0x278FB754u, 0x818E2C0Fu, 0xD2520EE5u, 0x745395BEu, 0xD121B3FBu, 0x772028A0u,
    0x24FC0A4Au, 0x82FD9111u, 0x83444F9Eu, 0x2545D4C5u, 0x7699F62Fu, 0xD0986D74u,
    0x6E77A3C1u, 0xC876389Au, 0x9BAA1A70u, 0x3DAB812Bu, 0x3C125FA4u, 0x9A13C4FFu,
    0xC9CFE615u, 0x6FCE7D4Eu, 0xCABC5B0Bu, 0x6CBDC050u, 0x3F61E2BAu, 0x996079E1u,
    0x98D9A76Eu, 0x3ED83C35u, 0x6D041EDFu, 0xCB058584u, 0x9E3EDD52u, 0x383F4609u,
    0x6BE364E3u, 0xCDE2FFB8u, 0xCC5B2137u, 0x6A5ABA6Cu, 0x39869886u, 0x9F8703DDu,
    0x3AF52598u, 0x9CF4BEC3u, 0xCF289C29u, 0x69290772u, 0x6890D9FDu, 0xCE9142A6u,
    0x9D4D604Cu, 0x3B4CFB17u, 0x373BD1E0u, 0x913A4ABBu, 0xC2E66851u, 0x64E7F30Au,
    0x655E2D85u, 0xC35FB6DEu, 0x90839434u, 0x36820F6Fu, 0x93F0292Au, 0x35F1B271u,
    0x662D909Bu, 0xC02C0BC0u, 0xC195D54Fu, 0x67944E14u, 0x34486CFEu, 0x9249F7A5u,
    0xC772AF73u, 0x61733428u, 0x32AF16C2u, 0x94AE8D99u, 0x95175316u, 0x3316C84Du,
    0x60CAEAA7u, 0xC6CB71FCu, 0x63B957B9u, 0xC5B8CCE2u, 0x9664EE08u, 0x30657553u,
    0x31DCABDCu, 0x97DD3087u, 0xC401126Du, 0x62008936u,
};
inline uint32_t crcInputTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileMixerOrdered: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTileMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixerOrdered {
public:
    void add(const VoiceTileMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixerOrdered> voices_;
};

// EpochTable: reflected CRC table for polynomial 0x6084806B.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x37091332u, 0x6E122664u, 0x591B3556u, 0x1D2D4C1Fu, 0x2A245F2Du,
    0x733F6A7Bu, 0x44367949u, 0x3A5A983Eu, 0x0D538B0Cu, 0x5448BE5Au, 0x6341AD68u,
    0x2777D421u, 0x107EC713u, 0x4965F245u, 0x7E6CE177u, 0x74B5307Cu, 0x43BC234Eu,
    0x1AA71618u, 0x2DAE052Au, 0x69987C63u, 0x5E916F51u, 0x078A5A07u, 0x30834935u,
    0x4EEFA842u, 0x79E6BB70u, 0x20FD8E26u, 0x17F49D14u, 0x53C2E45Du, 0x64CBF76Fu,
    0x3DD0C239u, 0x0AD9D10Bu, 0x2863602Fu, 0x1F6A731Du, 0x4671464Bu, 0x71785579u,
    0x354E2C30u, 0x02473F02u, 0x5B5C0A54u, 0x6C551966u, 0x1239F811u, 0x2530EB23u,
    0x7C2BDE75u, 0x4B22CD47u, 0x0F14B40Eu, 0x381DA73Cu, 0x6106926Au, 0x560F8158u,
    0x5CD65053u, 0x6BDF4361u, 0x32C47637u, 0x05CD6505u, 0x41FB1C4Cu, 0x76F20F7Eu,
    0x2FE93A28u, 0x18E0291Au, 0x668CC86Du, 0x5185DB5Fu, 0x089EEE09u, 0x3F97FD3Bu,
    0x7BA18472u, 0x4CA89740u, 0x15B3A216u, 0x22BAB124u, 0x50C6C05Eu, 0x67CFD36Cu,
    0x3ED4E63Au, 0x09DDF508u, 0x4DEB8C41u, 0x7AE29F73u, 0x23F9AA25u, 0x14F0B917u,
    0x6A9C5860u, 0x5D954B52u, 0x048E7E04u, 0x33876D36u, 0x77B1147Fu, 0x40B8074Du,
    0x19A3321Bu, 0x2EAA2129u, 0x2473F022u, 0x137AE310u, 0x4A61D646u, 0x7D68C574u,
    0x395EBC3Du, 0x0E57AF0Fu, 0x574C9A59u, 0x6045896Bu, 0x1E29681Cu, 0x29207B2Eu,
    0x703B4E78u, 0x47325D4Au, 0x03042403u, 0x340D3731u, 0x6D160267u, 0x5A1F1155u,
    0x78A5A071u, 0x4FACB343u, 0x16B78615u, 0x21BE9527u, 0x6588EC6Eu, 0x5281FF5Cu,
    0x0B9ACA0Au, 0x3C93D938u, 0x42FF384Fu, 0x75F62B7Du, 0x2CED1E2Bu, 0x1BE40D19u,
    0x5FD27450u, 0x68DB6762u, 0x31C05234u, 0x06C94106u, 0x0C10900Du, 0x3B19833Fu,
    0x6202B669u, 0x550BA55Bu, 0x113DDC12u, 0x2634CF20u, 0x7F2FFA76u, 0x4826E944u,
    0x364A0833u, 0x01431B01u, 0x58582E57u, 0x6F513D65u, 0x2B67442Cu, 0x1C6E571Eu,
    0x45756248u, 0x727C717Au, 0x6084806Bu, 0x578D9359u, 0x0E96A60Fu, 0x399FB53Du,
    0x7DA9CC74u, 0x4AA0DF46u, 0x13BBEA10u, 0x24B2F922u, 0x5ADE1855u, 0x6DD70B67u,
    0x34CC3E31u, 0x03C52D03u, 0x47F3544Au, 0x70FA4778u, 0x29E1722Eu, 0x1EE8611Cu,
    0x1431B017u, 0x2338A325u, 0x7A239673u, 0x4D2A8541u, 0x091CFC08u, 0x3E15EF3Au,
    0x670EDA6Cu, 0x5007C95Eu, 0x2E6B2829u, 0x19623B1Bu, 0x40790E4Du, 0x77701D7Fu,
    0x33466436u, 0x044F7704u, 0x5D544252u, 0x6A5D5160u, 0x48E7E044u, 0x7FEEF376u,
    0x26F5C620u, 0x11FCD512u, 0x55CAAC5Bu, 0x62C3BF69u, 0x3BD88A3Fu, 0x0CD1990Du,
    0x72BD787Au, 0x45B46B48u, 0x1CAF5E1Eu, 0x2BA64D2Cu, 0x6F903465u, 0x58992757u,
    0x01821201u, 0x368B0133u, 0x3C52D038u, 0x0B5BC30Au, 0x5240F65Cu, 0x6549E56Eu,
    0x217F9C27u, 0x16768F15u, 0x4F6DBA43u, 0x7864A971u, 0x06084806u, 0x31015B34u,
    0x681A6E62u, 0x5F137D50u, 0x1B250419u, 0x2C2C172Bu, 0x7537227Du, 0x423E314Fu,
    0x30424035u, 0x074B5307u, 0x5E506651u, 0x69597563u, 0x2D6F0C2Au, 0x1A661F18u,
    0x437D2A4Eu, 0x7474397Cu, 0x0A18D80Bu, 0x3D11CB39u, 0x640AFE6Fu, 0x5303ED5Du,
    0x17359414u, 0x203C8726u, 0x7927B270u, 0x4E2EA142u, 0x44F77049u, 0x73FE637Bu,
    0x2AE5562Du, 0x1DEC451Fu, 0x59DA3C56u, 0x6ED32F64u, 0x37C81A32u, 0x00C10900u,
    0x7EADE877u, 0x49A4FB45u, 0x10BFCE13u, 0x27B6DD21u, 0x6380A468u, 0x5489B75Au,
    0x0D92820Cu, 0x3A9B913Eu, 0x1821201Au, 0x2F283328u, 0x7633067Eu, 0x413A154Cu,
    0x050C6C05u, 0x32057F37u, 0x6B1E4A61u, 0x5C175953u, 0x227BB824u, 0x1572AB16u,
    0x4C699E40u, 0x7B608D72u, 0x3F56F43Bu, 0x085FE709u, 0x5144D25Fu, 0x664DC16Du,
    0x6C941066u, 0x5B9D0354u, 0x02863602u, 0x358F2530u, 0x71B95C79u, 0x46B04F4Bu,
    0x1FAB7A1Du, 0x28A2692Fu, 0x56CE8858u, 0x61C79B6Au, 0x38DCAE3Cu, 0x0FD5BD0Eu,
    0x4BE3C447u, 0x7CEAD775u, 0x25F1E223u, 0x12F8F111u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionTable: reflected CRC table for polynomial 0x4659F087.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x18C89612u, 0x31912C24u, 0x2959BA36u, 0x63225848u, 0x7BEACE5Au,
    0x52B3746Cu, 0x4A7BE27Eu, 0x4AF7519Fu, 0x523FC78Du, 0x7B667DBBu, 0x63AEEBA9u,
    0x29D509D7u, 0x311D9FC5u, 0x184425F3u, 0x008CB3E1u, 0x195D4231u, 0x0195D423u,
    0x28CC6E15u, 0x3004F807u, 0x7A7F1A79u, 0x62B78C6Bu, 0x4BEE365Du, 0x5326A04Fu,
    0x53AA13AEu, 0x4B6285BCu, 0x623B3F8Au, 0x7AF3A998u, 0x30884BE6u, 0x2840DDF4u,
    0x011967C2u, 0x19D1F1D0u, 0x32BA8462u, 0x2A721270u, 0x032BA846u, 0x1BE33E54u,
    0x5198DC2Au, 0x49504A38u, 0x6009F00Eu, 0x78C1661Cu, 0x784DD5FDu, 0x608543EFu,
    0x49DCF9D9u, 0x51146FCBu, 0x1B6F8DB5u, 0x03A71BA7u, 0x2AFEA191u, 0x32363783u,
    0x2BE7C653u, 0x332F5041u, 0x1A76EA77u, 0x02BE7C65u, 0x48C59E1Bu, 0x500D0809u,
    0x7954B23Fu, 0x619C242Du, 0x611097CCu, 0x79D801DEu, 0x5081BBE8u, 0x48492DFAu,
    0x0232CF84u, 0x1AFA5996u, 0x33A3E3A0u, 0x2B6B75B2u, 0x657508C4u, 0x7DBD9ED6u,
    0x54E424E0u, 0x4C2CB2F2u, 0x0657508Cu, 0x1E9FC69Eu, 0x37C67CA8u, 0x2F0EEABAu,
    0x2F82595Bu, 0x374ACF49u, 0x1E13757Fu, 0x06DBE36Du, 0x4CA00113u, 0x54689701u,
    0x7D312D37u, 0x65F9BB25u, 0x7C284AF5u, 0x64E0DCE7u, 0x4DB966D1u, 0x5571F0C3u,
    0x1F0A12BDu, 0x07C284AFu, 0x2E9B3E99u, 0x3653A88Bu, 0x36DF1B6Au, 0x2E178D78u,
    0x074E374Eu, 0x1F86A15Cu, 0x55FD4322u, 0x4D35D530u, 0x646C6F06u, 0x7CA4F914u,
    0x57CF8CA6u, 0x4F071AB4u, 0x665EA082u, 0x7E963690u, 0x34EDD4EEu, 0x2C2542FCu,
    0x057CF8CAu, 0x1DB46ED8u, 0x1D38DD39u, 0x05F04B2Bu, 0x2CA9F11Du, 0x3461670Fu,
    0x7E1A8571u, 0x66D21363u, 0x4F8BA955u, 0x57433F47u, 0x4E92CE97u, 0x565A5885u,
    0x7F03E2B3u, 0x67CB74A1u, 0x2DB096DFu, 0x357800CDu, 0x1C21BAFBu, 0x04E92CE9u,
    0x04659F08u, 0x1CAD091Au, 0x35F4B32Cu, 0x2D3C253Eu, 0x6747C740u, 0x7F8F5152u,
    0x56D6EB64u, 0x4E1E7D76u, 0x4659F087u, 0x5E916695u, 0x77C8DCA3u, 0x6F004AB1u,
    0x257BA8CFu, 0x3DB33EDDu, 0x14EA84EBu, 0x0C2212F9u, 0x0CAEA118u, 0x1466370Au,
    0x3D3F8D3Cu, 0x25F71B2Eu, 0x6F8CF950u, 0x77446F42u, 0x5E1DD574u, 0x46D54366u,
    0x5F04B2B6u, 0x47CC24A4u, 0x6E959E92u, 0x765D0880u, 0x3C26EAFEu, 0x24EE7CECu,
    0x0DB7C6DAu, 0x157F50C8u, 0x15F3E329u, 0x0D3B753Bu, 0x2462CF0Du, 0x3CAA591Fu,
    0x76D1BB61u, 0x6E192D73u, 0x47409745u, 0x5F880157u, 0x74E374E5u, 0x6C2BE2F7u,
    0x457258C1u, 0x5DBACED3u, 0x17C12CADu, 0x0F09BABFu, 0x26500089u, 0x3E98969Bu,
    0x3E14257Au, 0x26DCB368u, 0x0F85095Eu, 0x174D9F4Cu, 0x5D367D32u, 0x45FEEB20u,
    0x6CA75116u, 0x746FC704u, 0x6DBE36D4u, 0x7576A0C6u, 0x5C2F1AF0u, 0x44E78CE2u,
    0x0E9C6E9Cu, 0x1654F88Eu, 0x3F0D42B8u, 0x27C5D4AAu, 0x2749674Bu, 0x3F81F159u,
    0x16D84B6Fu, 0x0E10DD7Du, 0x446B3F03u, 0x5CA3A911u, 0x75FA1327u, 0x6D328535u,
    0x232CF843u, 0x3BE46E51u, 0x12BDD467u, 0x0A754275u, 0x400EA00Bu, 0x58C63619u,
    0x719F8C2Fu, 0x69571A3Du, 0x69DBA9DCu, 0x71133FCEu, 0x584A85F8u, 0x408213EAu,
    0x0AF9F194u, 0x12316786u, 0x3B68DDB0u, 0x23A04BA2u, 0x3A71BA72u, 0x22B92C60u,
    0x0BE09656u, 0x13280044u, 0x5953E23Au, 0x419B7428u, 0x68C2CE1Eu, 0x700A580Cu,
    0x7086EBEDu, 0x684E7DFFu, 0x4117C7C9u, 0x59DF51DBu, 0x13A4B3A5u, 0x0B6C25B7u,
    0x22359F81u, 0x3AFD0993u, 0x11967C21u, 0x095EEA33u, 0x20075005u, 0x38CFC617u,
    0x72B42469u, 0x6A7CB27Bu, 0x4325084Du, 0x5BED9E5Fu, 0x5B612DBEu, 0x43A9BBACu,
    0x6AF0019Au, 0x72389788u, 0x384375F6u, 0x208BE3E4u, 0x09D259D2u, 0x111ACFC0u,
    0x08CB3E10u, 0x1003A802u, 0x395A1234u, 0x21928426u, 0x6BE96658u, 0x7321F04Au,
    0x5A784A7Cu, 0x42B0DC6Eu, 0x423C6F8Fu, 0x5AF4F99Du, 0x73AD43ABu, 0x6B65D5B9u,
    0x211E37C7u, 0x39D6A1D5u, 0x108F1BE3u, 0x08478DF1u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixer {
public:
    void add(const VoiceLayerMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixer> voices_;
};

enum class ProbeStateShared : uint16_t {
    Shared = 0,
    Corrected = 1,
    Acked = 2,
    Faded = 3,
    Resolved = 8,
    Occluded = 10,
    Idle = 6,
    Retired = 14,
    Locked = 9,
    Draining = 11,
    Reliable = 20,
    Evicted = 12,
    Queued = 48,
    Stalled = 52,
    Duplicate = 15,
    Ordered = 16,
    Static = 17,
    Looping = 68,
    Pending = 72,
    OneShot = 19,
    Unique = 80,
    Predicted = 42,
    Streaming = 22
};
inline const char* toString(ProbeStateShared v) {
    switch (v) {
        case ProbeStateShared::Shared: return "Shared";
        case ProbeStateShared::Corrected: return "Corrected";
        case ProbeStateShared::Acked: return "Acked";
        case ProbeStateShared::Faded: return "Faded";
        case ProbeStateShared::Resolved: return "Resolved";
        case ProbeStateShared::Occluded: return "Occluded";
        case ProbeStateShared::Idle: return "Idle";
        case ProbeStateShared::Retired: return "Retired";
        case ProbeStateShared::Locked: return "Locked";
        case ProbeStateShared::Draining: return "Draining";
        case ProbeStateShared::Reliable: return "Reliable";
        case ProbeStateShared::Evicted: return "Evicted";
        case ProbeStateShared::Queued: return "Queued";
        case ProbeStateShared::Stalled: return "Stalled";
        case ProbeStateShared::Duplicate: return "Duplicate";
        case ProbeStateShared::Ordered: return "Ordered";
        case ProbeStateShared::Static: return "Static";
        case ProbeStateShared::Looping: return "Looping";
        case ProbeStateShared::Pending: return "Pending";
        case ProbeStateShared::OneShot: return "OneShot";
        case ProbeStateShared::Unique: return "Unique";
        case ProbeStateShared::Predicted: return "Predicted";
        case ProbeStateShared::Streaming: return "Streaming";
    }
    return "?";
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// IslandTableStable: reflected CRC table for polynomial 0x24C80E8F.
static const uint32_t kIslandTableStable[256] = {
    0x00000000u, 0x1B8CB4C3u, 0x37196986u, 0x2C95DD45u, 0x27A2CE13u, 0x3C2E7AD0u,
    0x10BBA795u, 0x0B371356u, 0x06D58139u, 0x1D5935FAu, 0x31CCE8BFu, 0x2A405C7Cu,
    0x21774F2Au, 0x3AFBFBE9u, 0x166E26ACu, 0x0DE2926Fu, 0x0DAB0272u, 0x1627B6B1u,
    0x3AB26BF4u, 0x213EDF37u, 0x2A09CC61u, 0x318578A2u, 0x1D10A5E7u, 0x069C1124u,
    0x0B7E834Bu, 0x10F23788u, 0x3C67EACDu, 0x27EB5E0Eu, 0x2CDC4D58u, 0x3750F99Bu,
    0x1BC524DEu, 0x0049901Du, 0x1B5604E4u, 0x00DAB027u, 0x2C4F6D62u, 0x37C3D9A1u,
    0x3CF4CAF7u, 0x27787E34u, 0x0BEDA371u, 0x106117B2u, 0x1D8385DDu, 0x060F311Eu,
    0x2A9AEC5Bu, 0x31165898u, 0x3A214BCEu, 0x21ADFF0Du, 0x0D382248u, 0x16B4968Bu,
    0x16FD0696u, 0x0D71B255u, 0x21E46F10u, 0x3A68DBD3u, 0x315FC885u, 0x2AD37C46u,
    0x0646A103u, 0x1DCA15C0u, 0x102887AFu, 0x0BA4336Cu, 0x2731EE29u, 0x3CBD5AEAu,
    0x378A49BCu, 0x2C06FD7Fu, 0x0093203Au, 0x1B1F94F9u, 0x36AC09C8u, 0x2D20BD0Bu,
    0x01B5604Eu, 0x1A39D48Du, 0x110EC7DBu, 0x0A827318u, 0x2617AE5Du, 0x3D9B1A9Eu,
    0x307988F1u, 0x2BF53C32u, 0x0760E177u, 0x1CEC55B4u, 0x17DB46E2u, 0x0C57F221u,
    0x20C22F64u, 0x3B4E9BA7u, 0x3B070BBAu, 0x208BBF79u, 0x0C1E623Cu, 0x1792D6FFu,
    0x1CA5C5A9u, 0x0729716Au, 0x2BBCAC2Fu, 0x303018ECu, 0x3DD28A83u, 0x265E3E40u,
    0x0ACBE305u, 0x114757C6u, 0x1A704490u, 0x01FCF053u, 0x2D692D16u, 0x36E599D5u,
    0x2DFA0D2Cu, 0x3676B9EFu, 0x1AE364AAu, 0x016FD069u, 0x0A58C33Fu, 0x11D477FCu,
    0x3D41AAB9u, 0x26CD1E7Au, 0x2B2F8C15u, 0x30A338D6u, 0x1C36E593u, 0x07BA5150u,
    0x0C8D4206u, 0x1701F6C5u, 0x3B942B80u, 0x20189F43u, 0x20510F5Eu, 0x3BDDBB9Du,
    0x174866D8u, 0x0CC4D21Bu, 0x07F3C14Du, 0x1C7F758Eu, 0x30EAA8CBu, 0x2B661C08u,
    0x26848E67u, 0x3D083AA4u, 0x119DE7E1u, 0x0A115322u, 0x01264074u, 0x1AAAF4B7u,
    0x363F29F2u, 0x2DB39D31u, 0x24C80E8Fu, 0x3F44BA4Cu, 0x13D16709u, 0x085DD3CAu,
    0x036AC09Cu, 0x18E6745Fu, 0x3473A91Au, 0x2FFF1DD9u, 0x221D8FB6u, 0x39913B75u,
    0x1504E630u, 0x0E8852F3u, 0x05BF41A5u, 0x1E33F566u, 0x32A62823u, 0x292A9CE0u,
    0x29630CFDu, 0x32EFB83Eu, 0x1E7A657Bu, 0x05F6D1B8u, 0x0EC1C2EEu, 0x154D762Du,
    0x39D8AB68u, 0x22541FABu, 0x2FB68DC4u, 0x343A3907u, 0x18AFE442u, 0x03235081u,
    0x081443D7u, 0x1398F714u, 0x3F0D2A51u, 0x24819E92u, 0x3F9E0A6Bu, 0x2412BEA8u,
    0x088763EDu, 0x130BD72Eu, 0x183CC478u, 0x03B070BBu, 0x2F25ADFEu, 0x34A9193Du,
    0x394B8B52u, 0x22C73F91u, 0x0E52E2D4u, 0x15DE5617u, 0x1EE94541u, 0x0565F182u,
    0x29F02CC7u, 0x327C9804u, 0x32350819u, 0x29B9BCDAu, 0x052C619Fu, 0x1EA0D55Cu,
    0x1597C60Au, 0x0E1B72C9u, 0x228EAF8Cu, 0x39021B4Fu, 0x34E08920u, 0x2F6C3DE3u,
    0x03F9E0A6u, 0x18755465u, 0x13424733u, 0x08CEF3F0u, 0x245B2EB5u, 0x3FD79A76u,
    0x12640747u, 0x09E8B384u, 0x257D6EC1u, 0x3EF1DA02u, 0x35C6C954u, 0x2E4A7D97u,
    0x02DFA0D2u, 0x19531411u, 0x14B1867Eu, 0x0F3D32BDu, 0x23A8EFF8u, 0x38245B3Bu,
    0x3313486Du, 0x289FFCAEu, 0x040A21EBu, 0x1F869528u, 0x1FCF0535u, 0x0443B1F6u,
    0x28D66CB3u, 0x335AD870u, 0x386DCB26u, 0x23E17FE5u, 0x0F74A2A0u, 0x14F81663u,
    0x191A840Cu, 0x029630CFu, 0x2E03ED8Au, 0x358F5949u, 0x3EB84A1Fu, 0x2534FEDCu,
    0x09A12399u, 0x122D975Au, 0x093203A3u, 0x12BEB760u, 0x3E2B6A25u, 0x25A7DEE6u,
    0x2E90CDB0u, 0x351C7973u, 0x1989A436u, 0x020510F5u, 0x0FE7829Au, 0x146B3659u,
    0x38FEEB1Cu, 0x23725FDFu, 0x28454C89u, 0x33C9F84Au, 0x1F5C250Fu, 0x04D091CCu,
    0x049901D1u, 0x1F15B512u, 0x33806857u, 0x280CDC94u, 0x233BCFC2u, 0x38B77B01u,
    0x1422A644u, 0x0FAE1287u, 0x024C80E8u, 0x19C0342Bu, 0x3555E96Eu, 0x2ED95DADu,
    0x25EE4EFBu, 0x3E62FA38u, 0x12F7277Du, 0x097B93BEu,
};
inline uint32_t crcIslandTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceVecSparse: 3-component vector helpers.
struct VoiceVecSparse { float x, y, z; };
inline VoiceVecSparse operator+(VoiceVecSparse a, VoiceVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecSparse operator-(VoiceVecSparse a, VoiceVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecSparse operator*(VoiceVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecSparse a, VoiceVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecSparse cross(VoiceVecSparse a, VoiceVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecSparse a) { return std::sqrt(dot(a, a)); }
inline VoiceVecSparse normalize(VoiceVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecSparse{0, 0, 0}; }
inline VoiceVecSparse lerp(VoiceVecSparse a, VoiceVecSparse b, float t) { return a + (b - a) * t; }

// FenceTableFast: reflected CRC table for polynomial 0x789064CB.
static const uint32_t kFenceTableFast[256] = {
    0x00000000u, 0x069A6716u, 0x0D34CE2Cu, 0x0BAEA93Au, 0x1A699C58u, 0x1CF3FB4Eu,
    0x175D5274u, 0x11C73562u, 0x34D338B0u, 0x32495FA6u, 0x39E7F69Cu, 0x3F7D918Au,
    0x2EBAA4E8u, 0x2820C3FEu, 0x238E6AC4u, 0x25140DD2u, 0x69A67160u, 0x6F3C1676u,
    0x6492BF4Cu, 0x6208D85Au, 0x73CFED38u, 0x75558A2Eu, 0x7EFB2314u, 0x78614402u,
    0x5D7549D0u, 0x5BEF2EC6u, 0x504187FCu, 0x56DBE0EAu, 0x471CD588u, 0x4186B29Eu,
    0x4A281BA4u, 0x4CB27CB2u, 0x226C2B57u, 0x24F64C41u, 0x2F58E57Bu, 0x29C2826Du,
    0x3805B70Fu, 0x3E9FD019u, 0x35317923u, 0x33AB1E35u, 0x16BF13E7u, 0x102574F1u,
    0x1B8BDDCBu, 0x1D11BADDu, 0x0CD68FBFu, 0x0A4CE8A9u, 0x01E24193u, 0x07782685u,
    0x4BCA5A37u, 0x4D503D21u, 0x46FE941Bu, 0x4064F30Du, 0x51A3C66Fu, 0x5739A179u,
    0x5C970843u, 0x5A0D6F55u, 0x7F196287u, 0x79830591u, 0x722DACABu, 0x74B7CBBDu,
    0x6570FEDFu, 0x63EA99C9u, 0x684430F3u, 0x6EDE57E5u, 0x44D856AEu, 0x424231B8u,
    0x49EC9882u, 0x4F76FF94u, 0x5EB1CAF6u, 0x582BADE0u, 0x538504DAu, 0x551F63CCu,
    0x700B6E1Eu, 0x76910908u, 0x7D3FA032u, 0x7BA5C724u, 0x6A62F246u, 0x6CF89550u,
    0x67563C6Au, 0x61CC5B7Cu, 0x2D7E27CEu, 0x2BE440D8u, 0x204AE9E2u, 0x26D08EF4u,
    0x3717BB96u, 0x318DDC80u, 0x3A2375BAu, 0x3CB912ACu, 0x19AD1F7Eu, 0x1F377868u,
    0x1499D152u, 0x1203B644u, 0x03C48326u, 0x055EE430u, 0x0EF04D0Au, 0x086A2A1Cu,
    0x66B47DF9u, 0x602E1AEFu, 0x6B80B3D5u, 0x6D1AD4C3u, 0x7CDDE1A1u, 0x7A4786B7u,
    0x71E92F8Du, 0x7773489Bu, 0x52674549u, 0x54FD225Fu, 0x5F538B65u, 0x59C9EC73u,
    0x480ED911u, 0x4E94BE07u, 0x453A173Du, 0x43A0702Bu, 0x0F120C99u, 0x09886B8Fu,
    0x0226C2B5u, 0x04BCA5A3u, 0x157B90C1u, 0x13E1F7D7u, 0x184F5EEDu, 0x1ED539FBu,
    0x3BC13429u, 0x3D5B533Fu, 0x36F5FA05u, 0x306F9D13u, 0x21A8A871u, 0x2732CF67u,
    0x2C9C665Du, 0x2A06014Bu, 0x789064CBu, 0x7E0A03DDu, 0x75A4AAE7u, 0x733ECDF1u,
    0x62F9F893u, 0x64639F85u, 0x6FCD36BFu, 0x695751A9u, 0x4C435C7Bu, 0x4AD93B6Du,
    0x41779257u, 0x47EDF541u, 0x562AC023u, 0x50B0A735u, 0x5B1E0E0Fu, 0x5D846919u,
    0x113615ABu, 0x17AC72BDu, 0x1C02DB87u, 0x1A98BC91u, 0x0B5F89F3u, 0x0DC5EEE5u,
    0x066B47DFu, 0x00F120C9u, 0x25E52D1Bu, 0x237F4A0Du, 0x28D1E337u, 0x2E4B8421u,
    0x3F8CB143u, 0x3916D655u, 0x32B87F6Fu, 0x34221879u, 0x5AFC4F9Cu, 0x5C66288Au,
    0x57C881B0u, 0x5152E6A6u, 0x4095D3C4u, 0x460FB4D2u, 0x4DA11DE8u, 0x4B3B7AFEu,
    0x6E2F772Cu, 0x68B5103Au, 0x631BB900u, 0x6581DE16u, 0x7446EB74u, 0x72DC8C62u,
    0x79722558u, 0x7FE8424Eu, 0x335A3EFCu, 0x35C059EAu, 0x3E6EF0D0u, 0x38F497C6u,
    0x2933A2A4u, 0x2FA9C5B2u, 0x24076C88u, 0x229D0B9Eu, 0x0789064Cu, 0x0113615Au,
    0x0ABDC860u, 0x0C27AF76u, 0x1DE09A14u, 0x1B7AFD02u, 0x10D45438u, 0x164E332Eu,
    0x3C483265u, 0x3AD25573u, 0x317CFC49u, 0x37E69B5Fu, 0x2621AE3Du, 0x20BBC92Bu,
    0x2B156011u, 0x2D8F0707u, 0x089B0AD5u, 0x0E016DC3u, 0x05AFC4F9u, 0x0335A3EFu,
    0x12F2968Du, 0x1468F19Bu, 0x1FC658A1u, 0x195C3FB7u, 0x55EE4305u, 0x53742413u,
    0x58DA8D29u, 0x5E40EA3Fu, 0x4F87DF5Du, 0x491DB84Bu, 0x42B31171u, 0x44297667u,
    0x613D7BB5u, 0x67A71CA3u, 0x6C09B599u, 0x6A93D28Fu, 0x7B54E7EDu, 0x7DCE80FBu,
    0x766029C1u, 0x70FA4ED7u, 0x1E241932u, 0x18BE7E24u, 0x1310D71Eu, 0x158AB008u,
    0x044D856Au, 0x02D7E27Cu, 0x09794B46u, 0x0FE32C50u, 0x2AF72182u, 0x2C6D4694u,
    0x27C3EFAEu, 0x215988B8u, 0x309EBDDAu, 0x3604DACCu, 0x3DAA73F6u, 0x3B3014E0u,
    0x77826852u, 0x71180F44u, 0x7AB6A67Eu, 0x7C2CC168u, 0x6DEBF40Au, 0x6B71931Cu,
    0x60DF3A26u, 0x66455D30u, 0x435150E2u, 0x45CB37F4u, 0x4E659ECEu, 0x48FFF9D8u,
    0x5938CCBAu, 0x5FA2ABACu, 0x540C0296u, 0x52966580u,
};
inline uint32_t crcFenceTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixer {
public:
    void add(const VoiceHandleMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixer> voices_;
};

} // namespace ath::audio
