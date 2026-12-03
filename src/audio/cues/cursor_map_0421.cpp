// src/audio/cues/cursor_map_0421.cpp
// ath engine 41.30-beta -- audio/cues
#include <functional>
#include <condition_variable>
#include <memory>
#include <utility>
#include <atomic>
#include <mutex>
#include <cmath>
#include "ath/audio/frame_pool_0602.h"
#include "ath/net/pixel_writer_0739.h"

namespace ath::audio {

static constexpr const char* kBuild_0421 = "41.30-beta";

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// BoneMixerFast: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixerFast {
public:
    void add(const VoiceBoneMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixerFast> voices_;
};

// LayerMixerDense: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixerDense {
public:
    void add(const VoiceLayerMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixerDense> voices_;
};

// BoneStreamMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BoneStreamMt {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardIndex {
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
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphTableDense: reflected CRC table for polynomial 0x020B0BF7.
static const uint32_t kGlyphTableDense[256] = {
    0x00000000u, 0x0148DEBDu, 0x0291BD7Au, 0x03D963C7u, 0x01356D1Bu, 0x007DB3A6u,
    0x03A4D061u, 0x02EC0EDCu, 0x026ADA36u, 0x0322048Bu, 0x00FB674Cu, 0x01B3B9F1u,
    0x035FB72Du, 0x02176990u, 0x01CE0A57u, 0x0086D4EAu, 0x00C3A383u, 0x018B7D3Eu,
    0x02521EF9u, 0x031AC044u, 0x01F6CE98u, 0x00BE1025u, 0x036773E2u, 0x022FAD5Fu,
    0x02A979B5u, 0x03E1A708u, 0x0038C4CFu, 0x01701A72u, 0x039C14AEu, 0x02D4CA13u,
    0x010DA9D4u, 0x00457769u, 0x01874706u, 0x00CF99BBu, 0x0316FA7Cu, 0x025E24C1u,
    0x00B22A1Du, 0x01FAF4A0u, 0x02239767u, 0x036B49DAu, 0x03ED9D30u, 0x02A5438Du,
    0x017C204Au, 0x0034FEF7u, 0x02D8F02Bu, 0x03902E96u, 0x00494D51u, 0x010193ECu,
    0x0144E485u, 0x000C3A38u, 0x03D559FFu, 0x029D8742u, 0x0071899Eu, 0x01395723u,
    0x02E034E4u, 0x03A8EA59u, 0x032E3EB3u, 0x0266E00Eu, 0x01BF83C9u, 0x00F75D74u,
    0x021B53A8u, 0x03538D15u, 0x008AEED2u, 0x01C2306Fu, 0x030E8E0Cu, 0x024650B1u,
    0x019F3376u, 0x00D7EDCBu, 0x023BE317u, 0x03733DAAu, 0x00AA5E6Du, 0x01E280D0u,
    0x0164543Au, 0x002C8A87u, 0x03F5E940u, 0x02BD37FDu, 0x00513921u, 0x0119E79Cu,
    0x02C0845Bu, 0x03885AE6u, 0x03CD2D8Fu, 0x0285F332u, 0x015C90F5u, 0x00144E48u,
    0x02F84094u, 0x03B09E29u, 0x0069FDEEu, 0x01212353u, 0x01A7F7B9u, 0x00EF2904u,
    0x03364AC3u, 0x027E947Eu, 0x00929AA2u, 0x01DA441Fu, 0x020327D8u, 0x034BF965u,
    0x0289C90Au, 0x03C117B7u, 0x00187470u, 0x0150AACDu, 0x03BCA411u, 0x02F47AACu,
    0x012D196Bu, 0x0065C7D6u, 0x00E3133Cu, 0x01ABCD81u, 0x0272AE46u, 0x033A70FBu,
    0x01D67E27u, 0x009EA09Au, 0x0347C35Du, 0x020F1DE0u, 0x024A6A89u, 0x0302B434u,
    0x00DBD7F3u, 0x0193094Eu, 0x037F0792u, 0x0237D92Fu, 0x01EEBAE8u, 0x00A66455u,
    0x0020B0BFu, 0x01686E02u, 0x02B10DC5u, 0x03F9D378u, 0x0115DDA4u, 0x005D0319u,
    0x038460DEu, 0x02CCBE63u, 0x020B0BF7u, 0x0343D54Au, 0x009AB68Du, 0x01D26830u,
    0x033E66ECu, 0x0276B851u, 0x01AFDB96u, 0x00E7052Bu, 0x0061D1C1u, 0x01290F7Cu,
    0x02F06CBBu, 0x03B8B206u, 0x0154BCDAu, 0x001C6267u, 0x03C501A0u, 0x028DDF1Du,
    0x02C8A874u, 0x038076C9u, 0x0059150Eu, 0x0111CBB3u, 0x03FDC56Fu, 0x02B51BD2u,
    0x016C7815u, 0x0024A6A8u, 0x00A27242u, 0x01EAACFFu, 0x0233CF38u, 0x037B1185u,
    0x01971F59u, 0x00DFC1E4u, 0x0306A223u, 0x024E7C9Eu, 0x038C4CF1u, 0x02C4924Cu,
    0x011DF18Bu, 0x00552F36u, 0x02B921EAu, 0x03F1FF57u, 0x00289C90u, 0x0160422Du,
    0x01E696C7u, 0x00AE487Au, 0x03772BBDu, 0x023FF500u, 0x00D3FBDCu, 0x019B2561u,
    0x024246A6u, 0x030A981Bu, 0x034FEF72u, 0x020731CFu, 0x01DE5208u, 0x00968CB5u,
    0x027A8269u, 0x03325CD4u, 0x00EB3F13u, 0x01A3E1AEu, 0x01253544u, 0x006DEBF9u,
    0x03B4883Eu, 0x02FC5683u, 0x0010585Fu, 0x015886E2u, 0x0281E525u, 0x03C93B98u,
    0x010585FBu, 0x004D5B46u, 0x03943881u, 0x02DCE63Cu, 0x0030E8E0u, 0x0178365Du,
    0x02A1559Au, 0x03E98B27u, 0x036F5FCDu, 0x02278170u, 0x01FEE2B7u, 0x00B63C0Au,
    0x025A32D6u, 0x0312EC6Bu, 0x00CB8FACu, 0x01835111u, 0x01C62678u, 0x008EF8C5u,
    0x03579B02u, 0x021F45BFu, 0x00F34B63u, 0x01BB95DEu, 0x0262F619u, 0x032A28A4u,
    0x03ACFC4Eu, 0x02E422F3u, 0x013D4134u, 0x00759F89u, 0x02999155u, 0x03D14FE8u,
    0x00082C2Fu, 0x0140F292u, 0x0082C2FDu, 0x01CA1C40u, 0x02137F87u, 0x035BA13Au,
    0x01B7AFE6u, 0x00FF715Bu, 0x0326129Cu, 0x026ECC21u, 0x02E818CBu, 0x03A0C676u,
    0x0079A5B1u, 0x01317B0Cu, 0x03DD75D0u, 0x0295AB6Du, 0x014CC8AAu, 0x00041617u,
    0x0041617Eu, 0x0109BFC3u, 0x02D0DC04u, 0x039802B9u, 0x01740C65u, 0x003CD2D8u,
    0x03E5B11Fu, 0x02AD6FA2u, 0x022BBB48u, 0x036365F5u, 0x00BA0632u, 0x01F2D88Fu,
    0x031ED653u, 0x025608EEu, 0x018F6B29u, 0x00C7B594u,
};
inline uint32_t crcGlyphTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandMixerDense: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceIslandMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixerDense {
public:
    void add(const VoiceIslandMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixerDense> voices_;
};

enum class BoneStateShared : uint16_t {
    Resident = 0,
    Queued = 1,
    Trigger = 2,
    Locked = 6,
    Staged = 4,
    Resolved = 5,
    Muted = 12,
    Duplicate = 14,
    Interpolated = 16,
    Ordered = 9,
    Faded = 10,
    Streaming = 44,
    Corrected = 13,
    OneShot = 15,
    Static = 56,
    Ready = 17,
    Draining = 18,
    Looping = 34,
    Ducked = 72
};
inline const char* toString(BoneStateShared v) {
    switch (v) {
        case BoneStateShared::Resident: return "Resident";
        case BoneStateShared::Queued: return "Queued";
        case BoneStateShared::Trigger: return "Trigger";
        case BoneStateShared::Locked: return "Locked";
        case BoneStateShared::Staged: return "Staged";
        case BoneStateShared::Resolved: return "Resolved";
        case BoneStateShared::Muted: return "Muted";
        case BoneStateShared::Duplicate: return "Duplicate";
        case BoneStateShared::Interpolated: return "Interpolated";
        case BoneStateShared::Ordered: return "Ordered";
        case BoneStateShared::Faded: return "Faded";
        case BoneStateShared::Streaming: return "Streaming";
        case BoneStateShared::Corrected: return "Corrected";
        case BoneStateShared::OneShot: return "OneShot";
        case BoneStateShared::Static: return "Static";
        case BoneStateShared::Ready: return "Ready";
        case BoneStateShared::Draining: return "Draining";
        case BoneStateShared::Looping: return "Looping";
        case BoneStateShared::Ducked: return "Ducked";
    }
    return "?";
}

// PixelTable: reflected CRC table for polynomial 0x6910AD4B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x07E7693Bu, 0x0FCED276u, 0x0829BB4Du, 0x1F9DA4ECu, 0x187ACDD7u,
    0x1053769Au, 0x17B41FA1u, 0x3F3B49D8u, 0x38DC20E3u, 0x30F59BAEu, 0x3712F295u,
    0x20A6ED34u, 0x2741840Fu, 0x2F683F42u, 0x288F5679u, 0x7E7693B0u, 0x7991FA8Bu,
    0x71B841C6u, 0x765F28FDu, 0x61EB375Cu, 0x660C5E67u, 0x6E25E52Au, 0x69C28C11u,
    0x414DDA68u, 0x46AAB353u, 0x4E83081Eu, 0x49646125u, 0x5ED07E84u, 0x593717BFu,
    0x511EACF2u, 0x56F9C5C9u, 0x2ECC7DF7u, 0x292B14CCu, 0x2102AF81u, 0x26E5C6BAu,
    0x3151D91Bu, 0x36B6B020u, 0x3E9F0B6Du, 0x39786256u, 0x11F7342Fu, 0x16105D14u,
    0x1E39E659u, 0x19DE8F62u, 0x0E6A90C3u, 0x098DF9F8u, 0x01A442B5u, 0x06432B8Eu,
    0x50BAEE47u, 0x575D877Cu, 0x5F743C31u, 0x5893550Au, 0x4F274AABu, 0x48C02390u,
    0x40E998DDu, 0x470EF1E6u, 0x6F81A79Fu, 0x6866CEA4u, 0x604F75E9u, 0x67A81CD2u,
    0x701C0373u, 0x77FB6A48u, 0x7FD2D105u, 0x7835B83Eu, 0x5D98FBEEu, 0x5A7F92D5u,
    0x52562998u, 0x55B140A3u, 0x42055F02u, 0x45E23639u, 0x4DCB8D74u, 0x4A2CE44Fu,
    0x62A3B236u, 0x6544DB0Du, 0x6D6D6040u, 0x6A8A097Bu, 0x7D3E16DAu, 0x7AD97FE1u,
    0x72F0C4ACu, 0x7517AD97u, 0x23EE685Eu, 0x24090165u, 0x2C20BA28u, 0x2BC7D313u,
    0x3C73CCB2u, 0x3B94A589u, 0x33BD1EC4u, 0x345A77FFu, 0x1CD52186u, 0x1B3248BDu,
    0x131BF3F0u, 0x14FC9ACBu, 0x0348856Au, 0x04AFEC51u, 0x0C86571Cu, 0x0B613E27u,
    0x73548619u, 0x74B3EF22u, 0x7C9A546Fu, 0x7B7D3D54u, 0x6CC922F5u, 0x6B2E4BCEu,
    0x6307F083u, 0x64E099B8u, 0x4C6FCFC1u, 0x4B88A6FAu, 0x43A11DB7u, 0x4446748Cu,
    0x53F26B2Du, 0x54150216u, 0x5C3CB95Bu, 0x5BDBD060u, 0x0D2215A9u, 0x0AC57C92u,
    0x02ECC7DFu, 0x050BAEE4u, 0x12BFB145u, 0x1558D87Eu, 0x1D716333u, 0x1A960A08u,
    0x32195C71u, 0x35FE354Au, 0x3DD78E07u, 0x3A30E73Cu, 0x2D84F89Du, 0x2A6391A6u,
    0x224A2AEBu, 0x25AD43D0u, 0x6910AD4Bu, 0x6EF7C470u, 0x66DE7F3Du, 0x61391606u,
    0x768D09A7u, 0x716A609Cu, 0x7943DBD1u, 0x7EA4B2EAu, 0x562BE493u, 0x51CC8DA8u,
    0x59E536E5u, 0x5E025FDEu, 0x49B6407Fu, 0x4E512944u, 0x46789209u, 0x419FFB32u,
    0x17663EFBu, 0x108157C0u, 0x18A8EC8Du, 0x1F4F85B6u, 0x08FB9A17u, 0x0F1CF32Cu,
    0x07354861u, 0x00D2215Au, 0x285D7723u, 0x2FBA1E18u, 0x2793A555u, 0x2074CC6Eu,
    0x37C0D3CFu, 0x3027BAF4u, 0x380E01B9u, 0x3FE96882u, 0x47DCD0BCu, 0x403BB987u,
    0x481202CAu, 0x4FF56BF1u, 0x58417450u, 0x5FA61D6Bu, 0x578FA626u, 0x5068CF1Du,
    0x78E79964u, 0x7F00F05Fu, 0x77294B12u, 0x70CE2229u, 0x677A3D88u, 0x609D54B3u,
    0x68B4EFFEu, 0x6F5386C5u, 0x39AA430Cu, 0x3E4D2A37u, 0x3664917Au, 0x3183F841u,
    0x2637E7E0u, 0x21D08EDBu, 0x29F93596u, 0x2E1E5CADu, 0x06910AD4u, 0x017663EFu,
    0x095FD8A2u, 0x0EB8B199u, 0x190CAE38u, 0x1EEBC703u, 0x16C27C4Eu, 0x11251575u,
    0x348856A5u, 0x336F3F9Eu, 0x3B4684D3u, 0x3CA1EDE8u, 0x2B15F249u, 0x2CF29B72u,
    0x24DB203Fu, 0x233C4904u, 0x0BB31F7Du, 0x0C547646u, 0x047DCD0Bu, 0x039AA430u,
    0x142EBB91u, 0x13C9D2AAu, 0x1BE069E7u, 0x1C0700DCu, 0x4AFEC515u, 0x4D19AC2Eu,
    0x45301763u, 0x42D77E58u, 0x556361F9u, 0x528408C2u, 0x5AADB38Fu, 0x5D4ADAB4u,
    0x75C58CCDu, 0x7222E5F6u, 0x7A0B5EBBu, 0x7DEC3780u, 0x6A582821u, 0x6DBF411Au,
    0x6596FA57u, 0x6271936Cu, 0x1A442B52u, 0x1DA34269u, 0x158AF924u, 0x126D901Fu,
    0x05D98FBEu, 0x023EE685u, 0x0A175DC8u, 0x0DF034F3u, 0x257F628Au, 0x22980BB1u,
    0x2AB1B0FCu, 0x2D56D9C7u, 0x3AE2C666u, 0x3D05AF5Du, 0x352C1410u, 0x32CB7D2Bu,
    0x6432B8E2u, 0x63D5D1D9u, 0x6BFC6A94u, 0x6C1B03AFu, 0x7BAF1C0Eu, 0x7C487535u,
    0x7461CE78u, 0x7386A743u, 0x5B09F13Au, 0x5CEE9801u, 0x54C7234Cu, 0x53204A77u,
    0x449455D6u, 0x43733CEDu, 0x4B5A87A0u, 0x4CBDEE9Bu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotCache: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotCache {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixer {
public:
    void add(const VoiceChannelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixer> voices_;
};

// TileMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceTileMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixer {
public:
    void add(const VoiceTileMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixer> voices_;
};

// AnchorMixerOrdered: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerOrdered {
public:
    void add(const VoiceAnchorMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerOrdered> voices_;
};

// IslandTable: reflected CRC table for polynomial 0x31FC9ED3.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x20F9A77Fu, 0x220A7359u, 0x02F3D426u, 0x27EDDB15u, 0x07147C6Au,
    0x05E7A84Cu, 0x251E0F33u, 0x2C228B8Du, 0x0CDB2CF2u, 0x0E28F8D4u, 0x2ED15FABu,
    0x0BCF5098u, 0x2B36F7E7u, 0x29C523C1u, 0x093C84BEu, 0x3BBC2ABDu, 0x1B458DC2u,
    0x19B659E4u, 0x394FFE9Bu, 0x1C51F1A8u, 0x3CA856D7u, 0x3E5B82F1u, 0x1EA2258Eu,
    0x179EA130u, 0x3767064Fu, 0x3594D269u, 0x156D7516u, 0x30737A25u, 0x108ADD5Au,
    0x1279097Cu, 0x3280AE03u, 0x148168DDu, 0x3478CFA2u, 0x368B1B84u, 0x1672BCFBu,
    0x336CB3C8u, 0x139514B7u, 0x1166C091u, 0x319F67EEu, 0x38A3E350u, 0x185A442Fu,
    0x1AA99009u, 0x3A503776u, 0x1F4E3845u, 0x3FB79F3Au, 0x3D444B1Cu, 0x1DBDEC63u,
    0x2F3D4260u, 0x0FC4E51Fu, 0x0D373139u, 0x2DCE9646u, 0x08D09975u, 0x28293E0Au,
    0x2ADAEA2Cu, 0x0A234D53u, 0x031FC9EDu, 0x23E66E92u, 0x2115BAB4u, 0x01EC1DCBu,
    0x24F212F8u, 0x040BB587u, 0x06F861A1u, 0x2601C6DEu, 0x2902D1BAu, 0x09FB76C5u,
    0x0B08A2E3u, 0x2BF1059Cu, 0x0EEF0AAFu, 0x2E16ADD0u, 0x2CE579F6u, 0x0C1CDE89u,
    0x05205A37u, 0x25D9FD48u, 0x272A296Eu, 0x07D38E11u, 0x22CD8122u, 0x0234265Du,
    0x00C7F27Bu, 0x203E5504u, 0x12BEFB07u, 0x32475C78u, 0x30B4885Eu, 0x104D2F21u,
    0x35532012u, 0x15AA876Du, 0x1759534Bu, 0x37A0F434u, 0x3E9C708Au, 0x1E65D7F5u,
    0x1C9603D3u, 0x3C6FA4ACu, 0x1971AB9Fu, 0x39880CE0u, 0x3B7BD8C6u, 0x1B827FB9u,
    0x3D83B967u, 0x1D7A1E18u, 0x1F89CA3Eu, 0x3F706D41u, 0x1A6E6272u, 0x3A97C50Du,
    0x3864112Bu, 0x189DB654u, 0x11A132EAu, 0x31589595u, 0x33AB41B3u, 0x1352E6CCu,
    0x364CE9FFu, 0x16B54E80u, 0x14469AA6u, 0x34BF3DD9u, 0x063F93DAu, 0x26C634A5u,
    0x2435E083u, 0x04CC47FCu, 0x21D248CFu, 0x012BEFB0u, 0x03D83B96u, 0x23219CE9u,
    0x2A1D1857u, 0x0AE4BF28u, 0x08176B0Eu, 0x28EECC71u, 0x0DF0C342u, 0x2D09643Du,
    0x2FFAB01Bu, 0x0F031764u, 0x31FC9ED3u, 0x110539ACu, 0x13F6ED8Au, 0x330F4AF5u,
    0x161145C6u, 0x36E8E2B9u, 0x341B369Fu, 0x14E291E0u, 0x1DDE155Eu, 0x3D27B221u,
    0x3FD46607u, 0x1F2DC178u, 0x3A33CE4Bu, 0x1ACA6934u, 0x1839BD12u, 0x38C01A6Du,
    0x0A40B46Eu, 0x2AB91311u, 0x284AC737u, 0x08B36048u, 0x2DAD6F7Bu, 0x0D54C804u,
    0x0FA71C22u, 0x2F5EBB5Du, 0x26623FE3u, 0x069B989Cu, 0x04684CBAu, 0x2491EBC5u,
    0x018FE4F6u, 0x21764389u, 0x238597AFu, 0x037C30D0u, 0x257DF60Eu, 0x05845171u,
    0x07778557u, 0x278E2228u, 0x02902D1Bu, 0x22698A64u, 0x209A5E42u, 0x0063F93Du,
    0x095F7D83u, 0x29A6DAFCu, 0x2B550EDAu, 0x0BACA9A5u, 0x2EB2A696u, 0x0E4B01E9u,
    0x0CB8D5CFu, 0x2C4172B0u, 0x1EC1DCB3u, 0x3E387BCCu, 0x3CCBAFEAu, 0x1C320895u,
    0x392C07A6u, 0x19D5A0D9u, 0x1B2674FFu, 0x3BDFD380u, 0x32E3573Eu, 0x121AF041u,
    0x10E92467u, 0x30108318u, 0x150E8C2Bu, 0x35F72B54u, 0x3704FF72u, 0x17FD580Du,
    0x18FE4F69u, 0x3807E816u, 0x3AF43C30u, 0x1A0D9B4Fu, 0x3F13947Cu, 0x1FEA3303u,
    0x1D19E725u, 0x3DE0405Au, 0x34DCC4E4u, 0x1425639Bu, 0x16D6B7BDu, 0x362F10C2u,
    0x13311FF1u, 0x33C8B88Eu, 0x313B6CA8u, 0x11C2CBD7u, 0x234265D4u, 0x03BBC2ABu,
    0x0148168Du, 0x21B1B1F2u, 0x04AFBEC1u, 0x245619BEu, 0x26A5CD98u, 0x065C6AE7u,
    0x0F60EE59u, 0x2F994926u, 0x2D6A9D00u, 0x0D933A7Fu, 0x288D354Cu, 0x08749233u,
    0x0A874615u, 0x2A7EE16Au, 0x0C7F27B4u, 0x2C8680CBu, 0x2E7554EDu, 0x0E8CF392u,
    0x2B92FCA1u, 0x0B6B5BDEu, 0x09988FF8u, 0x29612887u, 0x205DAC39u, 0x00A40B46u,
    0x0257DF60u, 0x22AE781Fu, 0x07B0772Cu, 0x2749D053u, 0x25BA0475u, 0x0543A30Au,
    0x37C30D09u, 0x173AAA76u, 0x15C97E50u, 0x3530D92Fu, 0x102ED61Cu, 0x30D77163u,
    0x3224A545u, 0x12DD023Au, 0x1BE18684u, 0x3B1821FBu, 0x39EBF5DDu, 0x191252A2u,
    0x3C0C5D91u, 0x1CF5FAEEu, 0x1E062EC8u, 0x3EFF89B7u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEpochMixShared(const void* data, size_t n, uint32_t seed = 0x9F73D545u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA3B9078Du; k = (k << 12) | (k >> 20); k *= 0x1136281Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2B7E0126u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA3B9078Du; t = (t << 12) | (t >> 20); t *= 0x1136281Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchMixerEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BatchMixerEx {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceSpanMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixer {
public:
    void add(const VoiceSpanMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixer> voices_;
};

} // namespace ath::audio
