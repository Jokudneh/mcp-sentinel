// include/ath/audio/layer_arena_0222.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <thread>
#include <condition_variable>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <memory>
#include <string>
#include "ath/render/entry_arena_0150.h"

namespace ath::audio {

static constexpr const char* kBuild_0222 = "41.30-beta";

// IslandMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixer> voices_;
};

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// TokenReaderFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenReaderFast {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0x9C4A15B7.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xC2AFE1A7u, 0xBDCBE821u, 0x7F640986u, 0x4303FB2Du, 0x81AC1A8Au,
    0xFEC8130Cu, 0x3C67F2ABu, 0x8607F65Au, 0x44A817FDu, 0x3BCC1E7Bu, 0xF963FFDCu,
    0xC5040D77u, 0x07ABECD0u, 0x78CFE556u, 0xBA6004F1u, 0x349BC7DBu, 0xF634267Cu,
    0x89502FFAu, 0x4BFFCE5Du, 0x77983CF6u, 0xB537DD51u, 0xCA53D4D7u, 0x08FC3570u,
    0xB29C3181u, 0x7033D026u, 0x0F57D9A0u, 0xCDF83807u, 0xF19FCAACu, 0x33302B0Bu,
    0x4C54228Du, 0x8EFBC32Au, 0x69378FB6u, 0xAB986E11u, 0xD4FC6797u, 0x16538630u,
    0x2A34749Bu, 0xE89B953Cu, 0x97FF9CBAu, 0x55507D1Du, 0xEF3079ECu, 0x2D9F984Bu,
    0x52FB91CDu, 0x9054706Au, 0xAC3382C1u, 0x6E9C6366u, 0x11F86AE0u, 0xD3578B47u,
    0x5DAC486Du, 0x9F03A9CAu, 0xE067A04Cu, 0x22C841EBu, 0x1EAFB340u, 0xDC0052E7u,
    0xA3645B61u, 0x61CBBAC6u, 0xDBABBE37u, 0x19045F90u, 0x66605616u, 0xA4CFB7B1u,
    0x98A8451Au, 0x5A07A4BDu, 0x2563AD3Bu, 0xE7CC4C9Cu, 0xD26F1F6Cu, 0x10C0FECBu,
    0x6FA4F74Du, 0xAD0B16EAu, 0x916CE441u, 0x53C305E6u, 0x2CA70C60u, 0xEE08EDC7u,
    0x5468E936u, 0x96C70891u, 0xE9A30117u, 0x2B0CE0B0u, 0x176B121Bu, 0xD5C4F3BCu,
    0xAAA0FA3Au, 0x680F1B9Du, 0xE6F4D8B7u, 0x245B3910u, 0x5B3F3096u, 0x9990D131u,
    0xA5F7239Au, 0x6758C23Du, 0x183CCBBBu, 0xDA932A1Cu, 0x60F32EEDu, 0xA25CCF4Au,
    0xDD38C6CCu, 0x1F97276Bu, 0x23F0D5C0u, 0xE15F3467u, 0x9E3B3DE1u, 0x5C94DC46u,
    0xBB5890DAu, 0x79F7717Du, 0x069378FBu, 0xC43C995Cu, 0xF85B6BF7u, 0x3AF48A50u,
    0x459083D6u, 0x873F6271u, 0x3D5F6680u, 0xFFF08727u, 0x80948EA1u, 0x423B6F06u,
    0x7E5C9DADu, 0xBCF37C0Au, 0xC397758Cu, 0x0138942Bu, 0x8FC35701u, 0x4D6CB6A6u,
    0x3208BF20u, 0xF0A75E87u, 0xCCC0AC2Cu, 0x0E6F4D8Bu, 0x710B440Du, 0xB3A4A5AAu,
    0x09C4A15Bu, 0xCB6B40FCu, 0xB40F497Au, 0x76A0A8DDu, 0x4AC75A76u, 0x8868BBD1u,
    0xF70CB257u, 0x35A353F0u, 0x9C4A15B7u, 0x5EE5F410u, 0x2181FD96u, 0xE32E1C31u,
    0xDF49EE9Au, 0x1DE60F3Du, 0x628206BBu, 0xA02DE71Cu, 0x1A4DE3EDu, 0xD8E2024Au,
    0xA7860BCCu, 0x6529EA6Bu, 0x594E18C0u, 0x9BE1F967u, 0xE485F0E1u, 0x262A1146u,
    0xA8D1D26Cu, 0x6A7E33CBu, 0x151A3A4Du, 0xD7B5DBEAu, 0xEBD22941u, 0x297DC8E6u,
    0x5619C160u, 0x94B620C7u, 0x2ED62436u, 0xEC79C591u, 0x931DCC17u, 0x51B22DB0u,
    0x6DD5DF1Bu, 0xAF7A3EBCu, 0xD01E373Au, 0x12B1D69Du, 0xF57D9A01u, 0x37D27BA6u,
    0x48B67220u, 0x8A199387u, 0xB67E612Cu, 0x74D1808Bu, 0x0BB5890Du, 0xC91A68AAu,
    0x737A6C5Bu, 0xB1D58DFCu, 0xCEB1847Au, 0x0C1E65DDu, 0x30799776u, 0xF2D676D1u,
    0x8DB27F57u, 0x4F1D9EF0u, 0xC1E65DDAu, 0x0349BC7Du, 0x7C2DB5FBu, 0xBE82545Cu,
    0x82E5A6F7u, 0x404A4750u, 0x3F2E4ED6u, 0xFD81AF71u, 0x47E1AB80u, 0x854E4A27u,
    0xFA2A43A1u, 0x3885A206u, 0x04E250ADu, 0xC64DB10Au, 0xB929B88Cu, 0x7B86592Bu,
    0x4E250ADBu, 0x8C8AEB7Cu, 0xF3EEE2FAu, 0x3141035Du, 0x0D26F1F6u, 0xCF891051u,
    0xB0ED19D7u, 0x7242F870u, 0xC822FC81u, 0x0A8D1D26u, 0x75E914A0u, 0xB746F507u,
    0x8B2107ACu, 0x498EE60Bu, 0x36EAEF8Du, 0xF4450E2Au, 0x7ABECD00u, 0xB8112CA7u,
    0xC7752521u, 0x05DAC486u, 0x39BD362Du, 0xFB12D78Au, 0x8476DE0Cu, 0x46D93FABu,
    0xFCB93B5Au, 0x3E16DAFDu, 0x4172D37Bu, 0x83DD32DCu, 0xBFBAC077u, 0x7D1521D0u,
    0x02712856u, 0xC0DEC9F1u, 0x2712856Du, 0xE5BD64CAu, 0x9AD96D4Cu, 0x58768CEBu,
    0x64117E40u, 0xA6BE9FE7u, 0xD9DA9661u, 0x1B7577C6u, 0xA1157337u, 0x63BA9290u,
    0x1CDE9B16u, 0xDE717AB1u, 0xE216881Au, 0x20B969BDu, 0x5FDD603Bu, 0x9D72819Cu,
    0x138942B6u, 0xD126A311u, 0xAE42AA97u, 0x6CED4B30u, 0x508AB99Bu, 0x9225583Cu,
    0xED4151BAu, 0x2FEEB01Du, 0x958EB4ECu, 0x5721554Bu, 0x28455CCDu, 0xEAEABD6Au,
    0xD68D4FC1u, 0x1422AE66u, 0x6B46A7E0u, 0xA9E94647u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputMixerStable: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceInputMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixerStable {
public:
    void add(const VoiceInputMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixerStable> voices_;
};

// FrameCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameCodec {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CellArena {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeSinkLite: ring of formatted log records; oldest overwritten when full.
class ProbeSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkTablePacked: reflected CRC table for polynomial 0xF981474B.
static const uint32_t kChunkTablePacked[256] = {
    0x00000000u, 0x0D8D13E7u, 0x1B1A27CEu, 0x16973429u, 0x36344F9Cu, 0x3BB95C7Bu,
    0x2D2E6852u, 0x20A37BB5u, 0x6C689F38u, 0x61E58CDFu, 0x7772B8F6u, 0x7AFFAB11u,
    0x5A5CD0A4u, 0x57D1C343u, 0x4146F76Au, 0x4CCBE48Du, 0xD8D13E70u, 0xD55C2D97u,
    0xC3CB19BEu, 0xCE460A59u, 0xEEE571ECu, 0xE368620Bu, 0xF5FF5622u, 0xF87245C5u,
    0xB4B9A148u, 0xB934B2AFu, 0xAFA38686u, 0xA22E9561u, 0x828DEED4u, 0x8F00FD33u,
    0x9997C91Au, 0x941ADAFDu, 0x42A0F277u, 0x4F2DE190u, 0x59BAD5B9u, 0x5437C65Eu,
    0x7494BDEBu, 0x7919AE0Cu, 0x6F8E9A25u, 0x620389C2u, 0x2EC86D4Fu, 0x23457EA8u,
    0x35D24A81u, 0x385F5966u, 0x18FC22D3u, 0x15713134u, 0x03E6051Du, 0x0E6B16FAu,
    0x9A71CC07u, 0x97FCDFE0u, 0x816BEBC9u, 0x8CE6F82Eu, 0xAC45839Bu, 0xA1C8907Cu,
    0xB75FA455u, 0xBAD2B7B2u, 0xF619533Fu, 0xFB9440D8u, 0xED0374F1u, 0xE08E6716u,
    0xC02D1CA3u, 0xCDA00F44u, 0xDB373B6Du, 0xD6BA288Au, 0x8541E4EEu, 0x88CCF709u,
    0x9E5BC320u, 0x93D6D0C7u, 0xB375AB72u, 0xBEF8B895u, 0xA86F8CBCu, 0xA5E29F5Bu,
    0xE9297BD6u, 0xE4A46831u, 0xF2335C18u, 0xFFBE4FFFu, 0xDF1D344Au, 0xD29027ADu,
    0xC4071384u, 0xC98A0063u, 0x5D90DA9Eu, 0x501DC979u, 0x468AFD50u, 0x4B07EEB7u,
    0x6BA49502u, 0x662986E5u, 0x70BEB2CCu, 0x7D33A12Bu, 0x31F845A6u, 0x3C755641u,
    0x2AE26268u, 0x276F718Fu, 0x07CC0A3Au, 0x0A4119DDu, 0x1CD62DF4u, 0x115B3E13u,
    0xC7E11699u, 0xCA6C057Eu, 0xDCFB3157u, 0xD17622B0u, 0xF1D55905u, 0xFC584AE2u,
    0xEACF7ECBu, 0xE7426D2Cu, 0xAB8989A1u, 0xA6049A46u, 0xB093AE6Fu, 0xBD1EBD88u,
    0x9DBDC63Du, 0x9030D5DAu, 0x86A7E1F3u, 0x8B2AF214u, 0x1F3028E9u, 0x12BD3B0Eu,
    0x042A0F27u, 0x09A71CC0u, 0x29046775u, 0x24897492u, 0x321E40BBu, 0x3F93535Cu,
    0x7358B7D1u, 0x7ED5A436u, 0x6842901Fu, 0x65CF83F8u, 0x456CF84Du, 0x48E1EBAAu,
    0x5E76DF83u, 0x53FBCC64u, 0xF981474Bu, 0xF40C54ACu, 0xE29B6085u, 0xEF167362u,
    0xCFB508D7u, 0xC2381B30u, 0xD4AF2F19u, 0xD9223CFEu, 0x95E9D873u, 0x9864CB94u,
    0x8EF3FFBDu, 0x837EEC5Au, 0xA3DD97EFu, 0xAE508408u, 0xB8C7B021u, 0xB54AA3C6u,
    0x2150793Bu, 0x2CDD6ADCu, 0x3A4A5EF5u, 0x37C74D12u, 0x176436A7u, 0x1AE92540u,
    0x0C7E1169u, 0x01F3028Eu, 0x4D38E603u, 0x40B5F5E4u, 0x5622C1CDu, 0x5BAFD22Au,
    0x7B0CA99Fu, 0x7681BA78u, 0x60168E51u, 0x6D9B9DB6u, 0xBB21B53Cu, 0xB6ACA6DBu,
    0xA03B92F2u, 0xADB68115u, 0x8D15FAA0u, 0x8098E947u, 0x960FDD6Eu, 0x9B82CE89u,
    0xD7492A04u, 0xDAC439E3u, 0xCC530DCAu, 0xC1DE1E2Du, 0xE17D6598u, 0xECF0767Fu,
    0xFA674256u, 0xF7EA51B1u, 0x63F08B4Cu, 0x6E7D98ABu, 0x78EAAC82u, 0x7567BF65u,
    0x55C4C4D0u, 0x5849D737u, 0x4EDEE31Eu, 0x4353F0F9u, 0x0F981474u, 0x02150793u,
    0x148233BAu, 0x190F205Du, 0x39AC5BE8u, 0x3421480Fu, 0x22B67C26u, 0x2F3B6FC1u,
    0x7CC0A3A5u, 0x714DB042u, 0x67DA846Bu, 0x6A57978Cu, 0x4AF4EC39u, 0x4779FFDEu,
    0x51EECBF7u, 0x5C63D810u, 0x10A83C9Du, 0x1D252F7Au, 0x0BB21B53u, 0x063F08B4u,
    0x269C7301u, 0x2B1160E6u, 0x3D8654CFu, 0x300B4728u, 0xA4119DD5u, 0xA99C8E32u,
    0xBF0BBA1Bu, 0xB286A9FCu, 0x9225D249u, 0x9FA8C1AEu, 0x893FF587u, 0x84B2E660u,
    0xC87902EDu, 0xC5F4110Au, 0xD3632523u, 0xDEEE36C4u, 0xFE4D4D71u, 0xF3C05E96u,
    0xE5576ABFu, 0xE8DA7958u, 0x3E6051D2u, 0x33ED4235u, 0x257A761Cu, 0x28F765FBu,
    0x08541E4Eu, 0x05D90DA9u, 0x134E3980u, 0x1EC32A67u, 0x5208CEEAu, 0x5F85DD0Du,
    0x4912E924u, 0x449FFAC3u, 0x643C8176u, 0x69B19291u, 0x7F26A6B8u, 0x72ABB55Fu,
    0xE6B16FA2u, 0xEB3C7C45u, 0xFDAB486Cu, 0xF0265B8Bu, 0xD085203Eu, 0xDD0833D9u,
    0xCB9F07F0u, 0xC6121417u, 0x8AD9F09Au, 0x8754E37Du, 0x91C3D754u, 0x9C4EC4B3u,
    0xBCEDBF06u, 0xB160ACE1u, 0xA7F798C8u, 0xAA7A8B2Fu,
};
inline uint32_t crcChunkTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandTable: reflected CRC table for polynomial 0x09ADB2F1.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x087A5FB9u, 0x03AFDA91u, 0x0BD58528u, 0x075FB522u, 0x0F25EA9Bu,
    0x04F06FB3u, 0x0C8A300Au, 0x0EBF6A44u, 0x06C535FDu, 0x0D10B0D5u, 0x056AEF6Cu,
    0x09E0DF66u, 0x019A80DFu, 0x0A4F05F7u, 0x02355A4Eu, 0x0E25B16Bu, 0x065FEED2u,
    0x0D8A6BFAu, 0x05F03443u, 0x097A0449u, 0x01005BF0u, 0x0AD5DED8u, 0x02AF8161u,
    0x009ADB2Fu, 0x08E08496u, 0x033501BEu, 0x0B4F5E07u, 0x07C56E0Du, 0x0FBF31B4u,
    0x046AB49Cu, 0x0C10EB25u, 0x0F100735u, 0x076A588Cu, 0x0CBFDDA4u, 0x04C5821Du,
    0x084FB217u, 0x0035EDAEu, 0x0BE06886u, 0x039A373Fu, 0x01AF6D71u, 0x09D532C8u,
    0x0200B7E0u, 0x0A7AE859u, 0x06F0D853u, 0x0E8A87EAu, 0x055F02C2u, 0x0D255D7Bu,
    0x0135B65Eu, 0x094FE9E7u, 0x029A6CCFu, 0x0AE03376u, 0x066A037Cu, 0x0E105CC5u,
    0x05C5D9EDu, 0x0DBF8654u, 0x0F8ADC1Au, 0x07F083A3u, 0x0C25068Bu, 0x045F5932u,
    0x08D56938u, 0x00AF3681u, 0x0B7AB3A9u, 0x0300EC10u, 0x0D7B6B89u, 0x05013430u,
    0x0ED4B118u, 0x06AEEEA1u, 0x0A24DEABu, 0x025E8112u, 0x098B043Au, 0x01F15B83u,
    0x03C401CDu, 0x0BBE5E74u, 0x006BDB5Cu, 0x081184E5u, 0x049BB4EFu, 0x0CE1EB56u,
    0x07346E7Eu, 0x0F4E31C7u, 0x035EDAE2u, 0x0B24855Bu, 0x00F10073u, 0x088B5FCAu,
    0x04016FC0u, 0x0C7B3079u, 0x07AEB551u, 0x0FD4EAE8u, 0x0DE1B0A6u, 0x059BEF1Fu,
    0x0E4E6A37u, 0x0634358Eu, 0x0ABE0584u, 0x02C45A3Du, 0x0911DF15u, 0x016B80ACu,
    0x026B6CBCu, 0x0A113305u, 0x01C4B62Du, 0x09BEE994u, 0x0534D99Eu, 0x0D4E8627u,
    0x069B030Fu, 0x0EE15CB6u, 0x0CD406F8u, 0x04AE5941u, 0x0F7BDC69u, 0x070183D0u,
    0x0B8BB3DAu, 0x03F1EC63u, 0x0824694Bu, 0x005E36F2u, 0x0C4EDDD7u, 0x0434826Eu,
    0x0FE10746u, 0x079B58FFu, 0x0B1168F5u, 0x036B374Cu, 0x08BEB264u, 0x00C4EDDDu,
    0x02F1B793u, 0x0A8BE82Au, 0x015E6D02u, 0x092432BBu, 0x05AE02B1u, 0x0DD45D08u,
    0x0601D820u, 0x0E7B8799u, 0x09ADB2F1u, 0x01D7ED48u, 0x0A026860u, 0x027837D9u,
    0x0EF207D3u, 0x0688586Au, 0x0D5DDD42u, 0x052782FBu, 0x0712D8B5u, 0x0F68870Cu,
    0x04BD0224u, 0x0CC75D9Du, 0x004D6D97u, 0x0837322Eu, 0x03E2B706u, 0x0B98E8BFu,
    0x0788039Au, 0x0FF25C23u, 0x0427D90Bu, 0x0C5D86B2u, 0x00D7B6B8u, 0x08ADE901u,
    0x03786C29u, 0x0B023390u, 0x093769DEu, 0x014D3667u, 0x0A98B34Fu, 0x02E2ECF6u,
    0x0E68DCFCu, 0x06128345u, 0x0DC7066Du, 0x05BD59D4u, 0x06BDB5C4u, 0x0EC7EA7Du,
    0x05126F55u, 0x0D6830ECu, 0x01E200E6u, 0x09985F5Fu, 0x024DDA77u, 0x0A3785CEu,
    0x0802DF80u, 0x00788039u, 0x0BAD0511u, 0x03D75AA8u, 0x0F5D6AA2u, 0x0727351Bu,
    0x0CF2B033u, 0x0488EF8Au, 0x089804AFu, 0x00E25B16u, 0x0B37DE3Eu, 0x034D8187u,
    0x0FC7B18Du, 0x07BDEE34u, 0x0C686B1Cu, 0x041234A5u, 0x06276EEBu, 0x0E5D3152u,
    0x0588B47Au, 0x0DF2EBC3u, 0x0178DBC9u, 0x09028470u, 0x02D70158u, 0x0AAD5EE1u,
    0x04D6D978u, 0x0CAC86C1u, 0x077903E9u, 0x0F035C50u, 0x03896C5Au, 0x0BF333E3u,
    0x0026B6CBu, 0x085CE972u, 0x0A69B33Cu, 0x0213EC85u, 0x09C669ADu, 0x01BC3614u,
    0x0D36061Eu, 0x054C59A7u, 0x0E99DC8Fu, 0x06E38336u, 0x0AF36813u, 0x028937AAu,
    0x095CB282u, 0x0126ED3Bu, 0x0DACDD31u, 0x05D68288u, 0x0E0307A0u, 0x06795819u,
    0x044C0257u, 0x0C365DEEu, 0x07E3D8C6u, 0x0F99877Fu, 0x0313B775u, 0x0B69E8CCu,
    0x00BC6DE4u, 0x08C6325Du, 0x0BC6DE4Du, 0x03BC81F4u, 0x086904DCu, 0x00135B65u,
    0x0C996B6Fu, 0x04E334D6u, 0x0F36B1FEu, 0x074CEE47u, 0x0579B409u, 0x0D03EBB0u,
    0x06D66E98u, 0x0EAC3121u, 0x0226012Bu, 0x0A5C5E92u, 0x0189DBBAu, 0x09F38403u,
    0x05E36F26u, 0x0D99309Fu, 0x064CB5B7u, 0x0E36EA0Eu, 0x02BCDA04u, 0x0AC685BDu,
    0x01130095u, 0x09695F2Cu, 0x0B5C0562u, 0x03265ADBu, 0x08F3DFF3u, 0x0089804Au,
    0x0C03B040u, 0x0479EFF9u, 0x0FAC6AD1u, 0x07D63568u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketTableOrdered: reflected CRC table for polynomial 0x9DAB536F.
static const uint32_t kSocketTableOrdered[256] = {
    0x00000000u, 0xB98C7C5Fu, 0x484E5E61u, 0xF1C2223Eu, 0x909CBCC2u, 0x2910C09Du,
    0xD8D2E2A3u, 0x615E9EFCu, 0x1A6FDF5Bu, 0xA3E3A304u, 0x5221813Au, 0xEBADFD65u,
    0x8AF36399u, 0x337F1FC6u, 0xC2BD3DF8u, 0x7B3141A7u, 0x34DFBEB6u, 0x8D53C2E9u,
    0x7C91E0D7u, 0xC51D9C88u, 0xA4430274u, 0x1DCF7E2Bu, 0xEC0D5C15u, 0x5581204Au,
    0x2EB061EDu, 0x973C1DB2u, 0x66FE3F8Cu, 0xDF7243D3u, 0xBE2CDD2Fu, 0x07A0A170u,
    0xF662834Eu, 0x4FEEFF11u, 0x69BF7D6Cu, 0xD0330133u, 0x21F1230Du, 0x987D5F52u,
    0xF923C1AEu, 0x40AFBDF1u, 0xB16D9FCFu, 0x08E1E390u, 0x73D0A237u, 0xCA5CDE68u,
    0x3B9EFC56u, 0x82128009u, 0xE34C1EF5u, 0x5AC062AAu, 0xAB024094u, 0x128E3CCBu,
    0x5D60C3DAu, 0xE4ECBF85u, 0x152E9DBBu, 0xACA2E1E4u, 0xCDFC7F18u, 0x74700347u,
    0x85B22179u, 0x3C3E5D26u, 0x470F1C81u, 0xFE8360DEu, 0x0F4142E0u, 0xB6CD3EBFu,
    0xD793A043u, 0x6E1FDC1Cu, 0x9FDDFE22u, 0x2651827Du, 0xD37EFAD8u, 0x6AF28687u,
    0x9B30A4B9u, 0x22BCD8E6u, 0x43E2461Au, 0xFA6E3A45u, 0x0BAC187Bu, 0xB2206424u,
    0xC9112583u, 0x709D59DCu, 0x815F7BE2u, 0x38D307BDu, 0x598D9941u, 0xE001E51Eu,
    0x11C3C720u, 0xA84FBB7Fu, 0xE7A1446Eu, 0x5E2D3831u, 0xAFEF1A0Fu, 0x16636650u,
    0x773DF8ACu, 0xCEB184F3u, 0x3F73A6CDu, 0x86FFDA92u, 0xFDCE9B35u, 0x4442E76Au,
    0xB580C554u, 0x0C0CB90Bu, 0x6D5227F7u, 0xD4DE5BA8u, 0x251C7996u, 0x9C9005C9u,
    0xBAC187B4u, 0x034DFBEBu, 0xF28FD9D5u, 0x4B03A58Au, 0x2A5D3B76u, 0x93D14729u,
    0x62136517u, 0xDB9F1948u, 0xA0AE58EFu, 0x192224B0u, 0xE8E0068Eu, 0x516C7AD1u,
    0x3032E42Du, 0x89BE9872u, 0x787CBA4Cu, 0xC1F0C613u, 0x8E1E3902u, 0x3792455Du,
    0xC6506763u, 0x7FDC1B3Cu, 0x1E8285C0u, 0xA70EF99Fu, 0x56CCDBA1u, 0xEF40A7FEu,
    0x9471E659u, 0x2DFD9A06u, 0xDC3FB838u, 0x65B3C467u, 0x04ED5A9Bu, 0xBD6126C4u,
    0x4CA304FAu, 0xF52F78A5u, 0x9DAB536Fu, 0x24272F30u, 0xD5E50D0Eu, 0x6C697151u,
    0x0D37EFADu, 0xB4BB93F2u, 0x4579B1CCu, 0xFCF5CD93u, 0x87C48C34u, 0x3E48F06Bu,
    0xCF8AD255u, 0x7606AE0Au, 0x175830F6u, 0xAED44CA9u, 0x5F166E97u, 0xE69A12C8u,
    0xA974EDD9u, 0x10F89186u, 0xE13AB3B8u, 0x58B6CFE7u, 0x39E8511Bu, 0x80642D44u,
    0x71A60F7Au, 0xC82A7325u, 0xB31B3282u, 0x0A974EDDu, 0xFB556CE3u, 0x42D910BCu,
    0x23878E40u, 0x9A0BF21Fu, 0x6BC9D021u, 0xD245AC7Eu, 0xF4142E03u, 0x4D98525Cu,
    0xBC5A7062u, 0x05D60C3Du, 0x648892C1u, 0xDD04EE9Eu, 0x2CC6CCA0u, 0x954AB0FFu,
    0xEE7BF158u, 0x57F78D07u, 0xA635AF39u, 0x1FB9D366u, 0x7EE74D9Au, 0xC76B31C5u,
    0x36A913FBu, 0x8F256FA4u, 0xC0CB90B5u, 0x7947ECEAu, 0x8885CED4u, 0x3109B28Bu,
    0x50572C77u, 0xE9DB5028u, 0x18197216u, 0xA1950E49u, 0xDAA44FEEu, 0x632833B1u,
    0x92EA118Fu, 0x2B666DD0u, 0x4A38F32Cu, 0xF3B48F73u, 0x0276AD4Du, 0xBBFAD112u,
    0x4ED5A9B7u, 0xF759D5E8u, 0x069BF7D6u, 0xBF178B89u, 0xDE491575u, 0x67C5692Au,
    0x96074B14u, 0x2F8B374Bu, 0x54BA76ECu, 0xED360AB3u, 0x1CF4288Du, 0xA57854D2u,
    0xC426CA2Eu, 0x7DAAB671u, 0x8C68944Fu, 0x35E4E810u, 0x7A0A1701u, 0xC3866B5Eu,
    0x32444960u, 0x8BC8353Fu, 0xEA96ABC3u, 0x531AD79Cu, 0xA2D8F5A2u, 0x1B5489FDu,
    0x6065C85Au, 0xD9E9B405u, 0x282B963Bu, 0x91A7EA64u, 0xF0F97498u, 0x497508C7u,
    0xB8B72AF9u, 0x013B56A6u, 0x276AD4DBu, 0x9EE6A884u, 0x6F248ABAu, 0xD6A8F6E5u,
    0xB7F66819u, 0x0E7A1446u, 0xFFB83678u, 0x46344A27u, 0x3D050B80u, 0x848977DFu,
    0x754B55E1u, 0xCCC729BEu, 0xAD99B742u, 0x1415CB1Du, 0xE5D7E923u, 0x5C5B957Cu,
    0x13B56A6Du, 0xAA391632u, 0x5BFB340Cu, 0xE2774853u, 0x8329D6AFu, 0x3AA5AAF0u,
    0xCB6788CEu, 0x72EBF491u, 0x09DAB536u, 0xB056C969u, 0x4194EB57u, 0xF8189708u,
    0x994609F4u, 0x20CA75ABu, 0xD1085795u, 0x68842BCAu,
};
inline uint32_t crcSocketTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochMixerLocal: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceEpochMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixerLocal {
public:
    void add(const VoiceEpochMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixerLocal> voices_;
};

// ShardTable: reflected CRC table for polynomial 0xB1E406BD.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x2A52798Du, 0x54A4F31Au, 0x7EF68A97u, 0xA949E634u, 0x831B9FB9u,
    0xFDED152Eu, 0xD7BF6CA3u, 0x315BC113u, 0x1B09B89Eu, 0x65FF3209u, 0x4FAD4B84u,
    0x98122727u, 0xB2405EAAu, 0xCCB6D43Du, 0xE6E4ADB0u, 0x62B78226u, 0x48E5FBABu,
    0x3613713Cu, 0x1C4108B1u, 0xCBFE6412u, 0xE1AC1D9Fu, 0x9F5A9708u, 0xB508EE85u,
    0x53EC4335u, 0x79BE3AB8u, 0x0748B02Fu, 0x2D1AC9A2u, 0xFAA5A501u, 0xD0F7DC8Cu,
    0xAE01561Bu, 0x84532F96u, 0xC56F044Cu, 0xEF3D7DC1u, 0x91CBF756u, 0xBB998EDBu,
    0x6C26E278u, 0x46749BF5u, 0x38821162u, 0x12D068EFu, 0xF434C55Fu, 0xDE66BCD2u,
    0xA0903645u, 0x8AC24FC8u, 0x5D7D236Bu, 0x772F5AE6u, 0x09D9D071u, 0x238BA9FCu,
    0xA7D8866Au, 0x8D8AFFE7u, 0xF37C7570u, 0xD92E0CFDu, 0x0E91605Eu, 0x24C319D3u,
    0x5A359344u, 0x7067EAC9u, 0x96834779u, 0xBCD13EF4u, 0xC227B463u, 0xE875CDEEu,
    0x3FCAA14Du, 0x1598D8C0u, 0x6B6E5257u, 0x413C2BDAu, 0xE91605E3u, 0xC3447C6Eu,
    0xBDB2F6F9u, 0x97E08F74u, 0x405FE3D7u, 0x6A0D9A5Au, 0x14FB10CDu, 0x3EA96940u,
    0xD84DC4F0u, 0xF21FBD7Du, 0x8CE937EAu, 0xA6BB4E67u, 0x710422C4u, 0x5B565B49u,
    0x25A0D1DEu, 0x0FF2A853u, 0x8BA187C5u, 0xA1F3FE48u, 0xDF0574DFu, 0xF5570D52u,
    0x22E861F1u, 0x08BA187Cu, 0x764C92EBu, 0x5C1EEB66u, 0xBAFA46D6u, 0x90A83F5Bu,
    0xEE5EB5CCu, 0xC40CCC41u, 0x13B3A0E2u, 0x39E1D96Fu, 0x471753F8u, 0x6D452A75u,
    0x2C7901AFu, 0x062B7822u, 0x78DDF2B5u, 0x528F8B38u, 0x8530E79Bu, 0xAF629E16u,
    0xD1941481u, 0xFBC66D0Cu, 0x1D22C0BCu, 0x3770B931u, 0x498633A6u, 0x63D44A2Bu,
    0xB46B2688u, 0x9E395F05u, 0xE0CFD592u, 0xCA9DAC1Fu, 0x4ECE8389u, 0x649CFA04u,
    0x1A6A7093u, 0x3038091Eu, 0xE78765BDu, 0xCDD51C30u, 0xB32396A7u, 0x9971EF2Au,
    0x7F95429Au, 0x55C73B17u, 0x2B31B180u, 0x0163C80Du, 0xD6DCA4AEu, 0xFC8EDD23u,
    0x827857B4u, 0xA82A2E39u, 0xB1E406BDu, 0x9BB67F30u, 0xE540F5A7u, 0xCF128C2Au,
    0x18ADE089u, 0x32FF9904u, 0x4C091393u, 0x665B6A1Eu, 0x80BFC7AEu, 0xAAEDBE23u,
    0xD41B34B4u, 0xFE494D39u, 0x29F6219Au, 0x03A45817u, 0x7D52D280u, 0x5700AB0Du,
    0xD353849Bu, 0xF901FD16u, 0x87F77781u, 0xADA50E0Cu, 0x7A1A62AFu, 0x50481B22u,
    0x2EBE91B5u, 0x04ECE838u, 0xE2084588u, 0xC85A3C05u, 0xB6ACB692u, 0x9CFECF1Fu,
    0x4B41A3BCu, 0x6113DA31u, 0x1FE550A6u, 0x35B7292Bu, 0x748B02F1u, 0x5ED97B7Cu,
    0x202FF1EBu, 0x0A7D8866u, 0xDDC2E4C5u, 0xF7909D48u, 0x896617DFu, 0xA3346E52u,
    0x45D0C3E2u, 0x6F82BA6Fu, 0x117430F8u, 0x3B264975u, 0xEC9925D6u, 0xC6CB5C5Bu,
    0xB83DD6CCu, 0x926FAF41u, 0x163C80D7u, 0x3C6EF95Au, 0x429873CDu, 0x68CA0A40u,
    0xBF7566E3u, 0x95271F6Eu, 0xEBD195F9u, 0xC183EC74u, 0x276741C4u, 0x0D353849u,
    0x73C3B2DEu, 0x5991CB53u, 0x8E2EA7F0u, 0xA47CDE7Du, 0xDA8A54EAu, 0xF0D82D67u,
    0x58F2035Eu, 0x72A07AD3u, 0x0C56F044u, 0x260489C9u, 0xF1BBE56Au, 0xDBE99CE7u,
    0xA51F1670u, 0x8F4D6FFDu, 0x69A9C24Du, 0x43FBBBC0u, 0x3D0D3157u, 0x175F48DAu,
    0xC0E02479u, 0xEAB25DF4u, 0x9444D763u, 0xBE16AEEEu, 0x3A458178u, 0x1017F8F5u,
    0x6EE17262u, 0x44B30BEFu, 0x930C674Cu, 0xB95E1EC1u, 0xC7A89456u, 0xEDFAEDDBu,
    0x0B1E406Bu, 0x214C39E6u, 0x5FBAB371u, 0x75E8CAFCu, 0xA257A65Fu, 0x8805DFD2u,
    0xF6F35545u, 0xDCA12CC8u, 0x9D9D0712u, 0xB7CF7E9Fu, 0xC939F408u, 0xE36B8D85u,
    0x34D4E126u, 0x1E8698ABu, 0x6070123Cu, 0x4A226BB1u, 0xACC6C601u, 0x8694BF8Cu,
    0xF862351Bu, 0xD2304C96u, 0x058F2035u, 0x2FDD59B8u, 0x512BD32Fu, 0x7B79AAA2u,
    0xFF2A8534u, 0xD578FCB9u, 0xAB8E762Eu, 0x81DC0FA3u, 0x56636300u, 0x7C311A8Du,
    0x02C7901Au, 0x2895E997u, 0xCE714427u, 0xE4233DAAu, 0x9AD5B73Du, 0xB087CEB0u,
    0x6738A213u, 0x4D6ADB9Eu, 0x339C5109u, 0x19CE2884u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xB0BF389Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF2E77DA1u; k = (k << 11) | (k >> 21); k *= 0xD2E53CEDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8B7C83EEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF2E77DA1u; t = (t << 11) | (t >> 21); t *= 0xD2E53CEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRegistryFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class AnchorRegistryFast {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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

// InputCacheSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class InputCacheSparse {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xD420F40Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAD5ECF1Bu; k = (k << 13) | (k >> 19); k *= 0x67098251u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1E84294Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAD5ECF1Bu; t = (t << 13) | (t >> 19); t *= 0x67098251u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelMixerOrdered: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixerOrdered {
public:
    void add(const VoicePixelMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixerOrdered> voices_;
};

} // namespace ath::audio
