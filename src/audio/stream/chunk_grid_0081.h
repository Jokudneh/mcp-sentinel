// src/audio/stream/chunk_grid_0081.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <cstddef>
#include <condition_variable>
#include <cmath>
#include <string>
#include <functional>
#include <array>

namespace ath::audio {

static constexpr const char* kBuild_0081 = "41.30-beta";

enum class ProbeState : uint16_t {
    Resolved = 0,
    Streaming = 1,
    Evicted = 4,
    Ordered = 6,
    Interpolated = 5,
    Closed = 7,
    Static = 8,
    Stalled = 14,
    Corrected = 9,
    Shared = 18,
    Looping = 10,
    Occluded = 22,
    Awake = 12,
    Predicted = 26,
    Staged = 15,
    Retired = 16,
    Late = 32,
    Trigger = 17,
    Open = 19
};
inline const char* toString(ProbeState v) {
    switch (v) {
        case ProbeState::Resolved: return "Resolved";
        case ProbeState::Streaming: return "Streaming";
        case ProbeState::Evicted: return "Evicted";
        case ProbeState::Ordered: return "Ordered";
        case ProbeState::Interpolated: return "Interpolated";
        case ProbeState::Closed: return "Closed";
        case ProbeState::Static: return "Static";
        case ProbeState::Stalled: return "Stalled";
        case ProbeState::Corrected: return "Corrected";
        case ProbeState::Shared: return "Shared";
        case ProbeState::Looping: return "Looping";
        case ProbeState::Occluded: return "Occluded";
        case ProbeState::Awake: return "Awake";
        case ProbeState::Predicted: return "Predicted";
        case ProbeState::Staged: return "Staged";
        case ProbeState::Retired: return "Retired";
        case ProbeState::Late: return "Late";
        case ProbeState::Trigger: return "Trigger";
        case ProbeState::Open: return "Open";
    }
    return "?";
}

// ChunkRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkRing {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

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
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixer> voices_;
};

// SocketStoreLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SocketStoreLite {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xBF304900u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD0A19D9u; k = (k << 12) | (k >> 20); k *= 0x5575BCBBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x534FED33u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD0A19D9u; t = (t << 12) | (t >> 20); t *= 0x5575BCBBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneTable: reflected CRC table for polynomial 0x175247D7.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x0299A56Au, 0x05334AD4u, 0x07AAEFBEu, 0x0A6695A8u, 0x08FF30C2u,
    0x0F55DF7Cu, 0x0DCC7A16u, 0x14CD2B50u, 0x16548E3Au, 0x11FE6184u, 0x1367C4EEu,
    0x1EABBEF8u, 0x1C321B92u, 0x1B98F42Cu, 0x19015146u, 0x073ED90Fu, 0x05A77C65u,
    0x020D93DBu, 0x009436B1u, 0x0D584CA7u, 0x0FC1E9CDu, 0x086B0673u, 0x0AF2A319u,
    0x13F3F25Fu, 0x116A5735u, 0x16C0B88Bu, 0x14591DE1u, 0x199567F7u, 0x1B0CC29Du,
    0x1CA62D23u, 0x1E3F8849u, 0x0E7DB21Eu, 0x0CE41774u, 0x0B4EF8CAu, 0x09D75DA0u,
    0x041B27B6u, 0x068282DCu, 0x01286D62u, 0x03B1C808u, 0x1AB0994Eu, 0x18293C24u,
    0x1F83D39Au, 0x1D1A76F0u, 0x10D60CE6u, 0x124FA98Cu, 0x15E54632u, 0x177CE358u,
    0x09436B11u, 0x0BDACE7Bu, 0x0C7021C5u, 0x0EE984AFu, 0x0325FEB9u, 0x01BC5BD3u,
    0x0616B46Du, 0x048F1107u, 0x1D8E4041u, 0x1F17E52Bu, 0x18BD0A95u, 0x1A24AFFFu,
    0x17E8D5E9u, 0x15717083u, 0x12DB9F3Du, 0x10423A57u, 0x1CFB643Cu, 0x1E62C156u,
    0x19C82EE8u, 0x1B518B82u, 0x169DF194u, 0x140454FEu, 0x13AEBB40u, 0x11371E2Au,
    0x08364F6Cu, 0x0AAFEA06u, 0x0D0505B8u, 0x0F9CA0D2u, 0x0250DAC4u, 0x00C97FAEu,
    0x07639010u, 0x05FA357Au, 0x1BC5BD33u, 0x195C1859u, 0x1EF6F7E7u, 0x1C6F528Du,
    0x11A3289Bu, 0x133A8DF1u, 0x1490624Fu, 0x1609C725u, 0x0F089663u, 0x0D913309u,
    0x0A3BDCB7u, 0x08A279DDu, 0x056E03CBu, 0x07F7A6A1u, 0x005D491Fu, 0x02C4EC75u,
    0x1286D622u, 0x101F7348u, 0x17B59CF6u, 0x152C399Cu, 0x18E0438Au, 0x1A79E6E0u,
    0x1DD3095Eu, 0x1F4AAC34u, 0x064BFD72u, 0x04D25818u, 0x0378B7A6u, 0x01E112CCu,
    0x0C2D68DAu, 0x0EB4CDB0u, 0x091E220Eu, 0x0B878764u, 0x15B80F2Du, 0x1721AA47u,
    0x108B45F9u, 0x1212E093u, 0x1FDE9A85u, 0x1D473FEFu, 0x1AEDD051u, 0x1874753Bu,
    0x0175247Du, 0x03EC8117u, 0x04466EA9u, 0x06DFCBC3u, 0x0B13B1D5u, 0x098A14BFu,
    0x0E20FB01u, 0x0CB95E6Bu, 0x175247D7u, 0x15CBE2BDu, 0x12610D03u, 0x10F8A869u,
    0x1D34D27Fu, 0x1FAD7715u, 0x180798ABu, 0x1A9E3DC1u, 0x039F6C87u, 0x0106C9EDu,
    0x06AC2653u, 0x04358339u, 0x09F9F92Fu, 0x0B605C45u, 0x0CCAB3FBu, 0x0E531691u,
    0x106C9ED8u, 0x12F53BB2u, 0x155FD40Cu, 0x17C67166u, 0x1A0A0B70u, 0x1893AE1Au,
    0x1F3941A4u, 0x1DA0E4CEu, 0x04A1B588u, 0x063810E2u, 0x0192FF5Cu, 0x030B5A36u,
    0x0EC72020u, 0x0C5E854Au, 0x0BF46AF4u, 0x096DCF9Eu, 0x192FF5C9u, 0x1BB650A3u,
    0x1C1CBF1Du, 0x1E851A77u, 0x13496061u, 0x11D0C50Bu, 0x167A2AB5u, 0x14E38FDFu,
    0x0DE2DE99u, 0x0F7B7BF3u, 0x08D1944Du, 0x0A483127u, 0x07844B31u, 0x051DEE5Bu,
    0x02B701E5u, 0x002EA48Fu, 0x1E112CC6u, 0x1C8889ACu, 0x1B226612u, 0x19BBC378u,
    0x1477B96Eu, 0x16EE1C04u, 0x1144F3BAu, 0x13DD56D0u, 0x0ADC0796u, 0x0845A2FCu,
    0x0FEF4D42u, 0x0D76E828u, 0x00BA923Eu, 0x02233754u, 0x0589D8EAu, 0x07107D80u,
    0x0BA923EBu, 0x09308681u, 0x0E9A693Fu, 0x0C03CC55u, 0x01CFB643u, 0x03561329u,
    0x04FCFC97u, 0x066559FDu, 0x1F6408BBu, 0x1DFDADD1u, 0x1A57426Fu, 0x18CEE705u,
    0x15029D13u, 0x179B3879u, 0x1031D7C7u, 0x12A872ADu, 0x0C97FAE4u, 0x0E0E5F8Eu,
    0x09A4B030u, 0x0B3D155Au, 0x06F16F4Cu, 0x0468CA26u, 0x03C22598u, 0x015B80F2u,
    0x185AD1B4u, 0x1AC374DEu, 0x1D699B60u, 0x1FF03E0Au, 0x123C441Cu, 0x10A5E176u,
    0x170F0EC8u, 0x1596ABA2u, 0x05D491F5u, 0x074D349Fu, 0x00E7DB21u, 0x027E7E4Bu,
    0x0FB2045Du, 0x0D2BA137u, 0x0A814E89u, 0x0818EBE3u, 0x1119BAA5u, 0x13801FCFu,
    0x142AF071u, 0x16B3551Bu, 0x1B7F2F0Du, 0x19E68A67u, 0x1E4C65D9u, 0x1CD5C0B3u,
    0x02EA48FAu, 0x0073ED90u, 0x07D9022Eu, 0x0540A744u, 0x088CDD52u, 0x0A157838u,
    0x0DBF9786u, 0x0F2632ECu, 0x162763AAu, 0x14BEC6C0u, 0x1314297Eu, 0x118D8C14u,
    0x1C41F602u, 0x1ED85368u, 0x1972BCD6u, 0x1BEB19BCu,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// TokenTableOrdered: reflected CRC table for polynomial 0xBBF60FDF.
