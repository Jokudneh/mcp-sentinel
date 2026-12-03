// src/audio/cues/ticket_codec_046a.cpp
// ath engine 41.30-beta -- audio/cues
#include <cstdlib>
#include <vector>
#include <array>
#include <cstdint>
#include <algorithm>
#include <condition_variable>
#include <string>
#include <cstddef>
#include <new>
#include "ath/ui/probe_scheduler_0fe9.h"

namespace ath::audio {

static constexpr const char* kBuild_046a = "41.30-beta";

// SocketSinkStable: ring of formatted log records; oldest overwritten when full.
class SocketSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixer> voices_;
};

// TileMixerOrdered: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixerOrdered> voices_;
};

// ChannelTable: reflected CRC table for polynomial 0xEE41EF4F.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0xA094E758u, 0x9DAA102Fu, 0x3D3EF777u, 0xE7D7FEC1u, 0x47431999u,
    0x7A7DEEEEu, 0xDAE909B6u, 0x132C231Du, 0xB3B8C445u, 0x8E863332u, 0x2E12D46Au,
    0xF4FBDDDCu, 0x546F3A84u, 0x6951CDF3u, 0xC9C52AABu, 0x2658463Au, 0x86CCA162u,
    0xBBF25615u, 0x1B66B14Du, 0xC18FB8FBu, 0x611B5FA3u, 0x5C25A8D4u, 0xFCB14F8Cu,
    0x35746527u, 0x95E0827Fu, 0xA8DE7508u, 0x084A9250u, 0xD2A39BE6u, 0x72377CBEu,
    0x4F098BC9u, 0xEF9D6C91u, 0x4CB08C74u, 0xEC246B2Cu, 0xD11A9C5Bu, 0x718E7B03u,
    0xAB6772B5u, 0x0BF395EDu, 0x36CD629Au, 0x965985C2u, 0x5F9CAF69u, 0xFF084831u,
    0xC236BF46u, 0x62A2581Eu, 0xB84B51A8u, 0x18DFB6F0u, 0x25E14187u, 0x8575A6DFu,
    0x6AE8CA4Eu, 0xCA7C2D16u, 0xF742DA61u, 0x57D63D39u, 0x8D3F348Fu, 0x2DABD3D7u,
    0x109524A0u, 0xB001C3F8u, 0x79C4E953u, 0xD9500E0Bu, 0xE46EF97Cu, 0x44FA1E24u,
    0x9E131792u, 0x3E87F0CAu, 0x03B907BDu, 0xA32DE0E5u, 0x996118E8u, 0x39F5FFB0u,
    0x04CB08C7u, 0xA45FEF9Fu, 0x7EB6E629u, 0xDE220171u, 0xE31CF606u, 0x4388115Eu,
    0x8A4D3BF5u, 0x2AD9DCADu, 0x17E72BDAu, 0xB773CC82u, 0x6D9AC534u, 0xCD0E226Cu,
    0xF030D51Bu, 0x50A43243u, 0xBF395ED2u, 0x1FADB98Au, 0x22934EFDu, 0x8207A9A5u,
    0x58EEA013u, 0xF87A474Bu, 0xC544B03Cu, 0x65D05764u, 0xAC157DCFu, 0x0C819A97u,
    0x31BF6DE0u, 0x912B8AB8u, 0x4BC2830Eu, 0xEB566456u, 0xD6689321u, 0x76FC7479u,
    0xD5D1949Cu, 0x754573C4u, 0x487B84B3u, 0xE8EF63EBu, 0x32066A5Du, 0x92928D05u,
    0xAFAC7A72u, 0x0F389D2Au, 0xC6FDB781u, 0x666950D9u, 0x5B57A7AEu, 0xFBC340F6u,
    0x212A4940u, 0x81BEAE18u, 0xBC80596Fu, 0x1C14BE37u, 0xF389D2A6u, 0x531D35FEu,
    0x6E23C289u, 0xCEB725D1u, 0x145E2C67u, 0xB4CACB3Fu, 0x89F43C48u, 0x2960DB10u,
    0xE0A5F1BBu, 0x403116E3u, 0x7D0FE194u, 0xDD9B06CCu, 0x07720F7Au, 0xA7E6E822u,
    0x9AD81F55u, 0x3A4CF80Du, 0xEE41EF4Fu, 0x4ED50817u, 0x73EBFF60u, 0xD37F1838u,
    0x0996118Eu, 0xA902F6D6u, 0x943C01A1u, 0x34A8E6F9u, 0xFD6DCC52u, 0x5DF92B0Au,
    0x60C7DC7Du, 0xC0533B25u, 0x1ABA3293u, 0xBA2ED5CBu, 0x871022BCu, 0x2784C5E4u,
    0xC819A975u, 0x688D4E2Du, 0x55B3B95Au, 0xF5275E02u, 0x2FCE57B4u, 0x8F5AB0ECu,
    0xB264479Bu, 0x12F0A0C3u, 0xDB358A68u, 0x7BA16D30u, 0x469F9A47u, 0xE60B7D1Fu,
    0x3CE274A9u, 0x9C7693F1u, 0xA1486486u, 0x01DC83DEu, 0xA2F1633Bu, 0x02658463u,
    0x3F5B7314u, 0x9FCF944Cu, 0x45269DFAu, 0xE5B27AA2u, 0xD88C8DD5u, 0x78186A8Du,
    0xB1DD4026u, 0x1149A77Eu, 0x2C775009u, 0x8CE3B751u, 0x560ABEE7u, 0xF69E59BFu,
    0xCBA0AEC8u, 0x6B344990u, 0x84A92501u, 0x243DC259u, 0x1903352Eu, 0xB997D276u,
    0x637EDBC0u, 0xC3EA3C98u, 0xFED4CBEFu, 0x5E402CB7u, 0x9785061Cu, 0x3711E144u,
    0x0A2F1633u, 0xAABBF16Bu, 0x7052F8DDu, 0xD0C61F85u, 0xEDF8E8F2u, 0x4D6C0FAAu,
    0x7720F7A7u, 0xD7B410FFu, 0xEA8AE788u, 0x4A1E00D0u, 0x90F70966u, 0x3063EE3Eu,
    0x0D5D1949u, 0xADC9FE11u, 0x640CD4BAu, 0xC49833E2u, 0xF9A6C495u, 0x593223CDu,
    0x83DB2A7Bu, 0x234FCD23u, 0x1E713A54u, 0xBEE5DD0Cu, 0x5178B19Du, 0xF1EC56C5u,
    0xCCD2A1B2u, 0x6C4646EAu, 0xB6AF4F5Cu, 0x163BA804u, 0x2B055F73u, 0x8B91B82Bu,
    0x42549280u, 0xE2C075D8u, 0xDFFE82AFu, 0x7F6A65F7u, 0xA5836C41u, 0x05178B19u,
    0x38297C6Eu, 0x98BD9B36u, 0x3B907BD3u, 0x9B049C8Bu, 0xA63A6BFCu, 0x06AE8CA4u,
    0xDC478512u, 0x7CD3624Au, 0x41ED953Du, 0xE1797265u, 0x28BC58CEu, 0x8828BF96u,
    0xB51648E1u, 0x1582AFB9u, 0xCF6BA60Fu, 0x6FFF4157u, 0x52C1B620u, 0xF2555178u,
    0x1DC83DE9u, 0xBD5CDAB1u, 0x80622DC6u, 0x20F6CA9Eu, 0xFA1FC328u, 0x5A8B2470u,
    0x67B5D307u, 0xC721345Fu, 0x0EE41EF4u, 0xAE70F9ACu, 0x934E0EDBu, 0x33DAE983u,
    0xE933E035u, 0x49A7076Du, 0x7499F01Au, 0xD40D1742u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class FrameState : uint16_t {
    Acked = 0,
    None = 2,
    Streaming = 3,
    Clean = 12,
    Open = 4,
    Faded = 10,
    Static = 24,
    Sequenced = 14,
    Staged = 32,
    Kinematic = 36,
    Corrected = 11,
    Sensor = 22,
    Locked = 13,
    Duplicate = 26,
    Pending = 56,
    Interpolated = 30,
    Looping = 16,
    Authoritative = 68,
    Ready = 18,
    Sleeping = 19,
    Ducked = 40
};
inline const char* toString(FrameState v) {
    switch (v) {
        case FrameState::Acked: return "Acked";
        case FrameState::None: return "None";
        case FrameState::Streaming: return "Streaming";
        case FrameState::Clean: return "Clean";
        case FrameState::Open: return "Open";
        case FrameState::Faded: return "Faded";
        case FrameState::Static: return "Static";
        case FrameState::Sequenced: return "Sequenced";
        case FrameState::Staged: return "Staged";
        case FrameState::Kinematic: return "Kinematic";
        case FrameState::Corrected: return "Corrected";
        case FrameState::Sensor: return "Sensor";
        case FrameState::Locked: return "Locked";
        case FrameState::Duplicate: return "Duplicate";
        case FrameState::Pending: return "Pending";
        case FrameState::Interpolated: return "Interpolated";
        case FrameState::Looping: return "Looping";
        case FrameState::Authoritative: return "Authoritative";
        case FrameState::Ready: return "Ready";
        case FrameState::Sleeping: return "Sleeping";
        case FrameState::Ducked: return "Ducked";
    }
    return "?";
}

