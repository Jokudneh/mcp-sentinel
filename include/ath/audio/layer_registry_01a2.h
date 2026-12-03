// include/ath/audio/layer_registry_01a2.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <array>
#include <cstddef>
#include <algorithm>
#include <memory>
#include <vector>
#include <condition_variable>
#include <cstdint>

namespace ath::audio {

static constexpr const char* kBuild_01a2 = "41.30-beta";

// AnchorFilterMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorFilterMt {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0xDB385BB7.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xAF19ECC3u, 0xE8436EE9u, 0x475A822Au, 0x66F66ABDu, 0xC9EF867Eu,
    0x8EB50454u, 0x21ACE897u, 0xCDECD57Au, 0x62F539B9u, 0x25AFBB93u, 0x8AB65750u,
    0xAB1ABFC7u, 0x04035304u, 0x4359D12Eu, 0xEC403DEDu, 0x2DA91D9Bu, 0x82B0F158u,
    0xC5EA7372u, 0x6AF39FB1u, 0x4B5F7726u, 0xE4469BE5u, 0xA31C19CFu, 0x0C05F50Cu,
    0xE045C8E1u, 0x4F5C2422u, 0x0806A608u, 0xA71F4ACBu, 0x86B3A25Cu, 0x29AA4E9Fu,
    0x6EF0CCB5u, 0xC1E92076u, 0x5B523B36u, 0xF44BD7F5u, 0xB31155DFu, 0x1C08B91Cu,
    0x3DA4518Bu, 0x92BDBD48u, 0xD5E73F62u, 0x7AFED3A1u, 0x96BEEE4Cu, 0x39A7028Fu,
    0x7EFD80A5u, 0xD1E46C66u, 0xF04884F1u, 0x5F516832u, 0x180BEA18u, 0xB71206DBu,
    0x76FB26ADu, 0xD9E2CA6Eu, 0x9EB84844u, 0x31A1A487u, 0x100D4C10u, 0xBF14A0D3u,
    0xF84E22F9u, 0x5757CE3Au, 0xBB17F3D7u, 0x140E1F14u, 0x53549D3Eu, 0xFC4D71FDu,
    0xDDE1996Au, 0x72F875A9u, 0x35A2F783u, 0x9ABB1B40u, 0xB6A4766Cu, 0x19BD9AAFu,
    0x5EE71885u, 0xF1FEF446u, 0xD0521CD1u, 0x7F4BF012u, 0x38117238u, 0x97089EFBu,
    0x7B48A316u, 0xD4514FD5u, 0x930BCDFFu, 0x3C12213Cu, 0x1DBEC9ABu, 0xB2A72568u,
    0xF5FDA742u, 0x5AE44B81u, 0x9B0D6BF7u, 0x34148734u, 0x734E051Eu, 0xDC57E9DDu,
    0xFDFB014Au, 0x52E2ED89u, 0x15B86FA3u, 0xBAA18360u, 0x56E1BE8Du, 0xF9F8524Eu,
    0xBEA2D064u, 0x11BB3CA7u, 0x3017D430u, 0x9F0E38F3u, 0xD854BAD9u, 0x774D561Au,
    0xEDF64D5Au, 0x42EFA199u, 0x05B523B3u, 0xAAACCF70u, 0x8B0027E7u, 0x2419CB24u,
    0x6343490Eu, 0xCC5AA5CDu, 0x201A9820u, 0x8F0374E3u, 0xC859F6C9u, 0x67401A0Au,
    0x46ECF29Du, 0xE9F51E5Eu, 0xAEAF9C74u, 0x01B670B7u, 0xC05F50C1u, 0x6F46BC02u,
    0x281C3E28u, 0x8705D2EBu, 0xA6A93A7Cu, 0x09B0D6BFu, 0x4EEA5495u, 0xE1F3B856u,
    0x0DB385BBu, 0xA2AA6978u, 0xE5F0EB52u, 0x4AE90791u, 0x6B45EF06u, 0xC45C03C5u,
    0x830681EFu, 0x2C1F6D2Cu, 0xDB385BB7u, 0x7421B774u, 0x337B355Eu, 0x9C62D99Du,
    0xBDCE310Au, 0x12D7DDC9u, 0x558D5FE3u, 0xFA94B320u, 0x16D48ECDu, 0xB9CD620Eu,
    0xFE97E024u, 0x518E0CE7u, 0x7022E470u, 0xDF3B08B3u, 0x98618A99u, 0x3778665Au,
    0xF691462Cu, 0x5988AAEFu, 0x1ED228C5u, 0xB1CBC406u, 0x90672C91u, 0x3F7EC052u,
    0x78244278u, 0xD73DAEBBu, 0x3B7D9356u, 0x94647F95u, 0xD33EFDBFu, 0x7C27117Cu,
    0x5D8BF9EBu, 0xF2921528u, 0xB5C89702u, 0x1AD17BC1u, 0x806A6081u, 0x2F738C42u,
    0x68290E68u, 0xC730E2ABu, 0xE69C0A3Cu, 0x4985E6FFu, 0x0EDF64D5u, 0xA1C68816u,
    0x4D86B5FBu, 0xE29F5938u, 0xA5C5DB12u, 0x0ADC37D1u, 0x2B70DF46u, 0x84693385u,
    0xC333B1AFu, 0x6C2A5D6Cu, 0xADC37D1Au, 0x02DA91D9u, 0x458013F3u, 0xEA99FF30u,
    0xCB3517A7u, 0x642CFB64u, 0x2376794Eu, 0x8C6F958Du, 0x602FA860u, 0xCF3644A3u,
    0x886CC689u, 0x27752A4Au, 0x06D9C2DDu, 0xA9C02E1Eu, 0xEE9AAC34u, 0x418340F7u,
    0x6D9C2DDBu, 0xC285C118u, 0x85DF4332u, 0x2AC6AFF1u, 0x0B6A4766u, 0xA473ABA5u,
    0xE329298Fu, 0x4C30C54Cu, 0xA070F8A1u, 0x0F691462u, 0x48339648u, 0xE72A7A8Bu,
    0xC686921Cu, 0x699F7EDFu, 0x2EC5FCF5u, 0x81DC1036u, 0x40353040u, 0xEF2CDC83u,
    0xA8765EA9u, 0x076FB26Au, 0x26C35AFDu, 0x89DAB63Eu, 0xCE803414u, 0x6199D8D7u,
    0x8DD9E53Au, 0x22C009F9u, 0x659A8BD3u, 0xCA836710u, 0xEB2F8F87u, 0x44366344u,
    0x036CE16Eu, 0xAC750DADu, 0x36CE16EDu, 0x99D7FA2Eu, 0xDE8D7804u, 0x719494C7u,
    0x50387C50u, 0xFF219093u, 0xB87B12B9u, 0x1762FE7Au, 0xFB22C397u, 0x543B2F54u,
    0x1361AD7Eu, 0xBC7841BDu, 0x9DD4A92Au, 0x32CD45E9u, 0x7597C7C3u, 0xDA8E2B00u,
    0x1B670B76u, 0xB47EE7B5u, 0xF324659Fu, 0x5C3D895Cu, 0x7D9161CBu, 0xD2888D08u,
    0x95D20F22u, 0x3ACBE3E1u, 0xD68BDE0Cu, 0x799232CFu, 0x3EC8B0E5u, 0x91D15C26u,
    0xB07DB4B1u, 0x1F645872u, 0x583EDA58u, 0xF727369Bu,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneMixerLinear: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLaneMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixerLinear {
public:
    void add(const VoiceLaneMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixerLinear> voices_;
};

// EpochTable: reflected CRC table for polynomial 0xC424CE53.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x81619564u, 0x8A8AB66Fu, 0x0BEB230Bu, 0x9D5CF079u, 0x1C3D651Du,
    0x17D64616u, 0x96B7D372u, 0xB2F07C55u, 0x3391E931u, 0x387ACA3Au, 0xB91B5F5Eu,
    0x2FAC8C2Cu, 0xAECD1948u, 0xA5263A43u, 0x2447AF27u, 0xEDA9640Du, 0x6CC8F169u,
    0x6723D262u, 0xE6424706u, 0x70F59474u, 0xF1940110u, 0xFA7F221Bu, 0x7B1EB77Fu,
    0x5F591858u, 0xDE388D3Cu, 0xD5D3AE37u, 0x54B23B53u, 0xC205E821u, 0x43647D45u,
    0x488F5E4Eu, 0xC9EECB2Au, 0x531B54BDu, 0xD27AC1D9u, 0xD991E2D2u, 0x58F077B6u,
    0xCE47A4C4u, 0x4F2631A0u, 0x44CD12ABu, 0xC5AC87CFu, 0xE1EB28E8u, 0x608ABD8Cu,
    0x6B619E87u, 0xEA000BE3u, 0x7CB7D891u, 0xFDD64DF5u, 0xF63D6EFEu, 0x775CFB9Au,
    0xBEB230B0u, 0x3FD3A5D4u, 0x343886DFu, 0xB55913BBu, 0x23EEC0C9u, 0xA28F55ADu,
    0xA96476A6u, 0x2805E3C2u, 0x0C424CE5u, 0x8D23D981u, 0x86C8FA8Au, 0x07A96FEEu,
    0x911EBC9Cu, 0x107F29F8u, 0x1B940AF3u, 0x9AF59F97u, 0xA636A97Au, 0x27573C1Eu,
    0x2CBC1F15u, 0xADDD8A71u, 0x3B6A5903u, 0xBA0BCC67u, 0xB1E0EF6Cu, 0x30817A08u,
    0x14C6D52Fu, 0x95A7404Bu, 0x9E4C6340u, 0x1F2DF624u, 0x899A2556u, 0x08FBB032u,
    0x03109339u, 0x8271065Du, 0x4B9FCD77u, 0xCAFE5813u, 0xC1157B18u, 0x4074EE7Cu,
    0xD6C33D0Eu, 0x57A2A86Au, 0x5C498B61u, 0xDD281E05u, 0xF96FB122u, 0x780E2446u,
    0x73E5074Du, 0xF2849229u, 0x6433415Bu, 0xE552D43Fu, 0xEEB9F734u, 0x6FD86250u,
    0xF52DFDC7u, 0x744C68A3u, 0x7FA74BA8u, 0xFEC6DECCu, 0x68710DBEu, 0xE91098DAu,
    0xE2FBBBD1u, 0x639A2EB5u, 0x47DD8192u, 0xC6BC14F6u, 0xCD5737FDu, 0x4C36A299u,
    0xDA8171EBu, 0x5BE0E48Fu, 0x500BC784u, 0xD16A52E0u, 0x188499CAu, 0x99E50CAEu,
    0x920E2FA5u, 0x136FBAC1u, 0x85D869B3u, 0x04B9FCD7u, 0x0F52DFDCu, 0x8E334AB8u,
    0xAA74E59Fu, 0x2B1570FBu, 0x20FE53F0u, 0xA19FC694u, 0x372815E6u, 0xB6498082u,
    0xBDA2A389u, 0x3CC336EDu, 0xC424CE53u, 0x45455B37u, 0x4EAE783Cu, 0xCFCFED58u,
    0x59783E2Au, 0xD819AB4Eu, 0xD3F28845u, 0x52931D21u, 0x76D4B206u, 0xF7B52762u,
    0xFC5E0469u, 0x7D3F910Du, 0xEB88427Fu, 0x6AE9D71Bu, 0x6102F410u, 0xE0636174u,
    0x298DAA5Eu, 0xA8EC3F3Au, 0xA3071C31u, 0x22668955u, 0xB4D15A27u, 0x35B0CF43u,
    0x3E5BEC48u, 0xBF3A792Cu, 0x9B7DD60Bu, 0x1A1C436Fu, 0x11F76064u, 0x9096F500u,
    0x06212672u, 0x8740B316u, 0x8CAB901Du, 0x0DCA0579u, 0x973F9AEEu, 0x165E0F8Au,
    0x1DB52C81u, 0x9CD4B9E5u, 0x0A636A97u, 0x8B02FFF3u, 0x80E9DCF8u, 0x0188499Cu,
    0x25CFE6BBu, 0xA4AE73DFu, 0xAF4550D4u, 0x2E24C5B0u, 0xB89316C2u, 0x39F283A6u,
    0x3219A0ADu, 0xB37835C9u, 0x7A96FEE3u, 0xFBF76B87u, 0xF01C488Cu, 0x717DDDE8u,
    0xE7CA0E9Au, 0x66AB9BFEu, 0x6D40B8F5u, 0xEC212D91u, 0xC86682B6u, 0x490717D2u,
    0x42EC34D9u, 0xC38DA1BDu, 0x553A72CFu, 0xD45BE7ABu, 0xDFB0C4A0u, 0x5ED151C4u,
    0x62126729u, 0xE373F24Du, 0xE898D146u, 0x69F94422u, 0xFF4E9750u, 0x7E2F0234u,
    0x75C4213Fu, 0xF4A5B45Bu, 0xD0E21B7Cu, 0x51838E18u, 0x5A68AD13u, 0xDB093877u,
    0x4DBEEB05u, 0xCCDF7E61u, 0xC7345D6Au, 0x4655C80Eu, 0x8FBB0324u, 0x0EDA9640u,
    0x0531B54Bu, 0x8450202Fu, 0x12E7F35Du, 0x93866639u, 0x986D4532u, 0x190CD056u,
    0x3D4B7F71u, 0xBC2AEA15u, 0xB7C1C91Eu, 0x36A05C7Au, 0xA0178F08u, 0x21761A6Cu,
    0x2A9D3967u, 0xABFCAC03u, 0x31093394u, 0xB068A6F0u, 0xBB8385FBu, 0x3AE2109Fu,
    0xAC55C3EDu, 0x2D345689u, 0x26DF7582u, 0xA7BEE0E6u, 0x83F94FC1u, 0x0298DAA5u,
    0x0973F9AEu, 0x88126CCAu, 0x1EA5BFB8u, 0x9FC42ADCu, 0x942F09D7u, 0x154E9CB3u,
    0xDCA05799u, 0x5DC1C2FDu, 0x562AE1F6u, 0xD74B7492u, 0x41FCA7E0u, 0xC09D3284u,
    0xCB76118Fu, 0x4A1784EBu, 0x6E502BCCu, 0xEF31BEA8u, 0xE4DA9DA3u, 0x65BB08C7u,
    0xF30CDBB5u, 0x726D4ED1u, 0x79866DDAu, 0xF8E7F8BEu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ProbeWindow {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashProbeMixMt(const void* data, size_t n, uint32_t seed = 0x6D7F2BF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD7BF68ABu; k = (k << 17) | (k >> 15); k *= 0xB1FBF777u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE2A2188Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD7BF68ABu; t = (t << 17) | (t >> 15); t *= 0xB1FBF777u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameMode : uint16_t {
    Unreliable = 0,
    Kinematic = 1,
    Occluded = 2,
    Lost = 12,
    Resident = 4,
    Faded = 5,
    Resolved = 6,
    Sensor = 14,
    Trigger = 16,
    Static = 9,
    Sleeping = 40,
    Dynamic = 11,
    Unique = 13,
    Shared = 15,
    Active = 56,
    Muted = 17,
    Open = 18,
    Streaming = 19,
    None = 36,
    Late = 20,
    Ducked = 80,
    Acked = 21,
    Draining = 22,
    Duplicate = 23,
    Looping = 48,
    Queued = 25,
    Clean = 104,
    Interpolated = 108,
    Locked = 112,
    Retired = 29,
    Culled = 60,
    Awake = 62,
    Staged = 32,
    Corrected = 33,
    Predicted = 136,
    Sequenced = 70,
    Idle = 37,
    Ordered = 38
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Resident: return "Resident";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Static: return "Static";
        case FrameMode::Sleeping: return "Sleeping";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Shared: return "Shared";
        case FrameMode::Active: return "Active";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Open: return "Open";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::None: return "None";
        case FrameMode::Late: return "Late";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Queued: return "Queued";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Interpolated: return "Interpolated";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Staged: return "Staged";
        case FrameMode::Corrected: return "Corrected";
        case FrameMode::Predicted: return "Predicted";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Ordered: return "Ordered";
    }
    return "?";
}

// BoneTable: reflected CRC table for polynomial 0xA06D0897.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0xB7A1C7B6u, 0x2F999E43u, 0x983859F5u, 0x5F333C86u, 0xE892FB30u,
    0x70AAA2C5u, 0xC70B6573u, 0xBE66790Cu, 0x09C7BEBAu, 0x91FFE74Fu, 0x265E20F9u,
    0xE155458Au, 0x56F4823Cu, 0xCECCDBC9u, 0x796D1C7Fu, 0x3C16E337u, 0x8BB72481u,
    0x138F7D74u, 0xA42EBAC2u, 0x6325DFB1u, 0xD4841807u, 0x4CBC41F2u, 0xFB1D8644u,
    0x82709A3Bu, 0x35D15D8Du, 0xADE90478u, 0x1A48C3CEu, 0xDD43A6BDu, 0x6AE2610Bu,
    0xF2DA38FEu, 0x457BFF48u, 0x782DC66Eu, 0xCF8C01D8u, 0x57B4582Du, 0xE0159F9Bu,
    0x271EFAE8u, 0x90BF3D5Eu, 0x088764ABu, 0xBF26A31Du, 0xC64BBF62u, 0x71EA78D4u,
    0xE9D22121u, 0x5E73E697u, 0x997883E4u, 0x2ED94452u, 0xB6E11DA7u, 0x0140DA11u,
    0x443B2559u, 0xF39AE2EFu, 0x6BA2BB1Au, 0xDC037CACu, 0x1B0819DFu, 0xACA9DE69u,
    0x3491879Cu, 0x8330402Au, 0xFA5D5C55u, 0x4DFC9BE3u, 0xD5C4C216u, 0x626505A0u,
    0xA56E60D3u, 0x12CFA765u, 0x8AF7FE90u, 0x3D563926u, 0xF05B8CDCu, 0x47FA4B6Au,
    0xDFC2129Fu, 0x6863D529u, 0xAF68B05Au, 0x18C977ECu, 0x80F12E19u, 0x3750E9AFu,
    0x4E3DF5D0u, 0xF99C3266u, 0x61A46B93u, 0xD605AC25u, 0x110EC956u, 0xA6AF0EE0u,
    0x3E975715u, 0x893690A3u, 0xCC4D6FEBu, 0x7BECA85Du, 0xE3D4F1A8u, 0x5475361Eu,
    0x937E536Du, 0x24DF94DBu, 0xBCE7CD2Eu, 0x0B460A98u, 0x722B16E7u, 0xC58AD151u,
    0x5DB288A4u, 0xEA134F12u, 0x2D182A61u, 0x9AB9EDD7u, 0x0281B422u, 0xB5207394u,
    0x88764AB2u, 0x3FD78D04u, 0xA7EFD4F1u, 0x104E1347u, 0xD7457634u, 0x60E4B182u,
    0xF8DCE877u, 0x4F7D2FC1u, 0x361033BEu, 0x81B1F408u, 0x1989ADFDu, 0xAE286A4Bu,
    0x69230F38u, 0xDE82C88Eu, 0x46BA917Bu, 0xF11B56CDu, 0xB460A985u, 0x03C16E33u,
    0x9BF937C6u, 0x2C58F070u, 0xEB539503u, 0x5CF252B5u, 0xC4CA0B40u, 0x736BCCF6u,
    0x0A06D089u, 0xBDA7173Fu, 0x259F4ECAu, 0x923E897Cu, 0x5535EC0Fu, 0xE2942BB9u,
    0x7AAC724Cu, 0xCD0DB5FAu, 0xA06D0897u, 0x17CCCF21u, 0x8FF496D4u, 0x38555162u,
    0xFF5E3411u, 0x48FFF3A7u, 0xD0C7AA52u, 0x67666DE4u, 0x1E0B719Bu, 0xA9AAB62Du,
    0x3192EFD8u, 0x8633286Eu, 0x41384D1Du, 0xF6998AABu, 0x6EA1D35Eu, 0xD90014E8u,
    0x9C7BEBA0u, 0x2BDA2C16u, 0xB3E275E3u, 0x0443B255u, 0xC348D726u, 0x74E91090u,
    0xECD14965u, 0x5B708ED3u, 0x221D92ACu, 0x95BC551Au, 0x0D840CEFu, 0xBA25CB59u,
    0x7D2EAE2Au, 0xCA8F699Cu, 0x52B73069u, 0xE516F7DFu, 0xD840CEF9u, 0x6FE1094Fu,
    0xF7D950BAu, 0x4078970Cu, 0x8773F27Fu, 0x30D235C9u, 0xA8EA6C3Cu, 0x1F4BAB8Au,
    0x6626B7F5u, 0xD1877043u, 0x49BF29B6u, 0xFE1EEE00u, 0x39158B73u, 0x8EB44CC5u,
    0x168C1530u, 0xA12DD286u, 0xE4562DCEu, 0x53F7EA78u, 0xCBCFB38Du, 0x7C6E743Bu,
    0xBB651148u, 0x0CC4D6FEu, 0x94FC8F0Bu, 0x235D48BDu, 0x5A3054C2u, 0xED919374u,
    0x75A9CA81u, 0xC2080D37u, 0x05036844u, 0xB2A2AFF2u, 0x2A9AF607u, 0x9D3B31B1u,
    0x5036844Bu, 0xE79743FDu, 0x7FAF1A08u, 0xC80EDDBEu, 0x0F05B8CDu, 0xB8A47F7Bu,
    0x209C268Eu, 0x973DE138u, 0xEE50FD47u, 0x59F13AF1u, 0xC1C96304u, 0x7668A4B2u,
    0xB163C1C1u, 0x06C20677u, 0x9EFA5F82u, 0x295B9834u, 0x6C20677Cu, 0xDB81A0CAu,
    0x43B9F93Fu, 0xF4183E89u, 0x33135BFAu, 0x84B29C4Cu, 0x1C8AC5B9u, 0xAB2B020Fu,
    0xD2461E70u, 0x65E7D9C6u, 0xFDDF8033u, 0x4A7E4785u, 0x8D7522F6u, 0x3AD4E540u,
    0xA2ECBCB5u, 0x154D7B03u, 0x281B4225u, 0x9FBA8593u, 0x0782DC66u, 0xB0231BD0u,
    0x77287EA3u, 0xC089B915u, 0x58B1E0E0u, 0xEF102756u, 0x967D3B29u, 0x21DCFC9Fu,
    0xB9E4A56Au, 0x0E4562DCu, 0xC94E07AFu, 0x7EEFC019u, 0xE6D799ECu, 0x51765E5Au,
    0x140DA112u, 0xA3AC66A4u, 0x3B943F51u, 0x8C35F8E7u, 0x4B3E9D94u, 0xFC9F5A22u,
    0x64A703D7u, 0xD306C461u, 0xAA6BD81Eu, 0x1DCA1FA8u, 0x85F2465Du, 0x325381EBu,
    0xF558E498u, 0x42F9232Eu, 0xDAC17ADBu, 0x6D60BD6Du,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
