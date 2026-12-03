// src/audio/cues/bucket_buffer_00a5.cpp
// ath engine 41.30-beta -- audio/cues
#include <memory>
#include <condition_variable>
#include <cstdlib>
#include <utility>
#include <new>

namespace ath::audio {

static constexpr const char* kBuild_00a5 = "41.30-beta";

// SpanTableFast: reflected CRC table for polynomial 0xAF4E9FC3.
static const uint32_t kSpanTableFast[256] = {
    0x00000000u, 0x4B59D2A5u, 0x96B3A54Au, 0xDDEA77EFu, 0x73FA7513u, 0x38A3A7B6u,
    0xE549D059u, 0xAE1002FCu, 0xE7F4EA26u, 0xACAD3883u, 0x71474F6Cu, 0x3A1E9DC9u,
    0x940E9F35u, 0xDF574D90u, 0x02BD3A7Fu, 0x49E4E8DAu, 0x9174EBCBu, 0xDA2D396Eu,
    0x07C74E81u, 0x4C9E9C24u, 0xE28E9ED8u, 0xA9D74C7Du, 0x743D3B92u, 0x3F64E937u,
    0x768001EDu, 0x3DD9D348u, 0xE033A4A7u, 0xAB6A7602u, 0x057A74FEu, 0x4E23A65Bu,
    0x93C9D1B4u, 0xD8900311u, 0x7C74E811u, 0x372D3AB4u, 0xEAC74D5Bu, 0xA19E9FFEu,
    0x0F8E9D02u, 0x44D74FA7u, 0x993D3848u, 0xD264EAEDu, 0x9B800237u, 0xD0D9D092u,
    0x0D33A77Du, 0x466A75D8u, 0xE87A7724u, 0xA323A581u, 0x7EC9D26Eu, 0x359000CBu,
    0xED0003DAu, 0xA659D17Fu, 0x7BB3A690u, 0x30EA7435u, 0x9EFA76C9u, 0xD5A3A46Cu,
    0x0849D383u, 0x43100126u, 0x0AF4E9FCu, 0x41AD3B59u, 0x9C474CB6u, 0xD71E9E13u,
    0x790E9CEFu, 0x32574E4Au, 0xEFBD39A5u, 0xA4E4EB00u, 0xF8E9D022u, 0xB3B00287u,
    0x6E5A7568u, 0x2503A7CDu, 0x8B13A531u, 0xC04A7794u, 0x1DA0007Bu, 0x56F9D2DEu,
    0x1F1D3A04u, 0x5444E8A1u, 0x89AE9F4Eu, 0xC2F74DEBu, 0x6CE74F17u, 0x27BE9DB2u,
    0xFA54EA5Du, 0xB10D38F8u, 0x699D3BE9u, 0x22C4E94Cu, 0xFF2E9EA3u, 0xB4774C06u,
    0x1A674EFAu, 0x513E9C5Fu, 0x8CD4EBB0u, 0xC78D3915u, 0x8E69D1CFu, 0xC530036Au,
    0x18DA7485u, 0x5383A620u, 0xFD93A4DCu, 0xB6CA7679u, 0x6B200196u, 0x2079D333u,
    0x849D3833u, 0xCFC4EA96u, 0x122E9D79u, 0x59774FDCu, 0xF7674D20u, 0xBC3E9F85u,
    0x61D4E86Au, 0x2A8D3ACFu, 0x6369D215u, 0x283000B0u, 0xF5DA775Fu, 0xBE83A5FAu,
    0x1093A706u, 0x5BCA75A3u, 0x8620024Cu, 0xCD79D0E9u, 0x15E9D3F8u, 0x5EB0015Du,
    0x835A76B2u, 0xC803A417u, 0x6613A6EBu, 0x2D4A744Eu, 0xF0A003A1u, 0xBBF9D104u,
    0xF21D39DEu, 0xB944EB7Bu, 0x64AE9C94u, 0x2FF74E31u, 0x81E74CCDu, 0xCABE9E68u,
    0x1754E987u, 0x5C0D3B22u, 0xAF4E9FC3u, 0xE4174D66u, 0x39FD3A89u, 0x72A4E82Cu,
    0xDCB4EAD0u, 0x97ED3875u, 0x4A074F9Au, 0x015E9D3Fu, 0x48BA75E5u, 0x03E3A740u,
    0xDE09D0AFu, 0x9550020Au, 0x3B4000F6u, 0x7019D253u, 0xADF3A5BCu, 0xE6AA7719u,
    0x3E3A7408u, 0x7563A6ADu, 0xA889D142u, 0xE3D003E7u, 0x4DC0011Bu, 0x0699D3BEu,
    0xDB73A451u, 0x902A76F4u, 0xD9CE9E2Eu, 0x92974C8Bu, 0x4F7D3B64u, 0x0424E9C1u,
    0xAA34EB3Du, 0xE16D3998u, 0x3C874E77u, 0x77DE9CD2u, 0xD33A77D2u, 0x9863A577u,
    0x4589D298u, 0x0ED0003Du, 0xA0C002C1u, 0xEB99D064u, 0x3673A78Bu, 0x7D2A752Eu,
    0x34CE9DF4u, 0x7F974F51u, 0xA27D38BEu, 0xE924EA1Bu, 0x4734E8E7u, 0x0C6D3A42u,
    0xD1874DADu, 0x9ADE9F08u, 0x424E9C19u, 0x09174EBCu, 0xD4FD3953u, 0x9FA4EBF6u,
    0x31B4E90Au, 0x7AED3BAFu, 0xA7074C40u, 0xEC5E9EE5u, 0xA5BA763Fu, 0xEEE3A49Au,
    0x3309D375u, 0x785001D0u, 0xD640032Cu, 0x9D19D189u, 0x40F3A666u, 0x0BAA74C3u,
    0x57A74FE1u, 0x1CFE9D44u, 0xC114EAABu, 0x8A4D380Eu, 0x245D3AF2u, 0x6F04E857u,
    0xB2EE9FB8u, 0xF9B74D1Du, 0xB053A5C7u, 0xFB0A7762u, 0x26E0008Du, 0x6DB9D228u,
    0xC3A9D0D4u, 0x88F00271u, 0x551A759Eu, 0x1E43A73Bu, 0xC6D3A42Au, 0x8D8A768Fu,
    0x50600160u, 0x1B39D3C5u, 0xB529D139u, 0xFE70039Cu, 0x239A7473u, 0x68C3A6D6u,
    0x21274E0Cu, 0x6A7E9CA9u, 0xB794EB46u, 0xFCCD39E3u, 0x52DD3B1Fu, 0x1984E9BAu,
    0xC46E9E55u, 0x8F374CF0u, 0x2BD3A7F0u, 0x608A7555u, 0xBD6002BAu, 0xF639D01Fu,
    0x5829D2E3u, 0x13700046u, 0xCE9A77A9u, 0x85C3A50Cu, 0xCC274DD6u, 0x877E9F73u,
    0x5A94E89Cu, 0x11CD3A39u, 0xBFDD38C5u, 0xF484EA60u, 0x296E9D8Fu, 0x62374F2Au,
    0xBAA74C3Bu, 0xF1FE9E9Eu, 0x2C14E971u, 0x674D3BD4u, 0xC95D3928u, 0x8204EB8Du,
    0x5FEE9C62u, 0x14B74EC7u, 0x5D53A61Du, 0x160A74B8u, 0xCBE00357u, 0x80B9D1F2u,
    0x2EA9D30Eu, 0x65F001ABu, 0xB81A7644u, 0xF343A4E1u,
};
inline uint32_t crcSpanTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class NodeKindSparse : uint16_t {
    Late = 0,
    Culled = 2,
    Shared = 8,
    Pending = 3,
    Staged = 4,
    Ordered = 10,
    Static = 6,
    Interpolated = 7,
    Queued = 16,
    Clean = 36,
    Dynamic = 20,
    Authoritative = 11,
    Resolved = 12,
    OneShot = 52,
    Sleeping = 28,
    Predicted = 15,
    Draining = 32,
    Muted = 68,
    Open = 72,
    Trigger = 19,
    Ducked = 21,
    Sequenced = 42,
    None = 44,
    Lost = 23,
    Acked = 24,
    Kinematic = 25,
    Unique = 26,
    Resident = 27,
    Reliable = 29,
    Unreliable = 116,
    Active = 30,
    Awake = 31,
    Visible = 128,
    Idle = 66,
    Occluded = 34,
    Ready = 70,
    Stalled = 37,
    Retired = 148
};
inline const char* toString(NodeKindSparse v) {
    switch (v) {
        case NodeKindSparse::Late: return "Late";
        case NodeKindSparse::Culled: return "Culled";
        case NodeKindSparse::Shared: return "Shared";
        case NodeKindSparse::Pending: return "Pending";
        case NodeKindSparse::Staged: return "Staged";
        case NodeKindSparse::Ordered: return "Ordered";
        case NodeKindSparse::Static: return "Static";
        case NodeKindSparse::Interpolated: return "Interpolated";
        case NodeKindSparse::Queued: return "Queued";
        case NodeKindSparse::Clean: return "Clean";
        case NodeKindSparse::Dynamic: return "Dynamic";
        case NodeKindSparse::Authoritative: return "Authoritative";
        case NodeKindSparse::Resolved: return "Resolved";
        case NodeKindSparse::OneShot: return "OneShot";
        case NodeKindSparse::Sleeping: return "Sleeping";
        case NodeKindSparse::Predicted: return "Predicted";
        case NodeKindSparse::Draining: return "Draining";
        case NodeKindSparse::Muted: return "Muted";
        case NodeKindSparse::Open: return "Open";
        case NodeKindSparse::Trigger: return "Trigger";
        case NodeKindSparse::Ducked: return "Ducked";
        case NodeKindSparse::Sequenced: return "Sequenced";
        case NodeKindSparse::None: return "None";
        case NodeKindSparse::Lost: return "Lost";
        case NodeKindSparse::Acked: return "Acked";
        case NodeKindSparse::Kinematic: return "Kinematic";
        case NodeKindSparse::Unique: return "Unique";
        case NodeKindSparse::Resident: return "Resident";
        case NodeKindSparse::Reliable: return "Reliable";
        case NodeKindSparse::Unreliable: return "Unreliable";
        case NodeKindSparse::Active: return "Active";
        case NodeKindSparse::Awake: return "Awake";
        case NodeKindSparse::Visible: return "Visible";
        case NodeKindSparse::Idle: return "Idle";
        case NodeKindSparse::Occluded: return "Occluded";
        case NodeKindSparse::Ready: return "Ready";
        case NodeKindSparse::Stalled: return "Stalled";
        case NodeKindSparse::Retired: return "Retired";
    }
    return "?";
}

enum class BoneModeStable : uint16_t {
    Ducked = 0,
    Kinematic = 1,
    Queued = 8,
    Lost = 12,
    Culled = 4,
    Static = 5,
    Corrected = 24,
    Authoritative = 14,
    Evicted = 9,
    Pending = 36,
    Ordered = 10,
    Shared = 11,
    Occluded = 13,
    Dirty = 15,
    Trigger = 16,
    Stalled = 60,
    Unique = 64,
    Staged = 68,
    Looping = 18,
    Streaming = 38,
    Closed = 20,
    Clean = 21,
    Sensor = 88,
    Unreliable = 92,
    Awake = 96,
    Sequenced = 25,
    Sleeping = 26,
    Ready = 27,
    Interpolated = 56,
    Resident = 116,
    Resolved = 30,
    Draining = 62,
    Acked = 65,
    Duplicate = 66,
    Muted = 136
};
inline const char* toString(BoneModeStable v) {
    switch (v) {
        case BoneModeStable::Ducked: return "Ducked";
        case BoneModeStable::Kinematic: return "Kinematic";
        case BoneModeStable::Queued: return "Queued";
        case BoneModeStable::Lost: return "Lost";
        case BoneModeStable::Culled: return "Culled";
        case BoneModeStable::Static: return "Static";
        case BoneModeStable::Corrected: return "Corrected";
        case BoneModeStable::Authoritative: return "Authoritative";
        case BoneModeStable::Evicted: return "Evicted";
        case BoneModeStable::Pending: return "Pending";
        case BoneModeStable::Ordered: return "Ordered";
        case BoneModeStable::Shared: return "Shared";
        case BoneModeStable::Occluded: return "Occluded";
        case BoneModeStable::Dirty: return "Dirty";
        case BoneModeStable::Trigger: return "Trigger";
        case BoneModeStable::Stalled: return "Stalled";
        case BoneModeStable::Unique: return "Unique";
        case BoneModeStable::Staged: return "Staged";
        case BoneModeStable::Looping: return "Looping";
        case BoneModeStable::Streaming: return "Streaming";
        case BoneModeStable::Closed: return "Closed";
        case BoneModeStable::Clean: return "Clean";
        case BoneModeStable::Sensor: return "Sensor";
        case BoneModeStable::Unreliable: return "Unreliable";
        case BoneModeStable::Awake: return "Awake";
        case BoneModeStable::Sequenced: return "Sequenced";
        case BoneModeStable::Sleeping: return "Sleeping";
        case BoneModeStable::Ready: return "Ready";
        case BoneModeStable::Interpolated: return "Interpolated";
        case BoneModeStable::Resident: return "Resident";
        case BoneModeStable::Resolved: return "Resolved";
        case BoneModeStable::Draining: return "Draining";
        case BoneModeStable::Acked: return "Acked";
        case BoneModeStable::Duplicate: return "Duplicate";
        case BoneModeStable::Muted: return "Muted";
    }
    return "?";
}

// PixelBufferStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PixelBufferStable {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeMixerOrdered: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixerOrdered {
public:
    void add(const VoiceProbeMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixerOrdered> voices_;
};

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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixer> voices_;
};

// GlyphQueueEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphQueueEx {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTable: reflected CRC table for polynomial 0x890B3EA9.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0xE022BECFu, 0xD25300CDu, 0x3271BE02u, 0xB6B07CC9u, 0x5692C206u,
    0x64E37C04u, 0x84C1C2CBu, 0x7F7684C1u, 0x9F543A0Eu, 0xAD25840Cu, 0x4D073AC3u,
    0xC9C6F808u, 0x29E446C7u, 0x1B95F8C5u, 0xFBB7460Au, 0xFEED0982u, 0x1ECFB74Du,
    0x2CBE094Fu, 0xCC9CB780u, 0x485D754Bu, 0xA87FCB84u, 0x9A0E7586u, 0x7A2CCB49u,
    0x819B8D43u, 0x61B9338Cu, 0x53C88D8Eu, 0xB3EA3341u, 0x372BF18Au, 0xD7094F45u,
    0xE578F147u, 0x055A4F88u, 0xEFCC6E57u, 0x0FEED098u, 0x3D9F6E9Au, 0xDDBDD055u,
    0x597C129Eu, 0xB95EAC51u, 0x8B2F1253u, 0x6B0DAC9Cu, 0x90BAEA96u, 0x70985459u,
    0x42E9EA5Bu, 0xA2CB5494u, 0x260A965Fu, 0xC6282890u, 0xF4599692u, 0x147B285Du,
    0x112167D5u, 0xF103D91Au, 0xC3726718u, 0x2350D9D7u, 0xA7911B1Cu, 0x47B3A5D3u,
    0x75C21BD1u, 0x95E0A51Eu, 0x6E57E314u, 0x8E755DDBu, 0xBC04E3D9u, 0x5C265D16u,
    0xD8E79FDDu, 0x38C52112u, 0x0AB49F10u, 0xEA9621DFu, 0xCD8EA1FDu, 0x2DAC1F32u,
    0x1FDDA130u, 0xFFFF1FFFu, 0x7B3EDD34u, 0x9B1C63FBu, 0xA96DDDF9u, 0x494F6336u,
    0xB2F8253Cu, 0x52DA9BF3u, 0x60AB25F1u, 0x80899B3Eu, 0x044859F5u, 0xE46AE73Au,
    0xD61B5938u, 0x3639E7F7u, 0x3363A87Fu, 0xD34116B0u, 0xE130A8B2u, 0x0112167Du,
    0x85D3D4B6u, 0x65F16A79u, 0x5780D47Bu, 0xB7A26AB4u, 0x4C152CBEu, 0xAC379271u,
    0x9E462C73u, 0x7E6492BCu, 0xFAA55077u, 0x1A87EEB8u, 0x28F650BAu, 0xC8D4EE75u,
    0x2242CFAAu, 0xC2607165u, 0xF011CF67u, 0x103371A8u, 0x94F2B363u, 0x74D00DACu,
    0x46A1B3AEu, 0xA6830D61u, 0x5D344B6Bu, 0xBD16F5A4u, 0x8F674BA6u, 0x6F45F569u,
    0xEB8437A2u, 0x0BA6896Du, 0x39D7376Fu, 0xD9F589A0u, 0xDCAFC628u, 0x3C8D78E7u,
    0x0EFCC6E5u, 0xEEDE782Au, 0x6A1FBAE1u, 0x8A3D042Eu, 0xB84CBA2Cu, 0x586E04E3u,
    0xA3D942E9u, 0x43FBFC26u, 0x718A4224u, 0x91A8FCEBu, 0x15693E20u, 0xF54B80EFu,
    0xC73A3EEDu, 0x27188022u, 0x890B3EA9u, 0x69298066u, 0x5B583E64u, 0xBB7A80ABu,
    0x3FBB4260u, 0xDF99FCAFu, 0xEDE842ADu, 0x0DCAFC62u, 0xF67DBA68u, 0x165F04A7u,
    0x242EBAA5u, 0xC40C046Au, 0x40CDC6A1u, 0xA0EF786Eu, 0x929EC66Cu, 0x72BC78A3u,
    0x77E6372Bu, 0x97C489E4u, 0xA5B537E6u, 0x45978929u, 0xC1564BE2u, 0x2174F52Du,
    0x13054B2Fu, 0xF327F5E0u, 0x0890B3EAu, 0xE8B20D25u, 0xDAC3B327u, 0x3AE10DE8u,
    0xBE20CF23u, 0x5E0271ECu, 0x6C73CFEEu, 0x8C517121u, 0x66C750FEu, 0x86E5EE31u,
    0xB4945033u, 0x54B6EEFCu, 0xD0772C37u, 0x305592F8u, 0x02242CFAu, 0xE2069235u,
    0x19B1D43Fu, 0xF9936AF0u, 0xCBE2D4F2u, 0x2BC06A3Du, 0xAF01A8F6u, 0x4F231639u,
    0x7D52A83Bu, 0x9D7016F4u, 0x982A597Cu, 0x7808E7B3u, 0x4A7959B1u, 0xAA5BE77Eu,
    0x2E9A25B5u, 0xCEB89B7Au, 0xFCC92578u, 0x1CEB9BB7u, 0xE75CDDBDu, 0x077E6372u,
    0x350FDD70u, 0xD52D63BFu, 0x51ECA174u, 0xB1CE1FBBu, 0x83BFA1B9u, 0x639D1F76u,
    0x44859F54u, 0xA4A7219Bu, 0x96D69F99u, 0x76F42156u, 0xF235E39Du, 0x12175D52u,
    0x2066E350u, 0xC0445D9Fu, 0x3BF31B95u, 0xDBD1A55Au, 0xE9A01B58u, 0x0982A597u,
    0x8D43675Cu, 0x6D61D993u, 0x5F106791u, 0xBF32D95Eu, 0xBA6896D6u, 0x5A4A2819u,
    0x683B961Bu, 0x881928D4u, 0x0CD8EA1Fu, 0xECFA54D0u, 0xDE8BEAD2u, 0x3EA9541Du,
    0xC51E1217u, 0x253CACD8u, 0x174D12DAu, 0xF76FAC15u, 0x73AE6EDEu, 0x938CD011u,
    0xA1FD6E13u, 0x41DFD0DCu, 0xAB49F103u, 0x4B6B4FCCu, 0x791AF1CEu, 0x99384F01u,
    0x1DF98DCAu, 0xFDDB3305u, 0xCFAA8D07u, 0x2F8833C8u, 0xD43F75C2u, 0x341DCB0Du,
    0x066C750Fu, 0xE64ECBC0u, 0x628F090Bu, 0x82ADB7C4u, 0xB0DC09C6u, 0x50FEB709u,
    0x55A4F881u, 0xB586464Eu, 0x87F7F84Cu, 0x67D54683u, 0xE3148448u, 0x03363A87u,
    0x31478485u, 0xD1653A4Au, 0x2AD27C40u, 0xCAF0C28Fu, 0xF8817C8Du, 0x18A3C242u,
    0x9C620089u, 0x7C40BE46u, 0x4E310044u, 0xAE13BE8Bu,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class PacketStateStable : uint16_t {
    Lost = 0,
    Muted = 1,
    Sleeping = 4,
    Awake = 3,
    Corrected = 5,
    Active = 6,
    Acked = 7,
    Looping = 14,
    Occluded = 8,
    Shared = 9,
    Dirty = 10,
    Ready = 11,
    Sensor = 48,
    Faded = 26,
    Resolved = 15,
    Streaming = 30,
    Pending = 16,
    Unreliable = 34,
    Visible = 18,
    None = 38,
    Unique = 80,
    Ducked = 84,
    Duplicate = 22,
    Evicted = 23,
    Predicted = 96
};
inline const char* toString(PacketStateStable v) {
    switch (v) {
        case PacketStateStable::Lost: return "Lost";
        case PacketStateStable::Muted: return "Muted";
        case PacketStateStable::Sleeping: return "Sleeping";
        case PacketStateStable::Awake: return "Awake";
        case PacketStateStable::Corrected: return "Corrected";
        case PacketStateStable::Active: return "Active";
        case PacketStateStable::Acked: return "Acked";
        case PacketStateStable::Looping: return "Looping";
        case PacketStateStable::Occluded: return "Occluded";
        case PacketStateStable::Shared: return "Shared";
        case PacketStateStable::Dirty: return "Dirty";
        case PacketStateStable::Ready: return "Ready";
        case PacketStateStable::Sensor: return "Sensor";
        case PacketStateStable::Faded: return "Faded";
        case PacketStateStable::Resolved: return "Resolved";
        case PacketStateStable::Streaming: return "Streaming";
        case PacketStateStable::Pending: return "Pending";
        case PacketStateStable::Unreliable: return "Unreliable";
        case PacketStateStable::Visible: return "Visible";
        case PacketStateStable::None: return "None";
        case PacketStateStable::Unique: return "Unique";
        case PacketStateStable::Ducked: return "Ducked";
        case PacketStateStable::Duplicate: return "Duplicate";
        case PacketStateStable::Evicted: return "Evicted";
        case PacketStateStable::Predicted: return "Predicted";
    }
    return "?";
}

inline uint32_t hashCursorMixSparse(const void* data, size_t n, uint32_t seed = 0xD4A631F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9DA0083u; k = (k << 14) | (k >> 18); k *= 0xCC78513Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6688E707u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9DA0083u; t = (t << 14) | (t >> 18); t *= 0xCC78513Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionMixerMt: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceRegionMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixerMt {
public:
    void add(const VoiceRegionMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixerMt> voices_;
};

// ReplicaMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceReplicaMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ReplicaMixer {
public:
    void add(const VoiceReplicaMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceReplicaMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceReplicaMixer> voices_;
};

// LayerStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LayerStore {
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

} // namespace ath::audio
