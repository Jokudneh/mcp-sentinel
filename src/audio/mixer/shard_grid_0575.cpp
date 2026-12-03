// src/audio/mixer/shard_grid_0575.cpp
// ath engine 41.30-beta -- audio/mixer
#include <algorithm>
#include <new>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "ath/audio/shard_grid_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_0575 = "41.30-beta";

// RegionQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class RegionQueue {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceBatchMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixer {
public:
    void add(const VoiceBatchMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixer> voices_;
};

// PacketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePacketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixer {
public:
    void add(const VoicePacketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

// ContactMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceContactMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixer {
public:
    void add(const VoiceContactMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixer> voices_;
};

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x95DC2B73u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A91B0F7u; k = (k << 12) | (k >> 20); k *= 0x1941091Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1D5FCBD6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A91B0F7u; t = (t << 12) | (t >> 20); t *= 0x1941091Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class PacketSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorTable: reflected CRC table for polynomial 0x946CEE6B.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x4009D3B6u, 0x8013A76Cu, 0xC01A74DAu, 0x28FE920Fu, 0x68F741B9u,
    0xA8ED3563u, 0xE8E4E6D5u, 0x51FD241Eu, 0x11F4F7A8u, 0xD1EE8372u, 0x91E750C4u,
    0x7903B611u, 0x390A65A7u, 0xF910117Du, 0xB919C2CBu, 0xA3FA483Cu, 0xE3F39B8Au,
    0x23E9EF50u, 0x63E03CE6u, 0x8B04DA33u, 0xCB0D0985u, 0x0B177D5Fu, 0x4B1EAEE9u,
    0xF2076C22u, 0xB20EBF94u, 0x7214CB4Eu, 0x321D18F8u, 0xDAF9FE2Du, 0x9AF02D9Bu,
    0x5AEA5941u, 0x1AE38AF7u, 0x6F2D4CAFu, 0x2F249F19u, 0xEF3EEBC3u, 0xAF373875u,
    0x47D3DEA0u, 0x07DA0D16u, 0xC7C079CCu, 0x87C9AA7Au, 0x3ED068B1u, 0x7ED9BB07u,
    0xBEC3CFDDu, 0xFECA1C6Bu, 0x162EFABEu, 0x56272908u, 0x963D5DD2u, 0xD6348E64u,
    0xCCD70493u, 0x8CDED725u, 0x4CC4A3FFu, 0x0CCD7049u, 0xE429969Cu, 0xA420452Au,
    0x643A31F0u, 0x2433E246u, 0x9D2A208Du, 0xDD23F33Bu, 0x1D3987E1u, 0x5D305457u,
    0xB5D4B282u, 0xF5DD6134u, 0x35C715EEu, 0x75CEC658u, 0xDE5A995Eu, 0x9E534AE8u,
    0x5E493E32u, 0x1E40ED84u, 0xF6A40B51u, 0xB6ADD8E7u, 0x76B7AC3Du, 0x36BE7F8Bu,
    0x8FA7BD40u, 0xCFAE6EF6u, 0x0FB41A2Cu, 0x4FBDC99Au, 0xA7592F4Fu, 0xE750FCF9u,
    0x274A8823u, 0x67435B95u, 0x7DA0D162u, 0x3DA902D4u, 0xFDB3760Eu, 0xBDBAA5B8u,
    0x555E436Du, 0x155790DBu, 0xD54DE401u, 0x954437B7u, 0x2C5DF57Cu, 0x6C5426CAu,
    0xAC4E5210u, 0xEC4781A6u, 0x04A36773u, 0x44AAB4C5u, 0x84B0C01Fu, 0xC4B913A9u,
    0xB177D5F1u, 0xF17E0647u, 0x3164729Du, 0x716DA12Bu, 0x998947FEu, 0xD9809448u,
    0x199AE092u, 0x59933324u, 0xE08AF1EFu, 0xA0832259u, 0x60995683u, 0x20908535u,
    0xC87463E0u, 0x887DB056u, 0x4867C48Cu, 0x086E173Au, 0x128D9DCDu, 0x52844E7Bu,
    0x929E3AA1u, 0xD297E917u, 0x3A730FC2u, 0x7A7ADC74u, 0xBA60A8AEu, 0xFA697B18u,
    0x4370B9D3u, 0x03796A65u, 0xC3631EBFu, 0x836ACD09u, 0x6B8E2BDCu, 0x2B87F86Au,
    0xEB9D8CB0u, 0xAB945F06u, 0x946CEE6Bu, 0xD4653DDDu, 0x147F4907u, 0x54769AB1u,
    0xBC927C64u, 0xFC9BAFD2u, 0x3C81DB08u, 0x7C8808BEu, 0xC591CA75u, 0x859819C3u,
    0x45826D19u, 0x058BBEAFu, 0xED6F587Au, 0xAD668BCCu, 0x6D7CFF16u, 0x2D752CA0u,
    0x3796A657u, 0x779F75E1u, 0xB785013Bu, 0xF78CD28Du, 0x1F683458u, 0x5F61E7EEu,
    0x9F7B9334u, 0xDF724082u, 0x666B8249u, 0x266251FFu, 0xE6782525u, 0xA671F693u,
    0x4E951046u, 0x0E9CC3F0u, 0xCE86B72Au, 0x8E8F649Cu, 0xFB41A2C4u, 0xBB487172u,
    0x7B5205A8u, 0x3B5BD61Eu, 0xD3BF30CBu, 0x93B6E37Du, 0x53AC97A7u, 0x13A54411u,
    0xAABC86DAu, 0xEAB5556Cu, 0x2AAF21B6u, 0x6AA6F200u, 0x824214D5u, 0xC24BC763u,
    0x0251B3B9u, 0x4258600Fu, 0x58BBEAF8u, 0x18B2394Eu, 0xD8A84D94u, 0x98A19E22u,
    0x704578F7u, 0x304CAB41u, 0xF056DF9Bu, 0xB05F0C2Du, 0x0946CEE6u, 0x494F1D50u,
    0x8955698Au, 0xC95CBA3Cu, 0x21B85CE9u, 0x61B18F5Fu, 0xA1ABFB85u, 0xE1A22833u,
    0x4A367735u, 0x0A3FA483u, 0xCA25D059u, 0x8A2C03EFu, 0x62C8E53Au, 0x22C1368Cu,
    0xE2DB4256u, 0xA2D291E0u, 0x1BCB532Bu, 0x5BC2809Du, 0x9BD8F447u, 0xDBD127F1u,
    0x3335C124u, 0x733C1292u, 0xB3266648u, 0xF32FB5FEu, 0xE9CC3F09u, 0xA9C5ECBFu,
    0x69DF9865u, 0x29D64BD3u, 0xC132AD06u, 0x813B7EB0u, 0x41210A6Au, 0x0128D9DCu,
    0xB8311B17u, 0xF838C8A1u, 0x3822BC7Bu, 0x782B6FCDu, 0x90CF8918u, 0xD0C65AAEu,
    0x10DC2E74u, 0x50D5FDC2u, 0x251B3B9Au, 0x6512E82Cu, 0xA5089CF6u, 0xE5014F40u,
    0x0DE5A995u, 0x4DEC7A23u, 0x8DF60EF9u, 0xCDFFDD4Fu, 0x74E61F84u, 0x34EFCC32u,
    0xF4F5B8E8u, 0xB4FC6B5Eu, 0x5C188D8Bu, 0x1C115E3Du, 0xDC0B2AE7u, 0x9C02F951u,
    0x86E173A6u, 0xC6E8A010u, 0x06F2D4CAu, 0x46FB077Cu, 0xAE1FE1A9u, 0xEE16321Fu,
    0x2E0C46C5u, 0x6E059573u, 0xD71C57B8u, 0x9715840Eu, 0x570FF0D4u, 0x17062362u,
    0xFFE2C5B7u, 0xBFEB1601u, 0x7FF162DBu, 0x3FF8B16Du,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochTableLinear: reflected CRC table for polynomial 0xC9681C6F.
static const uint32_t kEpochTableLinear[256] = {
    0x00000000u, 0xF9856B3Du, 0x61DAEEA5u, 0x985F8598u, 0xC3B5DD4Au, 0x3A30B677u,
    0xA26F33EFu, 0x5BEA58D2u, 0x15BB824Bu, 0xEC3EE976u, 0x74616CEEu, 0x8DE407D3u,
    0xD60E5F01u, 0x2F8B343Cu, 0xB7D4B1A4u, 0x4E51DA99u, 0x2B770496u, 0xD2F26FABu,
    0x4AADEA33u, 0xB328810Eu, 0xE8C2D9DCu, 0x1147B2E1u, 0x89183779u, 0x709D5C44u,
    0x3ECC86DDu, 0xC749EDE0u, 0x5F166878u, 0xA6930345u, 0xFD795B97u, 0x04FC30AAu,
    0x9CA3B532u, 0x6526DE0Fu, 0x56EE092Cu, 0xAF6B6211u, 0x3734E789u, 0xCEB18CB4u,
    0x955BD466u, 0x6CDEBF5Bu, 0xF4813AC3u, 0x0D0451FEu, 0x43558B67u, 0xBAD0E05Au,
    0x228F65C2u, 0xDB0A0EFFu, 0x80E0562Du, 0x79653D10u, 0xE13AB888u, 0x18BFD3B5u,
    0x7D990DBAu, 0x841C6687u, 0x1C43E31Fu, 0xE5C68822u, 0xBE2CD0F0u, 0x47A9BBCDu,
    0xDFF63E55u, 0x26735568u, 0x68228FF1u, 0x91A7E4CCu, 0x09F86154u, 0xF07D0A69u,
    0xAB9752BBu, 0x52123986u, 0xCA4DBC1Eu, 0x33C8D723u, 0xADDC1258u, 0x54597965u,
    0xCC06FCFDu, 0x358397C0u, 0x6E69CF12u, 0x97ECA42Fu, 0x0FB321B7u, 0xF6364A8Au,
    0xB8679013u, 0x41E2FB2Eu, 0xD9BD7EB6u, 0x2038158Bu, 0x7BD24D59u, 0x82572664u,
    0x1A08A3FCu, 0xE38DC8C1u, 0x86AB16CEu, 0x7F2E7DF3u, 0xE771F86Bu, 0x1EF49356u,
    0x451ECB84u, 0xBC9BA0B9u, 0x24C42521u, 0xDD414E1Cu, 0x93109485u, 0x6A95FFB8u,
    0xF2CA7A20u, 0x0B4F111Du, 0x50A549CFu, 0xA92022F2u, 0x317FA76Au, 0xC8FACC57u,
    0xFB321B74u, 0x02B77049u, 0x9AE8F5D1u, 0x636D9EECu, 0x3887C63Eu, 0xC102AD03u,
    0x595D289Bu, 0xA0D843A6u, 0xEE89993Fu, 0x170CF202u, 0x8F53779Au, 0x76D61CA7u,
    0x2D3C4475u, 0xD4B92F48u, 0x4CE6AAD0u, 0xB563C1EDu, 0xD0451FE2u, 0x29C074DFu,
    0xB19FF147u, 0x481A9A7Au, 0x13F0C2A8u, 0xEA75A995u, 0x722A2C0Du, 0x8BAF4730u,
    0xC5FE9DA9u, 0x3C7BF694u, 0xA424730Cu, 0x5DA11831u, 0x064B40E3u, 0xFFCE2BDEu,
    0x6791AE46u, 0x9E14C57Bu, 0xC9681C6Fu, 0x30ED7752u, 0xA8B2F2CAu, 0x513799F7u,
    0x0ADDC125u, 0xF358AA18u, 0x6B072F80u, 0x928244BDu, 0xDCD39E24u, 0x2556F519u,
    0xBD097081u, 0x448C1BBCu, 0x1F66436Eu, 0xE6E32853u, 0x7EBCADCBu, 0x8739C6F6u,
    0xE21F18F9u, 0x1B9A73C4u, 0x83C5F65Cu, 0x7A409D61u, 0x21AAC5B3u, 0xD82FAE8Eu,
    0x40702B16u, 0xB9F5402Bu, 0xF7A49AB2u, 0x0E21F18Fu, 0x967E7417u, 0x6FFB1F2Au,
    0x341147F8u, 0xCD942CC5u, 0x55CBA95Du, 0xAC4EC260u, 0x9F861543u, 0x66037E7Eu,
    0xFE5CFBE6u, 0x07D990DBu, 0x5C33C809u, 0xA5B6A334u, 0x3DE926ACu, 0xC46C4D91u,
    0x8A3D9708u, 0x73B8FC35u, 0xEBE779ADu, 0x12621290u, 0x49884A42u, 0xB00D217Fu,
    0x2852A4E7u, 0xD1D7CFDAu, 0xB4F111D5u, 0x4D747AE8u, 0xD52BFF70u, 0x2CAE944Du,
    0x7744CC9Fu, 0x8EC1A7A2u, 0x169E223Au, 0xEF1B4907u, 0xA14A939Eu, 0x58CFF8A3u,
    0xC0907D3Bu, 0x39151606u, 0x62FF4ED4u, 0x9B7A25E9u, 0x0325A071u, 0xFAA0CB4Cu,
    0x64B40E37u, 0x9D31650Au, 0x056EE092u, 0xFCEB8BAFu, 0xA701D37Du, 0x5E84B840u,
    0xC6DB3DD8u, 0x3F5E56E5u, 0x710F8C7Cu, 0x888AE741u, 0x10D562D9u, 0xE95009E4u,
    0xB2BA5136u, 0x4B3F3A0Bu, 0xD360BF93u, 0x2AE5D4AEu, 0x4FC30AA1u, 0xB646619Cu,
    0x2E19E404u, 0xD79C8F39u, 0x8C76D7EBu, 0x75F3BCD6u, 0xEDAC394Eu, 0x14295273u,
    0x5A7888EAu, 0xA3FDE3D7u, 0x3BA2664Fu, 0xC2270D72u, 0x99CD55A0u, 0x60483E9Du,
    0xF817BB05u, 0x0192D038u, 0x325A071Bu, 0xCBDF6C26u, 0x5380E9BEu, 0xAA058283u,
    0xF1EFDA51u, 0x086AB16Cu, 0x903534F4u, 0x69B05FC9u, 0x27E18550u, 0xDE64EE6Du,
    0x463B6BF5u, 0xBFBE00C8u, 0xE454581Au, 0x1DD13327u, 0x858EB6BFu, 0x7C0BDD82u,
    0x192D038Du, 0xE0A868B0u, 0x78F7ED28u, 0x81728615u, 0xDA98DEC7u, 0x231DB5FAu,
    0xBB423062u, 0x42C75B5Fu, 0x0C9681C6u, 0xF513EAFBu, 0x6D4C6F63u, 0x94C9045Eu,
    0xCF235C8Cu, 0x36A637B1u, 0xAEF9B229u, 0x577CD914u,
};
inline uint32_t crcEpochTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionTablePacked: reflected CRC table for polynomial 0xA427C24D.
static const uint32_t kRegionTablePacked[256] = {
    0x00000000u, 0x54EA0FB9u, 0xA9D41F72u, 0xFD3E10CBu, 0x1BE7BA7Fu, 0x4F0DB5C6u,
    0xB233A50Du, 0xE6D9AAB4u, 0x37CF74FEu, 0x63257B47u, 0x9E1B6B8Cu, 0xCAF16435u,
    0x2C28CE81u, 0x78C2C138u, 0x85FCD1F3u, 0xD116DE4Au, 0x6F9EE9FCu, 0x3B74E645u,
    0xC64AF68Eu, 0x92A0F937u, 0x74795383u, 0x20935C3Au, 0xDDAD4CF1u, 0x89474348u,
    0x58519D02u, 0x0CBB92BBu, 0xF1858270u, 0xA56F8DC9u, 0x43B6277Du, 0x175C28C4u,
    0xEA62380Fu, 0xBE8837B6u, 0xDF3DD3F8u, 0x8BD7DC41u, 0x76E9CC8Au, 0x2203C333u,
    0xC4DA6987u, 0x9030663Eu, 0x6D0E76F5u, 0x39E4794Cu, 0xE8F2A706u, 0xBC18A8BFu,
    0x4126B874u, 0x15CCB7CDu, 0xF3151D79u, 0xA7FF12C0u, 0x5AC1020Bu, 0x0E2B0DB2u,
    0xB0A33A04u, 0xE44935BDu, 0x19772576u, 0x4D9D2ACFu, 0xAB44807Bu, 0xFFAE8FC2u,
    0x02909F09u, 0x567A90B0u, 0x876C4EFAu, 0xD3864143u, 0x2EB85188u, 0x7A525E31u,
    0x9C8BF485u, 0xC861FB3Cu, 0x355FEBF7u, 0x61B5E44Eu, 0xF634236Bu, 0xA2DE2CD2u,
    0x5FE03C19u, 0x0B0A33A0u, 0xEDD39914u, 0xB93996ADu, 0x44078666u, 0x10ED89DFu,
    0xC1FB5795u, 0x9511582Cu, 0x682F48E7u, 0x3CC5475Eu, 0xDA1CEDEAu, 0x8EF6E253u,
    0x73C8F298u, 0x2722FD21u, 0x99AACA97u, 0xCD40C52Eu, 0x307ED5E5u, 0x6494DA5Cu,
    0x824D70E8u, 0xD6A77F51u, 0x2B996F9Au, 0x7F736023u, 0xAE65BE69u, 0xFA8FB1D0u,
    0x07B1A11Bu, 0x535BAEA2u, 0xB5820416u, 0xE1680BAFu, 0x1C561B64u, 0x48BC14DDu,
    0x2909F093u, 0x7DE3FF2Au, 0x80DDEFE1u, 0xD437E058u, 0x32EE4AECu, 0x66044555u,
    0x9B3A559Eu, 0xCFD05A27u, 0x1EC6846Du, 0x4A2C8BD4u, 0xB7129B1Fu, 0xE3F894A6u,
    0x05213E12u, 0x51CB31ABu, 0xACF52160u, 0xF81F2ED9u, 0x4697196Fu, 0x127D16D6u,
    0xEF43061Du, 0xBBA909A4u, 0x5D70A310u, 0x099AACA9u, 0xF4A4BC62u, 0xA04EB3DBu,
    0x71586D91u, 0x25B26228u, 0xD88C72E3u, 0x8C667D5Au, 0x6ABFD7EEu, 0x3E55D857u,
    0xC36BC89Cu, 0x9781C725u, 0xA427C24Du, 0xF0CDCDF4u, 0x0DF3DD3Fu, 0x5919D286u,
    0xBFC07832u, 0xEB2A778Bu, 0x16146740u, 0x42FE68F9u, 0x93E8B6B3u, 0xC702B90Au,
    0x3A3CA9C1u, 0x6ED6A678u, 0x880F0CCCu, 0xDCE50375u, 0x21DB13BEu, 0x75311C07u,
    0xCBB92BB1u, 0x9F532408u, 0x626D34C3u, 0x36873B7Au, 0xD05E91CEu, 0x84B49E77u,
    0x798A8EBCu, 0x2D608105u, 0xFC765F4Fu, 0xA89C50F6u, 0x55A2403Du, 0x01484F84u,
    0xE791E530u, 0xB37BEA89u, 0x4E45FA42u, 0x1AAFF5FBu, 0x7B1A11B5u, 0x2FF01E0Cu,
    0xD2CE0EC7u, 0x8624017Eu, 0x60FDABCAu, 0x3417A473u, 0xC929B4B8u, 0x9DC3BB01u,
    0x4CD5654Bu, 0x183F6AF2u, 0xE5017A39u, 0xB1EB7580u, 0x5732DF34u, 0x03D8D08Du,
    0xFEE6C046u, 0xAA0CCFFFu, 0x1484F849u, 0x406EF7F0u, 0xBD50E73Bu, 0xE9BAE882u,
    0x0F634236u, 0x5B894D8Fu, 0xA6B75D44u, 0xF25D52FDu, 0x234B8CB7u, 0x77A1830Eu,
    0x8A9F93C5u, 0xDE759C7Cu, 0x38AC36C8u, 0x6C463971u, 0x917829BAu, 0xC5922603u,
    0x5213E126u, 0x06F9EE9Fu, 0xFBC7FE54u, 0xAF2DF1EDu, 0x49F45B59u, 0x1D1E54E0u,
    0xE020442Bu, 0xB4CA4B92u, 0x65DC95D8u, 0x31369A61u, 0xCC088AAAu, 0x98E28513u,
    0x7E3B2FA7u, 0x2AD1201Eu, 0xD7EF30D5u, 0x83053F6Cu, 0x3D8D08DAu, 0x69670763u,
    0x945917A8u, 0xC0B31811u, 0x266AB2A5u, 0x7280BD1Cu, 0x8FBEADD7u, 0xDB54A26Eu,
    0x0A427C24u, 0x5EA8739Du, 0xA3966356u, 0xF77C6CEFu, 0x11A5C65Bu, 0x454FC9E2u,
    0xB871D929u, 0xEC9BD690u, 0x8D2E32DEu, 0xD9C43D67u, 0x24FA2DACu, 0x70102215u,
    0x96C988A1u, 0xC2238718u, 0x3F1D97D3u, 0x6BF7986Au, 0xBAE14620u, 0xEE0B4999u,
    0x13355952u, 0x47DF56EBu, 0xA106FC5Fu, 0xF5ECF3E6u, 0x08D2E32Du, 0x5C38EC94u,
    0xE2B0DB22u, 0xB65AD49Bu, 0x4B64C450u, 0x1F8ECBE9u, 0xF957615Du, 0xADBD6EE4u,
    0x50837E2Fu, 0x04697196u, 0xD57FAFDCu, 0x8195A065u, 0x7CABB0AEu, 0x2841BF17u,
    0xCE9815A3u, 0x9A721A1Au, 0x674C0AD1u, 0x33A60568u,
};
inline uint32_t crcRegionTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputAllocatorShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputAllocatorShared {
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// LaneTable: reflected CRC table for polynomial 0xE745E809.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0xD5897FBBu, 0x65992F65u, 0xB01050DEu, 0xCB325ECAu, 0x1EBB2171u,
    0xAEAB71AFu, 0x7B220E14u, 0x58EF6D87u, 0x8D66123Cu, 0x3D7642E2u, 0xE8FF3D59u,
    0x93DD334Du, 0x46544CF6u, 0xF6441C28u, 0x23CD6393u, 0xB1DEDB0Eu, 0x6457A4B5u,
    0xD447F46Bu, 0x01CE8BD0u, 0x7AEC85C4u, 0xAF65FA7Fu, 0x1F75AAA1u, 0xCAFCD51Au,
    0xE931B689u, 0x3CB8C932u, 0x8CA899ECu, 0x5921E657u, 0x2203E843u, 0xF78A97F8u,
    0x479AC726u, 0x9213B89Du, 0xAD36660Fu, 0x78BF19B4u, 0xC8AF496Au, 0x1D2636D1u,
    0x660438C5u, 0xB38D477Eu, 0x039D17A0u, 0xD614681Bu, 0xF5D90B88u, 0x20507433u,
    0x904024EDu, 0x45C95B56u, 0x3EEB5542u, 0xEB622AF9u, 0x5B727A27u, 0x8EFB059Cu,
    0x1CE8BD01u, 0xC961C2BAu, 0x79719264u, 0xACF8EDDFu, 0xD7DAE3CBu, 0x02539C70u,
    0xB243CCAEu, 0x67CAB315u, 0x4407D086u, 0x918EAF3Du, 0x219EFFE3u, 0xF4178058u,
    0x8F358E4Cu, 0x5ABCF1F7u, 0xEAACA129u, 0x3F25DE92u, 0x94E71C0Du, 0x416E63B6u,
    0xF17E3368u, 0x24F74CD3u, 0x5FD542C7u, 0x8A5C3D7Cu, 0x3A4C6DA2u, 0xEFC51219u,
    0xCC08718Au, 0x19810E31u, 0xA9915EEFu, 0x7C182154u, 0x073A2F40u, 0xD2B350FBu,
    0x62A30025u, 0xB72A7F9Eu, 0x2539C703u, 0xF0B0B8B8u, 0x40A0E866u, 0x952997DDu,
    0xEE0B99C9u, 0x3B82E672u, 0x8B92B6ACu, 0x5E1BC917u, 0x7DD6AA84u, 0xA85FD53Fu,
    0x184F85E1u, 0xCDC6FA5Au, 0xB6E4F44Eu, 0x636D8BF5u, 0xD37DDB2Bu, 0x06F4A490u,
    0x39D17A02u, 0xEC5805B9u, 0x5C485567u, 0x89C12ADCu, 0xF2E324C8u, 0x276A5B73u,
    0x977A0BADu, 0x42F37416u, 0x613E1785u, 0xB4B7683Eu, 0x04A738E0u, 0xD12E475Bu,
    0xAA0C494Fu, 0x7F8536F4u, 0xCF95662Au, 0x1A1C1991u, 0x880FA10Cu, 0x5D86DEB7u,
    0xED968E69u, 0x381FF1D2u, 0x433DFFC6u, 0x96B4807Du, 0x26A4D0A3u, 0xF32DAF18u,
    0xD0E0CC8Bu, 0x0569B330u, 0xB579E3EEu, 0x60F09C55u, 0x1BD29241u, 0xCE5BEDFAu,
    0x7E4BBD24u, 0xABC2C29Fu, 0xE745E809u, 0x32CC97B2u, 0x82DCC76Cu, 0x5755B8D7u,
    0x2C77B6C3u, 0xF9FEC978u, 0x49EE99A6u, 0x9C67E61Du, 0xBFAA858Eu, 0x6A23FA35u,
    0xDA33AAEBu, 0x0FBAD550u, 0x7498DB44u, 0xA111A4FFu, 0x1101F421u, 0xC4888B9Au,
    0x569B3307u, 0x83124CBCu, 0x33021C62u, 0xE68B63D9u, 0x9DA96DCDu, 0x48201276u,
    0xF83042A8u, 0x2DB93D13u, 0x0E745E80u, 0xDBFD213Bu, 0x6BED71E5u, 0xBE640E5Eu,
    0xC546004Au, 0x10CF7FF1u, 0xA0DF2F2Fu, 0x75565094u, 0x4A738E06u, 0x9FFAF1BDu,
    0x2FEAA163u, 0xFA63DED8u, 0x8141D0CCu, 0x54C8AF77u, 0xE4D8FFA9u, 0x31518012u,
    0x129CE381u, 0xC7159C3Au, 0x7705CCE4u, 0xA28CB35Fu, 0xD9AEBD4Bu, 0x0C27C2F0u,
    0xBC37922Eu, 0x69BEED95u, 0xFBAD5508u, 0x2E242AB3u, 0x9E347A6Du, 0x4BBD05D6u,
    0x309F0BC2u, 0xE5167479u, 0x550624A7u, 0x808F5B1Cu, 0xA342388Fu, 0x76CB4734u,
    0xC6DB17EAu, 0x13526851u, 0x68706645u, 0xBDF919FEu, 0x0DE94920u, 0xD860369Bu,
    0x73A2F404u, 0xA62B8BBFu, 0x163BDB61u, 0xC3B2A4DAu, 0xB890AACEu, 0x6D19D575u,
    0xDD0985ABu, 0x0880FA10u, 0x2B4D9983u, 0xFEC4E638u, 0x4ED4B6E6u, 0x9B5DC95Du,
    0xE07FC749u, 0x35F6B8F2u, 0x85E6E82Cu, 0x506F9797u, 0xC27C2F0Au, 0x17F550B1u,
    0xA7E5006Fu, 0x726C7FD4u, 0x094E71C0u, 0xDCC70E7Bu, 0x6CD75EA5u, 0xB95E211Eu,
    0x9A93428Du, 0x4F1A3D36u, 0xFF0A6DE8u, 0x2A831253u, 0x51A11C47u, 0x842863FCu,
    0x34383322u, 0xE1B14C99u, 0xDE94920Bu, 0x0B1DEDB0u, 0xBB0DBD6Eu, 0x6E84C2D5u,
    0x15A6CCC1u, 0xC02FB37Au, 0x703FE3A4u, 0xA5B69C1Fu, 0x867BFF8Cu, 0x53F28037u,
    0xE3E2D0E9u, 0x366BAF52u, 0x4D49A146u, 0x98C0DEFDu, 0x28D08E23u, 0xFD59F198u,
    0x6F4A4905u, 0xBAC336BEu, 0x0AD36660u, 0xDF5A19DBu, 0xA47817CFu, 0x71F16874u,
    0xC1E138AAu, 0x14684711u, 0x37A52482u, 0xE22C5B39u, 0x523C0BE7u, 0x87B5745Cu,
    0xFC977A48u, 0x291E05F3u, 0x990E552Du, 0x4C872A96u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelMixerLite: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceChannelMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ChannelMixerLite {
public:
    void add(const VoiceChannelMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceChannelMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceChannelMixerLite> voices_;
};

// TokenTableEx: reflected CRC table for polynomial 0x5EBEC61B.
static const uint32_t kTokenTableEx[256] = {
    0x00000000u, 0x1383DB73u, 0x2707B6E6u, 0x34846D95u, 0x4E0F6DCCu, 0x5D8CB6BFu,
    0x6908DB2Au, 0x7A8B0059u, 0x216357AFu, 0x32E08CDCu, 0x0664E149u, 0x15E73A3Au,
    0x6F6C3A63u, 0x7CEFE110u, 0x486B8C85u, 0x5BE857F6u, 0x42C6AF5Eu, 0x5145742Du,
    0x65C119B8u, 0x7642C2CBu, 0x0CC9C292u, 0x1F4A19E1u, 0x2BCE7474u, 0x384DAF07u,
    0x63A5F8F1u, 0x70262382u, 0x44A24E17u, 0x57219564u, 0x2DAA953Du, 0x3E294E4Eu,
    0x0AAD23DBu, 0x192EF8A8u, 0x38F0D28Bu, 0x2B7309F8u, 0x1FF7646Du, 0x0C74BF1Eu,
    0x76FFBF47u, 0x657C6434u, 0x51F809A1u, 0x427BD2D2u, 0x19938524u, 0x0A105E57u,
    0x3E9433C2u, 0x2D17E8B1u, 0x579CE8E8u, 0x441F339Bu, 0x709B5E0Eu, 0x6318857Du,
    0x7A367DD5u, 0x69B5A6A6u, 0x5D31CB33u, 0x4EB21040u, 0x34391019u, 0x27BACB6Au,
    0x133EA6FFu, 0x00BD7D8Cu, 0x5B552A7Au, 0x48D6F109u, 0x7C529C9Cu, 0x6FD147EFu,
    0x155A47B6u, 0x06D99CC5u, 0x325DF150u, 0x21DE2A23u, 0x71E1A516u, 0x62627E65u,
    0x56E613F0u, 0x4565C883u, 0x3FEEC8DAu, 0x2C6D13A9u, 0x18E97E3Cu, 0x0B6AA54Fu,
    0x5082F2B9u, 0x430129CAu, 0x7785445Fu, 0x64069F2Cu, 0x1E8D9F75u, 0x0D0E4406u,
    0x398A2993u, 0x2A09F2E0u, 0x33270A48u, 0x20A4D13Bu, 0x1420BCAEu, 0x07A367DDu,
    0x7D286784u, 0x6EABBCF7u, 0x5A2FD162u, 0x49AC0A11u, 0x12445DE7u, 0x01C78694u,
    0x3543EB01u, 0x26C03072u, 0x5C4B302Bu, 0x4FC8EB58u, 0x7B4C86CDu, 0x68CF5DBEu,
    0x4911779Du, 0x5A92ACEEu, 0x6E16C17Bu, 0x7D951A08u, 0x071E1A51u, 0x149DC122u,
    0x2019ACB7u, 0x339A77C4u, 0x68722032u, 0x7BF1FB41u, 0x4F7596D4u, 0x5CF64DA7u,
    0x267D4DFEu, 0x35FE968Du, 0x017AFB18u, 0x12F9206Bu, 0x0BD7D8C3u, 0x185403B0u,
    0x2CD06E25u, 0x3F53B556u, 0x45D8B50Fu, 0x565B6E7Cu, 0x62DF03E9u, 0x715CD89Au,
    0x2AB48F6Cu, 0x3937541Fu, 0x0DB3398Au, 0x1E30E2F9u, 0x64BBE2A0u, 0x773839D3u,
    0x43BC5446u, 0x503F8F35u, 0x5EBEC61Bu, 0x4D3D1D68u, 0x79B970FDu, 0x6A3AAB8Eu,
    0x10B1ABD7u, 0x033270A4u, 0x37B61D31u, 0x2435C642u, 0x7FDD91B4u, 0x6C5E4AC7u,
    0x58DA2752u, 0x4B59FC21u, 0x31D2FC78u, 0x2251270Bu, 0x16D54A9Eu, 0x055691EDu,
    0x1C786945u, 0x0FFBB236u, 0x3B7FDFA3u, 0x28FC04D0u, 0x52770489u, 0x41F4DFFAu,
    0x7570B26Fu, 0x66F3691Cu, 0x3D1B3EEAu, 0x2E98E599u, 0x1A1C880Cu, 0x099F537Fu,
    0x73145326u, 0x60978855u, 0x5413E5C0u, 0x47903EB3u, 0x664E1490u, 0x75CDCFE3u,
    0x4149A276u, 0x52CA7905u, 0x2841795Cu, 0x3BC2A22Fu, 0x0F46CFBAu, 0x1CC514C9u,
    0x472D433Fu, 0x54AE984Cu, 0x602AF5D9u, 0x73A92EAAu, 0x09222EF3u, 0x1AA1F580u,
    0x2E259815u, 0x3DA64366u, 0x2488BBCEu, 0x370B60BDu, 0x038F0D28u, 0x100CD65Bu,
    0x6A87D602u, 0x79040D71u, 0x4D8060E4u, 0x5E03BB97u, 0x05EBEC61u, 0x16683712u,
    0x22EC5A87u, 0x316F81F4u, 0x4BE481ADu, 0x58675ADEu, 0x6CE3374Bu, 0x7F60EC38u,
    0x2F5F630Du, 0x3CDCB87Eu, 0x0858D5EBu, 0x1BDB0E98u, 0x61500EC1u, 0x72D3D5B2u,
    0x4657B827u, 0x55D46354u, 0x0E3C34A2u, 0x1DBFEFD1u, 0x293B8244u, 0x3AB85937u,
    0x4033596Eu, 0x53B0821Du, 0x6734EF88u, 0x74B734FBu, 0x6D99CC53u, 0x7E1A1720u,
    0x4A9E7AB5u, 0x591DA1C6u, 0x2396A19Fu, 0x30157AECu, 0x04911779u, 0x1712CC0Au,
    0x4CFA9BFCu, 0x5F79408Fu, 0x6BFD2D1Au, 0x787EF669u, 0x02F5F630u, 0x11762D43u,
    0x25F240D6u, 0x36719BA5u, 0x17AFB186u, 0x042C6AF5u, 0x30A80760u, 0x232BDC13u,
    0x59A0DC4Au, 0x4A230739u, 0x7EA76AACu, 0x6D24B1DFu, 0x36CCE629u, 0x254F3D5Au,
    0x11CB50CFu, 0x02488BBCu, 0x78C38BE5u, 0x6B405096u, 0x5FC43D03u, 0x4C47E670u,
    0x55691ED8u, 0x46EAC5ABu, 0x726EA83Eu, 0x61ED734Du, 0x1B667314u, 0x08E5A867u,
    0x3C61C5F2u, 0x2FE21E81u, 0x740A4977u, 0x67899204u, 0x530DFF91u, 0x408E24E2u,
    0x3A0524BBu, 0x2986FFC8u, 0x1D02925Du, 0x0E81492Eu,
};
inline uint32_t crcTokenTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactTable: reflected CRC table for polynomial 0x746E8879.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x4B8537B0u, 0x7FD77F93u, 0x34524823u, 0x1773EFD5u, 0x5CF6D865u,
    0x68A49046u, 0x2321A7F6u, 0x2EE7DFAAu, 0x6562E81Au, 0x5130A039u, 0x1AB59789u,
    0x3994307Fu, 0x721107CFu, 0x46434FECu, 0x0DC6785Cu, 0x5DCFBF54u, 0x164A88E4u,
    0x2218C0C7u, 0x699DF777u, 0x4ABC5081u, 0x01396731u, 0x356B2F12u, 0x7EEE18A2u,
    0x732860FEu, 0x38AD574Eu, 0x0CFF1F6Du, 0x477A28DDu, 0x645B8F2Bu, 0x2FDEB89Bu,
    0x1B8CF0B8u, 0x5009C708u, 0x53426E5Bu, 0x18C759EBu, 0x2C9511C8u, 0x67102678u,
    0x4431818Eu, 0x0FB4B63Eu, 0x3BE6FE1Du, 0x7063C9ADu, 0x7DA5B1F1u, 0x36208641u,
    0x0272CE62u, 0x49F7F9D2u, 0x6AD65E24u, 0x21536994u, 0x150121B7u, 0x5E841607u,
    0x0E8DD10Fu, 0x4508E6BFu, 0x715AAE9Cu, 0x3ADF992Cu, 0x19FE3EDAu, 0x527B096Au,
    0x66294149u, 0x2DAC76F9u, 0x206A0EA5u, 0x6BEF3915u, 0x5FBD7136u, 0x14384686u,
    0x3719E170u, 0x7C9CD6C0u, 0x48CE9EE3u, 0x034BA953u, 0x4E59CC45u, 0x05DCFBF5u,
    0x318EB3D6u, 0x7A0B8466u, 0x592A2390u, 0x12AF1420u, 0x26FD5C03u, 0x6D786BB3u,
    0x60BE13EFu, 0x2B3B245Fu, 0x1F696C7Cu, 0x54EC5BCCu, 0x77CDFC3Au, 0x3C48CB8Au,
    0x081A83A9u, 0x439FB419u, 0x13967311u, 0x581344A1u, 0x6C410C82u, 0x27C43B32u,
    0x04E59CC4u, 0x4F60AB74u, 0x7B32E357u, 0x30B7D4E7u, 0x3D71ACBBu, 0x76F49B0Bu,
    0x42A6D328u, 0x0923E498u, 0x2A02436Eu, 0x618774DEu, 0x55D53CFDu, 0x1E500B4Du,
    0x1D1BA21Eu, 0x569E95AEu, 0x62CCDD8Du, 0x2949EA3Du, 0x0A684DCBu, 0x41ED7A7Bu,
    0x75BF3258u, 0x3E3A05E8u, 0x33FC7DB4u, 0x78794A04u, 0x4C2B0227u, 0x07AE3597u,
    0x248F9261u, 0x6F0AA5D1u, 0x5B58EDF2u, 0x10DDDA42u, 0x40D41D4Au, 0x0B512AFAu,
    0x3F0362D9u, 0x74865569u, 0x57A7F29Fu, 0x1C22C52Fu, 0x28708D0Cu, 0x63F5BABCu,
    0x6E33C2E0u, 0x25B6F550u, 0x11E4BD73u, 0x5A618AC3u, 0x79402D35u, 0x32C51A85u,
    0x069752A6u, 0x4D126516u, 0x746E8879u, 0x3FEBBFC9u, 0x0BB9F7EAu, 0x403CC05Au,
    0x631D67ACu, 0x2898501Cu, 0x1CCA183Fu, 0x574F2F8Fu, 0x5A8957D3u, 0x110C6063u,
    0x255E2840u, 0x6EDB1FF0u, 0x4DFAB806u, 0x067F8FB6u, 0x322DC795u, 0x79A8F025u,
    0x29A1372Du, 0x6224009Du, 0x567648BEu, 0x1DF37F0Eu, 0x3ED2D8F8u, 0x7557EF48u,
    0x4105A76Bu, 0x0A8090DBu, 0x0746E887u, 0x4CC3DF37u, 0x78919714u, 0x3314A0A4u,
    0x10350752u, 0x5BB030E2u, 0x6FE278C1u, 0x24674F71u, 0x272CE622u, 0x6CA9D192u,
    0x58FB99B1u, 0x137EAE01u, 0x305F09F7u, 0x7BDA3E47u, 0x4F887664u, 0x040D41D4u,
    0x09CB3988u, 0x424E0E38u, 0x761C461Bu, 0x3D9971ABu, 0x1EB8D65Du, 0x553DE1EDu,
    0x616FA9CEu, 0x2AEA9E7Eu, 0x7AE35976u, 0x31666EC6u, 0x053426E5u, 0x4EB11155u,
    0x6D90B6A3u, 0x26158113u, 0x1247C930u, 0x59C2FE80u, 0x540486DCu, 0x1F81B16Cu,
    0x2BD3F94Fu, 0x6056CEFFu, 0x43776909u, 0x08F25EB9u, 0x3CA0169Au, 0x7725212Au,
    0x3A37443Cu, 0x71B2738Cu, 0x45E03BAFu, 0x0E650C1Fu, 0x2D44ABE9u, 0x66C19C59u,
    0x5293D47Au, 0x1916E3CAu, 0x14D09B96u, 0x5F55AC26u, 0x6B07E405u, 0x2082D3B5u,
    0x03A37443u, 0x482643F3u, 0x7C740BD0u, 0x37F13C60u, 0x67F8FB68u, 0x2C7DCCD8u,
    0x182F84FBu, 0x53AAB34Bu, 0x708B14BDu, 0x3B0E230Du, 0x0F5C6B2Eu, 0x44D95C9Eu,
    0x491F24C2u, 0x029A1372u, 0x36C85B51u, 0x7D4D6CE1u, 0x5E6CCB17u, 0x15E9FCA7u,
    0x21BBB484u, 0x6A3E8334u, 0x69752A67u, 0x22F01DD7u, 0x16A255F4u, 0x5D276244u,
    0x7E06C5B2u, 0x3583F202u, 0x01D1BA21u, 0x4A548D91u, 0x4792F5CDu, 0x0C17C27Du,
    0x38458A5Eu, 0x73C0BDEEu, 0x50E11A18u, 0x1B642DA8u, 0x2F36658Bu, 0x64B3523Bu,
    0x34BA9533u, 0x7F3FA283u, 0x4B6DEAA0u, 0x00E8DD10u, 0x23C97AE6u, 0x684C4D56u,
    0x5C1E0575u, 0x179B32C5u, 0x1A5D4A99u, 0x51D87D29u, 0x658A350Au, 0x2E0F02BAu,
    0x0D2EA54Cu, 0x46AB92FCu, 0x72F9DADFu, 0x397CED6Fu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
