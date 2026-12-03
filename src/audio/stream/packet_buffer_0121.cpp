// src/audio/stream/packet_buffer_0121.cpp
// ath engine 41.30-beta -- audio/stream
#include <cmath>
#include <array>
#include <cstdint>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>
#include "ath/net/glyph_queue_09f2.h"
#include "ath/ui/bucket_list_030d.h"
#include "ath/core/cell_store_0fa6.h"

namespace ath::audio {

static constexpr const char* kBuild_0121 = "41.30-beta";

// HandleMixerEx: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceHandleMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixerEx {
public:
    void add(const VoiceHandleMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixerEx> voices_;
};

// FrameSinkOrdered: ring of formatted log records; oldest overwritten when full.
class FrameSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeMixerEx: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerEx {
public:
    void add(const VoiceNodeMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerEx> voices_;
};

// TicketTable: reflected CRC table for polynomial 0x06D1CAAF.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x01A29614u, 0x03452C28u, 0x02E7BA3Cu, 0x068A5850u, 0x0728CE44u,
    0x05CF7478u, 0x046DE26Cu, 0x00B725FFu, 0x0115B3EBu, 0x03F209D7u, 0x02509FC3u,
    0x063D7DAFu, 0x079FEBBBu, 0x05785187u, 0x04DAC793u, 0x016E4BFEu, 0x00CCDDEAu,
    0x022B67D6u, 0x0389F1C2u, 0x07E413AEu, 0x064685BAu, 0x04A13F86u, 0x0503A992u,
    0x01D96E01u, 0x007BF815u, 0x029C4229u, 0x033ED43Du, 0x07533651u, 0x06F1A045u,
    0x04161A79u, 0x05B48C6Du, 0x02DC97FCu, 0x037E01E8u, 0x0199BBD4u, 0x003B2DC0u,
    0x0456CFACu, 0x05F459B8u, 0x0713E384u, 0x06B17590u, 0x026BB203u, 0x03C92417u,
    0x012E9E2Bu, 0x008C083Fu, 0x04E1EA53u, 0x05437C47u, 0x07A4C67Bu, 0x0606506Fu,
    0x03B2DC02u, 0x02104A16u, 0x00F7F02Au, 0x0155663Eu, 0x05388452u, 0x049A1246u,
    0x067DA87Au, 0x07DF3E6Eu, 0x0305F9FDu, 0x02A76FE9u, 0x0040D5D5u, 0x01E243C1u,
    0x058FA1ADu, 0x042D37B9u, 0x06CA8D85u, 0x07681B91u, 0x05B92FF8u, 0x041BB9ECu,
    0x06FC03D0u, 0x075E95C4u, 0x033377A8u, 0x0291E1BCu, 0x00765B80u, 0x01D4CD94u,
    0x050E0A07u, 0x04AC9C13u, 0x064B262Fu, 0x07E9B03Bu, 0x03845257u, 0x0226C443u,
    0x00C17E7Fu, 0x0163E86Bu, 0x04D76406u, 0x0575F212u, 0x0792482Eu, 0x0630DE3Au,
    0x025D3C56u, 0x03FFAA42u, 0x0118107Eu, 0x00BA866Au, 0x046041F9u, 0x05C2D7EDu,
    0x07256DD1u, 0x0687FBC5u, 0x02EA19A9u, 0x03488FBDu, 0x01AF3581u, 0x000DA395u,
    0x0765B804u, 0x06C72E10u, 0x0420942Cu, 0x05820238u, 0x01EFE054u, 0x004D7640u,
    0x02AACC7Cu, 0x03085A68u, 0x07D29DFBu, 0x06700BEFu, 0x0497B1D3u, 0x053527C7u,
    0x0158C5ABu, 0x00FA53BFu, 0x021DE983u, 0x03BF7F97u, 0x060BF3FAu, 0x07A965EEu,
    0x054EDFD2u, 0x04EC49C6u, 0x0081ABAAu, 0x01233DBEu, 0x03C48782u, 0x02661196u,
    0x06BCD605u, 0x071E4011u, 0x05F9FA2Du, 0x045B6C39u, 0x00368E55u, 0x01941841u,
    0x0373A27Du, 0x02D13469u, 0x06D1CAAFu, 0x07735CBBu, 0x0594E687u, 0x04367093u,
    0x005B92FFu, 0x01F904EBu, 0x031EBED7u, 0x02BC28C3u, 0x0666EF50u, 0x07C47944u,
    0x0523C378u, 0x0481556Cu, 0x00ECB700u, 0x014E2114u, 0x03A99B28u, 0x020B0D3Cu,
    0x07BF8151u, 0x061D1745u, 0x04FAAD79u, 0x05583B6Du, 0x0135D901u, 0x00974F15u,
    0x0270F529u, 0x03D2633Du, 0x0708A4AEu, 0x06AA32BAu, 0x044D8886u, 0x05EF1E92u,
    0x0182FCFEu, 0x00206AEAu, 0x02C7D0D6u, 0x036546C2u, 0x040D5D53u, 0x05AFCB47u,
    0x0748717Bu, 0x06EAE76Fu, 0x02870503u, 0x03259317u, 0x01C2292Bu, 0x0060BF3Fu,
    0x04BA78ACu, 0x0518EEB8u, 0x07FF5484u, 0x065DC290u, 0x023020FCu, 0x0392B6E8u,
    0x01750CD4u, 0x00D79AC0u, 0x056316ADu, 0x04C180B9u, 0x06263A85u, 0x0784AC91u,
    0x03E94EFDu, 0x024BD8E9u, 0x00AC62D5u, 0x010EF4C1u, 0x05D43352u, 0x0476A546u,
    0x06911F7Au, 0x0733896Eu, 0x035E6B02u, 0x02FCFD16u, 0x001B472Au, 0x01B9D13Eu,
    0x0368E557u, 0x02CA7343u, 0x002DC97Fu, 0x018F5F6Bu, 0x05E2BD07u, 0x04402B13u,
    0x06A7912Fu, 0x0705073Bu, 0x03DFC0A8u, 0x027D56BCu, 0x009AEC80u, 0x01387A94u,
    0x055598F8u, 0x04F70EECu, 0x0610B4D0u, 0x07B222C4u, 0x0206AEA9u, 0x03A438BDu,
    0x01438281u, 0x00E11495u, 0x048CF6F9u, 0x052E60EDu, 0x07C9DAD1u, 0x066B4CC5u,
    0x02B18B56u, 0x03131D42u, 0x01F4A77Eu, 0x0056316Au, 0x043BD306u, 0x05994512u,
    0x077EFF2Eu, 0x06DC693Au, 0x01B472ABu, 0x0016E4BFu, 0x02F15E83u, 0x0353C897u,
    0x073E2AFBu, 0x069CBCEFu, 0x047B06D3u, 0x05D990C7u, 0x01035754u, 0x00A1C140u,
    0x02467B7Cu, 0x03E4ED68u, 0x07890F04u, 0x062B9910u, 0x04CC232Cu, 0x056EB538u,
    0x00DA3955u, 0x0178AF41u, 0x039F157Du, 0x023D8369u, 0x06506105u, 0x07F2F711u,
    0x05154D2Du, 0x04B7DB39u, 0x006D1CAAu, 0x01CF8ABEu, 0x03283082u, 0x028AA696u,
    0x06E744FAu, 0x0745D2EEu, 0x05A268D2u, 0x0400FEC6u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelTable: reflected CRC table for polynomial 0xD6D79BAD.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0xD297D629u, 0x08809B09u, 0xDA174D20u, 0x11013612u, 0xC396E03Bu,
    0x1981AD1Bu, 0xCB167B32u, 0x22026C24u, 0xF095BA0Du, 0x2A82F72Du, 0xF8152104u,
    0x33035A36u, 0xE1948C1Fu, 0x3B83C13Fu, 0xE9141716u, 0x4404D848u, 0x96930E61u,
    0x4C844341u, 0x9E139568u, 0x5505EE5Au, 0x87923873u, 0x5D857553u, 0x8F12A37Au,
    0x6606B46Cu, 0xB4916245u, 0x6E862F65u, 0xBC11F94Cu, 0x7707827Eu, 0xA5905457u,
    0x7F871977u, 0xAD10CF5Eu, 0x8809B090u, 0x5A9E66B9u, 0x80892B99u, 0x521EFDB0u,
    0x99088682u, 0x4B9F50ABu, 0x91881D8Bu, 0x431FCBA2u, 0xAA0BDCB4u, 0x789C0A9Du,
    0xA28B47BDu, 0x701C9194u, 0xBB0AEAA6u, 0x699D3C8Fu, 0xB38A71AFu, 0x611DA786u,
    0xCC0D68D8u, 0x1E9ABEF1u, 0xC48DF3D1u, 0x161A25F8u, 0xDD0C5ECAu, 0x0F9B88E3u,
    0xD58CC5C3u, 0x071B13EAu, 0xEE0F04FCu, 0x3C98D2D5u, 0xE68F9FF5u, 0x341849DCu,
    0xFF0E32EEu, 0x2D99E4C7u, 0xF78EA9E7u, 0x25197FCEu, 0xBDBC567Bu, 0x6F2B8052u,
    0xB53CCD72u, 0x67AB1B5Bu, 0xACBD6069u, 0x7E2AB640u, 0xA43DFB60u, 0x76AA2D49u,
    0x9FBE3A5Fu, 0x4D29EC76u, 0x973EA156u, 0x45A9777Fu, 0x8EBF0C4Du, 0x5C28DA64u,
    0x863F9744u, 0x54A8416Du, 0xF9B88E33u, 0x2B2F581Au, 0xF138153Au, 0x23AFC313u,
    0xE8B9B821u, 0x3A2E6E08u, 0xE0392328u, 0x32AEF501u, 0xDBBAE217u, 0x092D343Eu,
    0xD33A791Eu, 0x01ADAF37u, 0xCABBD405u, 0x182C022Cu, 0xC23B4F0Cu, 0x10AC9925u,
    0x35B5E6EBu, 0xE72230C2u, 0x3D357DE2u, 0xEFA2ABCBu, 0x24B4D0F9u, 0xF62306D0u,
    0x2C344BF0u, 0xFEA39DD9u, 0x17B78ACFu, 0xC5205CE6u, 0x1F3711C6u, 0xCDA0C7EFu,
    0x06B6BCDDu, 0xD4216AF4u, 0x0E3627D4u, 0xDCA1F1FDu, 0x71B13EA3u, 0xA326E88Au,
    0x7931A5AAu, 0xABA67383u, 0x60B008B1u, 0xB227DE98u, 0x683093B8u, 0xBAA74591u,
    0x53B35287u, 0x812484AEu, 0x5B33C98Eu, 0x89A41FA7u, 0x42B26495u, 0x9025B2BCu,
    0x4A32FF9Cu, 0x98A529B5u, 0xD6D79BADu, 0x04404D84u, 0xDE5700A4u, 0x0CC0D68Du,
    0xC7D6ADBFu, 0x15417B96u, 0xCF5636B6u, 0x1DC1E09Fu, 0xF4D5F789u, 0x264221A0u,
    0xFC556C80u, 0x2EC2BAA9u, 0xE5D4C19Bu, 0x374317B2u, 0xED545A92u, 0x3FC38CBBu,
    0x92D343E5u, 0x404495CCu, 0x9A53D8ECu, 0x48C40EC5u, 0x83D275F7u, 0x5145A3DEu,
    0x8B52EEFEu, 0x59C538D7u, 0xB0D12FC1u, 0x6246F9E8u, 0xB851B4C8u, 0x6AC662E1u,
    0xA1D019D3u, 0x7347CFFAu, 0xA95082DAu, 0x7BC754F3u, 0x5EDE2B3Du, 0x8C49FD14u,
    0x565EB034u, 0x84C9661Du, 0x4FDF1D2Fu, 0x9D48CB06u, 0x475F8626u, 0x95C8500Fu,
    0x7CDC4719u, 0xAE4B9130u, 0x745CDC10u, 0xA6CB0A39u, 0x6DDD710Bu, 0xBF4AA722u,
    0x655DEA02u, 0xB7CA3C2Bu, 0x1ADAF375u, 0xC84D255Cu, 0x125A687Cu, 0xC0CDBE55u,
    0x0BDBC567u, 0xD94C134Eu, 0x035B5E6Eu, 0xD1CC8847u, 0x38D89F51u, 0xEA4F4978u,
    0x30580458u, 0xE2CFD271u, 0x29D9A943u, 0xFB4E7F6Au, 0x2159324Au, 0xF3CEE463u,
    0x6B6BCDD6u, 0xB9FC1BFFu, 0x63EB56DFu, 0xB17C80F6u, 0x7A6AFBC4u, 0xA8FD2DEDu,
    0x72EA60CDu, 0xA07DB6E4u, 0x4969A1F2u, 0x9BFE77DBu, 0x41E93AFBu, 0x937EECD2u,
    0x586897E0u, 0x8AFF41C9u, 0x50E80CE9u, 0x827FDAC0u, 0x2F6F159Eu, 0xFDF8C3B7u,
    0x27EF8E97u, 0xF57858BEu, 0x3E6E238Cu, 0xECF9F5A5u, 0x36EEB885u, 0xE4796EACu,
    0x0D6D79BAu, 0xDFFAAF93u, 0x05EDE2B3u, 0xD77A349Au, 0x1C6C4FA8u, 0xCEFB9981u,
    0x14ECD4A1u, 0xC67B0288u, 0xE3627D46u, 0x31F5AB6Fu, 0xEBE2E64Fu, 0x39753066u,
    0xF2634B54u, 0x20F49D7Du, 0xFAE3D05Du, 0x28740674u, 0xC1601162u, 0x13F7C74Bu,
    0xC9E08A6Bu, 0x1B775C42u, 0xD0612770u, 0x02F6F159u, 0xD8E1BC79u, 0x0A766A50u,
    0xA766A50Eu, 0x75F17327u, 0xAFE63E07u, 0x7D71E82Eu, 0xB667931Cu, 0x64F04535u,
    0xBEE70815u, 0x6C70DE3Cu, 0x8564C92Au, 0x57F31F03u, 0x8DE45223u, 0x5F73840Au,
    0x9465FF38u, 0x46F22911u, 0x9CE56431u, 0x4E72B218u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ContactScheduler {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class AnchorState : uint16_t {
    Pending = 0,
    Static = 1,
    Active = 2,
    Ordered = 6,
    Acked = 16,
    Sensor = 5,
    Resident = 12,
    Clean = 7,
    Trigger = 8,
    Resolved = 18,
    Dirty = 10,
    Evicted = 22,
    Interpolated = 13,
    Visible = 52,
    Awake = 28,
    Idle = 30,
    OneShot = 17,
    Shared = 34
};
inline const char* toString(AnchorState v) {
    switch (v) {
        case AnchorState::Pending: return "Pending";
        case AnchorState::Static: return "Static";
        case AnchorState::Active: return "Active";
        case AnchorState::Ordered: return "Ordered";
        case AnchorState::Acked: return "Acked";
        case AnchorState::Sensor: return "Sensor";
        case AnchorState::Resident: return "Resident";
        case AnchorState::Clean: return "Clean";
        case AnchorState::Trigger: return "Trigger";
        case AnchorState::Resolved: return "Resolved";
        case AnchorState::Dirty: return "Dirty";
        case AnchorState::Evicted: return "Evicted";
        case AnchorState::Interpolated: return "Interpolated";
        case AnchorState::Visible: return "Visible";
        case AnchorState::Awake: return "Awake";
        case AnchorState::Idle: return "Idle";
        case AnchorState::OneShot: return "OneShot";
        case AnchorState::Shared: return "Shared";
    }
    return "?";
}

// TokenWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenWriter {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardTableOrdered: reflected CRC table for polynomial 0x6D7A10EB.
static const uint32_t kShardTableOrdered[256] = {
    0x00000000u, 0x3105B519u, 0x620B6A32u, 0x530EDF2Bu, 0x1EE2F5B3u, 0x2FE740AAu,
    0x7CE99F81u, 0x4DEC2A98u, 0x3DC5EB66u, 0x0CC05E7Fu, 0x5FCE8154u, 0x6ECB344Du,
    0x23271ED5u, 0x1222ABCCu, 0x412C74E7u, 0x7029C1FEu, 0x7B8BD6CCu, 0x4A8E63D5u,
    0x1980BCFEu, 0x288509E7u, 0x6569237Fu, 0x546C9666u, 0x0762494Du, 0x3667FC54u,
    0x464E3DAAu, 0x774B88B3u, 0x24455798u, 0x1540E281u, 0x58ACC819u, 0x69A97D00u,
    0x3AA7A22Bu, 0x0BA21732u, 0x2DE38C4Fu, 0x1CE63956u, 0x4FE8E67Du, 0x7EED5364u,
    0x330179FCu, 0x0204CCE5u, 0x510A13CEu, 0x600FA6D7u, 0x10266729u, 0x2123D230u,
    0x722D0D1Bu, 0x4328B802u, 0x0EC4929Au, 0x3FC12783u, 0x6CCFF8A8u, 0x5DCA4DB1u,
    0x56685A83u, 0x676DEF9Au, 0x346330B1u, 0x056685A8u, 0x488AAF30u, 0x798F1A29u,
    0x2A81C502u, 0x1B84701Bu, 0x6BADB1E5u, 0x5AA804FCu, 0x09A6DBD7u, 0x38A36ECEu,
    0x754F4456u, 0x444AF14Fu, 0x17442E64u, 0x26419B7Du, 0x5BC7189Eu, 0x6AC2AD87u,
    0x39CC72ACu, 0x08C9C7B5u, 0x4525ED2Du, 0x74205834u, 0x272E871Fu, 0x162B3206u,
    0x6602F3F8u, 0x570746E1u, 0x040999CAu, 0x350C2CD3u, 0x78E0064Bu, 0x49E5B352u,
    0x1AEB6C79u, 0x2BEED960u, 0x204CCE52u, 0x11497B4Bu, 0x4247A460u, 0x73421179u,
    0x3EAE3BE1u, 0x0FAB8EF8u, 0x5CA551D3u, 0x6DA0E4CAu, 0x1D892534u, 0x2C8C902Du,
    0x7F824F06u, 0x4E87FA1Fu, 0x036BD087u, 0x326E659Eu, 0x6160BAB5u, 0x50650FACu,
    0x762494D1u, 0x472121C8u, 0x142FFEE3u, 0x252A4BFAu, 0x68C66162u, 0x59C3D47Bu,
    0x0ACD0B50u, 0x3BC8BE49u, 0x4BE17FB7u, 0x7AE4CAAEu, 0x29EA1585u, 0x18EFA09Cu,
    0x55038A04u, 0x64063F1Du, 0x3708E036u, 0x060D552Fu, 0x0DAF421Du, 0x3CAAF704u,
    0x6FA4282Fu, 0x5EA19D36u, 0x134DB7AEu, 0x224802B7u, 0x7146DD9Cu, 0x40436885u,
    0x306AA97Bu, 0x016F1C62u, 0x5261C349u, 0x63647650u, 0x2E885CC8u, 0x1F8DE9D1u,
    0x4C8336FAu, 0x7D8683E3u, 0x6D7A10EBu, 0x5C7FA5F2u, 0x0F717AD9u, 0x3E74CFC0u,
    0x7398E558u, 0x429D5041u, 0x11938F6Au, 0x20963A73u, 0x50BFFB8Du, 0x61BA4E94u,
    0x32B491BFu, 0x03B124A6u, 0x4E5D0E3Eu, 0x7F58BB27u, 0x2C56640Cu, 0x1D53D115u,
    0x16F1C627u, 0x27F4733Eu, 0x74FAAC15u, 0x45FF190Cu, 0x08133394u, 0x3916868Du,
    0x6A1859A6u, 0x5B1DECBFu, 0x2B342D41u, 0x1A319858u, 0x493F4773u, 0x783AF26Au,
    0x35D6D8F2u, 0x04D36DEBu, 0x57DDB2C0u, 0x66D807D9u, 0x40999CA4u, 0x719C29BDu,
    0x2292F696u, 0x1397438Fu, 0x5E7B6917u, 0x6F7EDC0Eu, 0x3C700325u, 0x0D75B63Cu,
    0x7D5C77C2u, 0x4C59C2DBu, 0x1F571DF0u, 0x2E52A8E9u, 0x63BE8271u, 0x52BB3768u,
    0x01B5E843u, 0x30B05D5Au, 0x3B124A68u, 0x0A17FF71u, 0x5919205Au, 0x681C9543u,
    0x25F0BFDBu, 0x14F50AC2u, 0x47FBD5E9u, 0x76FE60F0u, 0x06D7A10Eu, 0x37D21417u,
    0x64DCCB3Cu, 0x55D97E25u, 0x183554BDu, 0x2930E1A4u, 0x7A3E3E8Fu, 0x4B3B8B96u,
    0x36BD0875u, 0x07B8BD6Cu, 0x54B66247u, 0x65B3D75Eu, 0x285FFDC6u, 0x195A48DFu,
    0x4A5497F4u, 0x7B5122EDu, 0x0B78E313u, 0x3A7D560Au, 0x69738921u, 0x58763C38u,
    0x159A16A0u, 0x249FA3B9u, 0x77917C92u, 0x4694C98Bu, 0x4D36DEB9u, 0x7C336BA0u,
    0x2F3DB48Bu, 0x1E380192u, 0x53D42B0Au, 0x62D19E13u, 0x31DF4138u, 0x00DAF421u,
    0x70F335DFu, 0x41F680C6u, 0x12F85FEDu, 0x23FDEAF4u, 0x6E11C06Cu, 0x5F147575u,
    0x0C1AAA5Eu, 0x3D1F1F47u, 0x1B5E843Au, 0x2A5B3123u, 0x7955EE08u, 0x48505B11u,
    0x05BC7189u, 0x34B9C490u, 0x67B71BBBu, 0x56B2AEA2u, 0x269B6F5Cu, 0x179EDA45u,
    0x4490056Eu, 0x7595B077u, 0x38799AEFu, 0x097C2FF6u, 0x5A72F0DDu, 0x6B7745C4u,
    0x60D552F6u, 0x51D0E7EFu, 0x02DE38C4u, 0x33DB8DDDu, 0x7E37A745u, 0x4F32125Cu,
    0x1C3CCD77u, 0x2D39786Eu, 0x5D10B990u, 0x6C150C89u, 0x3F1BD3A2u, 0x0E1E66BBu,
    0x43F24C23u, 0x72F7F93Au, 0x21F92611u, 0x10FC9308u,
};
inline uint32_t crcShardTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0xC58DD067.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x8C04DAA0u, 0x9312158Fu, 0x1F16CF2Fu, 0xAD3F8BD1u, 0x213B5171u,
    0x3E2D9E5Eu, 0xB22944FEu, 0xD164B76Du, 0x5D606DCDu, 0x4276A2E2u, 0xCE727842u,
    0x7C5B3CBCu, 0xF05FE61Cu, 0xEF492933u, 0x634DF393u, 0x29D2CE15u, 0xA5D614B5u,
    0xBAC0DB9Au, 0x36C4013Au, 0x84ED45C4u, 0x08E99F64u, 0x17FF504Bu, 0x9BFB8AEBu,
    0xF8B67978u, 0x74B2A3D8u, 0x6BA46CF7u, 0xE7A0B657u, 0x5589F2A9u, 0xD98D2809u,
    0xC69BE726u, 0x4A9F3D86u, 0x53A59C2Au, 0xDFA1468Au, 0xC0B789A5u, 0x4CB35305u,
    0xFE9A17FBu, 0x729ECD5Bu, 0x6D880274u, 0xE18CD8D4u, 0x82C12B47u, 0x0EC5F1E7u,
    0x11D33EC8u, 0x9DD7E468u, 0x2FFEA096u, 0xA3FA7A36u, 0xBCECB519u, 0x30E86FB9u,
    0x7A77523Fu, 0xF673889Fu, 0xE96547B0u, 0x65619D10u, 0xD748D9EEu, 0x5B4C034Eu,
    0x445ACC61u, 0xC85E16C1u, 0xAB13E552u, 0x27173FF2u, 0x3801F0DDu, 0xB4052A7Du,
    0x062C6E83u, 0x8A28B423u, 0x953E7B0Cu, 0x193AA1ACu, 0xA74B3854u, 0x2B4FE2F4u,
    0x34592DDBu, 0xB85DF77Bu, 0x0A74B385u, 0x86706925u, 0x9966A60Au, 0x15627CAAu,
    0x762F8F39u, 0xFA2B5599u, 0xE53D9AB6u, 0x69394016u, 0xDB1004E8u, 0x5714DE48u,
    0x48021167u, 0xC406CBC7u, 0x8E99F641u, 0x029D2CE1u, 0x1D8BE3CEu, 0x918F396Eu,
    0x23A67D90u, 0xAFA2A730u, 0xB0B4681Fu, 0x3CB0B2BFu, 0x5FFD412Cu, 0xD3F99B8Cu,
    0xCCEF54A3u, 0x40EB8E03u, 0xF2C2CAFDu, 0x7EC6105Du, 0x61D0DF72u, 0xEDD405D2u,
    0xF4EEA47Eu, 0x78EA7EDEu, 0x67FCB1F1u, 0xEBF86B51u, 0x59D12FAFu, 0xD5D5F50Fu,
    0xCAC33A20u, 0x46C7E080u, 0x258A1313u, 0xA98EC9B3u, 0xB698069Cu, 0x3A9CDC3Cu,
    0x88B598C2u, 0x04B14262u, 0x1BA78D4Du, 0x97A357EDu, 0xDD3C6A6Bu, 0x5138B0CBu,
    0x4E2E7FE4u, 0xC22AA544u, 0x7003E1BAu, 0xFC073B1Au, 0xE311F435u, 0x6F152E95u,
    0x0C58DD06u, 0x805C07A6u, 0x9F4AC889u, 0x134E1229u, 0xA16756D7u, 0x2D638C77u,
    0x32754358u, 0xBE7199F8u, 0xC58DD067u, 0x49890AC7u, 0x569FC5E8u, 0xDA9B1F48u,
    0x68B25BB6u, 0xE4B68116u, 0xFBA04E39u, 0x77A49499u, 0x14E9670Au, 0x98EDBDAAu,
    0x87FB7285u, 0x0BFFA825u, 0xB9D6ECDBu, 0x35D2367Bu, 0x2AC4F954u, 0xA6C023F4u,
    0xEC5F1E72u, 0x605BC4D2u, 0x7F4D0BFDu, 0xF349D15Du, 0x416095A3u, 0xCD644F03u,
    0xD272802Cu, 0x5E765A8Cu, 0x3D3BA91Fu, 0xB13F73BFu, 0xAE29BC90u, 0x222D6630u,
    0x900422CEu, 0x1C00F86Eu, 0x03163741u, 0x8F12EDE1u, 0x96284C4Du, 0x1A2C96EDu,
    0x053A59C2u, 0x893E8362u, 0x3B17C79Cu, 0xB7131D3Cu, 0xA805D213u, 0x240108B3u,
    0x474CFB20u, 0xCB482180u, 0xD45EEEAFu, 0x585A340Fu, 0xEA7370F1u, 0x6677AA51u,
    0x7961657Eu, 0xF565BFDEu, 0xBFFA8258u, 0x33FE58F8u, 0x2CE897D7u, 0xA0EC4D77u,
    0x12C50989u, 0x9EC1D329u, 0x81D71C06u, 0x0DD3C6A6u, 0x6E9E3535u, 0xE29AEF95u,
    0xFD8C20BAu, 0x7188FA1Au, 0xC3A1BEE4u, 0x4FA56444u, 0x50B3AB6Bu, 0xDCB771CBu,
    0x62C6E833u, 0xEEC23293u, 0xF1D4FDBCu, 0x7DD0271Cu, 0xCFF963E2u, 0x43FDB942u,
    0x5CEB766Du, 0xD0EFACCDu, 0xB3A25F5Eu, 0x3FA685FEu, 0x20B04AD1u, 0xACB49071u,
    0x1E9DD48Fu, 0x92990E2Fu, 0x8D8FC100u, 0x018B1BA0u, 0x4B142626u, 0xC710FC86u,
    0xD80633A9u, 0x5402E909u, 0xE62BADF7u, 0x6A2F7757u, 0x7539B878u, 0xF93D62D8u,
    0x9A70914Bu, 0x16744BEBu, 0x096284C4u, 0x85665E64u, 0x374F1A9Au, 0xBB4BC03Au,
    0xA45D0F15u, 0x2859D5B5u, 0x31637419u, 0xBD67AEB9u, 0xA2716196u, 0x2E75BB36u,
    0x9C5CFFC8u, 0x10582568u, 0x0F4EEA47u, 0x834A30E7u, 0xE007C374u, 0x6C0319D4u,
    0x7315D6FBu, 0xFF110C5Bu, 0x4D3848A5u, 0xC13C9205u, 0xDE2A5D2Au, 0x522E878Au,
    0x18B1BA0Cu, 0x94B560ACu, 0x8BA3AF83u, 0x07A77523u, 0xB58E31DDu, 0x398AEB7Du,
    0x269C2452u, 0xAA98FEF2u, 0xC9D50D61u, 0x45D1D7C1u, 0x5AC718EEu, 0xD6C3C24Eu,
    0x64EA86B0u, 0xE8EE5C10u, 0xF7F8933Fu, 0x7BFC499Fu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixer> voices_;
};

// SlotTable: reflected CRC table for polynomial 0x3F842DDB.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x331C7C9Cu, 0x1930A28Fu, 0x2A2CDE13u, 0x3261451Eu, 0x017D3982u,
    0x2B51E791u, 0x184D9B0Du, 0x1BCAD18Bu, 0x28D6AD17u, 0x02FA7304u, 0x31E60F98u,
    0x29AB9495u, 0x1AB7E809u, 0x309B361Au, 0x03874A86u, 0x3795A316u, 0x0489DF8Au,
    0x2EA50199u, 0x1DB97D05u, 0x05F4E608u, 0x36E89A94u, 0x1CC44487u, 0x2FD8381Bu,
    0x2C5F729Du, 0x1F430E01u, 0x356FD012u, 0x0673AC8Eu, 0x1E3E3783u, 0x2D224B1Fu,
    0x070E950Cu, 0x3412E990u, 0x10231D9Bu, 0x233F6107u, 0x0913BF14u, 0x3A0FC388u,
    0x22425885u, 0x115E2419u, 0x3B72FA0Au, 0x086E8696u, 0x0BE9CC10u, 0x38F5B08Cu,
    0x12D96E9Fu, 0x21C51203u, 0x3988890Eu, 0x0A94F592u, 0x20B82B81u, 0x13A4571Du,
    0x27B6BE8Du, 0x14AAC211u, 0x3E861C02u, 0x0D9A609Eu, 0x15D7FB93u, 0x26CB870Fu,
    0x0CE7591Cu, 0x3FFB2580u, 0x3C7C6F06u, 0x0F60139Au, 0x254CCD89u, 0x1650B115u,
    0x0E1D2A18u, 0x3D015684u, 0x172D8897u, 0x2431F40Bu, 0x20463B36u, 0x135A47AAu,
    0x397699B9u, 0x0A6AE525u, 0x12277E28u, 0x213B02B4u, 0x0B17DCA7u, 0x380BA03Bu,
    0x3B8CEABDu, 0x08909621u, 0x22BC4832u, 0x11A034AEu, 0x09EDAFA3u, 0x3AF1D33Fu,
    0x10DD0D2Cu, 0x23C171B0u, 0x17D39820u, 0x24CFE4BCu, 0x0EE33AAFu, 0x3DFF4633u,
    0x25B2DD3Eu, 0x16AEA1A2u, 0x3C827FB1u, 0x0F9E032Du, 0x0C1949ABu, 0x3F053537u,
    0x1529EB24u, 0x263597B8u, 0x3E780CB5u, 0x0D647029u, 0x2748AE3Au, 0x1454D2A6u,
    0x306526ADu, 0x03795A31u, 0x29558422u, 0x1A49F8BEu, 0x020463B3u, 0x31181F2Fu,
    0x1B34C13Cu, 0x2828BDA0u, 0x2BAFF726u, 0x18B38BBAu, 0x329F55A9u, 0x01832935u,
    0x19CEB238u, 0x2AD2CEA4u, 0x00FE10B7u, 0x33E26C2Bu, 0x07F085BBu, 0x34ECF927u,
    0x1EC02734u, 0x2DDC5BA8u, 0x3591C0A5u, 0x068DBC39u, 0x2CA1622Au, 0x1FBD1EB6u,
    0x1C3A5430u, 0x2F2628ACu, 0x050AF6BFu, 0x36168A23u, 0x2E5B112Eu, 0x1D476DB2u,
    0x376BB3A1u, 0x0477CF3Du, 0x3F842DDBu, 0x0C985147u, 0x26B48F54u, 0x15A8F3C8u,
    0x0DE568C5u, 0x3EF91459u, 0x14D5CA4Au, 0x27C9B6D6u, 0x244EFC50u, 0x175280CCu,
    0x3D7E5EDFu, 0x0E622243u, 0x162FB94Eu, 0x2533C5D2u, 0x0F1F1BC1u, 0x3C03675Du,
    0x08118ECDu, 0x3B0DF251u, 0x11212C42u, 0x223D50DEu, 0x3A70CBD3u, 0x096CB74Fu,
    0x2340695Cu, 0x105C15C0u, 0x13DB5F46u, 0x20C723DAu, 0x0AEBFDC9u, 0x39F78155u,
    0x21BA1A58u, 0x12A666C4u, 0x388AB8D7u, 0x0B96C44Bu, 0x2FA73040u, 0x1CBB4CDCu,
    0x369792CFu, 0x058BEE53u, 0x1DC6755Eu, 0x2EDA09C2u, 0x04F6D7D1u, 0x37EAAB4Du,
    0x346DE1CBu, 0x07719D57u, 0x2D5D4344u, 0x1E413FD8u, 0x060CA4D5u, 0x3510D849u,
    0x1F3C065Au, 0x2C207AC6u, 0x18329356u, 0x2B2EEFCAu, 0x010231D9u, 0x321E4D45u,
    0x2A53D648u, 0x194FAAD4u, 0x336374C7u, 0x007F085Bu, 0x03F842DDu, 0x30E43E41u,
    0x1AC8E052u, 0x29D49CCEu, 0x319907C3u, 0x02857B5Fu, 0x28A9A54Cu, 0x1BB5D9D0u,
    0x1FC216EDu, 0x2CDE6A71u, 0x06F2B462u, 0x35EEC8FEu, 0x2DA353F3u, 0x1EBF2F6Fu,
    0x3493F17Cu, 0x078F8DE0u, 0x0408C766u, 0x3714BBFAu, 0x1D3865E9u, 0x2E241975u,
    0x36698278u, 0x0575FEE4u, 0x2F5920F7u, 0x1C455C6Bu, 0x2857B5FBu, 0x1B4BC967u,
    0x31671774u, 0x027B6BE8u, 0x1A36F0E5u, 0x292A8C79u, 0x0306526Au, 0x301A2EF6u,
    0x339D6470u, 0x008118ECu, 0x2AADC6FFu, 0x19B1BA63u, 0x01FC216Eu, 0x32E05DF2u,
    0x18CC83E1u, 0x2BD0FF7Du, 0x0FE10B76u, 0x3CFD77EAu, 0x16D1A9F9u, 0x25CDD565u,
    0x3D804E68u, 0x0E9C32F4u, 0x24B0ECE7u, 0x17AC907Bu, 0x142BDAFDu, 0x2737A661u,
    0x0D1B7872u, 0x3E0704EEu, 0x264A9FE3u, 0x1556E37Fu, 0x3F7A3D6Cu, 0x0C6641F0u,
    0x3874A860u, 0x0B68D4FCu, 0x21440AEFu, 0x12587673u, 0x0A15ED7Eu, 0x390991E2u,
    0x13254FF1u, 0x2039336Du, 0x23BE79EBu, 0x10A20577u, 0x3A8EDB64u, 0x0992A7F8u,
    0x11DF3CF5u, 0x22C34069u, 0x08EF9E7Au, 0x3BF3E2E6u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTable: reflected CRC table for polynomial 0x42C40379.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x6412FAE2u, 0x4DADF337u, 0x29BF09D5u, 0x1ED3E09Du, 0x7AC11A7Fu,
    0x537E13AAu, 0x376CE948u, 0x3DA7C13Au, 0x59B53BD8u, 0x700A320Du, 0x1418C8EFu,
    0x237421A7u, 0x4766DB45u, 0x6ED9D290u, 0x0ACB2872u, 0x7B4F8274u, 0x1F5D7896u,
    0x36E27143u, 0x52F08BA1u, 0x659C62E9u, 0x018E980Bu, 0x283191DEu, 0x4C236B3Cu,
    0x46E8434Eu, 0x22FAB9ACu, 0x0B45B079u, 0x6F574A9Bu, 0x583BA3D3u, 0x3C295931u,
    0x159650E4u, 0x7184AA06u, 0x7317021Bu, 0x1705F8F9u, 0x3EBAF12Cu, 0x5AA80BCEu,
    0x6DC4E286u, 0x09D61864u, 0x206911B1u, 0x447BEB53u, 0x4EB0C321u, 0x2AA239C3u,
    0x031D3016u, 0x670FCAF4u, 0x506323BCu, 0x3471D95Eu, 0x1DCED08Bu, 0x79DC2A69u,
    0x0858806Fu, 0x6C4A7A8Du, 0x45F57358u, 0x21E789BAu, 0x168B60F2u, 0x72999A10u,
    0x5B2693C5u, 0x3F346927u, 0x35FF4155u, 0x51EDBBB7u, 0x7852B262u, 0x1C404880u,
    0x2B2CA1C8u, 0x4F3E5B2Au, 0x668152FFu, 0x0293A81Du, 0x63A602C5u, 0x07B4F827u,
    0x2E0BF1F2u, 0x4A190B10u, 0x7D75E258u, 0x196718BAu, 0x30D8116Fu, 0x54CAEB8Du,
    0x5E01C3FFu, 0x3A13391Du, 0x13AC30C8u, 0x77BECA2Au, 0x40D22362u, 0x24C0D980u,
    0x0D7FD055u, 0x696D2AB7u, 0x18E980B1u, 0x7CFB7A53u, 0x55447386u, 0x31568964u,
    0x063A602Cu, 0x62289ACEu, 0x4B97931Bu, 0x2F8569F9u, 0x254E418Bu, 0x415CBB69u,
    0x68E3B2BCu, 0x0CF1485Eu, 0x3B9DA116u, 0x5F8F5BF4u, 0x76305221u, 0x1222A8C3u,
    0x10B100DEu, 0x74A3FA3Cu, 0x5D1CF3E9u, 0x390E090Bu, 0x0E62E043u, 0x6A701AA1u,
    0x43CF1374u, 0x27DDE996u, 0x2D16C1E4u, 0x49043B06u, 0x60BB32D3u, 0x04A9C831u,
    0x33C52179u, 0x57D7DB9Bu, 0x7E68D24Eu, 0x1A7A28ACu, 0x6BFE82AAu, 0x0FEC7848u,
    0x2653719Du, 0x42418B7Fu, 0x752D6237u, 0x113F98D5u, 0x38809100u, 0x5C926BE2u,
    0x56594390u, 0x324BB972u, 0x1BF4B0A7u, 0x7FE64A45u, 0x488AA30Du, 0x2C9859EFu,
    0x0527503Au, 0x6135AAD8u, 0x42C40379u, 0x26D6F99Bu, 0x0F69F04Eu, 0x6B7B0AACu,
    0x5C17E3E4u, 0x38051906u, 0x11BA10D3u, 0x75A8EA31u, 0x7F63C243u, 0x1B7138A1u,
    0x32CE3174u, 0x56DCCB96u, 0x61B022DEu, 0x05A2D83Cu, 0x2C1DD1E9u, 0x480F2B0Bu,
    0x398B810Du, 0x5D997BEFu, 0x7426723Au, 0x103488D8u, 0x27586190u, 0x434A9B72u,
    0x6AF592A7u, 0x0EE76845u, 0x042C4037u, 0x603EBAD5u, 0x4981B300u, 0x2D9349E2u,
    0x1AFFA0AAu, 0x7EED5A48u, 0x5752539Du, 0x3340A97Fu, 0x31D30162u, 0x55C1FB80u,
    0x7C7EF255u, 0x186C08B7u, 0x2F00E1FFu, 0x4B121B1Du, 0x62AD12C8u, 0x06BFE82Au,
    0x0C74C058u, 0x68663ABAu, 0x41D9336Fu, 0x25CBC98Du, 0x12A720C5u, 0x76B5DA27u,
    0x5F0AD3F2u, 0x3B182910u, 0x4A9C8316u, 0x2E8E79F4u, 0x07317021u, 0x63238AC3u,
    0x544F638Bu, 0x305D9969u, 0x19E290BCu, 0x7DF06A5Eu, 0x773B422Cu, 0x1329B8CEu,
    0x3A96B11Bu, 0x5E844BF9u, 0x69E8A2B1u, 0x0DFA5853u, 0x24455186u, 0x4057AB64u,
    0x216201BCu, 0x4570FB5Eu, 0x6CCFF28Bu, 0x08DD0869u, 0x3FB1E121u, 0x5BA31BC3u,
    0x721C1216u, 0x160EE8F4u, 0x1CC5C086u, 0x78D73A64u, 0x516833B1u, 0x357AC953u,
    0x0216201Bu, 0x6604DAF9u, 0x4FBBD32Cu, 0x2BA929CEu, 0x5A2D83C8u, 0x3E3F792Au,
    0x178070FFu, 0x73928A1Du, 0x44FE6355u, 0x20EC99B7u, 0x09539062u, 0x6D416A80u,
    0x678A42F2u, 0x0398B810u, 0x2A27B1C5u, 0x4E354B27u, 0x7959A26Fu, 0x1D4B588Du,
    0x34F45158u, 0x50E6ABBAu, 0x527503A7u, 0x3667F945u, 0x1FD8F090u, 0x7BCA0A72u,
    0x4CA6E33Au, 0x28B419D8u, 0x010B100Du, 0x6519EAEFu, 0x6FD2C29Du, 0x0BC0387Fu,
    0x227F31AAu, 0x466DCB48u, 0x71012200u, 0x1513D8E2u, 0x3CACD137u, 0x58BE2BD5u,
    0x293A81D3u, 0x4D287B31u, 0x649772E4u, 0x00858806u, 0x37E9614Eu, 0x53FB9BACu,
    0x7A449279u, 0x1E56689Bu, 0x149D40E9u, 0x708FBA0Bu, 0x5930B3DEu, 0x3D22493Cu,
    0x0A4EA074u, 0x6E5C5A96u, 0x47E35343u, 0x23F1A9A1u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTicketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TicketMixer {
public:
    void add(const VoiceTicketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTicketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixer> voices_;
};

// TileMixerPacked: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTileMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixerPacked {
public:
    void add(const VoiceTileMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixerPacked> voices_;
};

inline uint32_t hashFrameMixLinear(const void* data, size_t n, uint32_t seed = 0xD610F357u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x125577D7u; k = (k << 17) | (k >> 15); k *= 0xB856E747u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xABDBA089u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x125577D7u; t = (t << 17) | (t >> 15); t *= 0xB856E747u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketTableLinear: reflected CRC table for polynomial 0x7B13AEA5.
static const uint32_t kBucketTableLinear[256] = {
    0x00000000u, 0x4B3AF8B1u, 0x6052AC29u, 0x2B685498u, 0x36820519u, 0x7DB8FDA8u,
    0x56D0A930u, 0x1DEA5181u, 0x6D040A32u, 0x263EF283u, 0x0D56A61Bu, 0x466C5EAAu,
    0x5B860F2Bu, 0x10BCF79Au, 0x3BD4A302u, 0x70EE5BB3u, 0x2C2F492Fu, 0x6715B19Eu,
    0x4C7DE506u, 0x07471DB7u, 0x1AAD4C36u, 0x5197B487u, 0x7AFFE01Fu, 0x31C518AEu,
    0x412B431Du, 0x0A11BBACu, 0x2179EF34u, 0x6A431785u, 0x77A94604u, 0x3C93BEB5u,
    0x17FBEA2Du, 0x5CC1129Cu, 0x585E925Eu, 0x13646AEFu, 0x380C3E77u, 0x7336C6C6u,
    0x6EDC9747u, 0x25E66FF6u, 0x0E8E3B6Eu, 0x45B4C3DFu, 0x355A986Cu, 0x7E6060DDu,
    0x55083445u, 0x1E32CCF4u, 0x03D89D75u, 0x48E265C4u, 0x638A315Cu, 0x28B0C9EDu,
    0x7471DB71u, 0x3F4B23C0u, 0x14237758u, 0x5F198FE9u, 0x42F3DE68u, 0x09C926D9u,
    0x22A17241u, 0x699B8AF0u, 0x1975D143u, 0x524F29F2u, 0x79277D6Au, 0x321D85DBu,
    0x2FF7D45Au, 0x64CD2CEBu, 0x4FA57873u, 0x049F80C2u, 0x469A79F7u, 0x0DA08146u,
    0x26C8D5DEu, 0x6DF22D6Fu, 0x70187CEEu, 0x3B22845Fu, 0x104AD0C7u, 0x5B702876u,
    0x2B9E73C5u, 0x60A48B74u, 0x4BCCDFECu, 0x00F6275Du, 0x1D1C76DCu, 0x56268E6Du,
    0x7D4EDAF5u, 0x36742244u, 0x6AB530D8u, 0x218FC869u, 0x0AE79CF1u, 0x41DD6440u,
    0x5C3735C1u, 0x170DCD70u, 0x3C6599E8u, 0x775F6159u, 0x07B13AEAu, 0x4C8BC25Bu,
    0x67E396C3u, 0x2CD96E72u, 0x31333FF3u, 0x7A09C742u, 0x516193DAu, 0x1A5B6B6Bu,
    0x1EC4EBA9u, 0x55FE1318u, 0x7E964780u, 0x35ACBF31u, 0x2846EEB0u, 0x637C1601u,
    0x48144299u, 0x032EBA28u, 0x73C0E19Bu, 0x38FA192Au, 0x13924DB2u, 0x58A8B503u,
    0x4542E482u, 0x0E781C33u, 0x251048ABu, 0x6E2AB01Au, 0x32EBA286u, 0x79D15A37u,
    0x52B90EAFu, 0x1983F61Eu, 0x0469A79Fu, 0x4F535F2Eu, 0x643B0BB6u, 0x2F01F307u,
    0x5FEFA8B4u, 0x14D55005u, 0x3FBD049Du, 0x7487FC2Cu, 0x696DADADu, 0x2257551Cu,
    0x093F0184u, 0x4205F935u, 0x7B13AEA5u, 0x30295614u, 0x1B41028Cu, 0x507BFA3Du,
    0x4D91ABBCu, 0x06AB530Du, 0x2DC30795u, 0x66F9FF24u, 0x1617A497u, 0x5D2D5C26u,
    0x764508BEu, 0x3D7FF00Fu, 0x2095A18Eu, 0x6BAF593Fu, 0x40C70DA7u, 0x0BFDF516u,
    0x573CE78Au, 0x1C061F3Bu, 0x376E4BA3u, 0x7C54B312u, 0x61BEE293u, 0x2A841A22u,
    0x01EC4EBAu, 0x4AD6B60Bu, 0x3A38EDB8u, 0x71021509u, 0x5A6A4191u, 0x1150B920u,
    0x0CBAE8A1u, 0x47801010u, 0x6CE84488u, 0x27D2BC39u, 0x234D3CFBu, 0x6877C44Au,
    0x431F90D2u, 0x08256863u, 0x15CF39E2u, 0x5EF5C153u, 0x759D95CBu, 0x3EA76D7Au,
    0x4E4936C9u, 0x0573CE78u, 0x2E1B9AE0u, 0x65216251u, 0x78CB33D0u, 0x33F1CB61u,
    0x18999FF9u, 0x53A36748u, 0x0F6275D4u, 0x44588D65u, 0x6F30D9FDu, 0x240A214Cu,
    0x39E070CDu, 0x72DA887Cu, 0x59B2DCE4u, 0x12882455u, 0x62667FE6u, 0x295C8757u,
    0x0234D3CFu, 0x490E2B7Eu, 0x54E47AFFu, 0x1FDE824Eu, 0x34B6D6D6u, 0x7F8C2E67u,
    0x3D89D752u, 0x76B32FE3u, 0x5DDB7B7Bu, 0x16E183CAu, 0x0B0BD24Bu, 0x40312AFAu,
    0x6B597E62u, 0x206386D3u, 0x508DDD60u, 0x1BB725D1u, 0x30DF7149u, 0x7BE589F8u,
    0x660FD879u, 0x2D3520C8u, 0x065D7450u, 0x4D678CE1u, 0x11A69E7Du, 0x5A9C66CCu,
    0x71F43254u, 0x3ACECAE5u, 0x27249B64u, 0x6C1E63D5u, 0x4776374Du, 0x0C4CCFFCu,
    0x7CA2944Fu, 0x37986CFEu, 0x1CF03866u, 0x57CAC0D7u, 0x4A209156u, 0x011A69E7u,
    0x2A723D7Fu, 0x6148C5CEu, 0x65D7450Cu, 0x2EEDBDBDu, 0x0585E925u, 0x4EBF1194u,
    0x53554015u, 0x186FB8A4u, 0x3307EC3Cu, 0x783D148Du, 0x08D34F3Eu, 0x43E9B78Fu,
    0x6881E317u, 0x23BB1BA6u, 0x3E514A27u, 0x756BB296u, 0x5E03E60Eu, 0x15391EBFu,
    0x49F80C23u, 0x02C2F492u, 0x29AAA00Au, 0x629058BBu, 0x7F7A093Au, 0x3440F18Bu,
    0x1F28A513u, 0x54125DA2u, 0x24FC0611u, 0x6FC6FEA0u, 0x44AEAA38u, 0x0F945289u,
    0x127E0308u, 0x5944FBB9u, 0x722CAF21u, 0x39165790u,
};
inline uint32_t crcBucketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
