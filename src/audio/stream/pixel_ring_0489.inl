// src/audio/stream/pixel_ring_0489.inl
// ath engine 41.30-beta -- audio/stream
#include <vector>
#include <utility>
#include <array>
#include <string>
#include <cstdint>
#include <mutex>
#include <functional>
#include <new>
#include <atomic>
#include "ath/ui/handle_writer_04df.h"

namespace ath::audio {

static constexpr const char* kBuild_0489 = "41.30-beta";

// HandleMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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

// EpochTable: reflected CRC table for polynomial 0x435DA389.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x542E3186u, 0x2EE7241Fu, 0x7AC91599u, 0x5DCE483Eu, 0x09E079B8u,
    0x73296C21u, 0x27075DA7u, 0x3D27D76Fu, 0x6909E6E9u, 0x13C0F370u, 0x47EEC2F6u,
    0x60E99F51u, 0x34C7AED7u, 0x4E0EBB4Eu, 0x1A208AC8u, 0x7A4FAEDEu, 0x2E619F58u,
    0x54A88AC1u, 0x0086BB47u, 0x2781E6E0u, 0x73AFD766u, 0x0966C2FFu, 0x5D48F379u,
    0x476879B1u, 0x13464837u, 0x698F5DAEu, 0x3DA16C28u, 0x1AA6318Fu, 0x4E880009u,
    0x34411590u, 0x606F2416u, 0x72241AAFu, 0x260A2B29u, 0x5CC33EB0u, 0x08ED0F36u,
    0x2FEA5291u, 0x7BC46317u, 0x010D768Eu, 0x55234708u, 0x4F03CDC0u, 0x1B2DFC46u,
    0x61E4E9DFu, 0x35CAD859u, 0x12CD85FEu, 0x46E3B478u, 0x3C2AA1E1u, 0x68049067u,
    0x086BB471u, 0x5C4585F7u, 0x268C906Eu, 0x72A2A1E8u, 0x55A5FC4Fu, 0x018BCDC9u,
    0x7B42D850u, 0x2F6CE9D6u, 0x354C631Eu, 0x61625298u, 0x1BAB4701u, 0x4F857687u,
    0x68822B20u, 0x3CAC1AA6u, 0x46650F3Fu, 0x124B3EB9u, 0x62F3724Du, 0x36DD43CBu,
    0x4C145652u, 0x183A67D4u, 0x3F3D3A73u, 0x6B130BF5u, 0x11DA1E6Cu, 0x45F42FEAu,
    0x5FD4A522u, 0x0BFA94A4u, 0x7133813Du, 0x251DB0BBu, 0x021AED1Cu, 0x5634DC9Au,
    0x2CFDC903u, 0x78D3F885u, 0x18BCDC93u, 0x4C92ED15u, 0x365BF88Cu, 0x6275C90Au,
    0x457294ADu, 0x115CA52Bu, 0x6B95B0B2u, 0x3FBB8134u, 0x259B0BFCu, 0x71B53A7Au,
    0x0B7C2FE3u, 0x5F521E65u, 0x785543C2u, 0x2C7B7244u, 0x56B267DDu, 0x029C565Bu,
    0x10D768E2u, 0x44F95964u, 0x3E304CFDu, 0x6A1E7D7Bu, 0x4D1920DCu, 0x1937115Au,
    0x63FE04C3u, 0x37D03545u, 0x2DF0BF8Du, 0x79DE8E0Bu, 0x03179B92u, 0x5739AA14u,
    0x703EF7B3u, 0x2410C635u, 0x5ED9D3ACu, 0x0AF7E22Au, 0x6A98C63Cu, 0x3EB6F7BAu,
    0x447FE223u, 0x1051D3A5u, 0x37568E02u, 0x6378BF84u, 0x19B1AA1Du, 0x4D9F9B9Bu,
    0x57BF1153u, 0x039120D5u, 0x7958354Cu, 0x2D7604CAu, 0x0A71596Du, 0x5E5F68EBu,
    0x24967D72u, 0x70B84CF4u, 0x435DA389u, 0x1773920Fu, 0x6DBA8796u, 0x3994B610u,
    0x1E93EBB7u, 0x4ABDDA31u, 0x3074CFA8u, 0x645AFE2Eu, 0x7E7A74E6u, 0x2A544560u,
    0x509D50F9u, 0x04B3617Fu, 0x23B43CD8u, 0x779A0D5Eu, 0x0D5318C7u, 0x597D2941u,
    0x39120D57u, 0x6D3C3CD1u, 0x17F52948u, 0x43DB18CEu, 0x64DC4569u, 0x30F274EFu,
    0x4A3B6176u, 0x1E1550F0u, 0x0435DA38u, 0x501BEBBEu, 0x2AD2FE27u, 0x7EFCCFA1u,
    0x59FB9206u, 0x0DD5A380u, 0x771CB619u, 0x2332879Fu, 0x3179B926u, 0x655788A0u,
    0x1F9E9D39u, 0x4BB0ACBFu, 0x6CB7F118u, 0x3899C09Eu, 0x4250D507u, 0x167EE481u,
    0x0C5E6E49u, 0x58705FCFu, 0x22B94A56u, 0x76977BD0u, 0x51902677u, 0x05BE17F1u,
    0x7F770268u, 0x2B5933EEu, 0x4B3617F8u, 0x1F18267Eu, 0x65D133E7u, 0x31FF0261u,
    0x16F85FC6u, 0x42D66E40u, 0x381F7BD9u, 0x6C314A5Fu, 0x7611C097u, 0x223FF111u,
    0x58F6E488u, 0x0CD8D50Eu, 0x2BDF88A9u, 0x7FF1B92Fu, 0x0538ACB6u, 0x51169D30u,
    0x21AED1C4u, 0x7580E042u, 0x0F49F5DBu, 0x5B67C45Du, 0x7C6099FAu, 0x284EA87Cu,
    0x5287BDE5u, 0x06A98C63u, 0x1C8906ABu, 0x48A7372Du, 0x326E22B4u, 0x66401332u,
    0x41474E95u, 0x15697F13u, 0x6FA06A8Au, 0x3B8E5B0Cu, 0x5BE17F1Au, 0x0FCF4E9Cu,
    0x75065B05u, 0x21286A83u, 0x062F3724u, 0x520106A2u, 0x28C8133Bu, 0x7CE622BDu,
    0x66C6A875u, 0x32E899F3u, 0x48218C6Au, 0x1C0FBDECu, 0x3B08E04Bu, 0x6F26D1CDu,
    0x15EFC454u, 0x41C1F5D2u, 0x538ACB6Bu, 0x07A4FAEDu, 0x7D6DEF74u, 0x2943DEF2u,
    0x0E448355u, 0x5A6AB2D3u, 0x20A3A74Au, 0x748D96CCu, 0x6EAD1C04u, 0x3A832D82u,
    0x404A381Bu, 0x1464099Du, 0x3363543Au, 0x674D65BCu, 0x1D847025u, 0x49AA41A3u,
    0x29C565B5u, 0x7DEB5433u, 0x072241AAu, 0x530C702Cu, 0x740B2D8Bu, 0x20251C0Du,
    0x5AEC0994u, 0x0EC23812u, 0x14E2B2DAu, 0x40CC835Cu, 0x3A0596C5u, 0x6E2BA743u,
    0x492CFAE4u, 0x1D02CB62u, 0x67CBDEFBu, 0x33E5EF7Du,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTable: reflected CRC table for polynomial 0xDD3F0CA7.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x40B926C5u, 0x81724D8Au, 0xC1CB6B4Fu, 0xB89A825Bu, 0xF823A49Eu,
    0x39E8CFD1u, 0x7951E914u, 0xCB4B1DF9u, 0x8BF23B3Cu, 0x4A395073u, 0x0A8076B6u,
    0x73D19FA2u, 0x3368B967u, 0xF2A3D228u, 0xB21AF4EDu, 0x2CE822BDu, 0x6C510478u,
    0xAD9A6F37u, 0xED2349F2u, 0x9472A0E6u, 0xD4CB8623u, 0x1500ED6Cu, 0x55B9CBA9u,
    0xE7A33F44u, 0xA71A1981u, 0x66D172CEu, 0x2668540Bu, 0x5F39BD1Fu, 0x1F809BDAu,
    0xDE4BF095u, 0x9EF2D650u, 0x59D0457Au, 0x196963BFu, 0xD8A208F0u, 0x981B2E35u,
    0xE14AC721u, 0xA1F3E1E4u, 0x60388AABu, 0x2081AC6Eu, 0x929B5883u, 0xD2227E46u,
    0x13E91509u, 0x535033CCu, 0x2A01DAD8u, 0x6AB8FC1Du, 0xAB739752u, 0xEBCAB197u,
    0x753867C7u, 0x35814102u, 0xF44A2A4Du, 0xB4F30C88u, 0xCDA2E59Cu, 0x8D1BC359u,
    0x4CD0A816u, 0x0C698ED3u, 0xBE737A3Eu, 0xFECA5CFBu, 0x3F0137B4u, 0x7FB81171u,
    0x06E9F865u, 0x4650DEA0u, 0x879BB5EFu, 0xC722932Au, 0xB3A08AF4u, 0xF319AC31u,
    0x32D2C77Eu, 0x726BE1BBu, 0x0B3A08AFu, 0x4B832E6Au, 0x8A484525u, 0xCAF163E0u,
    0x78EB970Du, 0x3852B1C8u, 0xF999DA87u, 0xB920FC42u, 0xC0711556u, 0x80C83393u,
    0x410358DCu, 0x01BA7E19u, 0x9F48A849u, 0xDFF18E8Cu, 0x1E3AE5C3u, 0x5E83C306u,
    0x27D22A12u, 0x676B0CD7u, 0xA6A06798u, 0xE619415Du, 0x5403B5B0u, 0x14BA9375u,
    0xD571F83Au, 0x95C8DEFFu, 0xEC9937EBu, 0xAC20112Eu, 0x6DEB7A61u, 0x2D525CA4u,
    0xEA70CF8Eu, 0xAAC9E94Bu, 0x6B028204u, 0x2BBBA4C1u, 0x52EA4DD5u, 0x12536B10u,
    0xD398005Fu, 0x9321269Au, 0x213BD277u, 0x6182F4B2u, 0xA0499FFDu, 0xE0F0B938u,
    0x99A1502Cu, 0xD91876E9u, 0x18D31DA6u, 0x586A3B63u, 0xC698ED33u, 0x8621CBF6u,
    0x47EAA0B9u, 0x0753867Cu, 0x7E026F68u, 0x3EBB49ADu, 0xFF7022E2u, 0xBFC90427u,
    0x0DD3F0CAu, 0x4D6AD60Fu, 0x8CA1BD40u, 0xCC189B85u, 0xB5497291u, 0xF5F05454u,
    0x343B3F1Bu, 0x748219DEu, 0xDD3F0CA7u, 0x9D862A62u, 0x5C4D412Du, 0x1CF467E8u,
    0x65A58EFCu, 0x251CA839u, 0xE4D7C376u, 0xA46EE5B3u, 0x1674115Eu, 0x56CD379Bu,
    0x97065CD4u, 0xD7BF7A11u, 0xAEEE9305u, 0xEE57B5C0u, 0x2F9CDE8Fu, 0x6F25F84Au,
    0xF1D72E1Au, 0xB16E08DFu, 0x70A56390u, 0x301C4555u, 0x494DAC41u, 0x09F48A84u,
    0xC83FE1CBu, 0x8886C70Eu, 0x3A9C33E3u, 0x7A251526u, 0xBBEE7E69u, 0xFB5758ACu,
    0x8206B1B8u, 0xC2BF977Du, 0x0374FC32u, 0x43CDDAF7u, 0x84EF49DDu, 0xC4566F18u,
    0x059D0457u, 0x45242292u, 0x3C75CB86u, 0x7CCCED43u, 0xBD07860Cu, 0xFDBEA0C9u,
    0x4FA45424u, 0x0F1D72E1u, 0xCED619AEu, 0x8E6F3F6Bu, 0xF73ED67Fu, 0xB787F0BAu,
    0x764C9BF5u, 0x36F5BD30u, 0xA8076B60u, 0xE8BE4DA5u, 0x297526EAu, 0x69CC002Fu,
    0x109DE93Bu, 0x5024CFFEu, 0x91EFA4B1u, 0xD1568274u, 0x634C7699u, 0x23F5505Cu,
    0xE23E3B13u, 0xA2871DD6u, 0xDBD6F4C2u, 0x9B6FD207u, 0x5AA4B948u, 0x1A1D9F8Du,
    0x6E9F8653u, 0x2E26A096u, 0xEFEDCBD9u, 0xAF54ED1Cu, 0xD6050408u, 0x96BC22CDu,
    0x57774982u, 0x17CE6F47u, 0xA5D49BAAu, 0xE56DBD6Fu, 0x24A6D620u, 0x641FF0E5u,
    0x1D4E19F1u, 0x5DF73F34u, 0x9C3C547Bu, 0xDC8572BEu, 0x4277A4EEu, 0x02CE822Bu,
    0xC305E964u, 0x83BCCFA1u, 0xFAED26B5u, 0xBA540070u, 0x7B9F6B3Fu, 0x3B264DFAu,
    0x893CB917u, 0xC9859FD2u, 0x084EF49Du, 0x48F7D258u, 0x31A63B4Cu, 0x711F1D89u,
    0xB0D476C6u, 0xF06D5003u, 0x374FC329u, 0x77F6E5ECu, 0xB63D8EA3u, 0xF684A866u,
    0x8FD54172u, 0xCF6C67B7u, 0x0EA70CF8u, 0x4E1E2A3Du, 0xFC04DED0u, 0xBCBDF815u,
    0x7D76935Au, 0x3DCFB59Fu, 0x449E5C8Bu, 0x04277A4Eu, 0xC5EC1101u, 0x855537C4u,
    0x1BA7E194u, 0x5B1EC751u, 0x9AD5AC1Eu, 0xDA6C8ADBu, 0xA33D63CFu, 0xE384450Au,
    0x224F2E45u, 0x62F60880u, 0xD0ECFC6Du, 0x9055DAA8u, 0x519EB1E7u, 0x11279722u,
    0x68767E36u, 0x28CF58F3u, 0xE90433BCu, 0xA9BD1579u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchMixerFast: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBatchMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixerFast {
public:
    void add(const VoiceBatchMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixerFast> voices_;
};

// AnchorMixerMt: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerMt {
public:
    void add(const VoiceAnchorMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerMt> voices_;
};

// AnchorMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// EntryMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixerSparse {
public:
    void add(const VoiceEntryMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixerSparse> voices_;
};

// AnchorTablePacked: reflected CRC table for polynomial 0x51CF109F.
static const uint32_t kAnchorTablePacked[256] = {
    0x00000000u, 0x78CC3AB3u, 0x52065459u, 0x2ACA6EEAu, 0x0792898Du, 0x7F5EB33Eu,
    0x5594DDD4u, 0x2D58E767u, 0x0F25131Au, 0x77E929A9u, 0x5D234743u, 0x25EF7DF0u,
    0x08B79A97u, 0x707BA024u, 0x5AB1CECEu, 0x227DF47Du, 0x1E4A2634u, 0x66861C87u,
    0x4C4C726Du, 0x348048DEu, 0x19D8AFB9u, 0x6114950Au, 0x4BDEFBE0u, 0x3312C153u,
    0x116F352Eu, 0x69A30F9Du, 0x43696177u, 0x3BA55BC4u, 0x16FDBCA3u, 0x6E318610u,
    0x44FBE8FAu, 0x3C37D249u, 0x3C944C68u, 0x445876DBu, 0x6E921831u, 0x165E2282u,
    0x3B06C5E5u, 0x43CAFF56u, 0x690091BCu, 0x11CCAB0Fu, 0x33B15F72u, 0x4B7D65C1u,
    0x61B70B2Bu, 0x197B3198u, 0x3423D6FFu, 0x4CEFEC4Cu, 0x662582A6u, 0x1EE9B815u,
    0x22DE6A5Cu, 0x5A1250EFu, 0x70D83E05u, 0x081404B6u, 0x254CE3D1u, 0x5D80D962u,
    0x774AB788u, 0x0F868D3Bu, 0x2DFB7946u, 0x553743F5u, 0x7FFD2D1Fu, 0x073117ACu,
    0x2A69F0CBu, 0x52A5CA78u, 0x786FA492u, 0x00A39E21u, 0x792898D0u, 0x01E4A263u,
    0x2B2ECC89u, 0x53E2F63Au, 0x7EBA115Du, 0x06762BEEu, 0x2CBC4504u, 0x54707FB7u,
    0x760D8BCAu, 0x0EC1B179u, 0x240BDF93u, 0x5CC7E520u, 0x719F0247u, 0x095338F4u,
    0x2399561Eu, 0x5B556CADu, 0x6762BEE4u, 0x1FAE8457u, 0x3564EABDu, 0x4DA8D00Eu,
    0x60F03769u, 0x183C0DDAu, 0x32F66330u, 0x4A3A5983u, 0x6847ADFEu, 0x108B974Du,
    0x3A41F9A7u, 0x428DC314u, 0x6FD52473u, 0x17191EC0u, 0x3DD3702Au, 0x451F4A99u,
    0x45BCD4B8u, 0x3D70EE0Bu, 0x17BA80E1u, 0x6F76BA52u, 0x422E5D35u, 0x3AE26786u,
    0x1028096Cu, 0x68E433DFu, 0x4A99C7A2u, 0x3255FD11u, 0x189F93FBu, 0x6053A948u,
    0x4D0B4E2Fu, 0x35C7749Cu, 0x1F0D1A76u, 0x67C120C5u, 0x5BF6F28Cu, 0x233AC83Fu,
    0x09F0A6D5u, 0x713C9C66u, 0x5C647B01u, 0x24A841B2u, 0x0E622F58u, 0x76AE15EBu,
    0x54D3E196u, 0x2C1FDB25u, 0x06D5B5CFu, 0x7E198F7Cu, 0x5341681Bu, 0x2B8D52A8u,
    0x01473C42u, 0x798B06F1u, 0x51CF109Fu, 0x29032A2Cu, 0x03C944C6u, 0x7B057E75u,
    0x565D9912u, 0x2E91A3A1u, 0x045BCD4Bu, 0x7C97F7F8u, 0x5EEA0385u, 0x26263936u,
    0x0CEC57DCu, 0x74206D6Fu, 0x59788A08u, 0x21B4B0BBu, 0x0B7EDE51u, 0x73B2E4E2u,
    0x4F8536ABu, 0x37490C18u, 0x1D8362F2u, 0x654F5841u, 0x4817BF26u, 0x30DB8595u,
    0x1A11EB7Fu, 0x62DDD1CCu, 0x40A025B1u, 0x386C1F02u, 0x12A671E8u, 0x6A6A4B5Bu,
    0x4732AC3Cu, 0x3FFE968Fu, 0x1534F865u, 0x6DF8C2D6u, 0x6D5B5CF7u, 0x15976644u,
    0x3F5D08AEu, 0x4791321Du, 0x6AC9D57Au, 0x1205EFC9u, 0x38CF8123u, 0x4003BB90u,
    0x627E4FEDu, 0x1AB2755Eu, 0x30781BB4u, 0x48B42107u, 0x65ECC660u, 0x1D20FCD3u,
    0x37EA9239u, 0x4F26A88Au, 0x73117AC3u, 0x0BDD4070u, 0x21172E9Au, 0x59DB1429u,
    0x7483F34Eu, 0x0C4FC9FDu, 0x2685A717u, 0x5E499DA4u, 0x7C3469D9u, 0x04F8536Au,
    0x2E323D80u, 0x56FE0733u, 0x7BA6E054u, 0x036ADAE7u, 0x29A0B40Du, 0x516C8EBEu,
    0x28E7884Fu, 0x502BB2FCu, 0x7AE1DC16u, 0x022DE6A5u, 0x2F7501C2u, 0x57B93B71u,
    0x7D73559Bu, 0x05BF6F28u, 0x27C29B55u, 0x5F0EA1E6u, 0x75C4CF0Cu, 0x0D08F5BFu,
    0x205012D8u, 0x589C286Bu, 0x72564681u, 0x0A9A7C32u, 0x36ADAE7Bu, 0x4E6194C8u,
    0x64ABFA22u, 0x1C67C091u, 0x313F27F6u, 0x49F31D45u, 0x633973AFu, 0x1BF5491Cu,
    0x3988BD61u, 0x414487D2u, 0x6B8EE938u, 0x1342D38Bu, 0x3E1A34ECu, 0x46D60E5Fu,
    0x6C1C60B5u, 0x14D05A06u, 0x1473C427u, 0x6CBFFE94u, 0x4675907Eu, 0x3EB9AACDu,
    0x13E14DAAu, 0x6B2D7719u, 0x41E719F3u, 0x392B2340u, 0x1B56D73Du, 0x639AED8Eu,
    0x49508364u, 0x319CB9D7u, 0x1CC45EB0u, 0x64086403u, 0x4EC20AE9u, 0x360E305Au,
    0x0A39E213u, 0x72F5D8A0u, 0x583FB64Au, 0x20F38CF9u, 0x0DAB6B9Eu, 0x7567512Du,
    0x5FAD3FC7u, 0x27610574u, 0x051CF109u, 0x7DD0CBBAu, 0x571AA550u, 0x2FD69FE3u,
    0x028E7884u, 0x7A424237u, 0x50882CDDu, 0x2844166Eu,
};
inline uint32_t crcAnchorTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketTableSparse: reflected CRC table for polynomial 0xA29AA7ED.
static const uint32_t kPacketTableSparse[256] = {
    0x00000000u, 0x06DB8AEFu, 0x0DB715DEu, 0x0B6C9F31u, 0x1B6E2BBCu, 0x1DB5A153u,
    0x16D93E62u, 0x1002B48Du, 0x36DC5778u, 0x3007DD97u, 0x3B6B42A6u, 0x3DB0C849u,
    0x2DB27CC4u, 0x2B69F62Bu, 0x2005691Au, 0x26DEE3F5u, 0x6DB8AEF0u, 0x6B63241Fu,
    0x600FBB2Eu, 0x66D431C1u, 0x76D6854Cu, 0x700D0FA3u, 0x7B619092u, 0x7DBA1A7Du,
    0x5B64F988u, 0x5DBF7367u, 0x56D3EC56u, 0x500866B9u, 0x400AD234u, 0x46D158DBu,
    0x4DBDC7EAu, 0x4B664D05u, 0xDB715DE0u, 0xDDAAD70Fu, 0xD6C6483Eu, 0xD01DC2D1u,
    0xC01F765Cu, 0xC6C4FCB3u, 0xCDA86382u, 0xCB73E96Du, 0xEDAD0A98u, 0xEB768077u,
    0xE01A1F46u, 0xE6C195A9u, 0xF6C32124u, 0xF018ABCBu, 0xFB7434FAu, 0xFDAFBE15u,
    0xB6C9F310u, 0xB01279FFu, 0xBB7EE6CEu, 0xBDA56C21u, 0xADA7D8ACu, 0xAB7C5243u,
    0xA010CD72u, 0xA6CB479Du, 0x8015A468u, 0x86CE2E87u, 0x8DA2B1B6u, 0x8B793B59u,
    0x9B7B8FD4u, 0x9DA0053Bu, 0x96CC9A0Au, 0x901710E5u, 0xF3D7F41Bu, 0xF50C7EF4u,
    0xFE60E1C5u, 0xF8BB6B2Au, 0xE8B9DFA7u, 0xEE625548u, 0xE50ECA79u, 0xE3D54096u,
    0xC50BA363u, 0xC3D0298Cu, 0xC8BCB6BDu, 0xCE673C52u, 0xDE6588DFu, 0xD8BE0230u,
    0xD3D29D01u, 0xD50917EEu, 0x9E6F5AEBu, 0x98B4D004u, 0x93D84F35u, 0x9503C5DAu,
    0x85017157u, 0x83DAFBB8u, 0x88B66489u, 0x8E6DEE66u, 0xA8B30D93u, 0xAE68877Cu,
    0xA504184Du, 0xA3DF92A2u, 0xB3DD262Fu, 0xB506ACC0u, 0xBE6A33F1u, 0xB8B1B91Eu,
    0x28A6A9FBu, 0x2E7D2314u, 0x2511BC25u, 0x23CA36CAu, 0x33C88247u, 0x351308A8u,
    0x3E7F9799u, 0x38A41D76u, 0x1E7AFE83u, 0x18A1746Cu, 0x13CDEB5Du, 0x151661B2u,
    0x0514D53Fu, 0x03CF5FD0u, 0x08A3C0E1u, 0x0E784A0Eu, 0x451E070Bu, 0x43C58DE4u,
    0x48A912D5u, 0x4E72983Au, 0x5E702CB7u, 0x58ABA658u, 0x53C73969u, 0x551CB386u,
    0x73C25073u, 0x7519DA9Cu, 0x7E7545ADu, 0x78AECF42u, 0x68AC7BCFu, 0x6E77F120u,
    0x651B6E11u, 0x63C0E4FEu, 0xA29AA7EDu, 0xA4412D02u, 0xAF2DB233u, 0xA9F638DCu,
    0xB9F48C51u, 0xBF2F06BEu, 0xB443998Fu, 0xB2981360u, 0x9446F095u, 0x929D7A7Au,
    0x99F1E54Bu, 0x9F2A6FA4u, 0x8F28DB29u, 0x89F351C6u, 0x829FCEF7u, 0x84444418u,
    0xCF22091Du, 0xC9F983F2u, 0xC2951CC3u, 0xC44E962Cu, 0xD44C22A1u, 0xD297A84Eu,
    0xD9FB377Fu, 0xDF20BD90u, 0xF9FE5E65u, 0xFF25D48Au, 0xF4494BBBu, 0xF292C154u,
    0xE29075D9u, 0xE44BFF36u, 0xEF276007u, 0xE9FCEAE8u, 0x79EBFA0Du, 0x7F3070E2u,
    0x745CEFD3u, 0x7287653Cu, 0x6285D1B1u, 0x645E5B5Eu, 0x6F32C46Fu, 0x69E94E80u,
    0x4F37AD75u, 0x49EC279Au, 0x4280B8ABu, 0x445B3244u, 0x545986C9u, 0x52820C26u,
    0x59EE9317u, 0x5F3519F8u, 0x145354FDu, 0x1288DE12u, 0x19E44123u, 0x1F3FCBCCu,
    0x0F3D7F41u, 0x09E6F5AEu, 0x028A6A9Fu, 0x0451E070u, 0x228F0385u, 0x2454896Au,
    0x2F38165Bu, 0x29E39CB4u, 0x39E12839u, 0x3F3AA2D6u, 0x34563DE7u, 0x328DB708u,
    0x514D53F6u, 0x5796D919u, 0x5CFA4628u, 0x5A21CCC7u, 0x4A23784Au, 0x4CF8F2A5u,
    0x47946D94u, 0x414FE77Bu, 0x6791048Eu, 0x614A8E61u, 0x6A261150u, 0x6CFD9BBFu,
    0x7CFF2F32u, 0x7A24A5DDu, 0x71483AECu, 0x7793B003u, 0x3CF5FD06u, 0x3A2E77E9u,
    0x3142E8D8u, 0x37996237u, 0x279BD6BAu, 0x21405C55u, 0x2A2CC364u, 0x2CF7498Bu,
    0x0A29AA7Eu, 0x0CF22091u, 0x079EBFA0u, 0x0145354Fu, 0x114781C2u, 0x179C0B2Du,
    0x1CF0941Cu, 0x1A2B1EF3u, 0x8A3C0E16u, 0x8CE784F9u, 0x878B1BC8u, 0x81509127u,
    0x915225AAu, 0x9789AF45u, 0x9CE53074u, 0x9A3EBA9Bu, 0xBCE0596Eu, 0xBA3BD381u,
    0xB1574CB0u, 0xB78CC65Fu, 0xA78E72D2u, 0xA155F83Du, 0xAA39670Cu, 0xACE2EDE3u,
    0xE784A0E6u, 0xE15F2A09u, 0xEA33B538u, 0xECE83FD7u, 0xFCEA8B5Au, 0xFA3101B5u,
    0xF15D9E84u, 0xF786146Bu, 0xD158F79Eu, 0xD7837D71u, 0xDCEFE240u, 0xDA3468AFu,
    0xCA36DC22u, 0xCCED56CDu, 0xC781C9FCu, 0xC15A4313u,
};
inline uint32_t crcPacketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