static const uint32_t kTokenTableOrdered[256] = {
    0x00000000u, 0x5E6333CFu, 0xBCC6679Eu, 0xE2A55451u, 0x0E60D083u, 0x5003E34Cu,
    0xB2A6B71Du, 0xECC584D2u, 0x1CC1A106u, 0x42A292C9u, 0xA007C698u, 0xFE64F557u,
    0x12A17185u, 0x4CC2424Au, 0xAE67161Bu, 0xF00425D4u, 0x3983420Cu, 0x67E071C3u,
    0x85452592u, 0xDB26165Du, 0x37E3928Fu, 0x6980A140u, 0x8B25F511u, 0xD546C6DEu,
    0x2542E30Au, 0x7B21D0C5u, 0x99848494u, 0xC7E7B75Bu, 0x2B223389u, 0x75410046u,
    0x97E45417u, 0xC98767D8u, 0x73068418u, 0x2D65B7D7u, 0xCFC0E386u, 0x91A3D049u,
    0x7D66549Bu, 0x23056754u, 0xC1A03305u, 0x9FC300CAu, 0x6FC7251Eu, 0x31A416D1u,
    0xD3014280u, 0x8D62714Fu, 0x61A7F59Du, 0x3FC4C652u, 0xDD619203u, 0x8302A1CCu,
    0x4A85C614u, 0x14E6F5DBu, 0xF643A18Au, 0xA8209245u, 0x44E51697u, 0x1A862558u,
    0xF8237109u, 0xA64042C6u, 0x56446712u, 0x082754DDu, 0xEA82008Cu, 0xB4E13343u,
    0x5824B791u, 0x0647845Eu, 0xE4E2D00Fu, 0xBA81E3C0u, 0xE60D0830u, 0xB86E3BFFu,
    0x5ACB6FAEu, 0x04A85C61u, 0xE86DD8B3u, 0xB60EEB7Cu, 0x54ABBF2Du, 0x0AC88CE2u,
    0xFACCA936u, 0xA4AF9AF9u, 0x460ACEA8u, 0x1869FD67u, 0xF4AC79B5u, 0xAACF4A7Au,
    0x486A1E2Bu, 0x16092DE4u, 0xDF8E4A3Cu, 0x81ED79F3u, 0x63482DA2u, 0x3D2B1E6Du,
    0xD1EE9ABFu, 0x8F8DA970u, 0x6D28FD21u, 0x334BCEEEu, 0xC34FEB3Au, 0x9D2CD8F5u,
    0x7F898CA4u, 0x21EABF6Bu, 0xCD2F3BB9u, 0x934C0876u, 0x71E95C27u, 0x2F8A6FE8u,
    0x950B8C28u, 0xCB68BFE7u, 0x29CDEBB6u, 0x77AED879u, 0x9B6B5CABu, 0xC5086F64u,
    0x27AD3B35u, 0x79CE08FAu, 0x89CA2D2Eu, 0xD7A91EE1u, 0x350C4AB0u, 0x6B6F797Fu,
    0x87AAFDADu, 0xD9C9CE62u, 0x3B6C9A33u, 0x650FA9FCu, 0xAC88CE24u, 0xF2EBFDEBu,
    0x104EA9BAu, 0x4E2D9A75u, 0xA2E81EA7u, 0xFC8B2D68u, 0x1E2E7939u, 0x404D4AF6u,
    0xB0496F22u, 0xEE2A5CEDu, 0x0C8F08BCu, 0x52EC3B73u, 0xBE29BFA1u, 0xE04A8C6Eu,
    0x02EFD83Fu, 0x5C8CEBF0u, 0xBBF60FDFu, 0xE5953C10u, 0x07306841u, 0x59535B8Eu,
    0xB596DF5Cu, 0xEBF5EC93u, 0x0950B8C2u, 0x57338B0Du, 0xA737AED9u, 0xF9549D16u,
    0x1BF1C947u, 0x4592FA88u, 0xA9577E5Au, 0xF7344D95u, 0x159119C4u, 0x4BF22A0Bu,
    0x82754DD3u, 0xDC167E1Cu, 0x3EB32A4Du, 0x60D01982u, 0x8C159D50u, 0xD276AE9Fu,
    0x30D3FACEu, 0x6EB0C901u, 0x9EB4ECD5u, 0xC0D7DF1Au, 0x22728B4Bu, 0x7C11B884u,
    0x90D43C56u, 0xCEB70F99u, 0x2C125BC8u, 0x72716807u, 0xC8F08BC7u, 0x9693B808u,
    0x7436EC59u, 0x2A55DF96u, 0xC6905B44u, 0x98F3688Bu, 0x7A563CDAu, 0x24350F15u,
    0xD4312AC1u, 0x8A52190Eu, 0x68F74D5Fu, 0x36947E90u, 0xDA51FA42u, 0x8432C98Du,
    0x66979DDCu, 0x38F4AE13u, 0xF173C9CBu, 0xAF10FA04u, 0x4DB5AE55u, 0x13D69D9Au,
    0xFF131948u, 0xA1702A87u, 0x43D57ED6u, 0x1DB64D19u, 0xEDB268CDu, 0xB3D15B02u,
    0x51740F53u, 0x0F173C9Cu, 0xE3D2B84Eu, 0xBDB18B81u, 0x5F14DFD0u, 0x0177EC1Fu,
    0x5DFB07EFu, 0x03983420u, 0xE13D6071u, 0xBF5E53BEu, 0x539BD76Cu, 0x0DF8E4A3u,
    0xEF5DB0F2u, 0xB13E833Du, 0x413AA6E9u, 0x1F599526u, 0xFDFCC177u, 0xA39FF2B8u,
    0x4F5A766Au, 0x113945A5u, 0xF39C11F4u, 0xADFF223Bu, 0x647845E3u, 0x3A1B762Cu,
    0xD8BE227Du, 0x86DD11B2u, 0x6A189560u, 0x347BA6AFu, 0xD6DEF2FEu, 0x88BDC131u,
    0x78B9E4E5u, 0x26DAD72Au, 0xC47F837Bu, 0x9A1CB0B4u, 0x76D93466u, 0x28BA07A9u,
    0xCA1F53F8u, 0x947C6037u, 0x2EFD83F7u, 0x709EB038u, 0x923BE469u, 0xCC58D7A6u,
    0x209D5374u, 0x7EFE60BBu, 0x9C5B34EAu, 0xC2380725u, 0x323C22F1u, 0x6C5F113Eu,
    0x8EFA456Fu, 0xD09976A0u, 0x3C5CF272u, 0x623FC1BDu, 0x809A95ECu, 0xDEF9A623u,
    0x177EC1FBu, 0x491DF234u, 0xABB8A665u, 0xF5DB95AAu, 0x191E1178u, 0x477D22B7u,
    0xA5D876E6u, 0xFBBB4529u, 0x0BBF60FDu, 0x55DC5332u, 0xB7790763u, 0xE91A34ACu,
    0x05DFB07Eu, 0x5BBC83B1u, 0xB919D7E0u, 0xE77AE42Fu,
};
inline uint32_t crcTokenTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneTableLinear: reflected CRC table for polynomial 0x46B2968D.
static const uint32_t kBoneTableLinear[256] = {
    0x00000000u, 0x6649E608u, 0x41F6E10Bu, 0x27BF0703u, 0x0E88EF0Du, 0x68C10905u,
    0x4F7E0E06u, 0x2937E80Eu, 0x1D11DE1Au, 0x7B583812u, 0x5CE73F11u, 0x3AAED919u,
    0x13993117u, 0x75D0D71Fu, 0x526FD01Cu, 0x34263614u, 0x3A23BC34u, 0x5C6A5A3Cu,
    0x7BD55D3Fu, 0x1D9CBB37u, 0x34AB5339u, 0x52E2B531u, 0x755DB232u, 0x1314543Au,
    0x2732622Eu, 0x417B8426u, 0x66C48325u, 0x008D652Du, 0x29BA8D23u, 0x4FF36B2Bu,
    0x684C6C28u, 0x0E058A20u, 0x74477868u, 0x120E9E60u, 0x35B19963u, 0x53F87F6Bu,
    0x7ACF9765u, 0x1C86716Du, 0x3B39766Eu, 0x5D709066u, 0x6956A672u, 0x0F1F407Au,
    0x28A04779u, 0x4EE9A171u, 0x67DE497Fu, 0x0197AF77u, 0x2628A874u, 0x40614E7Cu,
    0x4E64C45Cu, 0x282D2254u, 0x0F922557u, 0x69DBC35Fu, 0x40EC2B51u, 0x26A5CD59u,
    0x011ACA5Au, 0x67532C52u, 0x53751A46u, 0x353CFC4Eu, 0x1283FB4Du, 0x74CA1D45u,
    0x5DFDF54Bu, 0x3BB41343u, 0x1C0B1440u, 0x7A42F248u, 0x65EBDDCBu, 0x03A23BC3u,
    0x241D3CC0u, 0x4254DAC8u, 0x6B6332C6u, 0x0D2AD4CEu, 0x2A95D3CDu, 0x4CDC35C5u,
    0x78FA03D1u, 0x1EB3E5D9u, 0x390CE2DAu, 0x5F4504D2u, 0x7672ECDCu, 0x103B0AD4u,
    0x37840DD7u, 0x51CDEBDFu, 0x5FC861FFu, 0x398187F7u, 0x1E3E80F4u, 0x787766FCu,
    0x51408EF2u, 0x370968FAu, 0x10B66FF9u, 0x76FF89F1u, 0x42D9BFE5u, 0x249059EDu,
    0x032F5EEEu, 0x6566B8E6u, 0x4C5150E8u, 0x2A18B6E0u, 0x0DA7B1E3u, 0x6BEE57EBu,
    0x11ACA5A3u, 0x77E543ABu, 0x505A44A8u, 0x3613A2A0u, 0x1F244AAEu, 0x796DACA6u,
    0x5ED2ABA5u, 0x389B4DADu, 0x0CBD7BB9u, 0x6AF49DB1u, 0x4D4B9AB2u, 0x2B027CBAu,
    0x023594B4u, 0x647C72BCu, 0x43C375BFu, 0x258A93B7u, 0x2B8F1997u, 0x4DC6FF9Fu,
    0x6A79F89Cu, 0x0C301E94u, 0x2507F69Au, 0x434E1092u, 0x64F11791u, 0x02B8F199u,
    0x369EC78Du, 0x50D72185u, 0x77682686u, 0x1121C08Eu, 0x38162880u, 0x5E5FCE88u,
    0x79E0C98Bu, 0x1FA92F83u, 0x46B2968Du, 0x20FB7085u, 0x07447786u, 0x610D918Eu,
    0x483A7980u, 0x2E739F88u, 0x09CC988Bu, 0x6F857E83u, 0x5BA34897u, 0x3DEAAE9Fu,
    0x1A55A99Cu, 0x7C1C4F94u, 0x552BA79Au, 0x33624192u, 0x14DD4691u, 0x7294A099u,
    0x7C912AB9u, 0x1AD8CCB1u, 0x3D67CBB2u, 0x5B2E2DBAu, 0x7219C5B4u, 0x145023BCu,
    0x33EF24BFu, 0x55A6C2B7u, 0x6180F4A3u, 0x07C912ABu, 0x207615A8u, 0x463FF3A0u,
    0x6F081BAEu, 0x0941FDA6u, 0x2EFEFAA5u, 0x48B71CADu, 0x32F5EEE5u, 0x54BC08EDu,
    0x73030FEEu, 0x154AE9E6u, 0x3C7D01E8u, 0x5A34E7E0u, 0x7D8BE0E3u, 0x1BC206EBu,
    0x2FE430FFu, 0x49ADD6F7u, 0x6E12D1F4u, 0x085B37FCu, 0x216CDFF2u, 0x472539FAu,
    0x609A3EF9u, 0x06D3D8F1u, 0x08D652D1u, 0x6E9FB4D9u, 0x4920B3DAu, 0x2F6955D2u,
    0x065EBDDCu, 0x60175BD4u, 0x47A85CD7u, 0x21E1BADFu, 0x15C78CCBu, 0x738E6AC3u,
    0x54316DC0u, 0x32788BC8u, 0x1B4F63C6u, 0x7D0685CEu, 0x5AB982CDu, 0x3CF064C5u,
    0x23594B46u, 0x4510AD4Eu, 0x62AFAA4Du, 0x04E64C45u, 0x2DD1A44Bu, 0x4B984243u,
    0x6C274540u, 0x0A6EA348u, 0x3E48955Cu, 0x58017354u, 0x7FBE7457u, 0x19F7925Fu,
    0x30C07A51u, 0x56899C59u, 0x71369B5Au, 0x177F7D52u, 0x197AF772u, 0x7F33117Au,
    0x588C1679u, 0x3EC5F071u, 0x17F2187Fu, 0x71BBFE77u, 0x5604F974u, 0x304D1F7Cu,
    0x046B2968u, 0x6222CF60u, 0x459DC863u, 0x23D42E6Bu, 0x0AE3C665u, 0x6CAA206Du,
    0x4B15276Eu, 0x2D5CC166u, 0x571E332Eu, 0x3157D526u, 0x16E8D225u, 0x70A1342Du,
    0x5996DC23u, 0x3FDF3A2Bu, 0x18603D28u, 0x7E29DB20u, 0x4A0FED34u, 0x2C460B3Cu,
    0x0BF90C3Fu, 0x6DB0EA37u, 0x44870239u, 0x22CEE431u, 0x0571E332u, 0x6338053Au,
    0x6D3D8F1Au, 0x0B746912u, 0x2CCB6E11u, 0x4A828819u, 0x63B56017u, 0x05FC861Fu,
    0x2243811Cu, 0x440A6714u, 0x702C5100u, 0x1665B708u, 0x31DAB00Bu, 0x57935603u,
    0x7EA4BE0Du, 0x18ED5805u, 0x3F525F06u, 0x591BB90Eu,
};
inline uint32_t crcBoneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkMixerStable: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceChunkMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChunkMixerStable {
public:
    void add(const VoiceChunkMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChunkMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceChunkMixerStable> voices_;
};

// SocketTable: reflected CRC table for polynomial 0xE8C5E3EB.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x789C3383u, 0xF1386706u, 0x89A45485u, 0x33FB09DBu, 0x4B673A58u,
    0xC2C36EDDu, 0xBA5F5D5Eu, 0x67F613B6u, 0x1F6A2035u, 0x96CE74B0u, 0xEE524733u,
    0x540D1A6Du, 0x2C9129EEu, 0xA5357D6Bu, 0xDDA94EE8u, 0xCFEC276Cu, 0xB77014EFu,
    0x3ED4406Au, 0x464873E9u, 0xFC172EB7u, 0x848B1D34u, 0x0D2F49B1u, 0x75B37A32u,
    0xA81A34DAu, 0xD0860759u, 0x592253DCu, 0x21BE605Fu, 0x9BE13D01u, 0xE37D0E82u,
    0x6AD95A07u, 0x12456984u, 0x4E53890Fu, 0x36CFBA8Cu, 0xBF6BEE09u, 0xC7F7DD8Au,
    0x7DA880D4u, 0x0534B357u, 0x8C90E7D2u, 0xF40CD451u, 0x29A59AB9u, 0x5139A93Au,
    0xD89DFDBFu, 0xA001CE3Cu, 0x1A5E9362u, 0x62C2A0E1u, 0xEB66F464u, 0x93FAC7E7u,
    0x81BFAE63u, 0xF9239DE0u, 0x7087C965u, 0x081BFAE6u, 0xB244A7B8u, 0xCAD8943Bu,
    0x437CC0BEu, 0x3BE0F33Du, 0xE649BDD5u, 0x9ED58E56u, 0x1771DAD3u, 0x6FEDE950u,
    0xD5B2B40Eu, 0xAD2E878Du, 0x248AD308u, 0x5C16E08Bu, 0x9CA7121Eu, 0xE43B219Du,
    0x6D9F7518u, 0x1503469Bu, 0xAF5C1BC5u, 0xD7C02846u, 0x5E647CC3u, 0x26F84F40u,
    0xFB5101A8u, 0x83CD322Bu, 0x0A6966AEu, 0x72F5552Du, 0xC8AA0873u, 0xB0363BF0u,
    0x39926F75u, 0x410E5CF6u, 0x534B3572u, 0x2BD706F1u, 0xA2735274u, 0xDAEF61F7u,
    0x60B03CA9u, 0x182C0F2Au, 0x91885BAFu, 0xE914682Cu, 0x34BD26C4u, 0x4C211547u,
    0xC58541C2u, 0xBD197241u, 0x07462F1Fu, 0x7FDA1C9Cu, 0xF67E4819u, 0x8EE27B9Au,
    0xD2F49B11u, 0xAA68A892u, 0x23CCFC17u, 0x5B50CF94u, 0xE10F92CAu, 0x9993A149u,
    0x1037F5CCu, 0x68ABC64Fu, 0xB50288A7u, 0xCD9EBB24u, 0x443AEFA1u, 0x3CA6DC22u,
    0x86F9817Cu, 0xFE65B2FFu, 0x77C1E67Au, 0x0F5DD5F9u, 0x1D18BC7Du, 0x65848FFEu,
    0xEC20DB7Bu, 0x94BCE8F8u, 0x2EE3B5A6u, 0x567F8625u, 0xDFDBD2A0u, 0xA747E123u,
    0x7AEEAFCBu, 0x02729C48u, 0x8BD6C8CDu, 0xF34AFB4Eu, 0x4915A610u, 0x31899593u,
    0xB82DC116u, 0xC0B1F295u, 0xE8C5E3EBu, 0x9059D068u, 0x19FD84EDu, 0x6161B76Eu,
    0xDB3EEA30u, 0xA3A2D9B3u, 0x2A068D36u, 0x529ABEB5u, 0x8F33F05Du, 0xF7AFC3DEu,
    0x7E0B975Bu, 0x0697A4D8u, 0xBCC8F986u, 0xC454CA05u, 0x4DF09E80u, 0x356CAD03u,
    0x2729C487u, 0x5FB5F704u, 0xD611A381u, 0xAE8D9002u, 0x14D2CD5Cu, 0x6C4EFEDFu,
    0xE5EAAA5Au, 0x9D7699D9u, 0x40DFD731u, 0x3843E4B2u, 0xB1E7B037u, 0xC97B83B4u,
    0x7324DEEAu, 0x0BB8ED69u, 0x821CB9ECu, 0xFA808A6Fu, 0xA6966AE4u, 0xDE0A5967u,
    0x57AE0DE2u, 0x2F323E61u, 0x956D633Fu, 0xEDF150BCu, 0x64550439u, 0x1CC937BAu,
    0xC1607952u, 0xB9FC4AD1u, 0x30581E54u, 0x48C42DD7u, 0xF29B7089u, 0x8A07430Au,
    0x03A3178Fu, 0x7B3F240Cu, 0x697A4D88u, 0x11E67E0Bu, 0x98422A8Eu, 0xE0DE190Du,
    0x5A814453u, 0x221D77D0u, 0xABB92355u, 0xD32510D6u, 0x0E8C5E3Eu, 0x76106DBDu,
    0xFFB43938u, 0x87280ABBu, 0x3D7757E5u, 0x45EB6466u, 0xCC4F30E3u, 0xB4D30360u,
    0x7462F1F5u, 0x0CFEC276u, 0x855A96F3u, 0xFDC6A570u, 0x4799F82Eu, 0x3F05CBADu,
    0xB6A19F28u, 0xCE3DACABu, 0x1394E243u, 0x6B08D1C0u, 0xE2AC8545u, 0x9A30B6C6u,
    0x206FEB98u, 0x58F3D81Bu, 0xD1578C9Eu, 0xA9CBBF1Du, 0xBB8ED699u, 0xC312E51Au,
    0x4AB6B19Fu, 0x322A821Cu, 0x8875DF42u, 0xF0E9ECC1u, 0x794DB844u, 0x01D18BC7u,
    0xDC78C52Fu, 0xA4E4F6ACu, 0x2D40A229u, 0x55DC91AAu, 0xEF83CCF4u, 0x971FFF77u,
    0x1EBBABF2u, 0x66279871u, 0x3A3178FAu, 0x42AD4B79u, 0xCB091FFCu, 0xB3952C7Fu,
    0x09CA7121u, 0x715642A2u, 0xF8F21627u, 0x806E25A4u, 0x5DC76B4Cu, 0x255B58CFu,
    0xACFF0C4Au, 0xD4633FC9u, 0x6E3C6297u, 0x16A05114u, 0x9F040591u, 0xE7983612u,
    0xF5DD5F96u, 0x8D416C15u, 0x04E53890u, 0x7C790B13u, 0xC626564Du, 0xBEBA65CEu,
    0x371E314Bu, 0x4F8202C8u, 0x922B4C20u, 0xEAB77FA3u, 0x63132B26u, 0x1B8F18A5u,
    0xA1D045FBu, 0xD94C7678u, 0x50E822FDu, 0x2874117Eu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class RegionMixer {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FenceWindow {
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

enum class CellMode : uint16_t {
    Visible = 0,
    Trigger = 4,
    Open = 2,
    Staged = 3,
    Idle = 5,
    Sequenced = 20,
    Resolved = 6,
    None = 28,
    Pending = 8,
    Culled = 9,
    Closed = 10,
    Ready = 11,
    Sensor = 48,
    Unique = 52,
    Draining = 14,
    Lost = 15,
    Unreliable = 16,
    Looping = 34,
    Authoritative = 18,
    Dynamic = 38,
    Occluded = 21,
    Locked = 42,
    Ordered = 22,
    Active = 23,
    Dirty = 24,
    Shared = 100,
    Interpolated = 26,
    OneShot = 54,
    Duplicate = 112,
    Evicted = 29,
    Queued = 120,
    Corrected = 31,
    Static = 32,
    Reliable = 33,
    Awake = 136,
    Clean = 35,
    Ducked = 144,
    Acked = 74,
    Streaming = 39,
    Sleeping = 156
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Visible: return "Visible";
        case CellMode::Trigger: return "Trigger";
        case CellMode::Open: return "Open";
        case CellMode::Staged: return "Staged";
        case CellMode::Idle: return "Idle";
        case CellMode::Sequenced: return "Sequenced";
        case CellMode::Resolved: return "Resolved";
        case CellMode::None: return "None";
        case CellMode::Pending: return "Pending";
        case CellMode::Culled: return "Culled";
        case CellMode::Closed: return "Closed";
        case CellMode::Ready: return "Ready";
        case CellMode::Sensor: return "Sensor";
        case CellMode::Unique: return "Unique";
        case CellMode::Draining: return "Draining";
        case CellMode::Lost: return "Lost";
        case CellMode::Unreliable: return "Unreliable";
        case CellMode::Looping: return "Looping";
        case CellMode::Authoritative: return "Authoritative";
        case CellMode::Dynamic: return "Dynamic";
        case CellMode::Occluded: return "Occluded";
        case CellMode::Locked: return "Locked";
        case CellMode::Ordered: return "Ordered";
        case CellMode::Active: return "Active";
        case CellMode::Dirty: return "Dirty";
        case CellMode::Shared: return "Shared";
        case CellMode::Interpolated: return "Interpolated";
        case CellMode::OneShot: return "OneShot";
        case CellMode::Duplicate: return "Duplicate";
        case CellMode::Evicted: return "Evicted";
        case CellMode::Queued: return "Queued";
        case CellMode::Corrected: return "Corrected";
        case CellMode::Static: return "Static";
        case CellMode::Reliable: return "Reliable";
        case CellMode::Awake: return "Awake";
        case CellMode::Clean: return "Clean";
        case CellMode::Ducked: return "Ducked";
        case CellMode::Acked: return "Acked";
        case CellMode::Streaming: return "Streaming";
        case CellMode::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::audio
