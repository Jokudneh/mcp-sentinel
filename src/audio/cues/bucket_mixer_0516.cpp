// src/audio/cues/bucket_mixer_0516.cpp
// ath engine 41.30-beta -- audio/cues
#include <vector>
#include <thread>
#include <cstdlib>
#include <memory>
#include <new>
#include <functional>
#include <cstddef>
#include "ath/ui/bone_sampler_0f88.h"
#include "ath/net/tile_list_0007.h"
#include "ath/net/input_pool_0469.h"

namespace ath::audio {

static constexpr const char* kBuild_0516 = "41.30-beta";

// EpochMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceEpochMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixer {
public:
    void add(const VoiceEpochMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixer> voices_;
};

// GlyphMixerSparse: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixerSparse {
public:
    void add(const VoiceGlyphMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixerSparse> voices_;
};

// SpanMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSpanMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixer {
public:
    void add(const VoiceSpanMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixer> voices_;
};

// LaneTable: reflected CRC table for polynomial 0x7E43568F.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x21B4F513u, 0x4369EA26u, 0x62DD1F35u, 0x7A557953u, 0x5BE18C40u,
    0x393C9375u, 0x18886666u, 0x082C5FB9u, 0x2998AAAAu, 0x4B45B59Fu, 0x6AF1408Cu,
    0x727926EAu, 0x53CDD3F9u, 0x3110CCCCu, 0x10A439DFu, 0x1058BF72u, 0x31EC4A61u,
    0x53315554u, 0x7285A047u, 0x6A0DC621u, 0x4BB93332u, 0x29642C07u, 0x08D0D914u,
    0x1874E0CBu, 0x39C015D8u, 0x5B1D0AEDu, 0x7AA9FFFEu, 0x62219998u, 0x43956C8Bu,
    0x214873BEu, 0x00FC86ADu, 0x20B17EE4u, 0x01058BF7u, 0x63D894C2u, 0x426C61D1u,
    0x5AE407B7u, 0x7B50F2A4u, 0x198DED91u, 0x38391882u, 0x289D215Du, 0x0929D44Eu,
    0x6BF4CB7Bu, 0x4A403E68u, 0x52C8580Eu, 0x737CAD1Du, 0x11A1B228u, 0x3015473Bu,
    0x30E9C196u, 0x115D3485u, 0x73802BB0u, 0x5234DEA3u, 0x4ABCB8C5u, 0x6B084DD6u,
    0x09D552E3u, 0x2861A7F0u, 0x38C59E2Fu, 0x19716B3Cu, 0x7BAC7409u, 0x5A18811Au,
    0x4290E77Cu, 0x6324126Fu, 0x01F90D5Au, 0x204DF849u, 0x4162FDC8u, 0x60D608DBu,
    0x020B17EEu, 0x23BFE2FDu, 0x3B37849Bu, 0x1A837188u, 0x785E6EBDu, 0x59EA9BAEu,
    0x494EA271u, 0x68FA5762u, 0x0A274857u, 0x2B93BD44u, 0x331BDB22u, 0x12AF2E31u,
    0x70723104u, 0x51C6C417u, 0x513A42BAu, 0x708EB7A9u, 0x1253A89Cu, 0x33E75D8Fu,
    0x2B6F3BE9u, 0x0ADBCEFAu, 0x6806D1CFu, 0x49B224DCu, 0x59161D03u, 0x78A2E810u,
    0x1A7FF725u, 0x3BCB0236u, 0x23436450u, 0x02F79143u, 0x602A8E76u, 0x419E7B65u,
    0x61D3832Cu, 0x4067763Fu, 0x22BA690Au, 0x030E9C19u, 0x1B86FA7Fu, 0x3A320F6Cu,
    0x58EF1059u, 0x795BE54Au, 0x69FFDC95u, 0x484B2986u, 0x2A9636B3u, 0x0B22C3A0u,
    0x13AAA5C6u, 0x321E50D5u, 0x50C34FE0u, 0x7177BAF3u, 0x718B3C5Eu, 0x503FC94Du,
    0x32E2D678u, 0x1356236Bu, 0x0BDE450Du, 0x2A6AB01Eu, 0x48B7AF2Bu, 0x69035A38u,
    0x79A763E7u, 0x581396F4u, 0x3ACE89C1u, 0x1B7A7CD2u, 0x03F21AB4u, 0x2246EFA7u,
    0x409BF092u, 0x612F0581u, 0x7E43568Fu, 0x5FF7A39Cu, 0x3D2ABCA9u, 0x1C9E49BAu,
    0x04162FDCu, 0x25A2DACFu, 0x477FC5FAu, 0x66CB30E9u, 0x766F0936u, 0x57DBFC25u,
    0x3506E310u, 0x14B21603u, 0x0C3A7065u, 0x2D8E8576u, 0x4F539A43u, 0x6EE76F50u,
    0x6E1BE9FDu, 0x4FAF1CEEu, 0x2D7203DBu, 0x0CC6F6C8u, 0x144E90AEu, 0x35FA65BDu,
    0x57277A88u, 0x76938F9Bu, 0x6637B644u, 0x47834357u, 0x255E5C62u, 0x04EAA971u,
    0x1C62CF17u, 0x3DD63A04u, 0x5F0B2531u, 0x7EBFD022u, 0x5EF2286Bu, 0x7F46DD78u,
    0x1D9BC24Du, 0x3C2F375Eu, 0x24A75138u, 0x0513A42Bu, 0x67CEBB1Eu, 0x467A4E0Du,
    0x56DE77D2u, 0x776A82C1u, 0x15B79DF4u, 0x340368E7u, 0x2C8B0E81u, 0x0D3FFB92u,
    0x6FE2E4A7u, 0x4E5611B4u, 0x4EAA9719u, 0x6F1E620Au, 0x0DC37D3Fu, 0x2C77882Cu,
    0x34FFEE4Au, 0x154B1B59u, 0x7796046Cu, 0x5622F17Fu, 0x4686C8A0u, 0x67323DB3u,
    0x05EF2286u, 0x245BD795u, 0x3CD3B1F3u, 0x1D6744E0u, 0x7FBA5BD5u, 0x5E0EAEC6u,
    0x3F21AB47u, 0x1E955E54u, 0x7C484161u, 0x5DFCB472u, 0x4574D214u, 0x64C02707u,
    0x061D3832u, 0x27A9CD21u, 0x370DF4FEu, 0x16B901EDu, 0x74641ED8u, 0x55D0EBCBu,
    0x4D588DADu, 0x6CEC78BEu, 0x0E31678Bu, 0x2F859298u, 0x2F791435u, 0x0ECDE126u,
    0x6C10FE13u, 0x4DA40B00u, 0x552C6D66u, 0x74989875u, 0x16458740u, 0x37F17253u,
    0x27554B8Cu, 0x06E1BE9Fu, 0x643CA1AAu, 0x458854B9u, 0x5D0032DFu, 0x7CB4C7CCu,
    0x1E69D8F9u, 0x3FDD2DEAu, 0x1F90D5A3u, 0x3E2420B0u, 0x5CF93F85u, 0x7D4DCA96u,
    0x65C5ACF0u, 0x447159E3u, 0x26AC46D6u, 0x0718B3C5u, 0x17BC8A1Au, 0x36087F09u,
    0x54D5603Cu, 0x7561952Fu, 0x6DE9F349u, 0x4C5D065Au, 0x2E80196Fu, 0x0F34EC7Cu,
    0x0FC86AD1u, 0x2E7C9FC2u, 0x4CA180F7u, 0x6D1575E4u, 0x759D1382u, 0x5429E691u,
    0x36F4F9A4u, 0x17400CB7u, 0x07E43568u, 0x2650C07Bu, 0x448DDF4Eu, 0x65392A5Du,
    0x7DB14C3Bu, 0x5C05B928u, 0x3ED8A61Du, 0x1F6C530Eu,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelTableLocal: reflected CRC table for polynomial 0x56D294ED.
static const uint32_t kPixelTableLocal[256] = {
    0x00000000u, 0x03407BDDu, 0x0680F7BAu, 0x05C08C67u, 0x0D01EF74u, 0x0E4194A9u,
    0x0B8118CEu, 0x08C16313u, 0x1A03DEE8u, 0x1943A535u, 0x1C832952u, 0x1FC3528Fu,
    0x1702319Cu, 0x14424A41u, 0x1182C626u, 0x12C2BDFBu, 0x3407BDD0u, 0x3747C60Du,
    0x32874A6Au, 0x31C731B7u, 0x390652A4u, 0x3A462979u, 0x3F86A51Eu, 0x3CC6DEC3u,
    0x2E046338u, 0x2D4418E5u, 0x28849482u, 0x2BC4EF5Fu, 0x23058C4Cu, 0x2045F791u,
    0x25857BF6u, 0x26C5002Bu, 0x680F7BA0u, 0x6B4F007Du, 0x6E8F8C1Au, 0x6DCFF7C7u,
    0x650E94D4u, 0x664EEF09u, 0x638E636Eu, 0x60CE18B3u, 0x720CA548u, 0x714CDE95u,
    0x748C52F2u, 0x77CC292Fu, 0x7F0D4A3Cu, 0x7C4D31E1u, 0x798DBD86u, 0x7ACDC65Bu,
    0x5C08C670u, 0x5F48BDADu, 0x5A8831CAu, 0x59C84A17u, 0x51092904u, 0x524952D9u,
    0x5789DEBEu, 0x54C9A563u, 0x460B1898u, 0x454B6345u, 0x408BEF22u, 0x43CB94FFu,
    0x4B0AF7ECu, 0x484A8C31u, 0x4D8A0056u, 0x4ECA7B8Bu, 0x7DBBDE9Bu, 0x7EFBA546u,
    0x7B3B2921u, 0x787B52FCu, 0x70BA31EFu, 0x73FA4A32u, 0x763AC655u, 0x757ABD88u,
    0x67B80073u, 0x64F87BAEu, 0x6138F7C9u, 0x62788C14u, 0x6AB9EF07u, 0x69F994DAu,
    0x6C3918BDu, 0x6F796360u, 0x49BC634Bu, 0x4AFC1896u, 0x4F3C94F1u, 0x4C7CEF2Cu,
    0x44BD8C3Fu, 0x47FDF7E2u, 0x423D7B85u, 0x417D0058u, 0x53BFBDA3u, 0x50FFC67Eu,
    0x553F4A19u, 0x567F31C4u, 0x5EBE52D7u, 0x5DFE290Au, 0x583EA56Du, 0x5B7EDEB0u,
    0x15B4A53Bu, 0x16F4DEE6u, 0x13345281u, 0x1074295Cu, 0x18B54A4Fu, 0x1BF53192u,
    0x1E35BDF5u, 0x1D75C628u, 0x0FB77BD3u, 0x0CF7000Eu, 0x09378C69u, 0x0A77F7B4u,
    0x02B694A7u, 0x01F6EF7Au, 0x0436631Du, 0x077618C0u, 0x21B318EBu, 0x22F36336u,
    0x2733EF51u, 0x2473948Cu, 0x2CB2F79Fu, 0x2FF28C42u, 0x2A320025u, 0x29727BF8u,
    0x3BB0C603u, 0x38F0BDDEu, 0x3D3031B9u, 0x3E704A64u, 0x36B12977u, 0x35F152AAu,
    0x3031DECDu, 0x3371A510u, 0x56D294EDu, 0x5592EF30u, 0x50526357u, 0x5312188Au,
    0x5BD37B99u, 0x58930044u, 0x5D538C23u, 0x5E13F7FEu, 0x4CD14A05u, 0x4F9131D8u,
    0x4A51BDBFu, 0x4911C662u, 0x41D0A571u, 0x4290DEACu, 0x475052CBu, 0x44102916u,
    0x62D5293Du, 0x619552E0u, 0x6455DE87u, 0x6715A55Au, 0x6FD4C649u, 0x6C94BD94u,
    0x695431F3u, 0x6A144A2Eu, 0x78D6F7D5u, 0x7B968C08u, 0x7E56006Fu, 0x7D167BB2u,
    0x75D718A1u, 0x7697637Cu, 0x7357EF1Bu, 0x701794C6u, 0x3EDDEF4Du, 0x3D9D9490u,
    0x385D18F7u, 0x3B1D632Au, 0x33DC0039u, 0x309C7BE4u, 0x355CF783u, 0x361C8C5Eu,
    0x24DE31A5u, 0x279E4A78u, 0x225EC61Fu, 0x211EBDC2u, 0x29DFDED1u, 0x2A9FA50Cu,
    0x2F5F296Bu, 0x2C1F52B6u, 0x0ADA529Du, 0x099A2940u, 0x0C5AA527u, 0x0F1ADEFAu,
    0x07DBBDE9u, 0x049BC634u, 0x015B4A53u, 0x021B318Eu, 0x10D98C75u, 0x1399F7A8u,
    0x16597BCFu, 0x15190012u, 0x1DD86301u, 0x1E9818DCu, 0x1B5894BBu, 0x1818EF66u,
    0x2B694A76u, 0x282931ABu, 0x2DE9BDCCu, 0x2EA9C611u, 0x2668A502u, 0x2528DEDFu,
    0x20E852B8u, 0x23A82965u, 0x316A949Eu, 0x322AEF43u, 0x37EA6324u, 0x34AA18F9u,
    0x3C6B7BEAu, 0x3F2B0037u, 0x3AEB8C50u, 0x39ABF78Du, 0x1F6EF7A6u, 0x1C2E8C7Bu,
    0x19EE001Cu, 0x1AAE7BC1u, 0x126F18D2u, 0x112F630Fu, 0x14EFEF68u, 0x17AF94B5u,
    0x056D294Eu, 0x062D5293u, 0x03EDDEF4u, 0x00ADA529u, 0x086CC63Au, 0x0B2CBDE7u,
    0x0EEC3180u, 0x0DAC4A5Du, 0x436631D6u, 0x40264A0Bu, 0x45E6C66Cu, 0x46A6BDB1u,
    0x4E67DEA2u, 0x4D27A57Fu, 0x48E72918u, 0x4BA752C5u, 0x5965EF3Eu, 0x5A2594E3u,
    0x5FE51884u, 0x5CA56359u, 0x5464004Au, 0x57247B97u, 0x52E4F7F0u, 0x51A48C2Du,
    0x77618C06u, 0x7421F7DBu, 0x71E17BBCu, 0x72A10061u, 0x7A606372u, 0x792018AFu,
    0x7CE094C8u, 0x7FA0EF15u, 0x6D6252EEu, 0x6E222933u, 0x6BE2A554u, 0x68A2DE89u,
    0x6063BD9Au, 0x6323C647u, 0x66E34A20u, 0x65A331FDu,
};
inline uint32_t crcPixelTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
