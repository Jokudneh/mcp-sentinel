// include/ath/audio/batch_resolver_016b.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <string>
#include <functional>
#include <thread>
#include <cmath>
#include <algorithm>
#include <memory>
#include <new>

namespace ath::audio {

static constexpr const char* kBuild_016b = "41.30-beta";

// BoneVecDense: 3-component vector helpers.
struct BoneVecDense { float x, y, z; };
inline BoneVecDense operator+(BoneVecDense a, BoneVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecDense operator-(BoneVecDense a, BoneVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecDense operator*(BoneVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecDense a, BoneVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecDense cross(BoneVecDense a, BoneVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecDense a) { return std::sqrt(dot(a, a)); }
inline BoneVecDense normalize(BoneVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecDense{0, 0, 0}; }
inline BoneVecDense lerp(BoneVecDense a, BoneVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashContactMixDense(const void* data, size_t n, uint32_t seed = 0x216646FEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9D7F8739u; k = (k << 14) | (k >> 18); k *= 0x76918BA5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC517448Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9D7F8739u; t = (t << 14) | (t >> 18); t *= 0x76918BA5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketTrackerLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TicketTrackerLocal {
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

// FenceTable: reflected CRC table for polynomial 0x81BA23D5.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0xB6EBA28Cu, 0x6EA302B3u, 0xD848A03Fu, 0xDD460566u, 0x6BADA7EAu,
    0xB3E507D5u, 0x050EA559u, 0xB9F84D67u, 0x0F13EFEBu, 0xD75B4FD4u, 0x61B0ED58u,
    0x64BE4801u, 0xD255EA8Du, 0x0A1D4AB2u, 0xBCF6E83Eu, 0x7084DD65u, 0xC66F7FE9u,
    0x1E27DFD6u, 0xA8CC7D5Au, 0xADC2D803u, 0x1B297A8Fu, 0xC361DAB0u, 0x758A783Cu,
    0xC97C9002u, 0x7F97328Eu, 0xA7DF92B1u, 0x1134303Du, 0x143A9564u, 0xA2D137E8u,
    0x7A9997D7u, 0xCC72355Bu, 0xE109BACAu, 0x57E21846u, 0x8FAAB879u, 0x39411AF5u,
    0x3C4FBFACu, 0x8AA41D20u, 0x52ECBD1Fu, 0xE4071F93u, 0x58F1F7ADu, 0xEE1A5521u,
    0x3652F51Eu, 0x80B95792u, 0x85B7F2CBu, 0x335C5047u, 0xEB14F078u, 0x5DFF52F4u,
    0x918D67AFu, 0x2766C523u, 0xFF2E651Cu, 0x49C5C790u, 0x4CCB62C9u, 0xFA20C045u,
    0x2268607Au, 0x9483C2F6u, 0x28752AC8u, 0x9E9E8844u, 0x46D6287Bu, 0xF03D8AF7u,
    0xF5332FAEu, 0x43D88D22u, 0x9B902D1Du, 0x2D7B8F91u, 0xC167323Fu, 0x778C90B3u,
    0xAFC4308Cu, 0x192F9200u, 0x1C213759u, 0xAACA95D5u, 0x728235EAu, 0xC4699766u,
    0x789F7F58u, 0xCE74DDD4u, 0x163C7DEBu, 0xA0D7DF67u, 0xA5D97A3Eu, 0x1332D8B2u,
    0xCB7A788Du, 0x7D91DA01u, 0xB1E3EF5Au, 0x07084DD6u, 0xDF40EDE9u, 0x69AB4F65u,
    0x6CA5EA3Cu, 0xDA4E48B0u, 0x0206E88Fu, 0xB4ED4A03u, 0x081BA23Du, 0xBEF000B1u,
    0x66B8A08Eu, 0xD0530202u, 0xD55DA75Bu, 0x63B605D7u, 0xBBFEA5E8u, 0x0D150764u,
    0x206E88F5u, 0x96852A79u, 0x4ECD8A46u, 0xF82628CAu, 0xFD288D93u, 0x4BC32F1Fu,
    0x938B8F20u, 0x25602DACu, 0x9996C592u, 0x2F7D671Eu, 0xF735C721u, 0x41DE65ADu,
    0x44D0C0F4u, 0xF23B6278u, 0x2A73C247u, 0x9C9860CBu, 0x50EA5590u, 0xE601F71Cu,
    0x3E495723u, 0x88A2F5AFu, 0x8DAC50F6u, 0x3B47F27Au, 0xE30F5245u, 0x55E4F0C9u,
    0xE91218F7u, 0x5FF9BA7Bu, 0x87B11A44u, 0x315AB8C8u, 0x34541D91u, 0x82BFBF1Du,
    0x5AF71F22u, 0xEC1CBDAEu, 0x81BA23D5u, 0x37518159u, 0xEF192166u, 0x59F283EAu,
    0x5CFC26B3u, 0xEA17843Fu, 0x325F2400u, 0x84B4868Cu, 0x38426EB2u, 0x8EA9CC3Eu,
    0x56E16C01u, 0xE00ACE8Du, 0xE5046BD4u, 0x53EFC958u, 0x8BA76967u, 0x3D4CCBEBu,
    0xF13EFEB0u, 0x47D55C3Cu, 0x9F9DFC03u, 0x29765E8Fu, 0x2C78FBD6u, 0x9A93595Au,
    0x42DBF965u, 0xF4305BE9u, 0x48C6B3D7u, 0xFE2D115Bu, 0x2665B164u, 0x908E13E8u,
    0x9580B6B1u, 0x236B143Du, 0xFB23B402u, 0x4DC8168Eu, 0x60B3991Fu, 0xD6583B93u,
    0x0E109BACu, 0xB8FB3920u, 0xBDF59C79u, 0x0B1E3EF5u, 0xD3569ECAu, 0x65BD3C46u,
    0xD94BD478u, 0x6FA076F4u, 0xB7E8D6CBu, 0x01037447u, 0x040DD11Eu, 0xB2E67392u,
    0x6AAED3ADu, 0xDC457121u, 0x1037447Au, 0xA6DCE6F6u, 0x7E9446C9u, 0xC87FE445u,
    0xCD71411Cu, 0x7B9AE390u, 0xA3D243AFu, 0x1539E123u, 0xA9CF091Du, 0x1F24AB91u,
    0xC76C0BAEu, 0x7187A922u, 0x74890C7Bu, 0xC262AEF7u, 0x1A2A0EC8u, 0xACC1AC44u,
    0x40DD11EAu, 0xF636B366u, 0x2E7E1359u, 0x9895B1D5u, 0x9D9B148Cu, 0x2B70B600u,
    0xF338163Fu, 0x45D3B4B3u, 0xF9255C8Du, 0x4FCEFE01u, 0x97865E3Eu, 0x216DFCB2u,
    0x246359EBu, 0x9288FB67u, 0x4AC05B58u, 0xFC2BF9D4u, 0x3059CC8Fu, 0x86B26E03u,
    0x5EFACE3Cu, 0xE8116CB0u, 0xED1FC9E9u, 0x5BF46B65u, 0x83BCCB5Au, 0x355769D6u,
    0x89A181E8u, 0x3F4A2364u, 0xE702835Bu, 0x51E921D7u, 0x54E7848Eu, 0xE20C2602u,
    0x3A44863Du, 0x8CAF24B1u, 0xA1D4AB20u, 0x173F09ACu, 0xCF77A993u, 0x799C0B1Fu,
    0x7C92AE46u, 0xCA790CCAu, 0x1231ACF5u, 0xA4DA0E79u, 0x182CE647u, 0xAEC744CBu,
    0x768FE4F4u, 0xC0644678u, 0xC56AE321u, 0x738141ADu, 0xABC9E192u, 0x1D22431Eu,
    0xD1507645u, 0x67BBD4C9u, 0xBFF374F6u, 0x0918D67Au, 0x0C167323u, 0xBAFDD1AFu,
    0x62B57190u, 0xD45ED31Cu, 0x68A83B22u, 0xDE4399AEu, 0x060B3991u, 0xB0E09B1Du,
    0xB5EE3E44u, 0x03059CC8u, 0xDB4D3CF7u, 0x6DA69E7Bu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoicePacketMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixerStable {
public:
    void add(const VoicePacketMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixerStable> voices_;
};

// FrameTable: reflected CRC table for polynomial 0x205BCEE5.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x15E5987Fu, 0x2BCB30FEu, 0x3E2EA881u, 0x1721FC37u, 0x02C46448u,
    0x3CEACCC9u, 0x290F54B6u, 0x2E43F86Eu, 0x3BA66011u, 0x0588C890u, 0x106D50EFu,
    0x39620459u, 0x2C879C26u, 0x12A934A7u, 0x074CACD8u, 0x1C306D17u, 0x09D5F568u,
    0x37FB5DE9u, 0x221EC596u, 0x0B119120u, 0x1EF4095Fu, 0x20DAA1DEu, 0x353F39A1u,
    0x32739579u, 0x27960D06u, 0x19B8A587u, 0x0C5D3DF8u, 0x2552694Eu, 0x30B7F131u,
    0x0E9959B0u, 0x1B7CC1CFu, 0x3860DA2Eu, 0x2D854251u, 0x13ABEAD0u, 0x064E72AFu,
    0x2F412619u, 0x3AA4BE66u, 0x048A16E7u, 0x116F8E98u, 0x16232240u, 0x03C6BA3Fu,
    0x3DE812BEu, 0x280D8AC1u, 0x0102DE77u, 0x14E74608u, 0x2AC9EE89u, 0x3F2C76F6u,
    0x2450B739u, 0x31B52F46u, 0x0F9B87C7u, 0x1A7E1FB8u, 0x33714B0Eu, 0x2694D371u,
    0x18BA7BF0u, 0x0D5FE38Fu, 0x0A134F57u, 0x1FF6D728u, 0x21D87FA9u, 0x343DE7D6u,
    0x1D32B360u, 0x08D72B1Fu, 0x36F9839Eu, 0x231C1BE1u, 0x30762997u, 0x2593B1E8u,
    0x1BBD1969u, 0x0E588116u, 0x2757D5A0u, 0x32B24DDFu, 0x0C9CE55Eu, 0x19797D21u,
    0x1E35D1F9u, 0x0BD04986u, 0x35FEE107u, 0x201B7978u, 0x09142DCEu, 0x1CF1B5B1u,
    0x22DF1D30u, 0x373A854Fu, 0x2C464480u, 0x39A3DCFFu, 0x078D747Eu, 0x1268EC01u,
    0x3B67B8B7u, 0x2E8220C8u, 0x10AC8849u, 0x05491036u, 0x0205BCEEu, 0x17E02491u,
    0x29CE8C10u, 0x3C2B146Fu, 0x152440D9u, 0x00C1D8A6u, 0x3EEF7027u, 0x2B0AE858u,
    0x0816F3B9u, 0x1DF36BC6u, 0x23DDC347u, 0x36385B38u, 0x1F370F8Eu, 0x0AD297F1u,
    0x34FC3F70u, 0x2119A70Fu, 0x26550BD7u, 0x33B093A8u, 0x0D9E3B29u, 0x187BA356u,
    0x3174F7E0u, 0x24916F9Fu, 0x1ABFC71Eu, 0x0F5A5F61u, 0x14269EAEu, 0x01C306D1u,
    0x3FEDAE50u, 0x2A08362Fu, 0x03076299u, 0x16E2FAE6u, 0x28CC5267u, 0x3D29CA18u,
    0x3A6566C0u, 0x2F80FEBFu, 0x11AE563Eu, 0x044BCE41u, 0x2D449AF7u, 0x38A10288u,
    0x068FAA09u, 0x136A3276u, 0x205BCEE5u, 0x35BE569Au, 0x0B90FE1Bu, 0x1E756664u,
    0x377A32D2u, 0x229FAAADu, 0x1CB1022Cu, 0x09549A53u, 0x0E18368Bu, 0x1BFDAEF4u,
    0x25D30675u, 0x30369E0Au, 0x1939CABCu, 0x0CDC52C3u, 0x32F2FA42u, 0x2717623Du,
    0x3C6BA3F2u, 0x298E3B8Du, 0x17A0930Cu, 0x02450B73u, 0x2B4A5FC5u, 0x3EAFC7BAu,
    0x00816F3Bu, 0x1564F744u, 0x12285B9Cu, 0x07CDC3E3u, 0x39E36B62u, 0x2C06F31Du,
    0x0509A7ABu, 0x10EC3FD4u, 0x2EC29755u, 0x3B270F2Au, 0x183B14CBu, 0x0DDE8CB4u,
    0x33F02435u, 0x2615BC4Au, 0x0F1AE8FCu, 0x1AFF7083u, 0x24D1D802u, 0x3134407Du,
    0x3678ECA5u, 0x239D74DAu, 0x1DB3DC5Bu, 0x08564424u, 0x21591092u, 0x34BC88EDu,
    0x0A92206Cu, 0x1F77B813u, 0x040B79DCu, 0x11EEE1A3u, 0x2FC04922u, 0x3A25D15Du,
    0x132A85EBu, 0x06CF1D94u, 0x38E1B515u, 0x2D042D6Au, 0x2A4881B2u, 0x3FAD19CDu,
    0x0183B14Cu, 0x14662933u, 0x3D697D85u, 0x288CE5FAu, 0x16A24D7Bu, 0x0347D504u,
    0x102DE772u, 0x05C87F0Du, 0x3BE6D78Cu, 0x2E034FF3u, 0x070C1B45u, 0x12E9833Au,
    0x2CC72BBBu, 0x3922B3C4u, 0x3E6E1F1Cu, 0x2B8B8763u, 0x15A52FE2u, 0x0040B79Du,
    0x294FE32Bu, 0x3CAA7B54u, 0x0284D3D5u, 0x17614BAAu, 0x0C1D8A65u, 0x19F8121Au,
    0x27D6BA9Bu, 0x323322E4u, 0x1B3C7652u, 0x0ED9EE2Du, 0x30F746ACu, 0x2512DED3u,
    0x225E720Bu, 0x37BBEA74u, 0x099542F5u, 0x1C70DA8Au, 0x357F8E3Cu, 0x209A1643u,
    0x1EB4BEC2u, 0x0B5126BDu, 0x284D3D5Cu, 0x3DA8A523u, 0x03860DA2u, 0x166395DDu,
    0x3F6CC16Bu, 0x2A895914u, 0x14A7F195u, 0x014269EAu, 0x060EC532u, 0x13EB5D4Du,
    0x2DC5F5CCu, 0x38206DB3u, 0x112F3905u, 0x04CAA17Au, 0x3AE409FBu, 0x2F019184u,
    0x347D504Bu, 0x2198C834u, 0x1FB660B5u, 0x0A53F8CAu, 0x235CAC7Cu, 0x36B93403u,
    0x08979C82u, 0x1D7204FDu, 0x1A3EA825u, 0x0FDB305Au, 0x31F598DBu, 0x241000A4u,
    0x0D1F5412u, 0x18FACC6Du, 0x26D464ECu, 0x3331FC93u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
