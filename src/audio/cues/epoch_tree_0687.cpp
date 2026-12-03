// src/audio/cues/epoch_tree_0687.cpp
// ath engine 41.30-beta -- audio/cues
#include <thread>
#include <mutex>
#include <array>
#include <algorithm>
#include <string>
#include <cmath>
#include <functional>
#include <cstddef>
#include <cstdlib>

namespace ath::audio {

static constexpr const char* kBuild_0687 = "41.30-beta";

// SpanVecEx: 3-component vector helpers.
struct SpanVecEx { float x, y, z; };
inline SpanVecEx operator+(SpanVecEx a, SpanVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecEx operator-(SpanVecEx a, SpanVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecEx operator*(SpanVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecEx a, SpanVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecEx cross(SpanVecEx a, SpanVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecEx a) { return std::sqrt(dot(a, a)); }
inline SpanVecEx normalize(SpanVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecEx{0, 0, 0}; }
inline SpanVecEx lerp(SpanVecEx a, SpanVecEx b, float t) { return a + (b - a) * t; }

// ReplicaMixerMt: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceReplicaMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ReplicaMixerMt {
public:
    void add(const VoiceReplicaMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceReplicaMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceReplicaMixerMt> voices_;
};

// BucketMixerFast: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBucketMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BucketMixerFast {
public:
    void add(const VoiceBucketMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBucketMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBucketMixerFast> voices_;
};

// ProbePoolEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ProbePoolEx {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochTable: reflected CRC table for polynomial 0x8D5E6FA1.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0xB032E95Bu, 0x7AD90DF5u, 0xCAEBE4AEu, 0xF5B21BEAu, 0x4580F2B1u,
    0x8F6B161Fu, 0x3F59FF44u, 0xF1D8E897u, 0x41EA01CCu, 0x8B01E562u, 0x3B330C39u,
    0x046AF37Du, 0xB4581A26u, 0x7EB3FE88u, 0xCE8117D3u, 0xF90D0E6Du, 0x493FE736u,
    0x83D40398u, 0x33E6EAC3u, 0x0CBF1587u, 0xBC8DFCDCu, 0x76661872u, 0xC654F129u,
    0x08D5E6FAu, 0xB8E70FA1u, 0x720CEB0Fu, 0xC23E0254u, 0xFD67FD10u, 0x4D55144Bu,
    0x87BEF0E5u, 0x378C19BEu, 0xE8A6C399u, 0x58942AC2u, 0x927FCE6Cu, 0x224D2737u,
    0x1D14D873u, 0xAD263128u, 0x67CDD586u, 0xD7FF3CDDu, 0x197E2B0Eu, 0xA94CC255u,
    0x63A726FBu, 0xD395CFA0u, 0xECCC30E4u, 0x5CFED9BFu, 0x96153D11u, 0x2627D44Au,
    0x11ABCDF4u, 0xA19924AFu, 0x6B72C001u, 0xDB40295Au, 0xE419D61Eu, 0x542B3F45u,
    0x9EC0DBEBu, 0x2EF232B0u, 0xE0732563u, 0x5041CC38u, 0x9AAA2896u, 0x2A98C1CDu,
    0x15C13E89u, 0xA5F3D7D2u, 0x6F18337Cu, 0xDF2ADA27u, 0xCBF15871u, 0x7BC3B12Au,
    0xB1285584u, 0x011ABCDFu, 0x3E43439Bu, 0x8E71AAC0u, 0x449A4E6Eu, 0xF4A8A735u,
    0x3A29B0E6u, 0x8A1B59BDu, 0x40F0BD13u, 0xF0C25448u, 0xCF9BAB0Cu, 0x7FA94257u,
    0xB542A6F9u, 0x05704FA2u, 0x32FC561Cu, 0x82CEBF47u, 0x48255BE9u, 0xF817B2B2u,
    0xC74E4DF6u, 0x777CA4ADu, 0xBD974003u, 0x0DA5A958u, 0xC324BE8Bu, 0x731657D0u,
    0xB9FDB37Eu, 0x09CF5A25u, 0x3696A561u, 0x86A44C3Au, 0x4C4FA894u, 0xFC7D41CFu,
    0x23579BE8u, 0x936572B3u, 0x598E961Du, 0xE9BC7F46u, 0xD6E58002u, 0x66D76959u,
    0xAC3C8DF7u, 0x1C0E64ACu, 0xD28F737Fu, 0x62BD9A24u, 0xA8567E8Au, 0x186497D1u,
    0x273D6895u, 0x970F81CEu, 0x5DE46560u, 0xEDD68C3Bu, 0xDA5A9585u, 0x6A687CDEu,
    0xA0839870u, 0x10B1712Bu, 0x2FE88E6Fu, 0x9FDA6734u, 0x5531839Au, 0xE5036AC1u,
    0x2B827D12u, 0x9BB09449u, 0x515B70E7u, 0xE16999BCu, 0xDE3066F8u, 0x6E028FA3u,
    0xA4E96B0Du, 0x14DB8256u, 0x8D5E6FA1u, 0x3D6C86FAu, 0xF7876254u, 0x47B58B0Fu,
    0x78EC744Bu, 0xC8DE9D10u, 0x023579BEu, 0xB20790E5u, 0x7C868736u, 0xCCB46E6Du,
    0x065F8AC3u, 0xB66D6398u, 0x89349CDCu, 0x39067587u, 0xF3ED9129u, 0x43DF7872u,
    0x745361CCu, 0xC4618897u, 0x0E8A6C39u, 0xBEB88562u, 0x81E17A26u, 0x31D3937Du,
    0xFB3877D3u, 0x4B0A9E88u, 0x858B895Bu, 0x35B96000u, 0xFF5284AEu, 0x4F606DF5u,
    0x703992B1u, 0xC00B7BEAu, 0x0AE09F44u, 0xBAD2761Fu, 0x65F8AC38u, 0xD5CA4563u,
    0x1F21A1CDu, 0xAF134896u, 0x904AB7D2u, 0x20785E89u, 0xEA93BA27u, 0x5AA1537Cu,
    0x942044AFu, 0x2412ADF4u, 0xEEF9495Au, 0x5ECBA001u, 0x61925F45u, 0xD1A0B61Eu,
    0x1B4B52B0u, 0xAB79BBEBu, 0x9CF5A255u, 0x2CC74B0Eu, 0xE62CAFA0u, 0x561E46FBu,
    0x6947B9BFu, 0xD97550E4u, 0x139EB44Au, 0xA3AC5D11u, 0x6D2D4AC2u, 0xDD1FA399u,
    0x17F44737u, 0xA7C6AE6Cu, 0x989F5128u, 0x28ADB873u, 0xE2465CDDu, 0x5274B586u,
    0x46AF37D0u, 0xF69DDE8Bu, 0x3C763A25u, 0x8C44D37Eu, 0xB31D2C3Au, 0x032FC561u,
    0xC9C421CFu, 0x79F6C894u, 0xB777DF47u, 0x0745361Cu, 0xCDAED2B2u, 0x7D9C3BE9u,
    0x42C5C4ADu, 0xF2F72DF6u, 0x381CC958u, 0x882E2003u, 0xBFA239BDu, 0x0F90D0E6u,
    0xC57B3448u, 0x7549DD13u, 0x4A102257u, 0xFA22CB0Cu, 0x30C92FA2u, 0x80FBC6F9u,
    0x4E7AD12Au, 0xFE483871u, 0x34A3DCDFu, 0x84913584u, 0xBBC8CAC0u, 0x0BFA239Bu,
    0xC111C735u, 0x71232E6Eu, 0xAE09F449u, 0x1E3B1D12u, 0xD4D0F9BCu, 0x64E210E7u,
    0x5BBBEFA3u, 0xEB8906F8u, 0x2162E256u, 0x91500B0Du, 0x5FD11CDEu, 0xEFE3F585u,
    0x2508112Bu, 0x953AF870u, 0xAA630734u, 0x1A51EE6Fu, 0xD0BA0AC1u, 0x6088E39Au,
    0x5704FA24u, 0xE736137Fu, 0x2DDDF7D1u, 0x9DEF1E8Au, 0xA2B6E1CEu, 0x12840895u,
    0xD86FEC3Bu, 0x685D0560u, 0xA6DC12B3u, 0x16EEFBE8u, 0xDC051F46u, 0x6C37F61Du,
    0x536E0959u, 0xE35CE002u, 0x29B704ACu, 0x9985EDF7u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TicketKindEx : uint16_t {
    Duplicate = 0,
    Culled = 4,
    Reliable = 2,
    Awake = 3,
    Ordered = 5,
    Stalled = 20,
    Acked = 12,
    Unreliable = 7,
    Staged = 8,
    Late = 18,
    Faded = 10,
    Open = 22,
    Trigger = 13,
    Corrected = 14,
    Ready = 28,
    Draining = 15,
    Streaming = 16,
    Static = 17,
    Evicted = 72,
    Retired = 76,
    Clean = 21,
    Resident = 84,
    Closed = 44,
    Occluded = 46,
    Resolved = 24,
    Shared = 25,
    Kinematic = 26,
    Dirty = 27,
    Active = 56,
    Authoritative = 58,
    Locked = 60,
    Idle = 124,
    Visible = 128
};
inline const char* toString(TicketKindEx v) {
    switch (v) {
        case TicketKindEx::Duplicate: return "Duplicate";
        case TicketKindEx::Culled: return "Culled";
        case TicketKindEx::Reliable: return "Reliable";
        case TicketKindEx::Awake: return "Awake";
        case TicketKindEx::Ordered: return "Ordered";
        case TicketKindEx::Stalled: return "Stalled";
        case TicketKindEx::Acked: return "Acked";
        case TicketKindEx::Unreliable: return "Unreliable";
        case TicketKindEx::Staged: return "Staged";
        case TicketKindEx::Late: return "Late";
        case TicketKindEx::Faded: return "Faded";
        case TicketKindEx::Open: return "Open";
        case TicketKindEx::Trigger: return "Trigger";
        case TicketKindEx::Corrected: return "Corrected";
        case TicketKindEx::Ready: return "Ready";
        case TicketKindEx::Draining: return "Draining";
        case TicketKindEx::Streaming: return "Streaming";
        case TicketKindEx::Static: return "Static";
        case TicketKindEx::Evicted: return "Evicted";
        case TicketKindEx::Retired: return "Retired";
        case TicketKindEx::Clean: return "Clean";
        case TicketKindEx::Resident: return "Resident";
        case TicketKindEx::Closed: return "Closed";
        case TicketKindEx::Occluded: return "Occluded";
        case TicketKindEx::Resolved: return "Resolved";
        case TicketKindEx::Shared: return "Shared";
        case TicketKindEx::Kinematic: return "Kinematic";
        case TicketKindEx::Dirty: return "Dirty";
        case TicketKindEx::Active: return "Active";
        case TicketKindEx::Authoritative: return "Authoritative";
        case TicketKindEx::Locked: return "Locked";
        case TicketKindEx::Idle: return "Idle";
        case TicketKindEx::Visible: return "Visible";
    }
    return "?";
}

// BucketMixerDense: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBucketMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BucketMixerDense {
public:
    void add(const VoiceBucketMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBucketMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBucketMixerDense> voices_;
};

enum class LayerModeLocal : uint16_t {
    Ordered = 0,
    Muted = 1,
    Queued = 2,
    Active = 3,
    Awake = 16,
    Duplicate = 5,
    Closed = 24,
    Looping = 7,
    Stalled = 32,
    Unreliable = 18,
    Sleeping = 10,
    Ready = 22,
    Locked = 12,
    Sensor = 13,
    Authoritative = 14,
    Draining = 30,
    Predicted = 17,
    Clean = 19,
    Interpolated = 36,
    Dynamic = 20,
    Ducked = 80,
    Trigger = 21,
    Staged = 23,
    Sequenced = 25,
    Dirty = 26
};
inline const char* toString(LayerModeLocal v) {
    switch (v) {
        case LayerModeLocal::Ordered: return "Ordered";
        case LayerModeLocal::Muted: return "Muted";
        case LayerModeLocal::Queued: return "Queued";
        case LayerModeLocal::Active: return "Active";
        case LayerModeLocal::Awake: return "Awake";
        case LayerModeLocal::Duplicate: return "Duplicate";
        case LayerModeLocal::Closed: return "Closed";
        case LayerModeLocal::Looping: return "Looping";
        case LayerModeLocal::Stalled: return "Stalled";
        case LayerModeLocal::Unreliable: return "Unreliable";
        case LayerModeLocal::Sleeping: return "Sleeping";
        case LayerModeLocal::Ready: return "Ready";
        case LayerModeLocal::Locked: return "Locked";
        case LayerModeLocal::Sensor: return "Sensor";
        case LayerModeLocal::Authoritative: return "Authoritative";
        case LayerModeLocal::Draining: return "Draining";
        case LayerModeLocal::Predicted: return "Predicted";
        case LayerModeLocal::Clean: return "Clean";
        case LayerModeLocal::Interpolated: return "Interpolated";
        case LayerModeLocal::Dynamic: return "Dynamic";
        case LayerModeLocal::Ducked: return "Ducked";
        case LayerModeLocal::Trigger: return "Trigger";
        case LayerModeLocal::Staged: return "Staged";
        case LayerModeLocal::Sequenced: return "Sequenced";
        case LayerModeLocal::Dirty: return "Dirty";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0xDE462095.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x286EE9F0u, 0x50DDD3E0u, 0x78B33A10u, 0xA1BBA7C0u, 0x89D54E30u,
    0xF1667420u, 0xD9089DD0u, 0xFFFB0EABu, 0xD795E75Bu, 0xAF26DD4Bu, 0x874834BBu,
    0x5E40A96Bu, 0x762E409Bu, 0x0E9D7A8Bu, 0x26F3937Bu, 0x437A5C7Du, 0x6B14B58Du,
    0x13A78F9Du, 0x3BC9666Du, 0xE2C1FBBDu, 0xCAAF124Du, 0xB21C285Du, 0x9A72C1ADu,
    0xBC8152D6u, 0x94EFBB26u, 0xEC5C8136u, 0xC43268C6u, 0x1D3AF516u, 0x35541CE6u,
    0x4DE726F6u, 0x6589CF06u, 0x86F4B8FAu, 0xAE9A510Au, 0xD6296B1Au, 0xFE4782EAu,
    0x274F1F3Au, 0x0F21F6CAu, 0x7792CCDAu, 0x5FFC252Au, 0x790FB651u, 0x51615FA1u,
    0x29D265B1u, 0x01BC8C41u, 0xD8B41191u, 0xF0DAF861u, 0x8869C271u, 0xA0072B81u,
    0xC58EE487u, 0xEDE00D77u, 0x95533767u, 0xBD3DDE97u, 0x64354347u, 0x4C5BAAB7u,
    0x34E890A7u, 0x1C867957u, 0x3A75EA2Cu, 0x121B03DCu, 0x6AA839CCu, 0x42C6D03Cu,
    0x9BCE4DECu, 0xB3A0A41Cu, 0xCB139E0Cu, 0xE37D77FCu, 0xB16530DFu, 0x990BD92Fu,
    0xE1B8E33Fu, 0xC9D60ACFu, 0x10DE971Fu, 0x38B07EEFu, 0x400344FFu, 0x686DAD0Fu,
    0x4E9E3E74u, 0x66F0D784u, 0x1E43ED94u, 0x362D0464u, 0xEF2599B4u, 0xC74B7044u,
    0xBFF84A54u, 0x9796A3A4u, 0xF21F6CA2u, 0xDA718552u, 0xA2C2BF42u, 0x8AAC56B2u,
    0x53A4CB62u, 0x7BCA2292u, 0x03791882u, 0x2B17F172u, 0x0DE46209u, 0x258A8BF9u,
    0x5D39B1E9u, 0x75575819u, 0xAC5FC5C9u, 0x84312C39u, 0xFC821629u, 0xD4ECFFD9u,
    0x37918825u, 0x1FFF61D5u, 0x674C5BC5u, 0x4F22B235u, 0x962A2FE5u, 0xBE44C615u,
    0xC6F7FC05u, 0xEE9915F5u, 0xC86A868Eu, 0xE0046F7Eu, 0x98B7556Eu, 0xB0D9BC9Eu,
    0x69D1214Eu, 0x41BFC8BEu, 0x390CF2AEu, 0x11621B5Eu, 0x74EBD458u, 0x5C853DA8u,
    0x243607B8u, 0x0C58EE48u, 0xD5507398u, 0xFD3E9A68u, 0x858DA078u, 0xADE34988u,
    0x8B10DAF3u, 0xA37E3303u, 0xDBCD0913u, 0xF3A3E0E3u, 0x2AAB7D33u, 0x02C594C3u,
    0x7A76AED3u, 0x52184723u, 0xDE462095u, 0xF628C965u, 0x8E9BF375u, 0xA6F51A85u,
    0x7FFD8755u, 0x57936EA5u, 0x2F2054B5u, 0x074EBD45u, 0x21BD2E3Eu, 0x09D3C7CEu,
    0x7160FDDEu, 0x590E142Eu, 0x800689FEu, 0xA868600Eu, 0xD0DB5A1Eu, 0xF8B5B3EEu,
    0x9D3C7CE8u, 0xB5529518u, 0xCDE1AF08u, 0xE58F46F8u, 0x3C87DB28u, 0x14E932D8u,
    0x6C5A08C8u, 0x4434E138u, 0x62C77243u, 0x4AA99BB3u, 0x321AA1A3u, 0x1A744853u,
    0xC37CD583u, 0xEB123C73u, 0x93A10663u, 0xBBCFEF93u, 0x58B2986Fu, 0x70DC719Fu,
    0x086F4B8Fu, 0x2001A27Fu, 0xF9093FAFu, 0xD167D65Fu, 0xA9D4EC4Fu, 0x81BA05BFu,
    0xA74996C4u, 0x8F277F34u, 0xF7944524u, 0xDFFAACD4u, 0x06F23104u, 0x2E9CD8F4u,
    0x562FE2E4u, 0x7E410B14u, 0x1BC8C412u, 0x33A62DE2u, 0x4B1517F2u, 0x637BFE02u,
    0xBA7363D2u, 0x921D8A22u, 0xEAAEB032u, 0xC2C059C2u, 0xE433CAB9u, 0xCC5D2349u,
    0xB4EE1959u, 0x9C80F0A9u, 0x45886D79u, 0x6DE68489u, 0x1555BE99u, 0x3D3B5769u,
    0x6F23104Au, 0x474DF9BAu, 0x3FFEC3AAu, 0x17902A5Au, 0xCE98B78Au, 0xE6F65E7Au,
    0x9E45646Au, 0xB62B8D9Au, 0x90D81EE1u, 0xB8B6F711u, 0xC005CD01u, 0xE86B24F1u,
    0x3163B921u, 0x190D50D1u, 0x61BE6AC1u, 0x49D08331u, 0x2C594C37u, 0x0437A5C7u,
    0x7C849FD7u, 0x54EA7627u, 0x8DE2EBF7u, 0xA58C0207u, 0xDD3F3817u, 0xF551D1E7u,
    0xD3A2429Cu, 0xFBCCAB6Cu, 0x837F917Cu, 0xAB11788Cu, 0x7219E55Cu, 0x5A770CACu,
    0x22C436BCu, 0x0AAADF4Cu, 0xE9D7A8B0u, 0xC1B94140u, 0xB90A7B50u, 0x916492A0u,
    0x486C0F70u, 0x6002E680u, 0x18B1DC90u, 0x30DF3560u, 0x162CA61Bu, 0x3E424FEBu,
    0x46F175FBu, 0x6E9F9C0Bu, 0xB79701DBu, 0x9FF9E82Bu, 0xE74AD23Bu, 0xCF243BCBu,
    0xAAADF4CDu, 0x82C31D3Du, 0xFA70272Du, 0xD21ECEDDu, 0x0B16530Du, 0x2378BAFDu,
    0x5BCB80EDu, 0x73A5691Du, 0x5556FA66u, 0x7D381396u, 0x058B2986u, 0x2DE5C076u,
    0xF4ED5DA6u, 0xDC83B456u, 0xA4308E46u, 0x8C5E67B6u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class CursorBuffer {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
