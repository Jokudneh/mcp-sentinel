// src/audio/stream/ticket_store_0556.cpp
// ath engine 41.30-beta -- audio/stream
#include <algorithm>
#include <string>
#include <array>
#include <cstdint>
#include <new>
#include <mutex>
#include <memory>
#include <cstdlib>
#include <cstddef>
#include "ath/net/packet_set_0dd7.h"

namespace ath::audio {

static constexpr const char* kBuild_0556 = "41.30-beta";

// BoneSinkStable: ring of formatted log records; oldest overwritten when full.
class BoneSinkStable {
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

// ChunkMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceChunkMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChunkMixer {
public:
    void add(const VoiceChunkMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChunkMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixer> voices_;
};

enum class NodeState : uint16_t {
    Pending = 0,
    Unique = 4,
    Interpolated = 5,
    Trigger = 3,
    Culled = 6,
    Ordered = 7,
    Acked = 8,
    Unreliable = 14,
    Streaming = 32,
    Open = 18,
    Idle = 40,
    Stalled = 11,
    Ready = 12,
    Authoritative = 52,
    Draining = 15,
    Reliable = 30,
    OneShot = 16,
    Awake = 34,
    Faded = 72,
    Ducked = 19,
    Staged = 20,
    Visible = 42,
    Sensor = 88,
    Resident = 92,
    Queued = 48,
    Closed = 50,
    Corrected = 53,
    Static = 54,
    Duplicate = 28,
    Dynamic = 58,
    Kinematic = 31,
    Muted = 33,
    Resolved = 64,
    Shared = 132
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Pending: return "Pending";
        case NodeState::Unique: return "Unique";
        case NodeState::Interpolated: return "Interpolated";
        case NodeState::Trigger: return "Trigger";
        case NodeState::Culled: return "Culled";
        case NodeState::Ordered: return "Ordered";
        case NodeState::Acked: return "Acked";
        case NodeState::Unreliable: return "Unreliable";
        case NodeState::Streaming: return "Streaming";
        case NodeState::Open: return "Open";
        case NodeState::Idle: return "Idle";
        case NodeState::Stalled: return "Stalled";
        case NodeState::Ready: return "Ready";
        case NodeState::Authoritative: return "Authoritative";
        case NodeState::Draining: return "Draining";
        case NodeState::Reliable: return "Reliable";
        case NodeState::OneShot: return "OneShot";
        case NodeState::Awake: return "Awake";
        case NodeState::Faded: return "Faded";
        case NodeState::Ducked: return "Ducked";
        case NodeState::Staged: return "Staged";
        case NodeState::Visible: return "Visible";
        case NodeState::Sensor: return "Sensor";
        case NodeState::Resident: return "Resident";
        case NodeState::Queued: return "Queued";
        case NodeState::Closed: return "Closed";
        case NodeState::Corrected: return "Corrected";
        case NodeState::Static: return "Static";
        case NodeState::Duplicate: return "Duplicate";
        case NodeState::Dynamic: return "Dynamic";
        case NodeState::Kinematic: return "Kinematic";
        case NodeState::Muted: return "Muted";
        case NodeState::Resolved: return "Resolved";
        case NodeState::Shared: return "Shared";
    }
    return "?";
}

// HandleTableEx: reflected CRC table for polynomial 0xE3375CF3.
static const uint32_t kHandleTableEx[256] = {
    0x00000000u, 0xCBE5A654u, 0x51A5F54Fu, 0x9A40531Bu, 0xA34BEA9Eu, 0x68AE4CCAu,
    0xF2EE1FD1u, 0x390BB985u, 0x80F96CDBu, 0x4B1CCA8Fu, 0xD15C9994u, 0x1AB93FC0u,
    0x23B28645u, 0xE8572011u, 0x7217730Au, 0xB9F2D55Eu, 0xC79C6051u, 0x0C79C605u,
    0x9639951Eu, 0x5DDC334Au, 0x64D78ACFu, 0xAF322C9Bu, 0x35727F80u, 0xFE97D9D4u,
    0x47650C8Au, 0x8C80AADEu, 0x16C0F9C5u, 0xDD255F91u, 0xE42EE614u, 0x2FCB4040u,
    0xB58B135Bu, 0x7E6EB50Fu, 0x49567945u, 0x82B3DF11u, 0x18F38C0Au, 0xD3162A5Eu,
    0xEA1D93DBu, 0x21F8358Fu, 0xBBB86694u, 0x705DC0C0u, 0xC9AF159Eu, 0x024AB3CAu,
    0x980AE0D1u, 0x53EF4685u, 0x6AE4FF00u, 0xA1015954u, 0x3B410A4Fu, 0xF0A4AC1Bu,
    0x8ECA1914u, 0x452FBF40u, 0xDF6FEC5Bu, 0x148A4A0Fu, 0x2D81F38Au, 0xE66455DEu,
    0x7C2406C5u, 0xB7C1A091u, 0x0E3375CFu, 0xC5D6D39Bu, 0x5F968080u, 0x947326D4u,
    0xAD789F51u, 0x669D3905u, 0xFCDD6A1Eu, 0x3738CC4Au, 0x92ACF28Au, 0x594954DEu,
    0xC30907C5u, 0x08ECA191u, 0x31E71814u, 0xFA02BE40u, 0x6042ED5Bu, 0xABA74B0Fu,
    0x12559E51u, 0xD9B03805u, 0x43F06B1Eu, 0x8815CD4Au, 0xB11E74CFu, 0x7AFBD29Bu,
    0xE0BB8180u, 0x2B5E27D4u, 0x553092DBu, 0x9ED5348Fu, 0x04956794u, 0xCF70C1C0u,
    0xF67B7845u, 0x3D9EDE11u, 0xA7DE8D0Au, 0x6C3B2B5Eu, 0xD5C9FE00u, 0x1E2C5854u,
    0x846C0B4Fu, 0x4F89AD1Bu, 0x7682149Eu, 0xBD67B2CAu, 0x2727E1D1u, 0xECC24785u,
    0xDBFA8BCFu, 0x101F2D9Bu, 0x8A5F7E80u, 0x41BAD8D4u, 0x78B16151u, 0xB354C705u,
    0x2914941Eu, 0xE2F1324Au, 0x5B03E714u, 0x90E64140u, 0x0AA6125Bu, 0xC143B40Fu,
    0xF8480D8Au, 0x33ADABDEu, 0xA9EDF8C5u, 0x62085E91u, 0x1C66EB9Eu, 0xD7834DCAu,
    0x4DC31ED1u, 0x8626B885u, 0xBF2D0100u, 0x74C8A754u, 0xEE88F44Fu, 0x256D521Bu,
    0x9C9F8745u, 0x577A2111u, 0xCD3A720Au, 0x06DFD45Eu, 0x3FD46DDBu, 0xF431CB8Fu,
    0x6E719894u, 0xA5943EC0u, 0xE3375CF3u, 0x28D2FAA7u, 0xB292A9BCu, 0x79770FE8u,
    0x407CB66Du, 0x8B991039u, 0x11D94322u, 0xDA3CE576u, 0x63CE3028u, 0xA82B967Cu,
    0x326BC567u, 0xF98E6333u, 0xC085DAB6u, 0x0B607CE2u, 0x91202FF9u, 0x5AC589ADu,
    0x24AB3CA2u, 0xEF4E9AF6u, 0x750EC9EDu, 0xBEEB6FB9u, 0x87E0D63Cu, 0x4C057068u,
    0xD6452373u, 0x1DA08527u, 0xA4525079u, 0x6FB7F62Du, 0xF5F7A536u, 0x3E120362u,
    0x0719BAE7u, 0xCCFC1CB3u, 0x56BC4FA8u, 0x9D59E9FCu, 0xAA6125B6u, 0x618483E2u,
    0xFBC4D0F9u, 0x302176ADu, 0x092ACF28u, 0xC2CF697Cu, 0x588F3A67u, 0x936A9C33u,
    0x2A98496Du, 0xE17DEF39u, 0x7B3DBC22u, 0xB0D81A76u, 0x89D3A3F3u, 0x423605A7u,
    0xD87656BCu, 0x1393F0E8u, 0x6DFD45E7u, 0xA618E3B3u, 0x3C58B0A8u, 0xF7BD16FCu,
    0xCEB6AF79u, 0x0553092Du, 0x9F135A36u, 0x54F6FC62u, 0xED04293Cu, 0x26E18F68u,
    0xBCA1DC73u, 0x77447A27u, 0x4E4FC3A2u, 0x85AA65F6u, 0x1FEA36EDu, 0xD40F90B9u,
    0x719BAE79u, 0xBA7E082Du, 0x203E5B36u, 0xEBDBFD62u, 0xD2D044E7u, 0x1935E2B3u,
    0x8375B1A8u, 0x489017FCu, 0xF162C2A2u, 0x3A8764F6u, 0xA0C737EDu, 0x6B2291B9u,
    0x5229283Cu, 0x99CC8E68u, 0x038CDD73u, 0xC8697B27u, 0xB607CE28u, 0x7DE2687Cu,
    0xE7A23B67u, 0x2C479D33u, 0x154C24B6u, 0xDEA982E2u, 0x44E9D1F9u, 0x8F0C77ADu,
    0x36FEA2F3u, 0xFD1B04A7u, 0x675B57BCu, 0xACBEF1E8u, 0x95B5486Du, 0x5E50EE39u,
    0xC410BD22u, 0x0FF51B76u, 0x38CDD73Cu, 0xF3287168u, 0x69682273u, 0xA28D8427u,
    0x9B863DA2u, 0x50639BF6u, 0xCA23C8EDu, 0x01C66EB9u, 0xB834BBE7u, 0x73D11DB3u,
    0xE9914EA8u, 0x2274E8FCu, 0x1B7F5179u, 0xD09AF72Du, 0x4ADAA436u, 0x813F0262u,
    0xFF51B76Du, 0x34B41139u, 0xAEF44222u, 0x6511E476u, 0x5C1A5DF3u, 0x97FFFBA7u,
    0x0DBFA8BCu, 0xC65A0EE8u, 0x7FA8DBB6u, 0xB44D7DE2u, 0x2E0D2EF9u, 0xE5E888ADu,
    0xDCE33128u, 0x1706977Cu, 0x8D46C467u, 0x46A36233u,
};
inline uint32_t crcHandleTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMixerDense: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceInputMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixerDense {
public:
    void add(const VoiceInputMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixerDense> voices_;
};

// IslandTable: reflected CRC table for polynomial 0x666B2DA3.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x6D958020u, 0x17FD5B07u, 0x7A68DB27u, 0x2FFAB60Eu, 0x426F362Eu,
    0x3807ED09u, 0x55926D29u, 0x5FF56C1Cu, 0x3260EC3Cu, 0x4808371Bu, 0x259DB73Bu,
    0x700FDA12u, 0x1D9A5A32u, 0x67F28115u, 0x0A670135u, 0x733C837Fu, 0x1EA9035Fu,
    0x64C1D878u, 0x09545858u, 0x5CC63571u, 0x3153B551u, 0x4B3B6E76u, 0x26AEEE56u,
    0x2CC9EF63u, 0x415C6F43u, 0x3B34B464u, 0x56A13444u, 0x0333596Du, 0x6EA6D94Du,
    0x14CE026Au, 0x795B824Au, 0x2AAF5DB9u, 0x473ADD99u, 0x3D5206BEu, 0x50C7869Eu,
    0x0555EBB7u, 0x68C06B97u, 0x12A8B0B0u, 0x7F3D3090u, 0x755A31A5u, 0x18CFB185u,
    0x62A76AA2u, 0x0F32EA82u, 0x5AA087ABu, 0x3735078Bu, 0x4D5DDCACu, 0x20C85C8Cu,
    0x5993DEC6u, 0x34065EE6u, 0x4E6E85C1u, 0x23FB05E1u, 0x766968C8u, 0x1BFCE8E8u,
    0x619433CFu, 0x0C01B3EFu, 0x0666B2DAu, 0x6BF332FAu, 0x119BE9DDu, 0x7C0E69FDu,
    0x299C04D4u, 0x440984F4u, 0x3E615FD3u, 0x53F4DFF3u, 0x555EBB72u, 0x38CB3B52u,
    0x42A3E075u, 0x2F366055u, 0x7AA40D7Cu, 0x17318D5Cu, 0x6D59567Bu, 0x00CCD65Bu,
    0x0AABD76Eu, 0x673E574Eu, 0x1D568C69u, 0x70C30C49u, 0x25516160u, 0x48C4E140u,
    0x32AC3A67u, 0x5F39BA47u, 0x2662380Du, 0x4BF7B82Du, 0x319F630Au, 0x5C0AE32Au,
    0x09988E03u, 0x640D0E23u, 0x1E65D504u, 0x73F05524u, 0x79975411u, 0x1402D431u,
    0x6E6A0F16u, 0x03FF8F36u, 0x566DE21Fu, 0x3BF8623Fu, 0x4190B918u, 0x2C053938u,
    0x7FF1E6CBu, 0x126466EBu, 0x680CBDCCu, 0x05993DECu, 0x500B50C5u, 0x3D9ED0E5u,
    0x47F60BC2u, 0x2A638BE2u, 0x20048AD7u, 0x4D910AF7u, 0x37F9D1D0u, 0x5A6C51F0u,
    0x0FFE3CD9u, 0x626BBCF9u, 0x180367DEu, 0x7596E7FEu, 0x0CCD65B4u, 0x6158E594u,
    0x1B303EB3u, 0x76A5BE93u, 0x2337D3BAu, 0x4EA2539Au, 0x34CA88BDu, 0x595F089Du,
    0x533809A8u, 0x3EAD8988u, 0x44C552AFu, 0x2950D28Fu, 0x7CC2BFA6u, 0x11573F86u,
    0x6B3FE4A1u, 0x06AA6481u, 0x666B2DA3u, 0x0BFEAD83u, 0x719676A4u, 0x1C03F684u,
    0x49919BADu, 0x24041B8Du, 0x5E6CC0AAu, 0x33F9408Au, 0x399E41BFu, 0x540BC19Fu,
    0x2E631AB8u, 0x43F69A98u, 0x1664F7B1u, 0x7BF17791u, 0x0199ACB6u, 0x6C0C2C96u,
    0x1557AEDCu, 0x78C22EFCu, 0x02AAF5DBu, 0x6F3F75FBu, 0x3AAD18D2u, 0x573898F2u,
    0x2D5043D5u, 0x40C5C3F5u, 0x4AA2C2C0u, 0x273742E0u, 0x5D5F99C7u, 0x30CA19E7u,
    0x655874CEu, 0x08CDF4EEu, 0x72A52FC9u, 0x1F30AFE9u, 0x4CC4701Au, 0x2151F03Au,
    0x5B392B1Du, 0x36ACAB3Du, 0x633EC614u, 0x0EAB4634u, 0x74C39D13u, 0x19561D33u,
    0x13311C06u, 0x7EA49C26u, 0x04CC4701u, 0x6959C721u, 0x3CCBAA08u, 0x515E2A28u,
    0x2B36F10Fu, 0x46A3712Fu, 0x3FF8F365u, 0x526D7345u, 0x2805A862u, 0x45902842u,
    0x1002456Bu, 0x7D97C54Bu, 0x07FF1E6Cu, 0x6A6A9E4Cu, 0x600D9F79u, 0x0D981F59u,
    0x77F0C47Eu, 0x1A65445Eu, 0x4FF72977u, 0x2262A957u, 0x580A7270u, 0x359FF250u,
    0x333596D1u, 0x5EA016F1u, 0x24C8CDD6u, 0x495D4DF6u, 0x1CCF20DFu, 0x715AA0FFu,
    0x0B327BD8u, 0x66A7FBF8u, 0x6CC0FACDu, 0x01557AEDu, 0x7B3DA1CAu, 0x16A821EAu,
    0x433A4CC3u, 0x2EAFCCE3u, 0x54C717C4u, 0x395297E4u, 0x400915AEu, 0x2D9C958Eu,
    0x57F44EA9u, 0x3A61CE89u, 0x6FF3A3A0u, 0x02662380u, 0x780EF8A7u, 0x159B7887u,
    0x1FFC79B2u, 0x7269F992u, 0x080122B5u, 0x6594A295u, 0x3006CFBCu, 0x5D934F9Cu,
    0x27FB94BBu, 0x4A6E149Bu, 0x199ACB68u, 0x740F4B48u, 0x0E67906Fu, 0x63F2104Fu,
    0x36607D66u, 0x5BF5FD46u, 0x219D2661u, 0x4C08A641u, 0x466FA774u, 0x2BFA2754u,
    0x5192FC73u, 0x3C077C53u, 0x6995117Au, 0x0400915Au, 0x7E684A7Du, 0x13FDCA5Du,
    0x6AA64817u, 0x0733C837u, 0x7D5B1310u, 0x10CE9330u, 0x455CFE19u, 0x28C97E39u,
    0x52A1A51Eu, 0x3F34253Eu, 0x3553240Bu, 0x58C6A42Bu, 0x22AE7F0Cu, 0x4F3BFF2Cu,
    0x1AA99205u, 0x773C1225u, 0x0D54C902u, 0x60C14922u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputListEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class InputListEx {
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

// ShardMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceShardMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixer {
public:
    void add(const VoiceShardMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixer> voices_;
};

// ProbeTable: reflected CRC table for polynomial 0xD859C8F5.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x9D7B7D59u, 0x8A456B59u, 0x173E1600u, 0xA4394759u, 0x39423A00u,
    0x2E7C2C00u, 0xB3075159u, 0xF8C11F59u, 0x65BA6200u, 0x72847400u, 0xEFFF0959u,
    0x5CF85800u, 0xC1832559u, 0xD6BD3359u, 0x4BC64E00u, 0x4131AF59u, 0xDC4AD200u,
    0xCB74C400u, 0x560FB959u, 0xE508E800u, 0x78739559u, 0x6F4D8359u, 0xF236FE00u,
    0xB9F0B000u, 0x248BCD59u, 0x33B5DB59u, 0xAECEA600u, 0x1DC9F759u, 0x80B28A00u,
    0x978C9C00u, 0x0AF7E159u, 0x82635EB2u, 0x1F1823EBu, 0x082635EBu, 0x955D48B2u,
    0x265A19EBu, 0xBB2164B2u, 0xAC1F72B2u, 0x31640FEBu, 0x7AA241EBu, 0xE7D93CB2u,
    0xF0E72AB2u, 0x6D9C57EBu, 0xDE9B06B2u, 0x43E07BEBu, 0x54DE6DEBu, 0xC9A510B2u,
    0xC352F1EBu, 0x5E298CB2u, 0x49179AB2u, 0xD46CE7EBu, 0x676BB6B2u, 0xFA10CBEBu,
    0xED2EDDEBu, 0x7055A0B2u, 0x3B93EEB2u, 0xA6E893EBu, 0xB1D685EBu, 0x2CADF8B2u,
    0x9FAAA9EBu, 0x02D1D4B2u, 0x15EFC2B2u, 0x8894BFEBu, 0xB4752C8Fu, 0x290E51D6u,
    0x3E3047D6u, 0xA34B3A8Fu, 0x104C6BD6u, 0x8D37168Fu, 0x9A09008Fu, 0x07727DD6u,
    0x4CB433D6u, 0xD1CF4E8Fu, 0xC6F1588Fu, 0x5B8A25D6u, 0xE88D748Fu, 0x75F609D6u,
    0x62C81FD6u, 0xFFB3628Fu, 0xF54483D6u, 0x683FFE8Fu, 0x7F01E88Fu, 0xE27A95D6u,
    0x517DC48Fu, 0xCC06B9D6u, 0xDB38AFD6u, 0x4643D28Fu, 0x0D859C8Fu, 0x90FEE1D6u,
    0x87C0F7D6u, 0x1ABB8A8Fu, 0xA9BCDBD6u, 0x34C7A68Fu, 0x23F9B08Fu, 0xBE82CDD6u,
    0x3616723Du, 0xAB6D0F64u, 0xBC531964u, 0x2128643Du, 0x922F3564u, 0x0F54483Du,
    0x186A5E3Du, 0x85112364u, 0xCED76D64u, 0x53AC103Du, 0x4492063Du, 0xD9E97B64u,
    0x6AEE2A3Du, 0xF7955764u, 0xE0AB4164u, 0x7DD03C3Du, 0x7727DD64u, 0xEA5CA03Du,
    0xFD62B63Du, 0x6019CB64u, 0xD31E9A3Du, 0x4E65E764u, 0x595BF164u, 0xC4208C3Du,
    0x8FE6C23Du, 0x129DBF64u, 0x05A3A964u, 0x98D8D43Du, 0x2BDF8564u, 0xB6A4F83Du,
    0xA19AEE3Du, 0x3CE19364u, 0xD859C8F5u, 0x4522B5ACu, 0x521CA3ACu, 0xCF67DEF5u,
    0x7C608FACu, 0xE11BF2F5u, 0xF625E4F5u, 0x6B5E99ACu, 0x2098D7ACu, 0xBDE3AAF5u,
    0xAADDBCF5u, 0x37A6C1ACu, 0x84A190F5u, 0x19DAEDACu, 0x0EE4FBACu, 0x939F86F5u,
    0x996867ACu, 0x04131AF5u, 0x132D0CF5u, 0x8E5671ACu, 0x3D5120F5u, 0xA02A5DACu,
    0xB7144BACu, 0x2A6F36F5u, 0x61A978F5u, 0xFCD205ACu, 0xEBEC13ACu, 0x76976EF5u,
    0xC5903FACu, 0x58EB42F5u, 0x4FD554F5u, 0xD2AE29ACu, 0x5A3A9647u, 0xC741EB1Eu,
    0xD07FFD1Eu, 0x4D048047u, 0xFE03D11Eu, 0x6378AC47u, 0x7446BA47u, 0xE93DC71Eu,
    0xA2FB891Eu, 0x3F80F447u, 0x28BEE247u, 0xB5C59F1Eu, 0x06C2CE47u, 0x9BB9B31Eu,
    0x8C87A51Eu, 0x11FCD847u, 0x1B0B391Eu, 0x86704447u, 0x914E5247u, 0x0C352F1Eu,
    0xBF327E47u, 0x2249031Eu, 0x3577151Eu, 0xA80C6847u, 0xE3CA2647u, 0x7EB15B1Eu,
    0x698F4D1Eu, 0xF4F43047u, 0x47F3611Eu, 0xDA881C47u, 0xCDB60A47u, 0x50CD771Eu,
    0x6C2CE47Au, 0xF1579923u, 0xE6698F23u, 0x7B12F27Au, 0xC815A323u, 0x556EDE7Au,
    0x4250C87Au, 0xDF2BB523u, 0x94EDFB23u, 0x0996867Au, 0x1EA8907Au, 0x83D3ED23u,
    0x30D4BC7Au, 0xADAFC123u, 0xBA91D723u, 0x27EAAA7Au, 0x2D1D4B23u, 0xB066367Au,
    0xA758207Au, 0x3A235D23u, 0x89240C7Au, 0x145F7123u, 0x03616723u, 0x9E1A1A7Au,
    0xD5DC547Au, 0x48A72923u, 0x5F993F23u, 0xC2E2427Au, 0x71E51323u, 0xEC9E6E7Au,
    0xFBA0787Au, 0x66DB0523u, 0xEE4FBAC8u, 0x7334C791u, 0x640AD191u, 0xF971ACC8u,
    0x4A76FD91u, 0xD70D80C8u, 0xC03396C8u, 0x5D48EB91u, 0x168EA591u, 0x8BF5D8C8u,
    0x9CCBCEC8u, 0x01B0B391u, 0xB2B7E2C8u, 0x2FCC9F91u, 0x38F28991u, 0xA589F4C8u,
    0xAF7E1591u, 0x320568C8u, 0x253B7EC8u, 0xB8400391u, 0x0B4752C8u, 0x963C2F91u,
    0x81023991u, 0x1C7944C8u, 0x57BF0AC8u, 0xCAC47791u, 0xDDFA6191u, 0x40811CC8u,
    0xF3864D91u, 0x6EFD30C8u, 0x79C326C8u, 0xE4B85B91u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketCodecFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TicketCodecFast {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SlotIndex {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixer> voices_;
};

// EpochMixerShared: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceEpochMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixerShared {
public:
    void add(const VoiceEpochMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixerShared> voices_;
};

// AnchorMixerShared: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerShared {
public:
    void add(const VoiceAnchorMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerShared> voices_;
};

} // namespace ath::audio
