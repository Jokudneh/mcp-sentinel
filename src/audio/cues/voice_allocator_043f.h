// src/audio/cues/voice_allocator_043f.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <vector>
#include <cstdlib>
#include <cmath>
#include <utility>
#include <cstdint>
#include <mutex>
#include <atomic>
#include "ath/audio/ticket_tracker_0369.h"

namespace ath::audio {

static constexpr const char* kBuild_043f = "41.30-beta";

// NodeMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class NodeMixer {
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

// ContactVecDense: 3-component vector helpers.
struct ContactVecDense { float x, y, z; };
inline ContactVecDense operator+(ContactVecDense a, ContactVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecDense operator-(ContactVecDense a, ContactVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecDense operator*(ContactVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecDense a, ContactVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecDense cross(ContactVecDense a, ContactVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecDense a) { return std::sqrt(dot(a, a)); }
inline ContactVecDense normalize(ContactVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecDense{0, 0, 0}; }
inline ContactVecDense lerp(ContactVecDense a, ContactVecDense b, float t) { return a + (b - a) * t; }

// SpanSinkLocal: ring of formatted log records; oldest overwritten when full.
class SpanSinkLocal {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellTablePacked: reflected CRC table for polynomial 0x52F9A47F.
static const uint32_t kCellTablePacked[256] = {
    0x00000000u, 0x01EE15D9u, 0x03DC2BB2u, 0x02323E6Bu, 0x07B85764u, 0x065642BDu,
    0x04647CD6u, 0x058A690Fu, 0x0F70AEC8u, 0x0E9EBB11u, 0x0CAC857Au, 0x0D4290A3u,
    0x08C8F9ACu, 0x0926EC75u, 0x0B14D21Eu, 0x0AFAC7C7u, 0x1EE15D90u, 0x1F0F4849u,
    0x1D3D7622u, 0x1CD363FBu, 0x19590AF4u, 0x18B71F2Du, 0x1A852146u, 0x1B6B349Fu,
    0x1191F358u, 0x107FE681u, 0x124DD8EAu, 0x13A3CD33u, 0x1629A43Cu, 0x17C7B1E5u,
    0x15F58F8Eu, 0x141B9A57u, 0x3DC2BB20u, 0x3C2CAEF9u, 0x3E1E9092u, 0x3FF0854Bu,
    0x3A7AEC44u, 0x3B94F99Du, 0x39A6C7F6u, 0x3848D22Fu, 0x32B215E8u, 0x335C0031u,
    0x316E3E5Au, 0x30802B83u, 0x350A428Cu, 0x34E45755u, 0x36D6693Eu, 0x37387CE7u,
    0x2323E6B0u, 0x22CDF369u, 0x20FFCD02u, 0x2111D8DBu, 0x249BB1D4u, 0x2575A40Du,
    0x27479A66u, 0x26A98FBFu, 0x2C534878u, 0x2DBD5DA1u, 0x2F8F63CAu, 0x2E617613u,
    0x2BEB1F1Cu, 0x2A050AC5u, 0x283734AEu, 0x29D92177u, 0x7B857640u, 0x7A6B6399u,
    0x78595DF2u, 0x79B7482Bu, 0x7C3D2124u, 0x7DD334FDu, 0x7FE10A96u, 0x7E0F1F4Fu,
    0x74F5D888u, 0x751BCD51u, 0x7729F33Au, 0x76C7E6E3u, 0x734D8FECu, 0x72A39A35u,
    0x7091A45Eu, 0x717FB187u, 0x65642BD0u, 0x648A3E09u, 0x66B80062u, 0x675615BBu,
    0x62DC7CB4u, 0x6332696Du, 0x61005706u, 0x60EE42DFu, 0x6A148518u, 0x6BFA90C1u,
    0x69C8AEAAu, 0x6826BB73u, 0x6DACD27Cu, 0x6C42C7A5u, 0x6E70F9CEu, 0x6F9EEC17u,
    0x4647CD60u, 0x47A9D8B9u, 0x459BE6D2u, 0x4475F30Bu, 0x41FF9A04u, 0x40118FDDu,
    0x4223B1B6u, 0x43CDA46Fu, 0x493763A8u, 0x48D97671u, 0x4AEB481Au, 0x4B055DC3u,
    0x4E8F34CCu, 0x4F612115u, 0x4D531F7Eu, 0x4CBD0AA7u, 0x58A690F0u, 0x59488529u,
    0x5B7ABB42u, 0x5A94AE9Bu, 0x5F1EC794u, 0x5EF0D24Du, 0x5CC2EC26u, 0x5D2CF9FFu,
    0x57D63E38u, 0x56382BE1u, 0x540A158Au, 0x55E40053u, 0x506E695Cu, 0x51807C85u,
    0x53B242EEu, 0x525C5737u, 0x52F9A47Fu, 0x5317B1A6u, 0x51258FCDu, 0x50CB9A14u,
    0x5541F31Bu, 0x54AFE6C2u, 0x569DD8A9u, 0x5773CD70u, 0x5D890AB7u, 0x5C671F6Eu,
    0x5E552105u, 0x5FBB34DCu, 0x5A315DD3u, 0x5BDF480Au, 0x59ED7661u, 0x580363B8u,
    0x4C18F9EFu, 0x4DF6EC36u, 0x4FC4D25Du, 0x4E2AC784u, 0x4BA0AE8Bu, 0x4A4EBB52u,
    0x487C8539u, 0x499290E0u, 0x43685727u, 0x428642FEu, 0x40B47C95u, 0x415A694Cu,
    0x44D00043u, 0x453E159Au, 0x470C2BF1u, 0x46E23E28u, 0x6F3B1F5Fu, 0x6ED50A86u,
    0x6CE734EDu, 0x6D092134u, 0x6883483Bu, 0x696D5DE2u, 0x6B5F6389u, 0x6AB17650u,
    0x604BB197u, 0x61A5A44Eu, 0x63979A25u, 0x62798FFCu, 0x67F3E6F3u, 0x661DF32Au,
    0x642FCD41u, 0x65C1D898u, 0x71DA42CFu, 0x70345716u, 0x7206697Du, 0x73E87CA4u,
    0x766215ABu, 0x778C0072u, 0x75BE3E19u, 0x74502BC0u, 0x7EAAEC07u, 0x7F44F9DEu,
    0x7D76C7B5u, 0x7C98D26Cu, 0x7912BB63u, 0x78FCAEBAu, 0x7ACE90D1u, 0x7B208508u,
    0x297CD23Fu, 0x2892C7E6u, 0x2AA0F98Du, 0x2B4EEC54u, 0x2EC4855Bu, 0x2F2A9082u,
    0x2D18AEE9u, 0x2CF6BB30u, 0x260C7CF7u, 0x27E2692Eu, 0x25D05745u, 0x243E429Cu,
    0x21B42B93u, 0x205A3E4Au, 0x22680021u, 0x238615F8u, 0x379D8FAFu, 0x36739A76u,
    0x3441A41Du, 0x35AFB1C4u, 0x3025D8CBu, 0x31CBCD12u, 0x33F9F379u, 0x3217E6A0u,
    0x38ED2167u, 0x390334BEu, 0x3B310AD5u, 0x3ADF1F0Cu, 0x3F557603u, 0x3EBB63DAu,
    0x3C895DB1u, 0x3D674868u, 0x14BE691Fu, 0x15507CC6u, 0x176242ADu, 0x168C5774u,
    0x13063E7Bu, 0x12E82BA2u, 0x10DA15C9u, 0x11340010u, 0x1BCEC7D7u, 0x1A20D20Eu,
    0x1812EC65u, 0x19FCF9BCu, 0x1C7690B3u, 0x1D98856Au, 0x1FAABB01u, 0x1E44AED8u,
    0x0A5F348Fu, 0x0BB12156u, 0x09831F3Du, 0x086D0AE4u, 0x0DE763EBu, 0x0C097632u,
    0x0E3B4859u, 0x0FD55D80u, 0x052F9A47u, 0x04C18F9Eu, 0x06F3B1F5u, 0x071DA42Cu,
    0x0297CD23u, 0x0379D8FAu, 0x014BE691u, 0x00A5F348u,
};
inline uint32_t crcCellTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LayerMode : uint16_t {
    Idle = 0,
    Awake = 1,
    Late = 2,
    Duplicate = 3,
    Lost = 16,
    Acked = 20,
    Culled = 6,
    Unreliable = 14,
    Faded = 8,
    Locked = 9,
    Visible = 10,
    Staged = 22,
    Stalled = 12,
    Muted = 52,
    Open = 56,
    Pending = 60,
    None = 17,
    Evicted = 18,
    Sequenced = 36,
    Dynamic = 76,
    Closed = 21,
    Queued = 23,
    Looping = 88
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Idle: return "Idle";
        case LayerMode::Awake: return "Awake";
        case LayerMode::Late: return "Late";
        case LayerMode::Duplicate: return "Duplicate";
        case LayerMode::Lost: return "Lost";
        case LayerMode::Acked: return "Acked";
        case LayerMode::Culled: return "Culled";
        case LayerMode::Unreliable: return "Unreliable";
        case LayerMode::Faded: return "Faded";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Visible: return "Visible";
        case LayerMode::Staged: return "Staged";
        case LayerMode::Stalled: return "Stalled";
        case LayerMode::Muted: return "Muted";
        case LayerMode::Open: return "Open";
        case LayerMode::Pending: return "Pending";
        case LayerMode::None: return "None";
        case LayerMode::Evicted: return "Evicted";
        case LayerMode::Sequenced: return "Sequenced";
        case LayerMode::Dynamic: return "Dynamic";
        case LayerMode::Closed: return "Closed";
        case LayerMode::Queued: return "Queued";
        case LayerMode::Looping: return "Looping";
    }
    return "?";
}

// GlyphTable: reflected CRC table for polynomial 0xB857DBBB.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x7A2A9651u, 0xF4552CA2u, 0x8E7FBAF3u, 0x9805EE33u, 0xE22F7862u,
    0x6C50C291u, 0x167A54C0u, 0x40A46B11u, 0x3A8EFD40u, 0xB4F147B3u, 0xCEDBD1E2u,
    0xD8A18522u, 0xA28B1373u, 0x2CF4A980u, 0x56DE3FD1u, 0x8148D622u, 0xFB624073u,
    0x751DFA80u, 0x0F376CD1u, 0x194D3811u, 0x6367AE40u, 0xED1814B3u, 0x973282E2u,
    0xC1ECBD33u, 0xBBC62B62u, 0x35B99191u, 0x4F9307C0u, 0x59E95300u, 0x23C3C551u,
    0xADBC7FA2u, 0xD796E9F3u, 0x723E1B33u, 0x08148D62u, 0x866B3791u, 0xFC41A1C0u,
    0xEA3BF500u, 0x90116351u, 0x1E6ED9A2u, 0x64444FF3u, 0x329A7022u, 0x48B0E673u,
    0xC6CF5C80u, 0xBCE5CAD1u, 0xAA9F9E11u, 0xD0B50840u, 0x5ECAB2B3u, 0x24E024E2u,
    0xF376CD11u, 0x895C5B40u, 0x0723E1B3u, 0x7D0977E2u, 0x6B732322u, 0x1159B573u,
    0x9F260F80u, 0xE50C99D1u, 0xB3D2A600u, 0xC9F83051u, 0x47878AA2u, 0x3DAD1CF3u,
    0x2BD74833u, 0x51FDDE62u, 0xDF826491u, 0xA5A8F2C0u, 0xE47C3666u, 0x9E56A037u,
    0x10291AC4u, 0x6A038C95u, 0x7C79D855u, 0x06534E04u, 0x882CF4F7u, 0xF20662A6u,
    0xA4D85D77u, 0xDEF2CB26u, 0x508D71D5u, 0x2AA7E784u, 0x3CDDB344u, 0x46F72515u,
    0xC8889FE6u, 0xB2A209B7u, 0x6534E044u, 0x1F1E7615u, 0x9161CCE6u, 0xEB4B5AB7u,
    0xFD310E77u, 0x871B9826u, 0x096422D5u, 0x734EB484u, 0x25908B55u, 0x5FBA1D04u,
    0xD1C5A7F7u, 0xABEF31A6u, 0xBD956566u, 0xC7BFF337u, 0x49C049C4u, 0x33EADF95u,
    0x96422D55u, 0xEC68BB04u, 0x621701F7u, 0x183D97A6u, 0x0E47C366u, 0x746D5537u,
    0xFA12EFC4u, 0x80387995u, 0xD6E64644u, 0xACCCD015u, 0x22B36AE6u, 0x5899FCB7u,
    0x4EE3A877u, 0x34C93E26u, 0xBAB684D5u, 0xC09C1284u, 0x170AFB77u, 0x6D206D26u,
    0xE35FD7D5u, 0x99754184u, 0x8F0F1544u, 0xF5258315u, 0x7B5A39E6u, 0x0170AFB7u,
    0x57AE9066u, 0x2D840637u, 0xA3FBBCC4u, 0xD9D12A95u, 0xCFAB7E55u, 0xB581E804u,
    0x3BFE52F7u, 0x41D4C4A6u, 0xB857DBBBu, 0xC27D4DEAu, 0x4C02F719u, 0x36286148u,
    0x20523588u, 0x5A78A3D9u, 0xD407192Au, 0xAE2D8F7Bu, 0xF8F3B0AAu, 0x82D926FBu,
    0x0CA69C08u, 0x768C0A59u, 0x60F65E99u, 0x1ADCC8C8u, 0x94A3723Bu, 0xEE89E46Au,
    0x391F0D99u, 0x43359BC8u, 0xCD4A213Bu, 0xB760B76Au, 0xA11AE3AAu, 0xDB3075FBu,
    0x554FCF08u, 0x2F655959u, 0x79BB6688u, 0x0391F0D9u, 0x8DEE4A2Au, 0xF7C4DC7Bu,
    0xE1BE88BBu, 0x9B941EEAu, 0x15EBA419u, 0x6FC13248u, 0xCA69C088u, 0xB04356D9u,
    0x3E3CEC2Au, 0x44167A7Bu, 0x526C2EBBu, 0x2846B8EAu, 0xA6390219u, 0xDC139448u,
    0x8ACDAB99u, 0xF0E73DC8u, 0x7E98873Bu, 0x04B2116Au, 0x12C845AAu, 0x68E2D3FBu,
    0xE69D6908u, 0x9CB7FF59u, 0x4B2116AAu, 0x310B80FBu, 0xBF743A08u, 0xC55EAC59u,
    0xD324F899u, 0xA90E6EC8u, 0x2771D43Bu, 0x5D5B426Au, 0x0B857DBBu, 0x71AFEBEAu,
    0xFFD05119u, 0x85FAC748u, 0x93809388u, 0xE9AA05D9u, 0x67D5BF2Au, 0x1DFF297Bu,
    0x5C2BEDDDu, 0x26017B8Cu, 0xA87EC17Fu, 0xD254572Eu, 0xC42E03EEu, 0xBE0495BFu,
    0x307B2F4Cu, 0x4A51B91Du, 0x1C8F86CCu, 0x66A5109Du, 0xE8DAAA6Eu, 0x92F03C3Fu,
    0x848A68FFu, 0xFEA0FEAEu, 0x70DF445Du, 0x0AF5D20Cu, 0xDD633BFFu, 0xA749ADAEu,
    0x2936175Du, 0x531C810Cu, 0x4566D5CCu, 0x3F4C439Du, 0xB133F96Eu, 0xCB196F3Fu,
    0x9DC750EEu, 0xE7EDC6BFu, 0x69927C4Cu, 0x13B8EA1Du, 0x05C2BEDDu, 0x7FE8288Cu,
    0xF197927Fu, 0x8BBD042Eu, 0x2E15F6EEu, 0x543F60BFu, 0xDA40DA4Cu, 0xA06A4C1Du,
    0xB61018DDu, 0xCC3A8E8Cu, 0x4245347Fu, 0x386FA22Eu, 0x6EB19DFFu, 0x149B0BAEu,
    0x9AE4B15Du, 0xE0CE270Cu, 0xF6B473CCu, 0x8C9EE59Du, 0x02E15F6Eu, 0x78CBC93Fu,
    0xAF5D20CCu, 0xD577B69Du, 0x5B080C6Eu, 0x21229A3Fu, 0x3758CEFFu, 0x4D7258AEu,
    0xC30DE25Du, 0xB927740Cu, 0xEFF94BDDu, 0x95D3DD8Cu, 0x1BAC677Fu, 0x6186F12Eu,
    0x77FCA5EEu, 0x0DD633BFu, 0x83A9894Cu, 0xF9831F1Du,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixer> voices_;
};

// HandleVecFast: 3-component vector helpers.
struct HandleVecFast { float x, y, z; };
inline HandleVecFast operator+(HandleVecFast a, HandleVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecFast operator-(HandleVecFast a, HandleVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecFast operator*(HandleVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecFast a, HandleVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecFast cross(HandleVecFast a, HandleVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecFast a) { return std::sqrt(dot(a, a)); }
inline HandleVecFast normalize(HandleVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecFast{0, 0, 0}; }
inline HandleVecFast lerp(HandleVecFast a, HandleVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixFast(const void* data, size_t n, uint32_t seed = 0xAD34A04Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x41EB3737u; k = (k << 14) | (k >> 18); k *= 0xB7335D91u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x01F38E3Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x41EB3737u; t = (t << 14) | (t >> 18); t *= 0xB7335D91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorTableLite: reflected CRC table for polynomial 0x96F402D9.
static const uint32_t kAnchorTableLite[256] = {
    0x00000000u, 0x985ADAECu, 0x1D5DB06Bu, 0x85076A87u, 0x3ABB60D6u, 0xA2E1BA3Au,
    0x27E6D0BDu, 0xBFBC0A51u, 0x7576C1ACu, 0xED2C1B40u, 0x682B71C7u, 0xF071AB2Bu,
    0x4FCDA17Au, 0xD7977B96u, 0x52901111u, 0xCACACBFDu, 0xEAED8358u, 0x72B759B4u,
    0xF7B03333u, 0x6FEAE9DFu, 0xD056E38Eu, 0x480C3962u, 0xCD0B53E5u, 0x55518909u,
    0x9F9B42F4u, 0x07C19818u, 0x82C6F29Fu, 0x1A9C2873u, 0xA5202222u, 0x3D7AF8CEu,
    0xB87D9249u, 0x202748A5u, 0xF8330303u, 0x6069D9EFu, 0xE56EB368u, 0x7D346984u,
    0xC28863D5u, 0x5AD2B939u, 0xDFD5D3BEu, 0x478F0952u, 0x8D45C2AFu, 0x151F1843u,
    0x901872C4u, 0x0842A828u, 0xB7FEA279u, 0x2FA47895u, 0xAAA31212u, 0x32F9C8FEu,
    0x12DE805Bu, 0x8A845AB7u, 0x0F833030u, 0x97D9EADCu, 0x2865E08Du, 0xB03F3A61u,
    0x353850E6u, 0xAD628A0Au, 0x67A841F7u, 0xFFF29B1Bu, 0x7AF5F19Cu, 0xE2AF2B70u,
    0x5D132121u, 0xC549FBCDu, 0x404E914Au, 0xD8144BA6u, 0xDD8E03B5u, 0x45D4D959u,
    0xC0D3B3DEu, 0x58896932u, 0xE7356363u, 0x7F6FB98Fu, 0xFA68D308u, 0x623209E4u,
    0xA8F8C219u, 0x30A218F5u, 0xB5A57272u, 0x2DFFA89Eu, 0x9243A2CFu, 0x0A197823u,
    0x8F1E12A4u, 0x1744C848u, 0x376380EDu, 0xAF395A01u, 0x2A3E3086u, 0xB264EA6Au,
    0x0DD8E03Bu, 0x95823AD7u, 0x10855050u, 0x88DF8ABCu, 0x42154141u, 0xDA4F9BADu,
    0x5F48F12Au, 0xC7122BC6u, 0x78AE2197u, 0xE0F4FB7Bu, 0x65F391FCu, 0xFDA94B10u,
    0x25BD00B6u, 0xBDE7DA5Au, 0x38E0B0DDu, 0xA0BA6A31u, 0x1F066060u, 0x875CBA8Cu,
    0x025BD00Bu, 0x9A010AE7u, 0x50CBC11Au, 0xC8911BF6u, 0x4D967171u, 0xD5CCAB9Du,
    0x6A70A1CCu, 0xF22A7B20u, 0x772D11A7u, 0xEF77CB4Bu, 0xCF5083EEu, 0x570A5902u,
    0xD20D3385u, 0x4A57E969u, 0xF5EBE338u, 0x6DB139D4u, 0xE8B65353u, 0x70EC89BFu,
    0xBA264242u, 0x227C98AEu, 0xA77BF229u, 0x3F2128C5u, 0x809D2294u, 0x18C7F878u,
    0x9DC092FFu, 0x059A4813u, 0x96F402D9u, 0x0EAED835u, 0x8BA9B2B2u, 0x13F3685Eu,
    0xAC4F620Fu, 0x3415B8E3u, 0xB112D264u, 0x29480888u, 0xE382C375u, 0x7BD81999u,
    0xFEDF731Eu, 0x6685A9F2u, 0xD939A3A3u, 0x4163794Fu, 0xC46413C8u, 0x5C3EC924u,
    0x7C198181u, 0xE4435B6Du, 0x614431EAu, 0xF91EEB06u, 0x46A2E157u, 0xDEF83BBBu,
    0x5BFF513Cu, 0xC3A58BD0u, 0x096F402Du, 0x91359AC1u, 0x1432F046u, 0x8C682AAAu,
    0x33D420FBu, 0xAB8EFA17u, 0x2E899090u, 0xB6D34A7Cu, 0x6EC701DAu, 0xF69DDB36u,
    0x739AB1B1u, 0xEBC06B5Du, 0x547C610Cu, 0xCC26BBE0u, 0x4921D167u, 0xD17B0B8Bu,
    0x1BB1C076u, 0x83EB1A9Au, 0x06EC701Du, 0x9EB6AAF1u, 0x210AA0A0u, 0xB9507A4Cu,
    0x3C5710CBu, 0xA40DCA27u, 0x842A8282u, 0x1C70586Eu, 0x997732E9u, 0x012DE805u,
    0xBE91E254u, 0x26CB38B8u, 0xA3CC523Fu, 0x3B9688D3u, 0xF15C432Eu, 0x690699C2u,
    0xEC01F345u, 0x745B29A9u, 0xCBE723F8u, 0x53BDF914u, 0xD6BA9393u, 0x4EE0497Fu,
    0x4B7A016Cu, 0xD320DB80u, 0x5627B107u, 0xCE7D6BEBu, 0x71C161BAu, 0xE99BBB56u,
    0x6C9CD1D1u, 0xF4C60B3Du, 0x3E0CC0C0u, 0xA6561A2Cu, 0x235170ABu, 0xBB0BAA47u,
    0x04B7A016u, 0x9CED7AFAu, 0x19EA107Du, 0x81B0CA91u, 0xA1978234u, 0x39CD58D8u,
    0xBCCA325Fu, 0x2490E8B3u, 0x9B2CE2E2u, 0x0376380Eu, 0x86715289u, 0x1E2B8865u,
    0xD4E14398u, 0x4CBB9974u, 0xC9BCF3F3u, 0x51E6291Fu, 0xEE5A234Eu, 0x7600F9A2u,
    0xF3079325u, 0x6B5D49C9u, 0xB349026Fu, 0x2B13D883u, 0xAE14B204u, 0x364E68E8u,
    0x89F262B9u, 0x11A8B855u, 0x94AFD2D2u, 0x0CF5083Eu, 0xC63FC3C3u, 0x5E65192Fu,
    0xDB6273A8u, 0x4338A944u, 0xFC84A315u, 0x64DE79F9u, 0xE1D9137Eu, 0x7983C992u,
    0x59A48137u, 0xC1FE5BDBu, 0x44F9315Cu, 0xDCA3EBB0u, 0x631FE1E1u, 0xFB453B0Du,
    0x7E42518Au, 0xE6188B66u, 0x2CD2409Bu, 0xB4889A77u, 0x318FF0F0u, 0xA9D52A1Cu,
    0x1669204Du, 0x8E33FAA1u, 0x0B349026u, 0x936E4ACAu,
};
inline uint32_t crcAnchorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandTable: reflected CRC table for polynomial 0xA371E239.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x5D5F4462u, 0xBABE88C4u, 0xE7E1CCA6u, 0x339ED5FBu, 0x6EC19199u,
    0x89205D3Fu, 0xD47F195Du, 0x673DABF6u, 0x3A62EF94u, 0xDD832332u, 0x80DC6750u,
    0x54A37E0Du, 0x09FC3A6Fu, 0xEE1DF6C9u, 0xB342B2ABu, 0xCE7B57ECu, 0x9324138Eu,
    0x74C5DF28u, 0x299A9B4Au, 0xFDE58217u, 0xA0BAC675u, 0x475B0AD3u, 0x1A044EB1u,
    0xA946FC1Au, 0xF419B878u, 0x13F874DEu, 0x4EA730BCu, 0x9AD829E1u, 0xC7876D83u,
    0x2066A125u, 0x7D39E547u, 0xDA156BABu, 0x874A2FC9u, 0x60ABE36Fu, 0x3DF4A70Du,
    0xE98BBE50u, 0xB4D4FA32u, 0x53353694u, 0x0E6A72F6u, 0xBD28C05Du, 0xE077843Fu,
    0x07964899u, 0x5AC90CFBu, 0x8EB615A6u, 0xD3E951C4u, 0x34089D62u, 0x6957D900u,
    0x146E3C47u, 0x49317825u, 0xAED0B483u, 0xF38FF0E1u, 0x27F0E9BCu, 0x7AAFADDEu,
    0x9D4E6178u, 0xC011251Au, 0x735397B1u, 0x2E0CD3D3u, 0xC9ED1F75u, 0x94B25B17u,
    0x40CD424Au, 0x1D920628u, 0xFA73CA8Eu, 0xA72C8EECu, 0xF2C91325u, 0xAF965747u,
    0x48779BE1u, 0x1528DF83u, 0xC157C6DEu, 0x9C0882BCu, 0x7BE94E1Au, 0x26B60A78u,
    0x95F4B8D3u, 0xC8ABFCB1u, 0x2F4A3017u, 0x72157475u, 0xA66A6D28u, 0xFB35294Au,
    0x1CD4E5ECu, 0x418BA18Eu, 0x3CB244C9u, 0x61ED00ABu, 0x860CCC0Du, 0xDB53886Fu,
    0x0F2C9132u, 0x5273D550u, 0xB59219F6u, 0xE8CD5D94u, 0x5B8FEF3Fu, 0x06D0AB5Du,
    0xE13167FBu, 0xBC6E2399u, 0x68113AC4u, 0x354E7EA6u, 0xD2AFB200u, 0x8FF0F662u,
    0x28DC788Eu, 0x75833CECu, 0x9262F04Au, 0xCF3DB428u, 0x1B42AD75u, 0x461DE917u,
    0xA1FC25B1u, 0xFCA361D3u, 0x4FE1D378u, 0x12BE971Au, 0xF55F5BBCu, 0xA8001FDEu,
    0x7C7F0683u, 0x212042E1u, 0xC6C18E47u, 0x9B9ECA25u, 0xE6A72F62u, 0xBBF86B00u,
    0x5C19A7A6u, 0x0146E3C4u, 0xD539FA99u, 0x8866BEFBu, 0x6F87725Du, 0x32D8363Fu,
    0x819A8494u, 0xDCC5C0F6u, 0x3B240C50u, 0x667B4832u, 0xB204516Fu, 0xEF5B150Du,
    0x08BAD9ABu, 0x55E59DC9u, 0xA371E239u, 0xFE2EA65Bu, 0x19CF6AFDu, 0x44902E9Fu,
    0x90EF37C2u, 0xCDB073A0u, 0x2A51BF06u, 0x770EFB64u, 0xC44C49CFu, 0x99130DADu,
    0x7EF2C10Bu, 0x23AD8569u, 0xF7D29C34u, 0xAA8DD856u, 0x4D6C14F0u, 0x10335092u,
    0x6D0AB5D5u, 0x3055F1B7u, 0xD7B43D11u, 0x8AEB7973u, 0x5E94602Eu, 0x03CB244Cu,
    0xE42AE8EAu, 0xB975AC88u, 0x0A371E23u, 0x57685A41u, 0xB08996E7u, 0xEDD6D285u,
    0x39A9CBD8u, 0x64F68FBAu, 0x8317431Cu, 0xDE48077Eu, 0x79648992u, 0x243BCDF0u,
    0xC3DA0156u, 0x9E854534u, 0x4AFA5C69u, 0x17A5180Bu, 0xF044D4ADu, 0xAD1B90CFu,
    0x1E592264u, 0x43066606u, 0xA4E7AAA0u, 0xF9B8EEC2u, 0x2DC7F79Fu, 0x7098B3FDu,
    0x97797F5Bu, 0xCA263B39u, 0xB71FDE7Eu, 0xEA409A1Cu, 0x0DA156BAu, 0x50FE12D8u,
    0x84810B85u, 0xD9DE4FE7u, 0x3E3F8341u, 0x6360C723u, 0xD0227588u, 0x8D7D31EAu,
    0x6A9CFD4Cu, 0x37C3B92Eu, 0xE3BCA073u, 0xBEE3E411u, 0x590228B7u, 0x045D6CD5u,
    0x51B8F11Cu, 0x0CE7B57Eu, 0xEB0679D8u, 0xB6593DBAu, 0x622624E7u, 0x3F796085u,
    0xD898AC23u, 0x85C7E841u, 0x36855AEAu, 0x6BDA1E88u, 0x8C3BD22Eu, 0xD164964Cu,
    0x051B8F11u, 0x5844CB73u, 0xBFA507D5u, 0xE2FA43B7u, 0x9FC3A6F0u, 0xC29CE292u,
    0x257D2E34u, 0x78226A56u, 0xAC5D730Bu, 0xF1023769u, 0x16E3FBCFu, 0x4BBCBFADu,
    0xF8FE0D06u, 0xA5A14964u, 0x424085C2u, 0x1F1FC1A0u, 0xCB60D8FDu, 0x963F9C9Fu,
    0x71DE5039u, 0x2C81145Bu, 0x8BAD9AB7u, 0xD6F2DED5u, 0x31131273u, 0x6C4C5611u,
    0xB8334F4Cu, 0xE56C0B2Eu, 0x028DC788u, 0x5FD283EAu, 0xEC903141u, 0xB1CF7523u,
    0x562EB985u, 0x0B71FDE7u, 0xDF0EE4BAu, 0x8251A0D8u, 0x65B06C7Eu, 0x38EF281Cu,
    0x45D6CD5Bu, 0x18898939u, 0xFF68459Fu, 0xA23701FDu, 0x764818A0u, 0x2B175CC2u,
    0xCCF69064u, 0x91A9D406u, 0x22EB66ADu, 0x7FB422CFu, 0x9855EE69u, 0xC50AAA0Bu,
    0x1175B356u, 0x4C2AF734u, 0xABCB3B92u, 0xF6947FF0u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneTableSparse: reflected CRC table for polynomial 0xAAC19E89.
static const uint32_t kLaneTableSparse[256] = {
    0x00000000u, 0x8C756970u, 0x4D69EFF3u, 0xC11C8683u, 0x9AD3DFE6u, 0x16A6B696u,
    0xD7BA3015u, 0x5BCF5965u, 0x602482DFu, 0xEC51EBAFu, 0x2D4D6D2Cu, 0xA138045Cu,
    0xFAF75D39u, 0x76823449u, 0xB79EB2CAu, 0x3BEBDBBAu, 0xC04905BEu, 0x4C3C6CCEu,
    0x8D20EA4Du, 0x0155833Du, 0x5A9ADA58u, 0xD6EFB328u, 0x17F335ABu, 0x9B865CDBu,
    0xA06D8761u, 0x2C18EE11u, 0xED046892u, 0x617101E2u, 0x3ABE5887u, 0xB6CB31F7u,
    0x77D7B774u, 0xFBA2DE04u, 0xD511366Fu, 0x59645F1Fu, 0x9878D99Cu, 0x140DB0ECu,
    0x4FC2E989u, 0xC3B780F9u, 0x02AB067Au, 0x8EDE6F0Au, 0xB535B4B0u, 0x3940DDC0u,
    0xF85C5B43u, 0x74293233u, 0x2FE66B56u, 0xA3930226u, 0x628F84A5u, 0xEEFAEDD5u,
    0x155833D1u, 0x992D5AA1u, 0x5831DC22u, 0xD444B552u, 0x8F8BEC37u, 0x03FE8547u,
    0xC2E203C4u, 0x4E976AB4u, 0x757CB10Eu, 0xF909D87Eu, 0x38155EFDu, 0xB460378Du,
    0xEFAF6EE8u, 0x63DA0798u, 0xA2C6811Bu, 0x2EB3E86Bu, 0xFFA151CDu, 0x73D438BDu,
    0xB2C8BE3Eu, 0x3EBDD74Eu, 0x65728E2Bu, 0xE907E75Bu, 0x281B61D8u, 0xA46E08A8u,
    0x9F85D312u, 0x13F0BA62u, 0xD2EC3CE1u, 0x5E995591u, 0x05560CF4u, 0x89236584u,
    0x483FE307u, 0xC44A8A77u, 0x3FE85473u, 0xB39D3D03u, 0x7281BB80u, 0xFEF4D2F0u,
    0xA53B8B95u, 0x294EE2E5u, 0xE8526466u, 0x64270D16u, 0x5FCCD6ACu, 0xD3B9BFDCu,
    0x12A5395Fu, 0x9ED0502Fu, 0xC51F094Au, 0x496A603Au, 0x8876E6B9u, 0x04038FC9u,
    0x2AB067A2u, 0xA6C50ED2u, 0x67D98851u, 0xEBACE121u, 0xB063B844u, 0x3C16D134u,
    0xFD0A57B7u, 0x717F3EC7u, 0x4A94E57Du, 0xC6E18C0Du, 0x07FD0A8Eu, 0x8B8863FEu,
    0xD0473A9Bu, 0x5C3253EBu, 0x9D2ED568u, 0x115BBC18u, 0xEAF9621Cu, 0x668C0B6Cu,
    0xA7908DEFu, 0x2BE5E49Fu, 0x702ABDFAu, 0xFC5FD48Au, 0x3D435209u, 0xB1363B79u,
    0x8ADDE0C3u, 0x06A889B3u, 0xC7B40F30u, 0x4BC16640u, 0x100E3F25u, 0x9C7B5655u,
    0x5D67D0D6u, 0xD112B9A6u, 0xAAC19E89u, 0x26B4F7F9u, 0xE7A8717Au, 0x6BDD180Au,
    0x3012416Fu, 0xBC67281Fu, 0x7D7BAE9Cu, 0xF10EC7ECu, 0xCAE51C56u, 0x46907526u,
    0x878CF3A5u, 0x0BF99AD5u, 0x5036C3B0u, 0xDC43AAC0u, 0x1D5F2C43u, 0x912A4533u,
    0x6A889B37u, 0xE6FDF247u, 0x27E174C4u, 0xAB941DB4u, 0xF05B44D1u, 0x7C2E2DA1u,
    0xBD32AB22u, 0x3147C252u, 0x0AAC19E8u, 0x86D97098u, 0x47C5F61Bu, 0xCBB09F6Bu,
    0x907FC60Eu, 0x1C0AAF7Eu, 0xDD1629FDu, 0x5163408Du, 0x7FD0A8E6u, 0xF3A5C196u,
    0x32B94715u, 0xBECC2E65u, 0xE5037700u, 0x69761E70u, 0xA86A98F3u, 0x241FF183u,
    0x1FF42A39u, 0x93814349u, 0x529DC5CAu, 0xDEE8ACBAu, 0x8527F5DFu, 0x09529CAFu,
    0xC84E1A2Cu, 0x443B735Cu, 0xBF99AD58u, 0x33ECC428u, 0xF2F042ABu, 0x7E852BDBu,
    0x254A72BEu, 0xA93F1BCEu, 0x68239D4Du, 0xE456F43Du, 0xDFBD2F87u, 0x53C846F7u,
    0x92D4C074u, 0x1EA1A904u, 0x456EF061u, 0xC91B9911u, 0x08071F92u, 0x847276E2u,
    0x5560CF44u, 0xD915A634u, 0x180920B7u, 0x947C49C7u, 0xCFB310A2u, 0x43C679D2u,
    0x82DAFF51u, 0x0EAF9621u, 0x35444D9Bu, 0xB93124EBu, 0x782DA268u, 0xF458CB18u,
    0xAF97927Du, 0x23E2FB0Du, 0xE2FE7D8Eu, 0x6E8B14FEu, 0x9529CAFAu, 0x195CA38Au,
    0xD8402509u, 0x54354C79u, 0x0FFA151Cu, 0x838F7C6Cu, 0x4293FAEFu, 0xCEE6939Fu,
    0xF50D4825u, 0x79782155u, 0xB864A7D6u, 0x3411CEA6u, 0x6FDE97C3u, 0xE3ABFEB3u,
    0x22B77830u, 0xAEC21140u, 0x8071F92Bu, 0x0C04905Bu, 0xCD1816D8u, 0x416D7FA8u,
    0x1AA226CDu, 0x96D74FBDu, 0x57CBC93Eu, 0xDBBEA04Eu, 0xE0557BF4u, 0x6C201284u,
    0xAD3C9407u, 0x2149FD77u, 0x7A86A412u, 0xF6F3CD62u, 0x37EF4BE1u, 0xBB9A2291u,
    0x4038FC95u, 0xCC4D95E5u, 0x0D511366u, 0x81247A16u, 0xDAEB2373u, 0x569E4A03u,
    0x9782CC80u, 0x1BF7A5F0u, 0x201C7E4Au, 0xAC69173Au, 0x6D7591B9u, 0xE100F8C9u,
    0xBACFA1ACu, 0x36BAC8DCu, 0xF7A64E5Fu, 0x7BD3272Fu,
};
inline uint32_t crcLaneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
