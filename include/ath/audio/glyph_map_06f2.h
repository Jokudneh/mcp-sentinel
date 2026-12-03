// include/ath/audio/glyph_map_06f2.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <new>
#include <array>
#include <string>
#include <vector>
#include <cstring>
#include "ath/core/cell_set_046d.h"

namespace ath::audio {

static constexpr const char* kBuild_06f2 = "41.30-beta";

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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixer> voices_;
};

// ReplicaTable: reflected CRC table for polynomial 0x89686651.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0xD31BEDB1u, 0xB4E717C1u, 0x67FCFA70u, 0x7B1EE321u, 0xA8050E90u,
    0xCFF9F4E0u, 0x1CE21951u, 0xF63DC642u, 0x25262BF3u, 0x42DAD183u, 0x91C13C32u,
    0x8D232563u, 0x5E38C8D2u, 0x39C432A2u, 0xEADFDF13u, 0xFEAB4027u, 0x2DB0AD96u,
    0x4A4C57E6u, 0x9957BA57u, 0x85B5A306u, 0x56AE4EB7u, 0x3152B4C7u, 0xE2495976u,
    0x08968665u, 0xDB8D6BD4u, 0xBC7191A4u, 0x6F6A7C15u, 0x73886544u, 0xA09388F5u,
    0xC76F7285u, 0x14749F34u, 0xEF864CEDu, 0x3C9DA15Cu, 0x5B615B2Cu, 0x887AB69Du,
    0x9498AFCCu, 0x4783427Du, 0x207FB80Du, 0xF36455BCu, 0x19BB8AAFu, 0xCAA0671Eu,
    0xAD5C9D6Eu, 0x7E4770DFu, 0x62A5698Eu, 0xB1BE843Fu, 0xD6427E4Fu, 0x055993FEu,
    0x112D0CCAu, 0xC236E17Bu, 0xA5CA1B0Bu, 0x76D1F6BAu, 0x6A33EFEBu, 0xB928025Au,
    0xDED4F82Au, 0x0DCF159Bu, 0xE710CA88u, 0x340B2739u, 0x53F7DD49u, 0x80EC30F8u,
    0x9C0E29A9u, 0x4F15C418u, 0x28E93E68u, 0xFBF2D3D9u, 0xCDDC5579u, 0x1EC7B8C8u,
    0x793B42B8u, 0xAA20AF09u, 0xB6C2B658u, 0x65D95BE9u, 0x0225A199u, 0xD13E4C28u,
    0x3BE1933Bu, 0xE8FA7E8Au, 0x8F0684FAu, 0x5C1D694Bu, 0x40FF701Au, 0x93E49DABu,
    0xF41867DBu, 0x27038A6Au, 0x3377155Eu, 0xE06CF8EFu, 0x8790029Fu, 0x548BEF2Eu,
    0x4869F67Fu, 0x9B721BCEu, 0xFC8EE1BEu, 0x2F950C0Fu, 0xC54AD31Cu, 0x16513EADu,
    0x71ADC4DDu, 0xA2B6296Cu, 0xBE54303Du, 0x6D4FDD8Cu, 0x0AB327FCu, 0xD9A8CA4Du,
    0x225A1994u, 0xF141F425u, 0x96BD0E55u, 0x45A6E3E4u, 0x5944FAB5u, 0x8A5F1704u,
    0xEDA3ED74u, 0x3EB800C5u, 0xD467DFD6u, 0x077C3267u, 0x6080C817u, 0xB39B25A6u,
    0xAF793CF7u, 0x7C62D146u, 0x1B9E2B36u, 0xC885C687u, 0xDCF159B3u, 0x0FEAB402u,
    0x68164E72u, 0xBB0DA3C3u, 0xA7EFBA92u, 0x74F45723u, 0x1308AD53u, 0xC01340E2u,
    0x2ACC9FF1u, 0xF9D77240u, 0x9E2B8830u, 0x4D306581u, 0x51D27CD0u, 0x82C99161u,
    0xE5356B11u, 0x362E86A0u, 0x89686651u, 0x5A738BE0u, 0x3D8F7190u, 0xEE949C21u,
    0xF2768570u, 0x216D68C1u, 0x469192B1u, 0x958A7F00u, 0x7F55A013u, 0xAC4E4DA2u,
    0xCBB2B7D2u, 0x18A95A63u, 0x044B4332u, 0xD750AE83u, 0xB0AC54F3u, 0x63B7B942u,
    0x77C32676u, 0xA4D8CBC7u, 0xC32431B7u, 0x103FDC06u, 0x0CDDC557u, 0xDFC628E6u,
    0xB83AD296u, 0x6B213F27u, 0x81FEE034u, 0x52E50D85u, 0x3519F7F5u, 0xE6021A44u,
    0xFAE00315u, 0x29FBEEA4u, 0x4E0714D4u, 0x9D1CF965u, 0x66EE2ABCu, 0xB5F5C70Du,
    0xD2093D7Du, 0x0112D0CCu, 0x1DF0C99Du, 0xCEEB242Cu, 0xA917DE5Cu, 0x7A0C33EDu,
    0x90D3ECFEu, 0x43C8014Fu, 0x2434FB3Fu, 0xF72F168Eu, 0xEBCD0FDFu, 0x38D6E26Eu,
    0x5F2A181Eu, 0x8C31F5AFu, 0x98456A9Bu, 0x4B5E872Au, 0x2CA27D5Au, 0xFFB990EBu,
    0xE35B89BAu, 0x3040640Bu, 0x57BC9E7Bu, 0x84A773CAu, 0x6E78ACD9u, 0xBD634168u,
    0xDA9FBB18u, 0x098456A9u, 0x15664FF8u, 0xC67DA249u, 0xA1815839u, 0x729AB588u,
    0x44B43328u, 0x97AFDE99u, 0xF05324E9u, 0x2348C958u, 0x3FAAD009u, 0xECB13DB8u,
    0x8B4DC7C8u, 0x58562A79u, 0xB289F56Au, 0x619218DBu, 0x066EE2ABu, 0xD5750F1Au,
    0xC997164Bu, 0x1A8CFBFAu, 0x7D70018Au, 0xAE6BEC3Bu, 0xBA1F730Fu, 0x69049EBEu,
    0x0EF864CEu, 0xDDE3897Fu, 0xC101902Eu, 0x121A7D9Fu, 0x75E687EFu, 0xA6FD6A5Eu,
    0x4C22B54Du, 0x9F3958FCu, 0xF8C5A28Cu, 0x2BDE4F3Du, 0x373C566Cu, 0xE427BBDDu,
    0x83DB41ADu, 0x50C0AC1Cu, 0xAB327FC5u, 0x78299274u, 0x1FD56804u, 0xCCCE85B5u,
    0xD02C9CE4u, 0x03377155u, 0x64CB8B25u, 0xB7D06694u, 0x5D0FB987u, 0x8E145436u,
    0xE9E8AE46u, 0x3AF343F7u, 0x26115AA6u, 0xF50AB717u, 0x92F64D67u, 0x41EDA0D6u,
    0x55993FE2u, 0x8682D253u, 0xE17E2823u, 0x3265C592u, 0x2E87DCC3u, 0xFD9C3172u,
    0x9A60CB02u, 0x497B26B3u, 0xA3A4F9A0u, 0x70BF1411u, 0x1743EE61u, 0xC45803D0u,
    0xD8BA1A81u, 0x0BA1F730u, 0x6C5D0D40u, 0xBF46E0F1u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceIslandMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixer {
public:
    void add(const VoiceIslandMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixer> voices_;
};

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// ShardTable: reflected CRC table for polynomial 0xFEC74939.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x757F79F0u, 0xEAFEF3E0u, 0x9F818A10u, 0x287375B3u, 0x5D0C0C43u,
    0xC28D8653u, 0xB7F2FFA3u, 0x50E6EB66u, 0x25999296u, 0xBA181886u, 0xCF676176u,
    0x78959ED5u, 0x0DEAE725u, 0x926B6D35u, 0xE71414C5u, 0xA1CDD6CCu, 0xD4B2AF3Cu,
    0x4B33252Cu, 0x3E4C5CDCu, 0x89BEA37Fu, 0xFCC1DA8Fu, 0x6340509Fu, 0x163F296Fu,
    0xF12B3DAAu, 0x8454445Au, 0x1BD5CE4Au, 0x6EAAB7BAu, 0xD9584819u, 0xAC2731E9u,
    0x33A6BBF9u, 0x46D9C209u, 0xBE153FEBu, 0xCB6A461Bu, 0x54EBCC0Bu, 0x2194B5FBu,
    0x96664A58u, 0xE31933A8u, 0x7C98B9B8u, 0x09E7C048u, 0xEEF3D48Du, 0x9B8CAD7Du,
    0x040D276Du, 0x71725E9Du, 0xC680A13Eu, 0xB3FFD8CEu, 0x2C7E52DEu, 0x59012B2Eu,
    0x1FD8E927u, 0x6AA790D7u, 0xF5261AC7u, 0x80596337u, 0x37AB9C94u, 0x42D4E564u,
    0xDD556F74u, 0xA82A1684u, 0x4F3E0241u, 0x3A417BB1u, 0xA5C0F1A1u, 0xD0BF8851u,
    0x674D77F2u, 0x12320E02u, 0x8DB38412u, 0xF8CCFDE2u, 0x81A4EDA5u, 0xF4DB9455u,
    0x6B5A1E45u, 0x1E2567B5u, 0xA9D79816u, 0xDCA8E1E6u, 0x43296BF6u, 0x36561206u,
    0xD14206C3u, 0xA43D7F33u, 0x3BBCF523u, 0x4EC38CD3u, 0xF9317370u, 0x8C4E0A80u,
    0x13CF8090u, 0x66B0F960u, 0x20693B69u, 0x55164299u, 0xCA97C889u, 0xBFE8B179u,
    0x081A4EDAu, 0x7D65372Au, 0xE2E4BD3Au, 0x979BC4CAu, 0x708FD00Fu, 0x05F0A9FFu,
    0x9A7123EFu, 0xEF0E5A1Fu, 0x58FCA5BCu, 0x2D83DC4Cu, 0xB202565Cu, 0xC77D2FACu,
    0x3FB1D24Eu, 0x4ACEABBEu, 0xD54F21AEu, 0xA030585Eu, 0x17C2A7FDu, 0x62BDDE0Du,
    0xFD3C541Du, 0x88432DEDu, 0x6F573928u, 0x1A2840D8u, 0x85A9CAC8u, 0xF0D6B338u,
    0x47244C9Bu, 0x325B356Bu, 0xADDABF7Bu, 0xD8A5C68Bu, 0x9E7C0482u, 0xEB037D72u,
    0x7482F762u, 0x01FD8E92u, 0xB60F7131u, 0xC37008C1u, 0x5CF182D1u, 0x298EFB21u,
    0xCE9AEFE4u, 0xBBE59614u, 0x24641C04u, 0x511B65F4u, 0xE6E99A57u, 0x9396E3A7u,
    0x0C1769B7u, 0x79681047u, 0xFEC74939u, 0x8BB830C9u, 0x1439BAD9u, 0x6146C329u,
    0xD6B43C8Au, 0xA3CB457Au, 0x3C4ACF6Au, 0x4935B69Au, 0xAE21A25Fu, 0xDB5EDBAFu,
    0x44DF51BFu, 0x31A0284Fu, 0x8652D7ECu, 0xF32DAE1Cu, 0x6CAC240Cu, 0x19D35DFCu,
    0x5F0A9FF5u, 0x2A75E605u, 0xB5F46C15u, 0xC08B15E5u, 0x7779EA46u, 0x020693B6u,
    0x9D8719A6u, 0xE8F86056u, 0x0FEC7493u, 0x7A930D63u, 0xE5128773u, 0x906DFE83u,
    0x279F0120u, 0x52E078D0u, 0xCD61F2C0u, 0xB81E8B30u, 0x40D276D2u, 0x35AD0F22u,
    0xAA2C8532u, 0xDF53FCC2u, 0x68A10361u, 0x1DDE7A91u, 0x825FF081u, 0xF7208971u,
    0x10349DB4u, 0x654BE444u, 0xFACA6E54u, 0x8FB517A4u, 0x3847E807u, 0x4D3891F7u,
    0xD2B91BE7u, 0xA7C66217u, 0xE11FA01Eu, 0x9460D9EEu, 0x0BE153FEu, 0x7E9E2A0Eu,
    0xC96CD5ADu, 0xBC13AC5Du, 0x2392264Du, 0x56ED5FBDu, 0xB1F94B78u, 0xC4863288u,
    0x5B07B898u, 0x2E78C168u, 0x998A3ECBu, 0xECF5473Bu, 0x7374CD2Bu, 0x060BB4DBu,
    0x7F63A49Cu, 0x0A1CDD6Cu, 0x959D577Cu, 0xE0E22E8Cu, 0x5710D12Fu, 0x226FA8DFu,
    0xBDEE22CFu, 0xC8915B3Fu, 0x2F854FFAu, 0x5AFA360Au, 0xC57BBC1Au, 0xB004C5EAu,
    0x07F63A49u, 0x728943B9u, 0xED08C9A9u, 0x9877B059u, 0xDEAE7250u, 0xABD10BA0u,
    0x345081B0u, 0x412FF840u, 0xF6DD07E3u, 0x83A27E13u, 0x1C23F403u, 0x695C8DF3u,
    0x8E489936u, 0xFB37E0C6u, 0x64B66AD6u, 0x11C91326u, 0xA63BEC85u, 0xD3449575u,
    0x4CC51F65u, 0x39BA6695u, 0xC1769B77u, 0xB409E287u, 0x2B886897u, 0x5EF71167u,
    0xE905EEC4u, 0x9C7A9734u, 0x03FB1D24u, 0x768464D4u, 0x91907011u, 0xE4EF09E1u,
    0x7B6E83F1u, 0x0E11FA01u, 0xB9E305A2u, 0xCC9C7C52u, 0x531DF642u, 0x26628FB2u,
    0x60BB4DBBu, 0x15C4344Bu, 0x8A45BE5Bu, 0xFF3AC7ABu, 0x48C83808u, 0x3DB741F8u,
    0xA236CBE8u, 0xD749B218u, 0x305DA6DDu, 0x4522DF2Du, 0xDAA3553Du, 0xAFDC2CCDu,
    0x182ED36Eu, 0x6D51AA9Eu, 0xF2D0208Eu, 0x87AF597Eu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class PacketKind : uint16_t {
    Predicted = 0,
    Dirty = 1,
    Authoritative = 2,
    Shared = 3,
    Trigger = 8,
    Sequenced = 5,
    Stalled = 12,
    Faded = 7,
    Active = 9,
    Ordered = 18,
    Closed = 10,
    Muted = 22,
    Occluded = 13,
    Open = 52,
    Ducked = 28,
    Interpolated = 60,
    Evicted = 16,
    Unique = 68,
    Clean = 19,
    OneShot = 20,
    Retired = 21,
    Culled = 23,
    None = 88,
    Idle = 92,
    Draining = 96,
    Locked = 100,
    Corrected = 26,
    Kinematic = 27
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Predicted: return "Predicted";
        case PacketKind::Dirty: return "Dirty";
        case PacketKind::Authoritative: return "Authoritative";
        case PacketKind::Shared: return "Shared";
        case PacketKind::Trigger: return "Trigger";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Stalled: return "Stalled";
        case PacketKind::Faded: return "Faded";
        case PacketKind::Active: return "Active";
        case PacketKind::Ordered: return "Ordered";
        case PacketKind::Closed: return "Closed";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Occluded: return "Occluded";
        case PacketKind::Open: return "Open";
        case PacketKind::Ducked: return "Ducked";
        case PacketKind::Interpolated: return "Interpolated";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Unique: return "Unique";
        case PacketKind::Clean: return "Clean";
        case PacketKind::OneShot: return "OneShot";
        case PacketKind::Retired: return "Retired";
        case PacketKind::Culled: return "Culled";
        case PacketKind::None: return "None";
        case PacketKind::Idle: return "Idle";
        case PacketKind::Draining: return "Draining";
        case PacketKind::Locked: return "Locked";
        case PacketKind::Corrected: return "Corrected";
        case PacketKind::Kinematic: return "Kinematic";
    }
    return "?";
}

// FenceMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixer {
public:
    void add(const VoiceFenceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixer> voices_;
};

// ReplicaTableStable: reflected CRC table for polynomial 0x70FE2C85.
static const uint32_t kReplicaTableStable[256] = {
    0x00000000u, 0x7C441C9Au, 0x1974603Fu, 0x65307CA5u, 0x32E8C07Eu, 0x4EACDCE4u,
    0x2B9CA041u, 0x57D8BCDBu, 0x65D180FCu, 0x19959C66u, 0x7CA5E0C3u, 0x00E1FC59u,
    0x57394082u, 0x2B7D5C18u, 0x4E4D20BDu, 0x32093C27u, 0x2A5F58F3u, 0x561B4469u,
    0x332B38CCu, 0x4F6F2456u, 0x18B7988Du, 0x64F38417u, 0x01C3F8B2u, 0x7D87E428u,
    0x4F8ED80Fu, 0x33CAC495u, 0x56FAB830u, 0x2ABEA4AAu, 0x7D661871u, 0x012204EBu,
    0x6412784Eu, 0x185664D4u, 0x54BEB1E6u, 0x28FAAD7Cu, 0x4DCAD1D9u, 0x318ECD43u,
    0x66567198u, 0x1A126D02u, 0x7F2211A7u, 0x03660D3Du, 0x316F311Au, 0x4D2B2D80u,
    0x281B5125u, 0x545F4DBFu, 0x0387F164u, 0x7FC3EDFEu, 0x1AF3915Bu, 0x66B78DC1u,
    0x7EE1E915u, 0x02A5F58Fu, 0x6795892Au, 0x1BD195B0u, 0x4C09296Bu, 0x304D35F1u,
    0x557D4954u, 0x293955CEu, 0x1B3069E9u, 0x67747573u, 0x024409D6u, 0x7E00154Cu,
    0x29D8A997u, 0x559CB50Du, 0x30ACC9A8u, 0x4CE8D532u, 0x48813AC7u, 0x34C5265Du,
    0x51F55AF8u, 0x2DB14662u, 0x7A69FAB9u, 0x062DE623u, 0x631D9A86u, 0x1F59861Cu,
    0x2D50BA3Bu, 0x5114A6A1u, 0x3424DA04u, 0x4860C69Eu, 0x1FB87A45u, 0x63FC66DFu,
    0x06CC1A7Au, 0x7A8806E0u, 0x62DE6234u, 0x1E9A7EAEu, 0x7BAA020Bu, 0x07EE1E91u,
    0x5036A24Au, 0x2C72BED0u, 0x4942C275u, 0x3506DEEFu, 0x070FE2C8u, 0x7B4BFE52u,
    0x1E7B82F7u, 0x623F9E6Du, 0x35E722B6u, 0x49A33E2Cu, 0x2C934289u, 0x50D75E13u,
    0x1C3F8B21u, 0x607B97BBu, 0x054BEB1Eu, 0x790FF784u, 0x2ED74B5Fu, 0x529357C5u,
    0x37A32B60u, 0x4BE737FAu, 0x79EE0BDDu, 0x05AA1747u, 0x609A6BE2u, 0x1CDE7778u,
    0x4B06CBA3u, 0x3742D739u, 0x5272AB9Cu, 0x2E36B706u, 0x3660D3D2u, 0x4A24CF48u,
    0x2F14B3EDu, 0x5350AF77u, 0x048813ACu, 0x78CC0F36u, 0x1DFC7393u, 0x61B86F09u,
    0x53B1532Eu, 0x2FF54FB4u, 0x4AC53311u, 0x36812F8Bu, 0x61599350u, 0x1D1D8FCAu,
    0x782DF36Fu, 0x0469EFF5u, 0x70FE2C85u, 0x0CBA301Fu, 0x698A4CBAu, 0x15CE5020u,
    0x4216ECFBu, 0x3E52F061u, 0x5B628CC4u, 0x2726905Eu, 0x152FAC79u, 0x696BB0E3u,
    0x0C5BCC46u, 0x701FD0DCu, 0x27C76C07u, 0x5B83709Du, 0x3EB30C38u, 0x42F710A2u,
    0x5AA17476u, 0x26E568ECu, 0x43D51449u, 0x3F9108D3u, 0x6849B408u, 0x140DA892u,
    0x713DD437u, 0x0D79C8ADu, 0x3F70F48Au, 0x4334E810u, 0x260494B5u, 0x5A40882Fu,
    0x0D9834F4u, 0x71DC286Eu, 0x14EC54CBu, 0x68A84851u, 0x24409D63u, 0x580481F9u,
    0x3D34FD5Cu, 0x4170E1C6u, 0x16A85D1Du, 0x6AEC4187u, 0x0FDC3D22u, 0x739821B8u,
    0x41911D9Fu, 0x3DD50105u, 0x58E57DA0u, 0x24A1613Au, 0x7379DDE1u, 0x0F3DC17Bu,
    0x6A0DBDDEu, 0x1649A144u, 0x0E1FC590u, 0x725BD90Au, 0x176BA5AFu, 0x6B2FB935u,
    0x3CF705EEu, 0x40B31974u, 0x258365D1u, 0x59C7794Bu, 0x6BCE456Cu, 0x178A59F6u,
    0x72BA2553u, 0x0EFE39C9u, 0x59268512u, 0x25629988u, 0x4052E52Du, 0x3C16F9B7u,
    0x387F1642u, 0x443B0AD8u, 0x210B767Du, 0x5D4F6AE7u, 0x0A97D63Cu, 0x76D3CAA6u,
    0x13E3B603u, 0x6FA7AA99u, 0x5DAE96BEu, 0x21EA8A24u, 0x44DAF681u, 0x389EEA1Bu,
    0x6F4656C0u, 0x13024A5Au, 0x763236FFu, 0x0A762A65u, 0x12204EB1u, 0x6E64522Bu,
    0x0B542E8Eu, 0x77103214u, 0x20C88ECFu, 0x5C8C9255u, 0x39BCEEF0u, 0x45F8F26Au,
    0x77F1CE4Du, 0x0BB5D2D7u, 0x6E85AE72u, 0x12C1B2E8u, 0x45190E33u, 0x395D12A9u,
    0x5C6D6E0Cu, 0x20297296u, 0x6CC1A7A4u, 0x1085BB3Eu, 0x75B5C79Bu, 0x09F1DB01u,
    0x5E2967DAu, 0x226D7B40u, 0x475D07E5u, 0x3B191B7Fu, 0x09102758u, 0x75543BC2u,
    0x10644767u, 0x6C205BFDu, 0x3BF8E726u, 0x47BCFBBCu, 0x228C8719u, 0x5EC89B83u,
    0x469EFF57u, 0x3ADAE3CDu, 0x5FEA9F68u, 0x23AE83F2u, 0x74763F29u, 0x083223B3u,
    0x6D025F16u, 0x1146438Cu, 0x234F7FABu, 0x5F0B6331u, 0x3A3B1F94u, 0x467F030Eu,
    0x11A7BFD5u, 0x6DE3A34Fu, 0x08D3DFEAu, 0x7497C370u,
};
inline uint32_t crcReplicaTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionAllocatorPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class RegionAllocatorPacked {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactTableSparse: reflected CRC table for polynomial 0xBD6F3EBB.
static const uint32_t kContactTableSparse[256] = {
    0x00000000u, 0x79B5C19Fu, 0xF36B833Eu, 0x8ADE42A1u, 0x9C097B0Bu, 0xE5BCBA94u,
    0x6F62F835u, 0x16D739AAu, 0x42CC8B61u, 0x3B794AFEu, 0xB1A7085Fu, 0xC812C9C0u,
    0xDEC5F06Au, 0xA77031F5u, 0x2DAE7354u, 0x541BB2CBu, 0x859916C2u, 0xFC2CD75Du,
    0x76F295FCu, 0x0F475463u, 0x19906DC9u, 0x6025AC56u, 0xEAFBEEF7u, 0x934E2F68u,
    0xC7559DA3u, 0xBEE05C3Cu, 0x343E1E9Du, 0x4D8BDF02u, 0x5B5CE6A8u, 0x22E92737u,
    0xA8376596u, 0xD182A409u, 0x71EC50F3u, 0x0859916Cu, 0x8287D3CDu, 0xFB321252u,
    0xEDE52BF8u, 0x9450EA67u, 0x1E8EA8C6u, 0x673B6959u, 0x3320DB92u, 0x4A951A0Du,
    0xC04B58ACu, 0xB9FE9933u, 0xAF29A099u, 0xD69C6106u, 0x5C4223A7u, 0x25F7E238u,
    0xF4754631u, 0x8DC087AEu, 0x071EC50Fu, 0x7EAB0490u, 0x687C3D3Au, 0x11C9FCA5u,
    0x9B17BE04u, 0xE2A27F9Bu, 0xB6B9CD50u, 0xCF0C0CCFu, 0x45D24E6Eu, 0x3C678FF1u,
    0x2AB0B65Bu, 0x530577C4u, 0xD9DB3565u, 0xA06EF4FAu, 0xE3D8A1E6u, 0x9A6D6079u,
    0x10B322D8u, 0x6906E347u, 0x7FD1DAEDu, 0x06641B72u, 0x8CBA59D3u, 0xF50F984Cu,
    0xA1142A87u, 0xD8A1EB18u, 0x527FA9B9u, 0x2BCA6826u, 0x3D1D518Cu, 0x44A89013u,
    0xCE76D2B2u, 0xB7C3132Du, 0x6641B724u, 0x1FF476BBu, 0x952A341Au, 0xEC9FF585u,
    0xFA48CC2Fu, 0x83FD0DB0u, 0x09234F11u, 0x70968E8Eu, 0x248D3C45u, 0x5D38FDDAu,
    0xD7E6BF7Bu, 0xAE537EE4u, 0xB884474Eu, 0xC13186D1u, 0x4BEFC470u, 0x325A05EFu,
    0x9234F115u, 0xEB81308Au, 0x615F722Bu, 0x18EAB3B4u, 0x0E3D8A1Eu, 0x77884B81u,
    0xFD560920u, 0x84E3C8BFu, 0xD0F87A74u, 0xA94DBBEBu, 0x2393F94Au, 0x5A2638D5u,
    0x4CF1017Fu, 0x3544C0E0u, 0xBF9A8241u, 0xC62F43DEu, 0x17ADE7D7u, 0x6E182648u,
    0xE4C664E9u, 0x9D73A576u, 0x8BA49CDCu, 0xF2115D43u, 0x78CF1FE2u, 0x017ADE7Du,
    0x55616CB6u, 0x2CD4AD29u, 0xA60AEF88u, 0xDFBF2E17u, 0xC96817BDu, 0xB0DDD622u,
    0x3A039483u, 0x43B6551Cu, 0xBD6F3EBBu, 0xC4DAFF24u, 0x4E04BD85u, 0x37B17C1Au,
    0x216645B0u, 0x58D3842Fu, 0xD20DC68Eu, 0xABB80711u, 0xFFA3B5DAu, 0x86167445u,
    0x0CC836E4u, 0x757DF77Bu, 0x63AACED1u, 0x1A1F0F4Eu, 0x90C14DEFu, 0xE9748C70u,
    0x38F62879u, 0x4143E9E6u, 0xCB9DAB47u, 0xB2286AD8u, 0xA4FF5372u, 0xDD4A92EDu,
    0x5794D04Cu, 0x2E2111D3u, 0x7A3AA318u, 0x038F6287u, 0x89512026u, 0xF0E4E1B9u,
    0xE633D813u, 0x9F86198Cu, 0x15585B2Du, 0x6CED9AB2u, 0xCC836E48u, 0xB536AFD7u,
    0x3FE8ED76u, 0x465D2CE9u, 0x508A1543u, 0x293FD4DCu, 0xA3E1967Du, 0xDA5457E2u,
    0x8E4FE529u, 0xF7FA24B6u, 0x7D246617u, 0x0491A788u, 0x12469E22u, 0x6BF35FBDu,
    0xE12D1D1Cu, 0x9898DC83u, 0x491A788Au, 0x30AFB915u, 0xBA71FBB4u, 0xC3C43A2Bu,
    0xD5130381u, 0xACA6C21Eu, 0x267880BFu, 0x5FCD4120u, 0x0BD6F3EBu, 0x72633274u,
    0xF8BD70D5u, 0x8108B14Au, 0x97DF88E0u, 0xEE6A497Fu, 0x64B40BDEu, 0x1D01CA41u,
    0x5EB79F5Du, 0x27025EC2u, 0xADDC1C63u, 0xD469DDFCu, 0xC2BEE456u, 0xBB0B25C9u,
    0x31D56768u, 0x4860A6F7u, 0x1C7B143Cu, 0x65CED5A3u, 0xEF109702u, 0x96A5569Du,
    0x80726F37u, 0xF9C7AEA8u, 0x7319EC09u, 0x0AAC2D96u, 0xDB2E899Fu, 0xA29B4800u,
    0x28450AA1u, 0x51F0CB3Eu, 0x4727F294u, 0x3E92330Bu, 0xB44C71AAu, 0xCDF9B035u,
    0x99E202FEu, 0xE057C361u, 0x6A8981C0u, 0x133C405Fu, 0x05EB79F5u, 0x7C5EB86Au,
    0xF680FACBu, 0x8F353B54u, 0x2F5BCFAEu, 0x56EE0E31u, 0xDC304C90u, 0xA5858D0Fu,
    0xB352B4A5u, 0xCAE7753Au, 0x4039379Bu, 0x398CF604u, 0x6D9744CFu, 0x14228550u,
    0x9EFCC7F1u, 0xE749066Eu, 0xF19E3FC4u, 0x882BFE5Bu, 0x02F5BCFAu, 0x7B407D65u,
    0xAAC2D96Cu, 0xD37718F3u, 0x59A95A52u, 0x201C9BCDu, 0x36CBA267u, 0x4F7E63F8u,
    0xC5A02159u, 0xBC15E0C6u, 0xE80E520Du, 0x91BB9392u, 0x1B65D133u, 0x62D010ACu,
    0x74072906u, 0x0DB2E899u, 0x876CAA38u, 0xFED96BA7u,
};
inline uint32_t crcContactTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
