// include/ath/audio/channel_reader_056b.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <memory>
#include <utility>
#include <cstdint>
#include <thread>

namespace ath::audio {

static constexpr const char* kBuild_056b = "41.30-beta";

inline uint32_t hashChunkMixShared(const void* data, size_t n, uint32_t seed = 0xA7312BA9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FDC655Bu; k = (k << 11) | (k >> 21); k *= 0x78CAFE8Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x84929E31u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FDC655Bu; t = (t << 11) | (t >> 21); t *= 0x78CAFE8Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleMode : uint16_t {
    None = 0,
    Ordered = 4,
    Visible = 8,
    Pending = 3,
    Lost = 16,
    Dynamic = 5,
    Kinematic = 24,
    Active = 7,
    Sequenced = 32,
    Acked = 9,
    Faded = 20,
    Open = 44,
    Looping = 25,
    Retired = 26,
    Closed = 28,
    OneShot = 15,
    Sleeping = 64,
    Locked = 34,
    Queued = 18,
    Muted = 19,
    Draining = 21,
    Unreliable = 84,
    Duplicate = 88,
    Ducked = 46,
    Resolved = 27,
    Authoritative = 100,
    Streaming = 52,
    Awake = 29,
    Stalled = 112,
    Clean = 30,
    Reliable = 120
};
inline const char* toString(HandleMode v) {
    switch (v) {
        case HandleMode::None: return "None";
        case HandleMode::Ordered: return "Ordered";
        case HandleMode::Visible: return "Visible";
        case HandleMode::Pending: return "Pending";
        case HandleMode::Lost: return "Lost";
        case HandleMode::Dynamic: return "Dynamic";
        case HandleMode::Kinematic: return "Kinematic";
        case HandleMode::Active: return "Active";
        case HandleMode::Sequenced: return "Sequenced";
        case HandleMode::Acked: return "Acked";
        case HandleMode::Faded: return "Faded";
        case HandleMode::Open: return "Open";
        case HandleMode::Looping: return "Looping";
        case HandleMode::Retired: return "Retired";
        case HandleMode::Closed: return "Closed";
        case HandleMode::OneShot: return "OneShot";
        case HandleMode::Sleeping: return "Sleeping";
        case HandleMode::Locked: return "Locked";
        case HandleMode::Queued: return "Queued";
        case HandleMode::Muted: return "Muted";
        case HandleMode::Draining: return "Draining";
        case HandleMode::Unreliable: return "Unreliable";
        case HandleMode::Duplicate: return "Duplicate";
        case HandleMode::Ducked: return "Ducked";
        case HandleMode::Resolved: return "Resolved";
        case HandleMode::Authoritative: return "Authoritative";
        case HandleMode::Streaming: return "Streaming";
        case HandleMode::Awake: return "Awake";
        case HandleMode::Stalled: return "Stalled";
        case HandleMode::Clean: return "Clean";
        case HandleMode::Reliable: return "Reliable";
    }
    return "?";
}

// RegionMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceRegionMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixer {
public:
    void add(const VoiceRegionMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixer> voices_;
};

enum class EntryKind : uint16_t {
    Duplicate = 0,
    Retired = 1,
    Acked = 8,
    Dynamic = 6,
    Occluded = 4,
    Closed = 5,
    Ordered = 7,
    Looping = 9,
    Sensor = 16,
    Resolved = 10,
    Culled = 11,
    Visible = 22,
    Trigger = 48,
    Unreliable = 52,
    Ducked = 28,
    Kinematic = 30,
    Open = 17,
    Queued = 18,
    Muted = 19,
    Sequenced = 20,
    OneShot = 21,
    Sleeping = 84,
    Interpolated = 23,
    Awake = 92,
    Stalled = 96,
    Predicted = 25,
    Late = 26,
    None = 54,
    Draining = 29,
    Pending = 31,
    Locked = 120,
    Reliable = 32,
    Corrected = 64,
    Static = 33,
    Dirty = 34,
    Clean = 35,
    Evicted = 144
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Duplicate: return "Duplicate";
        case EntryKind::Retired: return "Retired";
        case EntryKind::Acked: return "Acked";
        case EntryKind::Dynamic: return "Dynamic";
        case EntryKind::Occluded: return "Occluded";
        case EntryKind::Closed: return "Closed";
        case EntryKind::Ordered: return "Ordered";
        case EntryKind::Looping: return "Looping";
        case EntryKind::Sensor: return "Sensor";
        case EntryKind::Resolved: return "Resolved";
        case EntryKind::Culled: return "Culled";
        case EntryKind::Visible: return "Visible";
        case EntryKind::Trigger: return "Trigger";
        case EntryKind::Unreliable: return "Unreliable";
        case EntryKind::Ducked: return "Ducked";
        case EntryKind::Kinematic: return "Kinematic";
        case EntryKind::Open: return "Open";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Sequenced: return "Sequenced";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Sleeping: return "Sleeping";
        case EntryKind::Interpolated: return "Interpolated";
        case EntryKind::Awake: return "Awake";
        case EntryKind::Stalled: return "Stalled";
        case EntryKind::Predicted: return "Predicted";
        case EntryKind::Late: return "Late";
        case EntryKind::None: return "None";
        case EntryKind::Draining: return "Draining";
        case EntryKind::Pending: return "Pending";
        case EntryKind::Locked: return "Locked";
        case EntryKind::Reliable: return "Reliable";
        case EntryKind::Corrected: return "Corrected";
        case EntryKind::Static: return "Static";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::Clean: return "Clean";
        case EntryKind::Evicted: return "Evicted";
    }
    return "?";
}

// FenceTable: reflected CRC table for polynomial 0xC8EB6211.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x75134B37u, 0xEA26966Eu, 0x9F35DD59u, 0x459BE8FFu, 0x3088A3C8u,
    0xAFBD7E91u, 0xDAAE35A6u, 0x8B37D1FEu, 0xFE249AC9u, 0x61114790u, 0x14020CA7u,
    0xCEAC3901u, 0xBBBF7236u, 0x248AAF6Fu, 0x5199E458u, 0x87B967DFu, 0xF2AA2CE8u,
    0x6D9FF1B1u, 0x188CBA86u, 0xC2228F20u, 0xB731C417u, 0x2804194Eu, 0x5D175279u,
    0x0C8EB621u, 0x799DFD16u, 0xE6A8204Fu, 0x93BB6B78u, 0x49155EDEu, 0x3C0615E9u,
    0xA333C8B0u, 0xD6208387u, 0x9EA40B9Du, 0xEBB740AAu, 0x74829DF3u, 0x0191D6C4u,
    0xDB3FE362u, 0xAE2CA855u, 0x3119750Cu, 0x440A3E3Bu, 0x1593DA63u, 0x60809154u,
    0xFFB54C0Du, 0x8AA6073Au, 0x5008329Cu, 0x251B79ABu, 0xBA2EA4F2u, 0xCF3DEFC5u,
    0x191D6C42u, 0x6C0E2775u, 0xF33BFA2Cu, 0x8628B11Bu, 0x5C8684BDu, 0x2995CF8Au,
    0xB6A012D3u, 0xC3B359E4u, 0x922ABDBCu, 0xE739F68Bu, 0x780C2BD2u, 0x0D1F60E5u,
    0xD7B15543u, 0xA2A21E74u, 0x3D97C32Du, 0x4884881Au, 0xAC9ED319u, 0xD98D982Eu,
    0x46B84577u, 0x33AB0E40u, 0xE9053BE6u, 0x9C1670D1u, 0x0323AD88u, 0x7630E6BFu,
    0x27A902E7u, 0x52BA49D0u, 0xCD8F9489u, 0xB89CDFBEu, 0x6232EA18u, 0x1721A12Fu,
    0x88147C76u, 0xFD073741u, 0x2B27B4C6u, 0x5E34FFF1u, 0xC10122A8u, 0xB412699Fu,
    0x6EBC5C39u, 0x1BAF170Eu, 0x849ACA57u, 0xF1898160u, 0xA0106538u, 0xD5032E0Fu,
    0x4A36F356u, 0x3F25B861u, 0xE58B8DC7u, 0x9098C6F0u, 0x0FAD1BA9u, 0x7ABE509Eu,
    0x323AD884u, 0x472993B3u, 0xD81C4EEAu, 0xAD0F05DDu, 0x77A1307Bu, 0x02B27B4Cu,
    0x9D87A615u, 0xE894ED22u, 0xB90D097Au, 0xCC1E424Du, 0x532B9F14u, 0x2638D423u,
    0xFC96E185u, 0x8985AAB2u, 0x16B077EBu, 0x63A33CDCu, 0xB583BF5Bu, 0xC090F46Cu,
    0x5FA52935u, 0x2AB66202u, 0xF01857A4u, 0x850B1C93u, 0x1A3EC1CAu, 0x6F2D8AFDu,
    0x3EB46EA5u, 0x4BA72592u, 0xD492F8CBu, 0xA181B3FCu, 0x7B2F865Au, 0x0E3CCD6Du,
    0x91091034u, 0xE41A5B03u, 0xC8EB6211u, 0xBDF82926u, 0x22CDF47Fu, 0x57DEBF48u,
    0x8D708AEEu, 0xF863C1D9u, 0x67561C80u, 0x124557B7u, 0x43DCB3EFu, 0x36CFF8D8u,
    0xA9FA2581u, 0xDCE96EB6u, 0x06475B10u, 0x73541027u, 0xEC61CD7Eu, 0x99728649u,
    0x4F5205CEu, 0x3A414EF9u, 0xA57493A0u, 0xD067D897u, 0x0AC9ED31u, 0x7FDAA606u,
    0xE0EF7B5Fu, 0x95FC3068u, 0xC465D430u, 0xB1769F07u, 0x2E43425Eu, 0x5B500969u,
    0x81FE3CCFu, 0xF4ED77F8u, 0x6BD8AAA1u, 0x1ECBE196u, 0x564F698Cu, 0x235C22BBu,
    0xBC69FFE2u, 0xC97AB4D5u, 0x13D48173u, 0x66C7CA44u, 0xF9F2171Du, 0x8CE15C2Au,
    0xDD78B872u, 0xA86BF345u, 0x375E2E1Cu, 0x424D652Bu, 0x98E3508Du, 0xEDF01BBAu,
    0x72C5C6E3u, 0x07D68DD4u, 0xD1F60E53u, 0xA4E54564u, 0x3BD0983Du, 0x4EC3D30Au,
    0x946DE6ACu, 0xE17EAD9Bu, 0x7E4B70C2u, 0x0B583BF5u, 0x5AC1DFADu, 0x2FD2949Au,
    0xB0E749C3u, 0xC5F402F4u, 0x1F5A3752u, 0x6A497C65u, 0xF57CA13Cu, 0x806FEA0Bu,
    0x6475B108u, 0x1166FA3Fu, 0x8E532766u, 0xFB406C51u, 0x21EE59F7u, 0x54FD12C0u,
    0xCBC8CF99u, 0xBEDB84AEu, 0xEF4260F6u, 0x9A512BC1u, 0x0564F698u, 0x7077BDAFu,
    0xAAD98809u, 0xDFCAC33Eu, 0x40FF1E67u, 0x35EC5550u, 0xE3CCD6D7u, 0x96DF9DE0u,
    0x09EA40B9u, 0x7CF90B8Eu, 0xA6573E28u, 0xD344751Fu, 0x4C71A846u, 0x3962E371u,
    0x68FB0729u, 0x1DE84C1Eu, 0x82DD9147u, 0xF7CEDA70u, 0x2D60EFD6u, 0x5873A4E1u,
    0xC74679B8u, 0xB255328Fu, 0xFAD1BA95u, 0x8FC2F1A2u, 0x10F72CFBu, 0x65E467CCu,
    0xBF4A526Au, 0xCA59195Du, 0x556CC404u, 0x207F8F33u, 0x71E66B6Bu, 0x04F5205Cu,
    0x9BC0FD05u, 0xEED3B632u, 0x347D8394u, 0x416EC8A3u, 0xDE5B15FAu, 0xAB485ECDu,
    0x7D68DD4Au, 0x087B967Du, 0x974E4B24u, 0xE25D0013u, 0x38F335B5u, 0x4DE07E82u,
    0xD2D5A3DBu, 0xA7C6E8ECu, 0xF65F0CB4u, 0x834C4783u, 0x1C799ADAu, 0x696AD1EDu,
    0xB3C4E44Bu, 0xC6D7AF7Cu, 0x59E27225u, 0x2CF13912u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// HandleMixerPacked: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerPacked {
public:
    void add(const VoiceHandleMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerPacked> voices_;
};

// SpanTableSparse: reflected CRC table for polynomial 0x761EEE45.
static const uint32_t kSpanTableSparse[256] = {
    0x00000000u, 0x0C476CDFu, 0x188ED9BEu, 0x14C9B561u, 0x311DB37Cu, 0x3D5ADFA3u,
    0x29936AC2u, 0x25D4061Du, 0x623B66F8u, 0x6E7C0A27u, 0x7AB5BF46u, 0x76F2D399u,
    0x5326D584u, 0x5F61B95Bu, 0x4BA80C3Au, 0x47EF60E5u, 0x284B117Bu, 0x240C7DA4u,
    0x30C5C8C5u, 0x3C82A41Au, 0x1956A207u, 0x1511CED8u, 0x01D87BB9u, 0x0D9F1766u,
    0x4A707783u, 0x46371B5Cu, 0x52FEAE3Du, 0x5EB9C2E2u, 0x7B6DC4FFu, 0x772AA820u,
    0x63E31D41u, 0x6FA4719Eu, 0x509622F6u, 0x5CD14E29u, 0x4818FB48u, 0x445F9797u,
    0x618B918Au, 0x6DCCFD55u, 0x79054834u, 0x754224EBu, 0x32AD440Eu, 0x3EEA28D1u,
    0x2A239DB0u, 0x2664F16Fu, 0x03B0F772u, 0x0FF79BADu, 0x1B3E2ECCu, 0x17794213u,
    0x78DD338Du, 0x749A5F52u, 0x6053EA33u, 0x6C1486ECu, 0x49C080F1u, 0x4587EC2Eu,
    0x514E594Fu, 0x5D093590u, 0x1AE65575u, 0x16A139AAu, 0x02688CCBu, 0x0E2FE014u,
    0x2BFBE609u, 0x27BC8AD6u, 0x33753FB7u, 0x3F325368u, 0x4D119967u, 0x4156F5B8u,
    0x559F40D9u, 0x59D82C06u, 0x7C0C2A1Bu, 0x704B46C4u, 0x6482F3A5u, 0x68C59F7Au,
    0x2F2AFF9Fu, 0x236D9340u, 0x37A42621u, 0x3BE34AFEu, 0x1E374CE3u, 0x1270203Cu,
    0x06B9955Du, 0x0AFEF982u, 0x655A881Cu, 0x691DE4C3u, 0x7DD451A2u, 0x71933D7Du,
    0x54473B60u, 0x580057BFu, 0x4CC9E2DEu, 0x408E8E01u, 0x0761EEE4u, 0x0B26823Bu,
    0x1FEF375Au, 0x13A85B85u, 0x367C5D98u, 0x3A3B3147u, 0x2EF28426u, 0x22B5E8F9u,
    0x1D87BB91u, 0x11C0D74Eu, 0x0509622Fu, 0x094E0EF0u, 0x2C9A08EDu, 0x20DD6432u,
    0x3414D153u, 0x3853BD8Cu, 0x7FBCDD69u, 0x73FBB1B6u, 0x673204D7u, 0x6B756808u,
    0x4EA16E15u, 0x42E602CAu, 0x562FB7ABu, 0x5A68DB74u, 0x35CCAAEAu, 0x398BC635u,
    0x2D427354u, 0x21051F8Bu, 0x04D11996u, 0x08967549u, 0x1C5FC028u, 0x1018ACF7u,
    0x57F7CC12u, 0x5BB0A0CDu, 0x4F7915ACu, 0x433E7973u, 0x66EA7F6Eu, 0x6AAD13B1u,
    0x7E64A6D0u, 0x7223CA0Fu, 0x761EEE45u, 0x7A59829Au, 0x6E9037FBu, 0x62D75B24u,
    0x47035D39u, 0x4B4431E6u, 0x5F8D8487u, 0x53CAE858u, 0x142588BDu, 0x1862E462u,
    0x0CAB5103u, 0x00EC3DDCu, 0x25383BC1u, 0x297F571Eu, 0x3DB6E27Fu, 0x31F18EA0u,
    0x5E55FF3Eu, 0x521293E1u, 0x46DB2680u, 0x4A9C4A5Fu, 0x6F484C42u, 0x630F209Du,
    0x77C695FCu, 0x7B81F923u, 0x3C6E99C6u, 0x3029F519u, 0x24E04078u, 0x28A72CA7u,
    0x0D732ABAu, 0x01344665u, 0x15FDF304u, 0x19BA9FDBu, 0x2688CCB3u, 0x2ACFA06Cu,
    0x3E06150Du, 0x324179D2u, 0x17957FCFu, 0x1BD21310u, 0x0F1BA671u, 0x035CCAAEu,
    0x44B3AA4Bu, 0x48F4C694u, 0x5C3D73F5u, 0x507A1F2Au, 0x75AE1937u, 0x79E975E8u,
    0x6D20C089u, 0x6167AC56u, 0x0EC3DDC8u, 0x0284B117u, 0x164D0476u, 0x1A0A68A9u,
    0x3FDE6EB4u, 0x3399026Bu, 0x2750B70Au, 0x2B17DBD5u, 0x6CF8BB30u, 0x60BFD7EFu,
    0x7476628Eu, 0x78310E51u, 0x5DE5084Cu, 0x51A26493u, 0x456BD1F2u, 0x492CBD2Du,
    0x3B0F7722u, 0x37481BFDu, 0x2381AE9Cu, 0x2FC6C243u, 0x0A12C45Eu, 0x0655A881u,
    0x129C1DE0u, 0x1EDB713Fu, 0x593411DAu, 0x55737D05u, 0x41BAC864u, 0x4DFDA4BBu,
    0x6829A2A6u, 0x646ECE79u, 0x70A77B18u, 0x7CE017C7u, 0x13446659u, 0x1F030A86u,
    0x0BCABFE7u, 0x078DD338u, 0x2259D525u, 0x2E1EB9FAu, 0x3AD70C9Bu, 0x36906044u,
    0x717F00A1u, 0x7D386C7Eu, 0x69F1D91Fu, 0x65B6B5C0u, 0x4062B3DDu, 0x4C25DF02u,
    0x58EC6A63u, 0x54AB06BCu, 0x6B9955D4u, 0x67DE390Bu, 0x73178C6Au, 0x7F50E0B5u,
    0x5A84E6A8u, 0x56C38A77u, 0x420A3F16u, 0x4E4D53C9u, 0x09A2332Cu, 0x05E55FF3u,
    0x112CEA92u, 0x1D6B864Du, 0x38BF8050u, 0x34F8EC8Fu, 0x203159EEu, 0x2C763531u,
    0x43D244AFu, 0x4F952870u, 0x5B5C9D11u, 0x571BF1CEu, 0x72CFF7D3u, 0x7E889B0Cu,
    0x6A412E6Du, 0x660642B2u, 0x21E92257u, 0x2DAE4E88u, 0x3967FBE9u, 0x35209736u,
    0x10F4912Bu, 0x1CB3FDF4u, 0x087A4895u, 0x043D244Au,
};
inline uint32_t crcSpanTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
