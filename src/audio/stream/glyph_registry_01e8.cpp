// src/audio/stream/glyph_registry_01e8.cpp
// ath engine 41.30-beta -- audio/stream
#include <algorithm>
#include <string>
#include <mutex>
#include <vector>
#include <utility>
#include <atomic>
#include <condition_variable>
#include <new>
#include <cstdint>
#include "ath/render/bucket_writer_0d82.h"

namespace ath::audio {

static constexpr const char* kBuild_01e8 = "41.30-beta";

// HandleTable: reflected CRC table for polynomial 0x69CD6AEB.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x330ECCA5u, 0x661D994Au, 0x551355EFu, 0x1FA1E743u, 0x2CAF2BE6u,
    0x79BC7E09u, 0x4AB2B2ACu, 0x3F43CE86u, 0x0C4D0223u, 0x595E57CCu, 0x6A509B69u,
    0x20E229C5u, 0x13ECE560u, 0x46FFB08Fu, 0x75F17C2Au, 0x7E879D0Cu, 0x4D8951A9u,
    0x189A0446u, 0x2B94C8E3u, 0x61267A4Fu, 0x5228B6EAu, 0x073BE305u, 0x34352FA0u,
    0x41C4538Au, 0x72CA9F2Fu, 0x27D9CAC0u, 0x14D70665u, 0x5E65B4C9u, 0x6D6B786Cu,
    0x38782D83u, 0x0B76E126u, 0x2E95EFCFu, 0x1D9B236Au, 0x48887685u, 0x7B86BA20u,
    0x3134088Cu, 0x023AC429u, 0x572991C6u, 0x64275D63u, 0x11D62149u, 0x22D8EDECu,
    0x77CBB803u, 0x44C574A6u, 0x0E77C60Au, 0x3D790AAFu, 0x686A5F40u, 0x5B6493E5u,
    0x501272C3u, 0x631CBE66u, 0x360FEB89u, 0x0501272Cu, 0x4FB39580u, 0x7CBD5925u,
    0x29AE0CCAu, 0x1AA0C06Fu, 0x6F51BC45u, 0x5C5F70E0u, 0x094C250Fu, 0x3A42E9AAu,
    0x70F05B06u, 0x43FE97A3u, 0x16EDC24Cu, 0x25E30EE9u, 0x5D2BDF9Eu, 0x6E25133Bu,
    0x3B3646D4u, 0x08388A71u, 0x428A38DDu, 0x7184F478u, 0x2497A197u, 0x17996D32u,
    0x62681118u, 0x5166DDBDu, 0x04758852u, 0x377B44F7u, 0x7DC9F65Bu, 0x4EC73AFEu,
    0x1BD46F11u, 0x28DAA3B4u, 0x23AC4292u, 0x10A28E37u, 0x45B1DBD8u, 0x76BF177Du,
    0x3C0DA5D1u, 0x0F036974u, 0x5A103C9Bu, 0x691EF03Eu, 0x1CEF8C14u, 0x2FE140B1u,
    0x7AF2155Eu, 0x49FCD9FBu, 0x034E6B57u, 0x3040A7F2u, 0x6553F21Du, 0x565D3EB8u,
    0x73BE3051u, 0x40B0FCF4u, 0x15A3A91Bu, 0x26AD65BEu, 0x6C1FD712u, 0x5F111BB7u,
    0x0A024E58u, 0x390C82FDu, 0x4CFDFED7u, 0x7FF33272u, 0x2AE0679Du, 0x19EEAB38u,
    0x535C1994u, 0x6052D531u, 0x354180DEu, 0x064F4C7Bu, 0x0D39AD5Du, 0x3E3761F8u,
    0x6B243417u, 0x582AF8B2u, 0x12984A1Eu, 0x219686BBu, 0x7485D354u, 0x478B1FF1u,
    0x327A63DBu, 0x0174AF7Eu, 0x5467FA91u, 0x67693634u, 0x2DDB8498u, 0x1ED5483Du,
    0x4BC61DD2u, 0x78C8D177u, 0x69CD6AEBu, 0x5AC3A64Eu, 0x0FD0F3A1u, 0x3CDE3F04u,
    0x766C8DA8u, 0x4562410Du, 0x107114E2u, 0x237FD847u, 0x568EA46Du, 0x658068C8u,
    0x30933D27u, 0x039DF182u, 0x492F432Eu, 0x7A218F8Bu, 0x2F32DA64u, 0x1C3C16C1u,
    0x174AF7E7u, 0x24443B42u, 0x71576EADu, 0x4259A208u, 0x08EB10A4u, 0x3BE5DC01u,
    0x6EF689EEu, 0x5DF8454Bu, 0x28093961u, 0x1B07F5C4u, 0x4E14A02Bu, 0x7D1A6C8Eu,
    0x37A8DE22u, 0x04A61287u, 0x51B54768u, 0x62BB8BCDu, 0x47588524u, 0x74564981u,
    0x21451C6Eu, 0x124BD0CBu, 0x58F96267u, 0x6BF7AEC2u, 0x3EE4FB2Du, 0x0DEA3788u,
    0x781B4BA2u, 0x4B158707u, 0x1E06D2E8u, 0x2D081E4Du, 0x67BAACE1u, 0x54B46044u,
    0x01A735ABu, 0x32A9F90Eu, 0x39DF1828u, 0x0AD1D48Du, 0x5FC28162u, 0x6CCC4DC7u,
    0x267EFF6Bu, 0x157033CEu, 0x40636621u, 0x736DAA84u, 0x069CD6AEu, 0x35921A0Bu,
    0x60814FE4u, 0x538F8341u, 0x193D31EDu, 0x2A33FD48u, 0x7F20A8A7u, 0x4C2E6402u,
    0x34E6B575u, 0x07E879D0u, 0x52FB2C3Fu, 0x61F5E09Au, 0x2B475236u, 0x18499E93u,
    0x4D5ACB7Cu, 0x7E5407D9u, 0x0BA57BF3u, 0x38ABB756u, 0x6DB8E2B9u, 0x5EB62E1Cu,
    0x14049CB0u, 0x270A5015u, 0x721905FAu, 0x4117C95Fu, 0x4A612879u, 0x796FE4DCu,
    0x2C7CB133u, 0x1F727D96u, 0x55C0CF3Au, 0x66CE039Fu, 0x33DD5670u, 0x00D39AD5u,
    0x7522E6FFu, 0x462C2A5Au, 0x133F7FB5u, 0x2031B310u, 0x6A8301BCu, 0x598DCD19u,
    0x0C9E98F6u, 0x3F905453u, 0x1A735ABAu, 0x297D961Fu, 0x7C6EC3F0u, 0x4F600F55u,
    0x05D2BDF9u, 0x36DC715Cu, 0x63CF24B3u, 0x50C1E816u, 0x2530943Cu, 0x163E5899u,
    0x432D0D76u, 0x7023C1D3u, 0x3A91737Fu, 0x099FBFDAu, 0x5C8CEA35u, 0x6F822690u,
    0x64F4C7B6u, 0x57FA0B13u, 0x02E95EFCu, 0x31E79259u, 0x7B5520F5u, 0x485BEC50u,
    0x1D48B9BFu, 0x2E46751Au, 0x5BB70930u, 0x68B9C595u, 0x3DAA907Au, 0x0EA45CDFu,
    0x4416EE73u, 0x771822D6u, 0x220B7739u, 0x1105BB9Cu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xAD6480A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5DA9E317u; k = (k << 14) | (k >> 18); k *= 0xBD309F77u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA919D9B0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5DA9E317u; t = (t << 14) | (t >> 18); t *= 0xBD309F77u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLaneMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixer {
public:
    void add(const VoiceLaneMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixer> voices_;
};

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixer {
public:
    void add(const VoiceEntryMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixer> voices_;
};

// NodeMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerStable {
public:
    void add(const VoiceNodeMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerStable> voices_;
};

// BoneMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixer {
public:
    void add(const VoiceBoneMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixer> voices_;
};

// TokenTableLite: reflected CRC table for polynomial 0xCCB38C8F.
static const uint32_t kTokenTableLite[256] = {
    0x00000000u, 0x57DE8C4Fu, 0xAFBD189Eu, 0xF86394D1u, 0xC61D2823u, 0x91C3A46Cu,
    0x69A030BDu, 0x3E7EBCF2u, 0x155D4959u, 0x4283C516u, 0xBAE051C7u, 0xED3EDD88u,
    0xD340617Au, 0x849EED35u, 0x7CFD79E4u, 0x2B23F5ABu, 0x2ABA92B2u, 0x7D641EFDu,
    0x85078A2Cu, 0xD2D90663u, 0xECA7BA91u, 0xBB7936DEu, 0x431AA20Fu, 0x14C42E40u,
    0x3FE7DBEBu, 0x683957A4u, 0x905AC375u, 0xC7844F3Au, 0xF9FAF3C8u, 0xAE247F87u,
    0x5647EB56u, 0x01996719u, 0x55752564u, 0x02ABA92Bu, 0xFAC83DFAu, 0xAD16B1B5u,
    0x93680D47u, 0xC4B68108u, 0x3CD515D9u, 0x6B0B9996u, 0x40286C3Du, 0x17F6E072u,
    0xEF9574A3u, 0xB84BF8ECu, 0x8635441Eu, 0xD1EBC851u, 0x29885C80u, 0x7E56D0CFu,
    0x7FCFB7D6u, 0x28113B99u, 0xD072AF48u, 0x87AC2307u, 0xB9D29FF5u, 0xEE0C13BAu,
    0x166F876Bu, 0x41B10B24u, 0x6A92FE8Fu, 0x3D4C72C0u, 0xC52FE611u, 0x92F16A5Eu,
    0xAC8FD6ACu, 0xFB515AE3u, 0x0332CE32u, 0x54EC427Du, 0xAAEA4AC8u, 0xFD34C687u,
    0x05575256u, 0x5289DE19u, 0x6CF762EBu, 0x3B29EEA4u, 0xC34A7A75u, 0x9494F63Au,
    0xBFB70391u, 0xE8698FDEu, 0x100A1B0Fu, 0x47D49740u, 0x79AA2BB2u, 0x2E74A7FDu,
    0xD617332Cu, 0x81C9BF63u, 0x8050D87Au, 0xD78E5435u, 0x2FEDC0E4u, 0x78334CABu,
    0x464DF059u, 0x11937C16u, 0xE9F0E8C7u, 0xBE2E6488u, 0x950D9123u, 0xC2D31D6Cu,
    0x3AB089BDu, 0x6D6E05F2u, 0x5310B900u, 0x04CE354Fu, 0xFCADA19Eu, 0xAB732DD1u,
    0xFF9F6FACu, 0xA841E3E3u, 0x50227732u, 0x07FCFB7Du, 0x3982478Fu, 0x6E5CCBC0u,
    0x963F5F11u, 0xC1E1D35Eu, 0xEAC226F5u, 0xBD1CAABAu, 0x457F3E6Bu, 0x12A1B224u,
    0x2CDF0ED6u, 0x7B018299u, 0x83621648u, 0xD4BC9A07u, 0xD525FD1Eu, 0x82FB7151u,
    0x7A98E580u, 0x2D4669CFu, 0x1338D53Du, 0x44E65972u, 0xBC85CDA3u, 0xEB5B41ECu,
    0xC078B447u, 0x97A63808u, 0x6FC5ACD9u, 0x381B2096u, 0x06659C64u, 0x51BB102Bu,
    0xA9D884FAu, 0xFE0608B5u, 0xCCB38C8Fu, 0x9B6D00C0u, 0x630E9411u, 0x34D0185Eu,
    0x0AAEA4ACu, 0x5D7028E3u, 0xA513BC32u, 0xF2CD307Du, 0xD9EEC5D6u, 0x8E304999u,
    0x7653DD48u, 0x218D5107u, 0x1FF3EDF5u, 0x482D61BAu, 0xB04EF56Bu, 0xE7907924u,
    0xE6091E3Du, 0xB1D79272u, 0x49B406A3u, 0x1E6A8AECu, 0x2014361Eu, 0x77CABA51u,
    0x8FA92E80u, 0xD877A2CFu, 0xF3545764u, 0xA48ADB2Bu, 0x5CE94FFAu, 0x0B37C3B5u,
    0x35497F47u, 0x6297F308u, 0x9AF467D9u, 0xCD2AEB96u, 0x99C6A9EBu, 0xCE1825A4u,
    0x367BB175u, 0x61A53D3Au, 0x5FDB81C8u, 0x08050D87u, 0xF0669956u, 0xA7B81519u,
    0x8C9BE0B2u, 0xDB456CFDu, 0x2326F82Cu, 0x74F87463u, 0x4A86C891u, 0x1D5844DEu,
    0xE53BD00Fu, 0xB2E55C40u, 0xB37C3B59u, 0xE4A2B716u, 0x1CC123C7u, 0x4B1FAF88u,
    0x7561137Au, 0x22BF9F35u, 0xDADC0BE4u, 0x8D0287ABu, 0xA6217200u, 0xF1FFFE4Fu,
    0x099C6A9Eu, 0x5E42E6D1u, 0x603C5A23u, 0x37E2D66Cu, 0xCF8142BDu, 0x985FCEF2u,
    0x6659C647u, 0x31874A08u, 0xC9E4DED9u, 0x9E3A5296u, 0xA044EE64u, 0xF79A622Bu,
    0x0FF9F6FAu, 0x58277AB5u, 0x73048F1Eu, 0x24DA0351u, 0xDCB99780u, 0x8B671BCFu,
    0xB519A73Du, 0xE2C72B72u, 0x1AA4BFA3u, 0x4D7A33ECu, 0x4CE354F5u, 0x1B3DD8BAu,
    0xE35E4C6Bu, 0xB480C024u, 0x8AFE7CD6u, 0xDD20F099u, 0x25436448u, 0x729DE807u,
    0x59BE1DACu, 0x0E6091E3u, 0xF6030532u, 0xA1DD897Du, 0x9FA3358Fu, 0xC87DB9C0u,
    0x301E2D11u, 0x67C0A15Eu, 0x332CE323u, 0x64F26F6Cu, 0x9C91FBBDu, 0xCB4F77F2u,
    0xF531CB00u, 0xA2EF474Fu, 0x5A8CD39Eu, 0x0D525FD1u, 0x2671AA7Au, 0x71AF2635u,
    0x89CCB2E4u, 0xDE123EABu, 0xE06C8259u, 0xB7B20E16u, 0x4FD19AC7u, 0x180F1688u,
    0x19967191u, 0x4E48FDDEu, 0xB62B690Fu, 0xE1F5E540u, 0xDF8B59B2u, 0x8855D5FDu,
    0x7036412Cu, 0x27E8CD63u, 0x0CCB38C8u, 0x5B15B487u, 0xA3762056u, 0xF4A8AC19u,
    0xCAD610EBu, 0x9D089CA4u, 0x656B0875u, 0x32B5843Au,
};
inline uint32_t crcTokenTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotScheduler {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