// CursorTable: reflected CRC table for polynomial 0xB9967E6B.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x54C72DD6u, 0xA98E5BACu, 0xFD49767Au, 0x20304B8Fu, 0x74F76659u,
    0x89BE1023u, 0xDD793DF5u, 0x4060971Eu, 0x14A7BAC8u, 0xE9EECCB2u, 0xBD29E164u,
    0x6050DC91u, 0x3497F147u, 0xC9DE873Du, 0x9D19AAEBu, 0x80C12E3Cu, 0xD40603EAu,
    0x294F7590u, 0x7D885846u, 0xA0F165B3u, 0xF4364865u, 0x097F3E1Fu, 0x5DB813C9u,
    0xC0A1B922u, 0x946694F4u, 0x692FE28Eu, 0x3DE8CF58u, 0xE091F2ADu, 0xB456DF7Bu,
    0x491FA901u, 0x1DD884D7u, 0x72AEA0AFu, 0x26698D79u, 0xDB20FB03u, 0x8FE7D6D5u,
    0x529EEB20u, 0x0659C6F6u, 0xFB10B08Cu, 0xAFD79D5Au, 0x32CE37B1u, 0x66091A67u,
    0x9B406C1Du, 0xCF8741CBu, 0x12FE7C3Eu, 0x463951E8u, 0xBB702792u, 0xEFB70A44u,
    0xF26F8E93u, 0xA6A8A345u, 0x5BE1D53Fu, 0x0F26F8E9u, 0xD25FC51Cu, 0x8698E8CAu,
    0x7BD19EB0u, 0x2F16B366u, 0xB20F198Du, 0xE6C8345Bu, 0x1B814221u, 0x4F466FF7u,
    0x923F5202u, 0xC6F87FD4u, 0x3BB109AEu, 0x6F762478u, 0xE55D415Eu, 0xB19A6C88u,
    0x4CD31AF2u, 0x18143724u, 0xC56D0AD1u, 0x91AA2707u, 0x6CE3517Du, 0x38247CABu,
    0xA53DD640u, 0xF1FAFB96u, 0x0CB38DECu, 0x5874A03Au, 0x850D9DCFu, 0xD1CAB019u,
    0x2C83C663u, 0x7844EBB5u, 0x659C6F62u, 0x315B42B4u, 0xCC1234CEu, 0x98D51918u,
    0x45AC24EDu, 0x116B093Bu, 0xEC227F41u, 0xB8E55297u, 0x25FCF87Cu, 0x713BD5AAu,
    0x8C72A3D0u, 0xD8B58E06u, 0x05CCB3F3u, 0x510B9E25u, 0xAC42E85Fu, 0xF885C589u,
    0x97F3E1F1u, 0xC334CC27u, 0x3E7DBA5Du, 0x6ABA978Bu, 0xB7C3AA7Eu, 0xE30487A8u,
    0x1E4DF1D2u, 0x4A8ADC04u, 0xD79376EFu, 0x83545B39u, 0x7E1D2D43u, 0x2ADA0095u,
    0xF7A33D60u, 0xA36410B6u, 0x5E2D66CCu, 0x0AEA4B1Au, 0x1732CFCDu, 0x43F5E21Bu,
    0xBEBC9461u, 0xEA7BB9B7u, 0x37028442u, 0x63C5A994u, 0x9E8CDFEEu, 0xCA4BF238u,
    0x575258D3u, 0x03957505u, 0xFEDC037Fu, 0xAA1B2EA9u, 0x7762135Cu, 0x23A53E8Au,
    0xDEEC48F0u, 0x8A2B6526u, 0xB9967E6Bu, 0xED5153BDu, 0x101825C7u, 0x44DF0811u,
    0x99A635E4u, 0xCD611832u, 0x30286E48u, 0x64EF439Eu, 0xF9F6E975u, 0xAD31C4A3u,
    0x5078B2D9u, 0x04BF9F0Fu, 0xD9C6A2FAu, 0x8D018F2Cu, 0x7048F956u, 0x248FD480u,
    0x39575057u, 0x6D907D81u, 0x90D90BFBu, 0xC41E262Du, 0x19671BD8u, 0x4DA0360Eu,
    0xB0E94074u, 0xE42E6DA2u, 0x7937C749u, 0x2DF0EA9Fu, 0xD0B99CE5u, 0x847EB133u,
    0x59078CC6u, 0x0DC0A110u, 0xF089D76Au, 0xA44EFABCu, 0xCB38DEC4u, 0x9FFFF312u,
    0x62B68568u, 0x3671A8BEu, 0xEB08954Bu, 0xBFCFB89Du, 0x4286CEE7u, 0x1641E331u,
    0x8B5849DAu, 0xDF9F640Cu, 0x22D61276u, 0x76113FA0u, 0xAB680255u, 0xFFAF2F83u,
    0x02E659F9u, 0x5621742Fu, 0x4BF9F0F8u, 0x1F3EDD2Eu, 0xE277AB54u, 0xB6B08682u,
    0x6BC9BB77u, 0x3F0E96A1u, 0xC247E0DBu, 0x9680CD0Du, 0x0B9967E6u, 0x5F5E4A30u,
    0xA2173C4Au, 0xF6D0119Cu, 0x2BA92C69u, 0x7F6E01BFu, 0x822777C5u, 0xD6E05A13u,
    0x5CCB3F35u, 0x080C12E3u, 0xF5456499u, 0xA182494Fu, 0x7CFB74BAu, 0x283C596Cu,
    0xD5752F16u, 0x81B202C0u, 0x1CABA82Bu, 0x486C85FDu, 0xB525F387u, 0xE1E2DE51u,
    0x3C9BE3A4u, 0x685CCE72u, 0x9515B808u, 0xC1D295DEu, 0xDC0A1109u, 0x88CD3CDFu,
    0x75844AA5u, 0x21436773u, 0xFC3A5A86u, 0xA8FD7750u, 0x55B4012Au, 0x01732CFCu,
    0x9C6A8617u, 0xC8ADABC1u, 0x35E4DDBBu, 0x6123F06Du, 0xBC5ACD98u, 0xE89DE04Eu,
    0x15D49634u, 0x4113BBE2u, 0x2E659F9Au, 0x7AA2B24Cu, 0x87EBC436u, 0xD32CE9E0u,
    0x0E55D415u, 0x5A92F9C3u, 0xA7DB8FB9u, 0xF31CA26Fu, 0x6E050884u, 0x3AC22552u,
    0xC78B5328u, 0x934C7EFEu, 0x4E35430Bu, 0x1AF26EDDu, 0xE7BB18A7u, 0xB37C3571u,
    0xAEA4B1A6u, 0xFA639C70u, 0x072AEA0Au, 0x53EDC7DCu, 0x8E94FA29u, 0xDA53D7FFu,
    0x271AA185u, 0x73DD8C53u, 0xEEC426B8u, 0xBA030B6Eu, 0x474A7D14u, 0x138D50C2u,
    0xCEF46D37u, 0x9A3340E1u, 0x677A369Bu, 0x33BD1B4Du,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
