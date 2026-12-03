// include/ath/audio/bone_planner_024d.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstring>
#include <string>
#include <memory>
#include <algorithm>
#include <mutex>
#include <new>
#include <atomic>
#include "ath/render/span_sampler_0206.h"

namespace ath::audio {

static constexpr const char* kBuild_024d = "41.30-beta";

// ShardMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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

// GlyphMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixerShared {
public:
    void add(const VoiceGlyphMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixerShared> voices_;
};

enum class SpanState : uint16_t {
    Dynamic = 0,
    Idle = 1,
    Ordered = 2,
    Stalled = 6,
    Staged = 8,
    Lost = 10,
    Looping = 12,
    Closed = 7,
    Active = 32,
    Pending = 36,
    Muted = 20,
    Late = 44,
    Sequenced = 13,
    Predicted = 52,
    Ready = 28,
    Kinematic = 15,
    Reliable = 16,
    Sensor = 17,
    Visible = 18,
    Queued = 19,
    Interpolated = 21,
    Authoritative = 22,
    Dirty = 45,
    Corrected = 23,
    Resolved = 24,
    Locked = 100,
    Resident = 26,
    Evicted = 108
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Idle: return "Idle";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Staged: return "Staged";
        case SpanState::Lost: return "Lost";
        case SpanState::Looping: return "Looping";
        case SpanState::Closed: return "Closed";
        case SpanState::Active: return "Active";
        case SpanState::Pending: return "Pending";
        case SpanState::Muted: return "Muted";
        case SpanState::Late: return "Late";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Ready: return "Ready";
        case SpanState::Kinematic: return "Kinematic";
        case SpanState::Reliable: return "Reliable";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Visible: return "Visible";
        case SpanState::Queued: return "Queued";
        case SpanState::Interpolated: return "Interpolated";
        case SpanState::Authoritative: return "Authoritative";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Resolved: return "Resolved";
        case SpanState::Locked: return "Locked";
        case SpanState::Resident: return "Resident";
        case SpanState::Evicted: return "Evicted";
    }
    return "?";
}

// VoiceMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// PacketSinkSparse: ring of formatted log records; oldest overwritten when full.
class PacketSinkSparse {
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

// TicketTableSparse: reflected CRC table for polynomial 0x8717FFB5.
static const uint32_t kTicketTableSparse[256] = {
    0x00000000u, 0x7586303Du, 0xEB0C607Au, 0x9E8A5047u, 0xD8373F9Fu, 0xADB10FA2u,
    0x333B5FE5u, 0x46BD6FD8u, 0xBE418055u, 0xCBC7B068u, 0x554DE02Fu, 0x20CBD012u,
    0x6676BFCAu, 0x13F08FF7u, 0x8D7ADFB0u, 0xF8FCEF8Du, 0x72ACFFC1u, 0x072ACFFCu,
    0x99A09FBBu, 0xEC26AF86u, 0xAA9BC05Eu, 0xDF1DF063u, 0x4197A024u, 0x34119019u,
    0xCCED7F94u, 0xB96B4FA9u, 0x27E11FEEu, 0x52672FD3u, 0x14DA400Bu, 0x615C7036u,
    0xFFD62071u, 0x8A50104Cu, 0xE559FF82u, 0x90DFCFBFu, 0x0E559FF8u, 0x7BD3AFC5u,
    0x3D6EC01Du, 0x48E8F020u, 0xD662A067u, 0xA3E4905Au, 0x5B187FD7u, 0x2E9E4FEAu,
    0xB0141FADu, 0xC5922F90u, 0x832F4048u, 0xF6A97075u, 0x68232032u, 0x1DA5100Fu,
    0x97F50043u, 0xE273307Eu, 0x7CF96039u, 0x097F5004u, 0x4FC23FDCu, 0x3A440FE1u,
    0xA4CE5FA6u, 0xD1486F9Bu, 0x29B48016u, 0x5C32B02Bu, 0xC2B8E06Cu, 0xB73ED051u,
    0xF183BF89u, 0x84058FB4u, 0x1A8FDFF3u, 0x6F09EFCEu, 0xC49C006Fu, 0xB11A3052u,
    0x2F906015u, 0x5A165028u, 0x1CAB3FF0u, 0x692D0FCDu, 0xF7A75F8Au, 0x82216FB7u,
    0x7ADD803Au, 0x0F5BB007u, 0x91D1E040u, 0xE457D07Du, 0xA2EABFA5u, 0xD76C8F98u,
    0x49E6DFDFu, 0x3C60EFE2u, 0xB630FFAEu, 0xC3B6CF93u, 0x5D3C9FD4u, 0x28BAAFE9u,
    0x6E07C031u, 0x1B81F00Cu, 0x850BA04Bu, 0xF08D9076u, 0x08717FFBu, 0x7DF74FC6u,
    0xE37D1F81u, 0x96FB2FBCu, 0xD0464064u, 0xA5C07059u, 0x3B4A201Eu, 0x4ECC1023u,
    0x21C5FFEDu, 0x5443CFD0u, 0xCAC99F97u, 0xBF4FAFAAu, 0xF9F2C072u, 0x8C74F04Fu,
    0x12FEA008u, 0x67789035u, 0x9F847FB8u, 0xEA024F85u, 0x74881FC2u, 0x010E2FFFu,
    0x47B34027u, 0x3235701Au, 0xACBF205Du, 0xD9391060u, 0x5369002Cu, 0x26EF3011u,
    0xB8656056u, 0xCDE3506Bu, 0x8B5E3FB3u, 0xFED80F8Eu, 0x60525FC9u, 0x15D46FF4u,
    0xED288079u, 0x98AEB044u, 0x0624E003u, 0x73A2D03Eu, 0x351FBFE6u, 0x40998FDBu,
    0xDE13DF9Cu, 0xAB95EFA1u, 0x8717FFB5u, 0xF291CF88u, 0x6C1B9FCFu, 0x199DAFF2u,
    0x5F20C02Au, 0x2AA6F017u, 0xB42CA050u, 0xC1AA906Du, 0x39567FE0u, 0x4CD04FDDu,
    0xD25A1F9Au, 0xA7DC2FA7u, 0xE161407Fu, 0x94E77042u, 0x0A6D2005u, 0x7FEB1038u,
    0xF5BB0074u, 0x803D3049u, 0x1EB7600Eu, 0x6B315033u, 0x2D8C3FEBu, 0x580A0FD6u,
    0xC6805F91u, 0xB3066FACu, 0x4BFA8021u, 0x3E7CB01Cu, 0xA0F6E05Bu, 0xD570D066u,
    0x93CDBFBEu, 0xE64B8F83u, 0x78C1DFC4u, 0x0D47EFF9u, 0x624E0037u, 0x17C8300Au,
    0x8942604Du, 0xFCC45070u, 0xBA793FA8u, 0xCFFF0F95u, 0x51755FD2u, 0x24F36FEFu,
    0xDC0F8062u, 0xA989B05Fu, 0x3703E018u, 0x4285D025u, 0x0438BFFDu, 0x71BE8FC0u,
    0xEF34DF87u, 0x9AB2EFBAu, 0x10E2FFF6u, 0x6564CFCBu, 0xFBEE9F8Cu, 0x8E68AFB1u,
    0xC8D5C069u, 0xBD53F054u, 0x23D9A013u, 0x565F902Eu, 0xAEA37FA3u, 0xDB254F9Eu,
    0x45AF1FD9u, 0x30292FE4u, 0x7694403Cu, 0x03127001u, 0x9D982046u, 0xE81E107Bu,
    0x438BFFDAu, 0x360DCFE7u, 0xA8879FA0u, 0xDD01AF9Du, 0x9BBCC045u, 0xEE3AF078u,
    0x70B0A03Fu, 0x05369002u, 0xFDCA7F8Fu, 0x884C4FB2u, 0x16C61FF5u, 0x63402FC8u,
    0x25FD4010u, 0x507B702Du, 0xCEF1206Au, 0xBB771057u, 0x3127001Bu, 0x44A13026u,
    0xDA2B6061u, 0xAFAD505Cu, 0xE9103F84u, 0x9C960FB9u, 0x021C5FFEu, 0x779A6FC3u,
    0x8F66804Eu, 0xFAE0B073u, 0x646AE034u, 0x11ECD009u, 0x5751BFD1u, 0x22D78FECu,
    0xBC5DDFABu, 0xC9DBEF96u, 0xA6D20058u, 0xD3543065u, 0x4DDE6022u, 0x3858501Fu,
    0x7EE53FC7u, 0x0B630FFAu, 0x95E95FBDu, 0xE06F6F80u, 0x1893800Du, 0x6D15B030u,
    0xF39FE077u, 0x8619D04Au, 0xC0A4BF92u, 0xB5228FAFu, 0x2BA8DFE8u, 0x5E2EEFD5u,
    0xD47EFF99u, 0xA1F8CFA4u, 0x3F729FE3u, 0x4AF4AFDEu, 0x0C49C006u, 0x79CFF03Bu,
    0xE745A07Cu, 0x92C39041u, 0x6A3F7FCCu, 0x1FB94FF1u, 0x81331FB6u, 0xF4B52F8Bu,
    0xB2084053u, 0xC78E706Eu, 0x59042029u, 0x2C821014u,
};
inline uint32_t crcTicketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardResolverFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ShardResolverFast {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// FenceTableLinear: reflected CRC table for polynomial 0x0E1CA491.
static const uint32_t kFenceTableLinear[256] = {
    0x00000000u, 0x0678A26Cu, 0x0CF144D8u, 0x0A89E6B4u, 0x05DBC093u, 0x03A362FFu,
    0x092A844Bu, 0x0F522627u, 0x0BB78126u, 0x0DCF234Au, 0x0746C5FEu, 0x013E6792u,
    0x0E6C41B5u, 0x0814E3D9u, 0x029D056Du, 0x04E5A701u, 0x0B564B6Fu, 0x0D2EE903u,
    0x07A70FB7u, 0x01DFADDBu, 0x0E8D8BFCu, 0x08F52990u, 0x027CCF24u, 0x04046D48u,
    0x00E1CA49u, 0x06996825u, 0x0C108E91u, 0x0A682CFDu, 0x053A0ADAu, 0x0342A8B6u,
    0x09CB4E02u, 0x0FB3EC6Eu, 0x0A95DFFDu, 0x0CED7D91u, 0x06649B25u, 0x001C3949u,
    0x0F4E1F6Eu, 0x0936BD02u, 0x03BF5BB6u, 0x05C7F9DAu, 0x01225EDBu, 0x075AFCB7u,
    0x0DD31A03u, 0x0BABB86Fu, 0x04F99E48u, 0x02813C24u, 0x0808DA90u, 0x0E7078FCu,
    0x01C39492u, 0x07BB36FEu, 0x0D32D04Au, 0x0B4A7226u, 0x04185401u, 0x0260F66Du,
    0x08E910D9u, 0x0E91B2B5u, 0x0A7415B4u, 0x0C0CB7D8u, 0x0685516Cu, 0x00FDF300u,
    0x0FAFD527u, 0x09D7774Bu, 0x035E91FFu, 0x05263393u, 0x0912F6D9u, 0x0F6A54B5u,
    0x05E3B201u, 0x039B106Du, 0x0CC9364Au, 0x0AB19426u, 0x00387292u, 0x0640D0FEu,
    0x02A577FFu, 0x04DDD593u, 0x0E543327u, 0x082C914Bu, 0x077EB76Cu, 0x01061500u,
    0x0B8FF3B4u, 0x0DF751D8u, 0x0244BDB6u, 0x043C1FDAu, 0x0EB5F96Eu, 0x08CD5B02u,
    0x079F7D25u, 0x01E7DF49u, 0x0B6E39FDu, 0x0D169B91u, 0x09F33C90u, 0x0F8B9EFCu,
    0x05027848u, 0x037ADA24u, 0x0C28FC03u, 0x0A505E6Fu, 0x00D9B8DBu, 0x06A11AB7u,
    0x03872924u, 0x05FF8B48u, 0x0F766DFCu, 0x090ECF90u, 0x065CE9B7u, 0x00244BDBu,
    0x0AADAD6Fu, 0x0CD50F03u, 0x0830A802u, 0x0E480A6Eu, 0x04C1ECDAu, 0x02B94EB6u,
    0x0DEB6891u, 0x0B93CAFDu, 0x011A2C49u, 0x07628E25u, 0x08D1624Bu, 0x0EA9C027u,
    0x04202693u, 0x025884FFu, 0x0D0AA2D8u, 0x0B7200B4u, 0x01FBE600u, 0x0783446Cu,
    0x0366E36Du, 0x051E4101u, 0x0F97A7B5u, 0x09EF05D9u, 0x06BD23FEu, 0x00C58192u,
    0x0A4C6726u, 0x0C34C54Au, 0x0E1CA491u, 0x086406FDu, 0x02EDE049u, 0x04954225u,
    0x0BC76402u, 0x0DBFC66Eu, 0x073620DAu, 0x014E82B6u, 0x05AB25B7u, 0x03D387DBu,
    0x095A616Fu, 0x0F22C303u, 0x0070E524u, 0x06084748u, 0x0C81A1FCu, 0x0AF90390u,
    0x054AEFFEu, 0x03324D92u, 0x09BBAB26u, 0x0FC3094Au, 0x00912F6Du, 0x06E98D01u,
    0x0C606BB5u, 0x0A18C9D9u, 0x0EFD6ED8u, 0x0885CCB4u, 0x020C2A00u, 0x0474886Cu,
    0x0B26AE4Bu, 0x0D5E0C27u, 0x07D7EA93u, 0x01AF48FFu, 0x04897B6Cu, 0x02F1D900u,
    0x08783FB4u, 0x0E009DD8u, 0x0152BBFFu, 0x072A1993u, 0x0DA3FF27u, 0x0BDB5D4Bu,
    0x0F3EFA4Au, 0x09465826u, 0x03CFBE92u, 0x05B71CFEu, 0x0AE53AD9u, 0x0C9D98B5u,
    0x06147E01u, 0x006CDC6Du, 0x0FDF3003u, 0x09A7926Fu, 0x032E74DBu, 0x0556D6B7u,
    0x0A04F090u, 0x0C7C52FCu, 0x06F5B448u, 0x008D1624u, 0x0468B125u, 0x02101349u,
    0x0899F5FDu, 0x0EE15791u, 0x01B371B6u, 0x07CBD3DAu, 0x0D42356Eu, 0x0B3A9702u,
    0x070E5248u, 0x0176F024u, 0x0BFF1690u, 0x0D87B4FCu, 0x02D592DBu, 0x04AD30B7u,
    0x0E24D603u, 0x085C746Fu, 0x0CB9D36Eu, 0x0AC17102u, 0x004897B6u, 0x063035DAu,
    0x096213FDu, 0x0F1AB191u, 0x05935725u, 0x03EBF549u, 0x0C581927u, 0x0A20BB4Bu,
    0x00A95DFFu, 0x06D1FF93u, 0x0983D9B4u, 0x0FFB7BD8u, 0x05729D6Cu, 0x030A3F00u,
    0x07EF9801u, 0x01973A6Du, 0x0B1EDCD9u, 0x0D667EB5u, 0x02345892u, 0x044CFAFEu,
    0x0EC51C4Au, 0x08BDBE26u, 0x0D9B8DB5u, 0x0BE32FD9u, 0x016AC96Du, 0x07126B01u,
    0x08404D26u, 0x0E38EF4Au, 0x04B109FEu, 0x02C9AB92u, 0x062C0C93u, 0x0054AEFFu,
    0x0ADD484Bu, 0x0CA5EA27u, 0x03F7CC00u, 0x058F6E6Cu, 0x0F0688D8u, 0x097E2AB4u,
    0x06CDC6DAu, 0x00B564B6u, 0x0A3C8202u, 0x0C44206Eu, 0x03160649u, 0x056EA425u,
    0x0FE74291u, 0x099FE0FDu, 0x0D7A47FCu, 0x0B02E590u, 0x018B0324u, 0x07F3A148u,
    0x08A1876Fu, 0x0ED92503u, 0x0450C3B7u, 0x022861DBu,
};
inline uint32_t crcFenceTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketVecLite: 3-component vector helpers.
struct SocketVecLite { float x, y, z; };
inline SocketVecLite operator+(SocketVecLite a, SocketVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecLite operator-(SocketVecLite a, SocketVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecLite operator*(SocketVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecLite a, SocketVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecLite cross(SocketVecLite a, SocketVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecLite a) { return std::sqrt(dot(a, a)); }
inline SocketVecLite normalize(SocketVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecLite{0, 0, 0}; }
inline SocketVecLite lerp(SocketVecLite a, SocketVecLite b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

} // namespace ath::audio
