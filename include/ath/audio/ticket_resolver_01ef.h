// include/ath/audio/ticket_resolver_01ef.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <vector>
#include <memory>
#include <new>
#include <functional>
#include <cstring>
#include <thread>
#include <cstdlib>
#include <string>
#include <cstdint>
#include "ath/audio/ticket_resolver_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_01ef = "41.30-beta";

// SlotCursorFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotCursorFast {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class BoneModeMt : uint16_t {
    Draining = 0,
    Ducked = 2,
    Looping = 4,
    Duplicate = 12,
    Interpolated = 5,
    Authoritative = 10,
    Resolved = 6,
    Sensor = 7,
    OneShot = 32,
    Retired = 9,
    Pending = 11,
    Streaming = 44,
    Unreliable = 13,
    Lost = 26,
    Reliable = 56,
    Closed = 15,
    Shared = 64,
    Muted = 17,
    Stalled = 18,
    Awake = 19,
    Staged = 80,
    Active = 42,
    Ordered = 22,
    Visible = 23,
    Open = 96,
    Late = 25,
    Resident = 27,
    Dynamic = 28,
    Sleeping = 29,
    Unique = 30,
    Locked = 31
};
inline const char* toString(BoneModeMt v) {
    switch (v) {
        case BoneModeMt::Draining: return "Draining";
        case BoneModeMt::Ducked: return "Ducked";
        case BoneModeMt::Looping: return "Looping";
        case BoneModeMt::Duplicate: return "Duplicate";
        case BoneModeMt::Interpolated: return "Interpolated";
        case BoneModeMt::Authoritative: return "Authoritative";
        case BoneModeMt::Resolved: return "Resolved";
        case BoneModeMt::Sensor: return "Sensor";
        case BoneModeMt::OneShot: return "OneShot";
        case BoneModeMt::Retired: return "Retired";
        case BoneModeMt::Pending: return "Pending";
        case BoneModeMt::Streaming: return "Streaming";
        case BoneModeMt::Unreliable: return "Unreliable";
        case BoneModeMt::Lost: return "Lost";
        case BoneModeMt::Reliable: return "Reliable";
        case BoneModeMt::Closed: return "Closed";
        case BoneModeMt::Shared: return "Shared";
        case BoneModeMt::Muted: return "Muted";
        case BoneModeMt::Stalled: return "Stalled";
        case BoneModeMt::Awake: return "Awake";
        case BoneModeMt::Staged: return "Staged";
        case BoneModeMt::Active: return "Active";
        case BoneModeMt::Ordered: return "Ordered";
        case BoneModeMt::Visible: return "Visible";
        case BoneModeMt::Open: return "Open";
        case BoneModeMt::Late: return "Late";
        case BoneModeMt::Resident: return "Resident";
        case BoneModeMt::Dynamic: return "Dynamic";
        case BoneModeMt::Sleeping: return "Sleeping";
        case BoneModeMt::Unique: return "Unique";
        case BoneModeMt::Locked: return "Locked";
    }
    return "?";
}

// SpanTable: reflected CRC table for polynomial 0xF5F10F29.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0xB8B975DEu, 0x9A90F5EFu, 0x22298031u, 0xDEC3F58Du, 0x667A8053u,
    0x44530062u, 0xFCEA75BCu, 0x5665F549u, 0xEEDC8097u, 0xCCF500A6u, 0x744C7578u,
    0x88A600C4u, 0x301F751Au, 0x1236F52Bu, 0xAA8F80F5u, 0xACCBEA92u, 0x14729F4Cu,
    0x365B1F7Du, 0x8EE26AA3u, 0x72081F1Fu, 0xCAB16AC1u, 0xE898EAF0u, 0x50219F2Eu,
    0xFAAE1FDBu, 0x42176A05u, 0x603EEA34u, 0xD8879FEAu, 0x246DEA56u, 0x9CD49F88u,
    0xBEFD1FB9u, 0x06446A67u, 0xB275CB77u, 0x0ACCBEA9u, 0x28E53E98u, 0x905C4B46u,
    0x6CB63EFAu, 0xD40F4B24u, 0xF626CB15u, 0x4E9FBECBu, 0xE4103E3Eu, 0x5CA94BE0u,
    0x7E80CBD1u, 0xC639BE0Fu, 0x3AD3CBB3u, 0x826ABE6Du, 0xA0433E5Cu, 0x18FA4B82u,
    0x1EBE21E5u, 0xA607543Bu, 0x842ED40Au, 0x3C97A1D4u, 0xC07DD468u, 0x78C4A1B6u,
    0x5AED2187u, 0xE2545459u, 0x48DBD4ACu, 0xF062A172u, 0xD24B2143u, 0x6AF2549Du,
    0x96182121u, 0x2EA154FFu, 0x0C88D4CEu, 0xB431A110u, 0x8F0988BDu, 0x37B0FD63u,
    0x15997D52u, 0xAD20088Cu, 0x51CA7D30u, 0xE97308EEu, 0xCB5A88DFu, 0x73E3FD01u,
    0xD96C7DF4u, 0x61D5082Au, 0x43FC881Bu, 0xFB45FDC5u, 0x07AF8879u, 0xBF16FDA7u,
    0x9D3F7D96u, 0x25860848u, 0x23C2622Fu, 0x9B7B17F1u, 0xB95297C0u, 0x01EBE21Eu,
    0xFD0197A2u, 0x45B8E27Cu, 0x6791624Du, 0xDF281793u, 0x75A79766u, 0xCD1EE2B8u,
    0xEF376289u, 0x578E1757u, 0xAB6462EBu, 0x13DD1735u, 0x31F49704u, 0x894DE2DAu,
    0x3D7C43CAu, 0x85C53614u, 0xA7ECB625u, 0x1F55C3FBu, 0xE3BFB647u, 0x5B06C399u,
    0x792F43A8u, 0xC1963676u, 0x6B19B683u, 0xD3A0C35Du, 0xF189436Cu, 0x493036B2u,
    0xB5DA430Eu, 0x0D6336D0u, 0x2F4AB6E1u, 0x97F3C33Fu, 0x91B7A958u, 0x290EDC86u,
    0x0B275CB7u, 0xB39E2969u, 0x4F745CD5u, 0xF7CD290Bu, 0xD5E4A93Au, 0x6D5DDCE4u,
    0xC7D25C11u, 0x7F6B29CFu, 0x5D42A9FEu, 0xE5FBDC20u, 0x1911A99Cu, 0xA1A8DC42u,
    0x83815C73u, 0x3B3829ADu, 0xF5F10F29u, 0x4D487AF7u, 0x6F61FAC6u, 0xD7D88F18u,
    0x2B32FAA4u, 0x938B8F7Au, 0xB1A20F4Bu, 0x091B7A95u, 0xA394FA60u, 0x1B2D8FBEu,
    0x39040F8Fu, 0x81BD7A51u, 0x7D570FEDu, 0xC5EE7A33u, 0xE7C7FA02u, 0x5F7E8FDCu,
    0x593AE5BBu, 0xE1839065u, 0xC3AA1054u, 0x7B13658Au, 0x87F91036u, 0x3F4065E8u,
    0x1D69E5D9u, 0xA5D09007u, 0x0F5F10F2u, 0xB7E6652Cu, 0x95CFE51Du, 0x2D7690C3u,
    0xD19CE57Fu, 0x692590A1u, 0x4B0C1090u, 0xF3B5654Eu, 0x4784C45Eu, 0xFF3DB180u,
    0xDD1431B1u, 0x65AD446Fu, 0x994731D3u, 0x21FE440Du, 0x03D7C43Cu, 0xBB6EB1E2u,
    0x11E13117u, 0xA95844C9u, 0x8B71C4F8u, 0x33C8B126u, 0xCF22C49Au, 0x779BB144u,
    0x55B23175u, 0xED0B44ABu, 0xEB4F2ECCu, 0x53F65B12u, 0x71DFDB23u, 0xC966AEFDu,
    0x358CDB41u, 0x8D35AE9Fu, 0xAF1C2EAEu, 0x17A55B70u, 0xBD2ADB85u, 0x0593AE5Bu,
    0x27BA2E6Au, 0x9F035BB4u, 0x63E92E08u, 0xDB505BD6u, 0xF979DBE7u, 0x41C0AE39u,
    0x7AF88794u, 0xC241F24Au, 0xE068727Bu, 0x58D107A5u, 0xA43B7219u, 0x1C8207C7u,
    0x3EAB87F6u, 0x8612F228u, 0x2C9D72DDu, 0x94240703u, 0xB60D8732u, 0x0EB4F2ECu,
    0xF25E8750u, 0x4AE7F28Eu, 0x68CE72BFu, 0xD0770761u, 0xD6336D06u, 0x6E8A18D8u,
    0x4CA398E9u, 0xF41AED37u, 0x08F0988Bu, 0xB049ED55u, 0x92606D64u, 0x2AD918BAu,
    0x8056984Fu, 0x38EFED91u, 0x1AC66DA0u, 0xA27F187Eu, 0x5E956DC2u, 0xE62C181Cu,
    0xC405982Du, 0x7CBCEDF3u, 0xC88D4CE3u, 0x7034393Du, 0x521DB90Cu, 0xEAA4CCD2u,
    0x164EB96Eu, 0xAEF7CCB0u, 0x8CDE4C81u, 0x3467395Fu, 0x9EE8B9AAu, 0x2651CC74u,
    0x04784C45u, 0xBCC1399Bu, 0x402B4C27u, 0xF89239F9u, 0xDABBB9C8u, 0x6202CC16u,
    0x6446A671u, 0xDCFFD3AFu, 0xFED6539Eu, 0x466F2640u, 0xBA8553FCu, 0x023C2622u,
    0x2015A613u, 0x98ACD3CDu, 0x32235338u, 0x8A9A26E6u, 0xA8B3A6D7u, 0x100AD309u,
    0xECE0A6B5u, 0x5459D36Bu, 0x7670535Au, 0xCEC92684u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TokenStateEx : uint16_t {
    Dirty = 0,
    Retired = 4,
    Muted = 2,
    Ordered = 3,
    Queued = 5,
    Duplicate = 6,
    Clean = 7,
    OneShot = 8,
    Interpolated = 9,
    Draining = 10,
    Idle = 40,
    Trigger = 11,
    Active = 12,
    None = 52
};
inline const char* toString(TokenStateEx v) {
    switch (v) {
        case TokenStateEx::Dirty: return "Dirty";
        case TokenStateEx::Retired: return "Retired";
        case TokenStateEx::Muted: return "Muted";
        case TokenStateEx::Ordered: return "Ordered";
        case TokenStateEx::Queued: return "Queued";
        case TokenStateEx::Duplicate: return "Duplicate";
        case TokenStateEx::Clean: return "Clean";
        case TokenStateEx::OneShot: return "OneShot";
        case TokenStateEx::Interpolated: return "Interpolated";
        case TokenStateEx::Draining: return "Draining";
        case TokenStateEx::Idle: return "Idle";
        case TokenStateEx::Trigger: return "Trigger";
        case TokenStateEx::Active: return "Active";
        case TokenStateEx::None: return "None";
    }
    return "?";
}

inline uint32_t hashLayerMixOrdered(const void* data, size_t n, uint32_t seed = 0x08FCBA13u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x98D6936Bu; k = (k << 17) | (k >> 15); k *= 0x59E43F8Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x297EC19Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x98D6936Bu; t = (t << 17) | (t >> 15); t *= 0x59E43F8Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoicePixelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixer {
public:
    void add(const VoicePixelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixer> voices_;
};

// RegionTreeEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class RegionTreeEx {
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

// VoiceTable: reflected CRC table for polynomial 0x83E26EAD.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x84F530BFu, 0x0E2EBC25u, 0x8ADB8C9Au, 0x1C5D784Au, 0x98A848F5u,
    0x1273C46Fu, 0x9686F4D0u, 0x38BAF094u, 0xBC4FC02Bu, 0x36944CB1u, 0xB2617C0Eu,
    0x24E788DEu, 0xA012B861u, 0x2AC934FBu, 0xAE3C0444u, 0x7175E128u, 0xF580D197u,
    0x7F5B5D0Du, 0xFBAE6DB2u, 0x6D289962u, 0xE9DDA9DDu, 0x63062547u, 0xE7F315F8u,
    0x49CF11BCu, 0xCD3A2103u, 0x47E1AD99u, 0xC3149D26u, 0x559269F6u, 0xD1675949u,
    0x5BBCD5D3u, 0xDF49E56Cu, 0xE2EBC250u, 0x661EF2EFu, 0xECC57E75u, 0x68304ECAu,
    0xFEB6BA1Au, 0x7A438AA5u, 0xF098063Fu, 0x746D3680u, 0xDA5132C4u, 0x5EA4027Bu,
    0xD47F8EE1u, 0x508ABE5Eu, 0xC60C4A8Eu, 0x42F97A31u, 0xC822F6ABu, 0x4CD7C614u,
    0x939E2378u, 0x176B13C7u, 0x9DB09F5Du, 0x1945AFE2u, 0x8FC35B32u, 0x0B366B8Du,
    0x81EDE717u, 0x0518D7A8u, 0xAB24D3ECu, 0x2FD1E353u, 0xA50A6FC9u, 0x21FF5F76u,
    0xB779ABA6u, 0x338C9B19u, 0xB9571783u, 0x3DA2273Cu, 0xC21359FBu, 0x46E66944u,
    0xCC3DE5DEu, 0x48C8D561u, 0xDE4E21B1u, 0x5ABB110Eu, 0xD0609D94u, 0x5495AD2Bu,
    0xFAA9A96Fu, 0x7E5C99D0u, 0xF487154Au, 0x707225F5u, 0xE6F4D125u, 0x6201E19Au,
    0xE8DA6D00u, 0x6C2F5DBFu, 0xB366B8D3u, 0x3793886Cu, 0xBD4804F6u, 0x39BD3449u,
    0xAF3BC099u, 0x2BCEF026u, 0xA1157CBCu, 0x25E04C03u, 0x8BDC4847u, 0x0F2978F8u,
    0x85F2F462u, 0x0107C4DDu, 0x9781300Du, 0x137400B2u, 0x99AF8C28u, 0x1D5ABC97u,
    0x20F89BABu, 0xA40DAB14u, 0x2ED6278Eu, 0xAA231731u, 0x3CA5E3E1u, 0xB850D35Eu,
    0x328B5FC4u, 0xB67E6F7Bu, 0x18426B3Fu, 0x9CB75B80u, 0x166CD71Au, 0x9299E7A5u,
    0x041F1375u, 0x80EA23CAu, 0x0A31AF50u, 0x8EC49FEFu, 0x518D7A83u, 0xD5784A3Cu,
    0x5FA3C6A6u, 0xDB56F619u, 0x4DD002C9u, 0xC9253276u, 0x43FEBEECu, 0xC70B8E53u,
    0x69378A17u, 0xEDC2BAA8u, 0x67193632u, 0xE3EC068Du, 0x756AF25Du, 0xF19FC2E2u,
    0x7B444E78u, 0xFFB17EC7u, 0x83E26EADu, 0x07175E12u, 0x8DCCD288u, 0x0939E237u,
    0x9FBF16E7u, 0x1B4A2658u, 0x9191AAC2u, 0x15649A7Du, 0xBB589E39u, 0x3FADAE86u,
    0xB576221Cu, 0x318312A3u, 0xA705E673u, 0x23F0D6CCu, 0xA92B5A56u, 0x2DDE6AE9u,
    0xF2978F85u, 0x7662BF3Au, 0xFCB933A0u, 0x784C031Fu, 0xEECAF7CFu, 0x6A3FC770u,
    0xE0E44BEAu, 0x64117B55u, 0xCA2D7F11u, 0x4ED84FAEu, 0xC403C334u, 0x40F6F38Bu,
    0xD670075Bu, 0x528537E4u, 0xD85EBB7Eu, 0x5CAB8BC1u, 0x6109ACFDu, 0xE5FC9C42u,
    0x6F2710D8u, 0xEBD22067u, 0x7D54D4B7u, 0xF9A1E408u, 0x737A6892u, 0xF78F582Du,
    0x59B35C69u, 0xDD466CD6u, 0x579DE04Cu, 0xD368D0F3u, 0x45EE2423u, 0xC11B149Cu,
    0x4BC09806u, 0xCF35A8B9u, 0x107C4DD5u, 0x94897D6Au, 0x1E52F1F0u, 0x9AA7C14Fu,
    0x0C21359Fu, 0x88D40520u, 0x020F89BAu, 0x86FAB905u, 0x28C6BD41u, 0xAC338DFEu,
    0x26E80164u, 0xA21D31DBu, 0x349BC50Bu, 0xB06EF5B4u, 0x3AB5792Eu, 0xBE404991u,
    0x41F13756u, 0xC50407E9u, 0x4FDF8B73u, 0xCB2ABBCCu, 0x5DAC4F1Cu, 0xD9597FA3u,
    0x5382F339u, 0xD777C386u, 0x794BC7C2u, 0xFDBEF77Du, 0x77657BE7u, 0xF3904B58u,
    0x6516BF88u, 0xE1E38F37u, 0x6B3803ADu, 0xEFCD3312u, 0x3084D67Eu, 0xB471E6C1u,
    0x3EAA6A5Bu, 0xBA5F5AE4u, 0x2CD9AE34u, 0xA82C9E8Bu, 0x22F71211u, 0xA60222AEu,
    0x083E26EAu, 0x8CCB1655u, 0x06109ACFu, 0x82E5AA70u, 0x14635EA0u, 0x90966E1Fu,
    0x1A4DE285u, 0x9EB8D23Au, 0xA31AF506u, 0x27EFC5B9u, 0xAD344923u, 0x29C1799Cu,
    0xBF478D4Cu, 0x3BB2BDF3u, 0xB1693169u, 0x359C01D6u, 0x9BA00592u, 0x1F55352Du,
    0x958EB9B7u, 0x117B8908u, 0x87FD7DD8u, 0x03084D67u, 0x89D3C1FDu, 0x0D26F142u,
    0xD26F142Eu, 0x569A2491u, 0xDC41A80Bu, 0x58B498B4u, 0xCE326C64u, 0x4AC75CDBu,
    0xC01CD041u, 0x44E9E0FEu, 0xEAD5E4BAu, 0x6E20D405u, 0xE4FB589Fu, 0x600E6820u,
    0xF6889CF0u, 0x727DAC4Fu, 0xF8A620D5u, 0x7C53106Au,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0x96B980E7.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0xE9EB85B3u, 0xFEA40AA9u, 0x174F8F1Au, 0xD03B149Du, 0x39D0912Eu,
    0x2E9F1E34u, 0xC7749B87u, 0x8D0528F5u, 0x64EEAD46u, 0x73A1225Cu, 0x9A4AA7EFu,
    0x5D3E3C68u, 0xB4D5B9DBu, 0xA39A36C1u, 0x4A71B372u, 0x37795025u, 0xDE92D596u,
    0xC9DD5A8Cu, 0x2036DF3Fu, 0xE74244B8u, 0x0EA9C10Bu, 0x19E64E11u, 0xF00DCBA2u,
    0xBA7C78D0u, 0x5397FD63u, 0x44D87279u, 0xAD33F7CAu, 0x6A476C4Du, 0x83ACE9FEu,
    0x94E366E4u, 0x7D08E357u, 0x6EF2A04Au, 0x871925F9u, 0x9056AAE3u, 0x79BD2F50u,
    0xBEC9B4D7u, 0x57223164u, 0x406DBE7Eu, 0xA9863BCDu, 0xE3F788BFu, 0x0A1C0D0Cu,
    0x1D538216u, 0xF4B807A5u, 0x33CC9C22u, 0xDA271991u, 0xCD68968Bu, 0x24831338u,
    0x598BF06Fu, 0xB06075DCu, 0xA72FFAC6u, 0x4EC47F75u, 0x89B0E4F2u, 0x605B6141u,
    0x7714EE5Bu, 0x9EFF6BE8u, 0xD48ED89Au, 0x3D655D29u, 0x2A2AD233u, 0xC3C15780u,
    0x04B5CC07u, 0xED5E49B4u, 0xFA11C6AEu, 0x13FA431Du, 0xDDE54094u, 0x340EC527u,
    0x23414A3Du, 0xCAAACF8Eu, 0x0DDE5409u, 0xE435D1BAu, 0xF37A5EA0u, 0x1A91DB13u,
    0x50E06861u, 0xB90BEDD2u, 0xAE4462C8u, 0x47AFE77Bu, 0x80DB7CFCu, 0x6930F94Fu,
    0x7E7F7655u, 0x9794F3E6u, 0xEA9C10B1u, 0x03779502u, 0x14381A18u, 0xFDD39FABu,
    0x3AA7042Cu, 0xD34C819Fu, 0xC4030E85u, 0x2DE88B36u, 0x67993844u, 0x8E72BDF7u,
    0x993D32EDu, 0x70D6B75Eu, 0xB7A22CD9u, 0x5E49A96Au, 0x49062670u, 0xA0EDA3C3u,
    0xB317E0DEu, 0x5AFC656Du, 0x4DB3EA77u, 0xA4586FC4u, 0x632CF443u, 0x8AC771F0u,
    0x9D88FEEAu, 0x74637B59u, 0x3E12C82Bu, 0xD7F94D98u, 0xC0B6C282u, 0x295D4731u,
    0xEE29DCB6u, 0x07C25905u, 0x108DD61Fu, 0xF96653ACu, 0x846EB0FBu, 0x6D853548u,
    0x7ACABA52u, 0x93213FE1u, 0x5455A466u, 0xBDBE21D5u, 0xAAF1AECFu, 0x431A2B7Cu,
    0x096B980Eu, 0xE0801DBDu, 0xF7CF92A7u, 0x1E241714u, 0xD9508C93u, 0x30BB0920u,
    0x27F4863Au, 0xCE1F0389u, 0x96B980E7u, 0x7F520554u, 0x681D8A4Eu, 0x81F60FFDu,
    0x4682947Au, 0xAF6911C9u, 0xB8269ED3u, 0x51CD1B60u, 0x1BBCA812u, 0xF2572DA1u,
    0xE518A2BBu, 0x0CF32708u, 0xCB87BC8Fu, 0x226C393Cu, 0x3523B626u, 0xDCC83395u,
    0xA1C0D0C2u, 0x482B5571u, 0x5F64DA6Bu, 0xB68F5FD8u, 0x71FBC45Fu, 0x981041ECu,
    0x8F5FCEF6u, 0x66B44B45u, 0x2CC5F837u, 0xC52E7D84u, 0xD261F29Eu, 0x3B8A772Du,
    0xFCFEECAAu, 0x15156919u, 0x025AE603u, 0xEBB163B0u, 0xF84B20ADu, 0x11A0A51Eu,
    0x06EF2A04u, 0xEF04AFB7u, 0x28703430u, 0xC19BB183u, 0xD6D43E99u, 0x3F3FBB2Au,
    0x754E0858u, 0x9CA58DEBu, 0x8BEA02F1u, 0x62018742u, 0xA5751CC5u, 0x4C9E9976u,
    0x5BD1166Cu, 0xB23A93DFu, 0xCF327088u, 0x26D9F53Bu, 0x31967A21u, 0xD87DFF92u,
    0x1F096415u, 0xF6E2E1A6u, 0xE1AD6EBCu, 0x0846EB0Fu, 0x4237587Du, 0xABDCDDCEu,
    0xBC9352D4u, 0x5578D767u, 0x920C4CE0u, 0x7BE7C953u, 0x6CA84649u, 0x8543C3FAu,
    0x4B5CC073u, 0xA2B745C0u, 0xB5F8CADAu, 0x5C134F69u, 0x9B67D4EEu, 0x728C515Du,
    0x65C3DE47u, 0x8C285BF4u, 0xC659E886u, 0x2FB26D35u, 0x38FDE22Fu, 0xD116679Cu,
    0x1662FC1Bu, 0xFF8979A8u, 0xE8C6F6B2u, 0x012D7301u, 0x7C259056u, 0x95CE15E5u,
    0x82819AFFu, 0x6B6A1F4Cu, 0xAC1E84CBu, 0x45F50178u, 0x52BA8E62u, 0xBB510BD1u,
    0xF120B8A3u, 0x18CB3D10u, 0x0F84B20Au, 0xE66F37B9u, 0x211BAC3Eu, 0xC8F0298Du,
    0xDFBFA697u, 0x36542324u, 0x25AE6039u, 0xCC45E58Au, 0xDB0A6A90u, 0x32E1EF23u,
    0xF59574A4u, 0x1C7EF117u, 0x0B317E0Du, 0xE2DAFBBEu, 0xA8AB48CCu, 0x4140CD7Fu,
    0x560F4265u, 0xBFE4C7D6u, 0x78905C51u, 0x917BD9E2u, 0x863456F8u, 0x6FDFD34Bu,
    0x12D7301Cu, 0xFB3CB5AFu, 0xEC733AB5u, 0x0598BF06u, 0xC2EC2481u, 0x2B07A132u,
    0x3C482E28u, 0xD5A3AB9Bu, 0x9FD218E9u, 0x76399D5Au, 0x61761240u, 0x889D97F3u,
    0x4FE90C74u, 0xA60289C7u, 0xB14D06DDu, 0x58A6836Eu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceContactMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixerStable {
public:
    void add(const VoiceContactMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixerStable> voices_;
};

// BoneTableLinear: reflected CRC table for polynomial 0x9F953D61.
static const uint32_t kBoneTableLinear[256] = {
    0x00000000u, 0x3A536C46u, 0x74A6D88Cu, 0x4EF5B4CAu, 0xE94DB118u, 0xD31EDD5Eu,
    0x9DEB6994u, 0xA7B805D2u, 0xEDB118F3u, 0xD7E274B5u, 0x9917C07Fu, 0xA344AC39u,
    0x04FCA9EBu, 0x3EAFC5ADu, 0x705A7167u, 0x4A091D21u, 0xE4484B25u, 0xDE1B2763u,
    0x90EE93A9u, 0xAABDFFEFu, 0x0D05FA3Du, 0x3756967Bu, 0x79A322B1u, 0x43F04EF7u,
    0x09F953D6u, 0x33AA3F90u, 0x7D5F8B5Au, 0x470CE71Cu, 0xE0B4E2CEu, 0xDAE78E88u,
    0x94123A42u, 0xAE415604u, 0xF7BAEC89u, 0xCDE980CFu, 0x831C3405u, 0xB94F5843u,
    0x1EF75D91u, 0x24A431D7u, 0x6A51851Du, 0x5002E95Bu, 0x1A0BF47Au, 0x2058983Cu,
    0x6EAD2CF6u, 0x54FE40B0u, 0xF3464562u, 0xC9152924u, 0x87E09DEEu, 0xBDB3F1A8u,
    0x13F2A7ACu, 0x29A1CBEAu, 0x67547F20u, 0x5D071366u, 0xFABF16B4u, 0xC0EC7AF2u,
    0x8E19CE38u, 0xB44AA27Eu, 0xFE43BF5Fu, 0xC410D319u, 0x8AE567D3u, 0xB0B60B95u,
    0x170E0E47u, 0x2D5D6201u, 0x63A8D6CBu, 0x59FBBA8Du, 0xD05FA3D1u, 0xEA0CCF97u,
    0xA4F97B5Du, 0x9EAA171Bu, 0x391212C9u, 0x03417E8Fu, 0x4DB4CA45u, 0x77E7A603u,
    0x3DEEBB22u, 0x07BDD764u, 0x494863AEu, 0x731B0FE8u, 0xD4A30A3Au, 0xEEF0667Cu,
    0xA005D2B6u, 0x9A56BEF0u, 0x3417E8F4u, 0x0E4484B2u, 0x40B13078u, 0x7AE25C3Eu,
    0xDD5A59ECu, 0xE70935AAu, 0xA9FC8160u, 0x93AFED26u, 0xD9A6F007u, 0xE3F59C41u,
    0xAD00288Bu, 0x975344CDu, 0x30EB411Fu, 0x0AB82D59u, 0x444D9993u, 0x7E1EF5D5u,
    0x27E54F58u, 0x1DB6231Eu, 0x534397D4u, 0x6910FB92u, 0xCEA8FE40u, 0xF4FB9206u,
    0xBA0E26CCu, 0x805D4A8Au, 0xCA5457ABu, 0xF0073BEDu, 0xBEF28F27u, 0x84A1E361u,
    0x2319E6B3u, 0x194A8AF5u, 0x57BF3E3Fu, 0x6DEC5279u, 0xC3AD047Du, 0xF9FE683Bu,
    0xB70BDCF1u, 0x8D58B0B7u, 0x2AE0B565u, 0x10B3D923u, 0x5E466DE9u, 0x641501AFu,
    0x2E1C1C8Eu, 0x144F70C8u, 0x5ABAC402u, 0x60E9A844u, 0xC751AD96u, 0xFD02C1D0u,
    0xB3F7751Au, 0x89A4195Cu, 0x9F953D61u, 0xA5C65127u, 0xEB33E5EDu, 0xD16089ABu,
    0x76D88C79u, 0x4C8BE03Fu, 0x027E54F5u, 0x382D38B3u, 0x72242592u, 0x487749D4u,
    0x0682FD1Eu, 0x3CD19158u, 0x9B69948Au, 0xA13AF8CCu, 0xEFCF4C06u, 0xD59C2040u,
    0x7BDD7644u, 0x418E1A02u, 0x0F7BAEC8u, 0x3528C28Eu, 0x9290C75Cu, 0xA8C3AB1Au,
    0xE6361FD0u, 0xDC657396u, 0x966C6EB7u, 0xAC3F02F1u, 0xE2CAB63Bu, 0xD899DA7Du,
    0x7F21DFAFu, 0x4572B3E9u, 0x0B870723u, 0x31D46B65u, 0x682FD1E8u, 0x527CBDAEu,
    0x1C890964u, 0x26DA6522u, 0x816260F0u, 0xBB310CB6u, 0xF5C4B87Cu, 0xCF97D43Au,
    0x859EC91Bu, 0xBFCDA55Du, 0xF1381197u, 0xCB6B7DD1u, 0x6CD37803u, 0x56801445u,
    0x1875A08Fu, 0x2226CCC9u, 0x8C679ACDu, 0xB634F68Bu, 0xF8C14241u, 0xC2922E07u,
    0x652A2BD5u, 0x5F794793u, 0x118CF359u, 0x2BDF9F1Fu, 0x61D6823Eu, 0x5B85EE78u,
    0x15705AB2u, 0x2F2336F4u, 0x889B3326u, 0xB2C85F60u, 0xFC3DEBAAu, 0xC66E87ECu,
    0x4FCA9EB0u, 0x7599F2F6u, 0x3B6C463Cu, 0x013F2A7Au, 0xA6872FA8u, 0x9CD443EEu,
    0xD221F724u, 0xE8729B62u, 0xA27B8643u, 0x9828EA05u, 0xD6DD5ECFu, 0xEC8E3289u,
    0x4B36375Bu, 0x71655B1Du, 0x3F90EFD7u, 0x05C38391u, 0xAB82D595u, 0x91D1B9D3u,
    0xDF240D19u, 0xE577615Fu, 0x42CF648Du, 0x789C08CBu, 0x3669BC01u, 0x0C3AD047u,
    0x4633CD66u, 0x7C60A120u, 0x329515EAu, 0x08C679ACu, 0xAF7E7C7Eu, 0x952D1038u,
    0xDBD8A4F2u, 0xE18BC8B4u, 0xB8707239u, 0x82231E7Fu, 0xCCD6AAB5u, 0xF685C6F3u,
    0x513DC321u, 0x6B6EAF67u, 0x259B1BADu, 0x1FC877EBu, 0x55C16ACAu, 0x6F92068Cu,
    0x2167B246u, 0x1B34DE00u, 0xBC8CDBD2u, 0x86DFB794u, 0xC82A035Eu, 0xF2796F18u,
    0x5C38391Cu, 0x666B555Au, 0x289EE190u, 0x12CD8DD6u, 0xB5758804u, 0x8F26E442u,
    0xC1D35088u, 0xFB803CCEu, 0xB18921EFu, 0x8BDA4DA9u, 0xC52FF963u, 0xFF7C9525u,
    0x58C490F7u, 0x6297FCB1u, 0x2C62487Bu, 0x1631243Du,
};
inline uint32_t crcBoneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionSinkShared: ring of formatted log records; oldest overwritten when full.
class RegionSinkShared {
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

// SlotSchedulerSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SlotSchedulerSparse {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCursorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixer {
public:
    void add(const VoiceCursorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixer> voices_;
};

// EpochCursorPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EpochCursorPacked {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class BoneKindLite : uint16_t {
    Looping = 0,
    Open = 1,
    Awake = 2,
    Unique = 12,
    Resident = 16,
    Authoritative = 10,
    Acked = 13,
    Visible = 14,
    Sequenced = 8,
    Active = 9,
    Locked = 11,
    Occluded = 15,
    Kinematic = 24,
    Corrected = 17,
    Stalled = 28,
    Queued = 18
};
inline const char* toString(BoneKindLite v) {
    switch (v) {
        case BoneKindLite::Looping: return "Looping";
        case BoneKindLite::Open: return "Open";
        case BoneKindLite::Awake: return "Awake";
        case BoneKindLite::Unique: return "Unique";
        case BoneKindLite::Resident: return "Resident";
        case BoneKindLite::Authoritative: return "Authoritative";
        case BoneKindLite::Acked: return "Acked";
        case BoneKindLite::Visible: return "Visible";
        case BoneKindLite::Sequenced: return "Sequenced";
        case BoneKindLite::Active: return "Active";
        case BoneKindLite::Locked: return "Locked";
        case BoneKindLite::Occluded: return "Occluded";
        case BoneKindLite::Kinematic: return "Kinematic";
        case BoneKindLite::Corrected: return "Corrected";
        case BoneKindLite::Stalled: return "Stalled";
        case BoneKindLite::Queued: return "Queued";
    }
    return "?";
}

// SpanTableDense: reflected CRC table for polynomial 0xF7A072A3.
static const uint32_t kSpanTableDense[256] = {
    0x00000000u, 0xE41FBAF2u, 0x277F90A3u, 0xC3602A51u, 0x4EFF2146u, 0xAAE09BB4u,
    0x6980B1E5u, 0x8D9F0B17u, 0x9DFE428Cu, 0x79E1F87Eu, 0xBA81D22Fu, 0x5E9E68DDu,
    0xD30163CAu, 0x371ED938u, 0xF47EF369u, 0x1061499Bu, 0xD4BC605Fu, 0x30A3DAADu,
    0xF3C3F0FCu, 0x17DC4A0Eu, 0x9A434119u, 0x7E5CFBEBu, 0xBD3CD1BAu, 0x59236B48u,
    0x494222D3u, 0xAD5D9821u, 0x6E3DB270u, 0x8A220882u, 0x07BD0395u, 0xE3A2B967u,
    0x20C29336u, 0xC4DD29C4u, 0x463825F9u, 0xA2279F0Bu, 0x6147B55Au, 0x85580FA8u,
    0x08C704BFu, 0xECD8BE4Du, 0x2FB8941Cu, 0xCBA72EEEu, 0xDBC66775u, 0x3FD9DD87u,
    0xFCB9F7D6u, 0x18A64D24u, 0x95394633u, 0x7126FCC1u, 0xB246D690u, 0x56596C62u,
    0x928445A6u, 0x769BFF54u, 0xB5FBD505u, 0x51E46FF7u, 0xDC7B64E0u, 0x3864DE12u,
    0xFB04F443u, 0x1F1B4EB1u, 0x0F7A072Au, 0xEB65BDD8u, 0x28059789u, 0xCC1A2D7Bu,
    0x4185266Cu, 0xA59A9C9Eu, 0x66FAB6CFu, 0x82E50C3Du, 0x8C704BF2u, 0x686FF100u,
    0xAB0FDB51u, 0x4F1061A3u, 0xC28F6AB4u, 0x2690D046u, 0xE5F0FA17u, 0x01EF40E5u,
    0x118E097Eu, 0xF591B38Cu, 0x36F199DDu, 0xD2EE232Fu, 0x5F712838u, 0xBB6E92CAu,
    0x780EB89Bu, 0x9C110269u, 0x58CC2BADu, 0xBCD3915Fu, 0x7FB3BB0Eu, 0x9BAC01FCu,
    0x16330AEBu, 0xF22CB019u, 0x314C9A48u, 0xD55320BAu, 0xC5326921u, 0x212DD3D3u,
    0xE24DF982u, 0x06524370u, 0x8BCD4867u, 0x6FD2F295u, 0xACB2D8C4u, 0x48AD6236u,
    0xCA486E0Bu, 0x2E57D4F9u, 0xED37FEA8u, 0x0928445Au, 0x84B74F4Du, 0x60A8F5BFu,
    0xA3C8DFEEu, 0x47D7651Cu, 0x57B62C87u, 0xB3A99675u, 0x70C9BC24u, 0x94D606D6u,
    0x19490DC1u, 0xFD56B733u, 0x3E369D62u, 0xDA292790u, 0x1EF40E54u, 0xFAEBB4A6u,
    0x398B9EF7u, 0xDD942405u, 0x500B2F12u, 0xB41495E0u, 0x7774BFB1u, 0x936B0543u,
    0x830A4CD8u, 0x6715F62Au, 0xA475DC7Bu, 0x406A6689u, 0xCDF56D9Eu, 0x29EAD76Cu,
    0xEA8AFD3Du, 0x0E9547CFu, 0xF7A072A3u, 0x13BFC851u, 0xD0DFE200u, 0x34C058F2u,
    0xB95F53E5u, 0x5D40E917u, 0x9E20C346u, 0x7A3F79B4u, 0x6A5E302Fu, 0x8E418ADDu,
    0x4D21A08Cu, 0xA93E1A7Eu, 0x24A11169u, 0xC0BEAB9Bu, 0x03DE81CAu, 0xE7C13B38u,
    0x231C12FCu, 0xC703A80Eu, 0x0463825Fu, 0xE07C38ADu, 0x6DE333BAu, 0x89FC8948u,
    0x4A9CA319u, 0xAE8319EBu, 0xBEE25070u, 0x5AFDEA82u, 0x999DC0D3u, 0x7D827A21u,
    0xF01D7136u, 0x1402CBC4u, 0xD762E195u, 0x337D5B67u, 0xB198575Au, 0x5587EDA8u,
    0x96E7C7F9u, 0x72F87D0Bu, 0xFF67761Cu, 0x1B78CCEEu, 0xD818E6BFu, 0x3C075C4Du,
    0x2C6615D6u, 0xC879AF24u, 0x0B198575u, 0xEF063F87u, 0x62993490u, 0x86868E62u,
    0x45E6A433u, 0xA1F91EC1u, 0x65243705u, 0x813B8DF7u, 0x425BA7A6u, 0xA6441D54u,
    0x2BDB1643u, 0xCFC4ACB1u, 0x0CA486E0u, 0xE8BB3C12u, 0xF8DA7589u, 0x1CC5CF7Bu,
    0xDFA5E52Au, 0x3BBA5FD8u, 0xB62554CFu, 0x523AEE3Du, 0x915AC46Cu, 0x75457E9Eu,
    0x7BD03951u, 0x9FCF83A3u, 0x5CAFA9F2u, 0xB8B01300u, 0x352F1817u, 0xD130A2E5u,
    0x125088B4u, 0xF64F3246u, 0xE62E7BDDu, 0x0231C12Fu, 0xC151EB7Eu, 0x254E518Cu,
    0xA8D15A9Bu, 0x4CCEE069u, 0x8FAECA38u, 0x6BB170CAu, 0xAF6C590Eu, 0x4B73E3FCu,
    0x8813C9ADu, 0x6C0C735Fu, 0xE1937848u, 0x058CC2BAu, 0xC6ECE8EBu, 0x22F35219u,
    0x32921B82u, 0xD68DA170u, 0x15ED8B21u, 0xF1F231D3u, 0x7C6D3AC4u, 0x98728036u,
    0x5B12AA67u, 0xBF0D1095u, 0x3DE81CA8u, 0xD9F7A65Au, 0x1A978C0Bu, 0xFE8836F9u,
    0x73173DEEu, 0x9708871Cu, 0x5468AD4Du, 0xB07717BFu, 0xA0165E24u, 0x4409E4D6u,
    0x8769CE87u, 0x63767475u, 0xEEE97F62u, 0x0AF6C590u, 0xC996EFC1u, 0x2D895533u,
    0xE9547CF7u, 0x0D4BC605u, 0xCE2BEC54u, 0x2A3456A6u, 0xA7AB5DB1u, 0x43B4E743u,
    0x80D4CD12u, 0x64CB77E0u, 0x74AA3E7Bu, 0x90B58489u, 0x53D5AED8u, 0xB7CA142Au,
    0x3A551F3Du, 0xDE4AA5CFu, 0x1D2A8F9Eu, 0xF935356Cu,
};
inline uint32_t crcSpanTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkTableFast: reflected CRC table for polynomial 0xE1FBD1CD.
static const uint32_t kChunkTableFast[256] = {
    0x00000000u, 0x75B62E8Cu, 0xEB6C5D18u, 0x9EDA7394u, 0x152F19ABu, 0x60993727u,
    0xFE4344B3u, 0x8BF56A3Fu, 0x2A5E3356u, 0x5FE81DDAu, 0xC1326E4Eu, 0xB48440C2u,
    0x3F712AFDu, 0x4AC70471u, 0xD41D77E5u, 0xA1AB5969u, 0x54BC66ACu, 0x210A4820u,
    0xBFD03BB4u, 0xCA661538u, 0x41937F07u, 0x3425518Bu, 0xAAFF221Fu, 0xDF490C93u,
    0x7EE255FAu, 0x0B547B76u, 0x958E08E2u, 0xE038266Eu, 0x6BCD4C51u, 0x1E7B62DDu,
    0x80A11149u, 0xF5173FC5u, 0xA978CD58u, 0xDCCEE3D4u, 0x42149040u, 0x37A2BECCu,
    0xBC57D4F3u, 0xC9E1FA7Fu, 0x573B89EBu, 0x228DA767u, 0x8326FE0Eu, 0xF690D082u,
    0x684AA316u, 0x1DFC8D9Au, 0x9609E7A5u, 0xE3BFC929u, 0x7D65BABDu, 0x08D39431u,
    0xFDC4ABF4u, 0x88728578u, 0x16A8F6ECu, 0x631ED860u, 0xE8EBB25Fu, 0x9D5D9CD3u,
    0x0387EF47u, 0x7631C1CBu, 0xD79A98A2u, 0xA22CB62Eu, 0x3CF6C5BAu, 0x4940EB36u,
    0xC2B58109u, 0xB703AF85u, 0x29D9DC11u, 0x5C6FF29Du, 0x9106392Bu, 0xE4B017A7u,
    0x7A6A6433u, 0x0FDC4ABFu, 0x84292080u, 0xF19F0E0Cu, 0x6F457D98u, 0x1AF35314u,
    0xBB580A7Du, 0xCEEE24F1u, 0x50345765u, 0x258279E9u, 0xAE7713D6u, 0xDBC13D5Au,
    0x451B4ECEu, 0x30AD6042u, 0xC5BA5F87u, 0xB00C710Bu, 0x2ED6029Fu, 0x5B602C13u,
    0xD095462Cu, 0xA52368A0u, 0x3BF91B34u, 0x4E4F35B8u, 0xEFE46CD1u, 0x9A52425Du,
    0x048831C9u, 0x713E1F45u, 0xFACB757Au, 0x8F7D5BF6u, 0x11A72862u, 0x641106EEu,
    0x387EF473u, 0x4DC8DAFFu, 0xD312A96Bu, 0xA6A487E7u, 0x2D51EDD8u, 0x58E7C354u,
    0xC63DB0C0u, 0xB38B9E4Cu, 0x1220C725u, 0x6796E9A9u, 0xF94C9A3Du, 0x8CFAB4B1u,
    0x070FDE8Eu, 0x72B9F002u, 0xEC638396u, 0x99D5AD1Au, 0x6CC292DFu, 0x1974BC53u,
    0x87AECFC7u, 0xF218E14Bu, 0x79ED8B74u, 0x0C5BA5F8u, 0x9281D66Cu, 0xE737F8E0u,
    0x469CA189u, 0x332A8F05u, 0xADF0FC91u, 0xD846D21Du, 0x53B3B822u, 0x260596AEu,
    0xB8DFE53Au, 0xCD69CBB6u, 0xE1FBD1CDu, 0x944DFF41u, 0x0A978CD5u, 0x7F21A259u,
    0xF4D4C866u, 0x8162E6EAu, 0x1FB8957Eu, 0x6A0EBBF2u, 0xCBA5E29Bu, 0xBE13CC17u,
    0x20C9BF83u, 0x557F910Fu, 0xDE8AFB30u, 0xAB3CD5BCu, 0x35E6A628u, 0x405088A4u,
    0xB547B761u, 0xC0F199EDu, 0x5E2BEA79u, 0x2B9DC4F5u, 0xA068AECAu, 0xD5DE8046u,
    0x4B04F3D2u, 0x3EB2DD5Eu, 0x9F198437u, 0xEAAFAABBu, 0x7475D92Fu, 0x01C3F7A3u,
    0x8A369D9Cu, 0xFF80B310u, 0x615AC084u, 0x14ECEE08u, 0x48831C95u, 0x3D353219u,
    0xA3EF418Du, 0xD6596F01u, 0x5DAC053Eu, 0x281A2BB2u, 0xB6C05826u, 0xC37676AAu,
    0x62DD2FC3u, 0x176B014Fu, 0x89B172DBu, 0xFC075C57u, 0x77F23668u, 0x024418E4u,
    0x9C9E6B70u, 0xE92845FCu, 0x1C3F7A39u, 0x698954B5u, 0xF7532721u, 0x82E509ADu,
    0x09106392u, 0x7CA64D1Eu, 0xE27C3E8Au, 0x97CA1006u, 0x3661496Fu, 0x43D767E3u,
    0xDD0D1477u, 0xA8BB3AFBu, 0x234E50C4u, 0x56F87E48u, 0xC8220DDCu, 0xBD942350u,
    0x70FDE8E6u, 0x054BC66Au, 0x9B91B5FEu, 0xEE279B72u, 0x65D2F14Du, 0x1064DFC1u,
    0x8EBEAC55u, 0xFB0882D9u, 0x5AA3DBB0u, 0x2F15F53Cu, 0xB1CF86A8u, 0xC479A824u,
    0x4F8CC21Bu, 0x3A3AEC97u, 0xA4E09F03u, 0xD156B18Fu, 0x24418E4Au, 0x51F7A0C6u,
    0xCF2DD352u, 0xBA9BFDDEu, 0x316E97E1u, 0x44D8B96Du, 0xDA02CAF9u, 0xAFB4E475u,
    0x0E1FBD1Cu, 0x7BA99390u, 0xE573E004u, 0x90C5CE88u, 0x1B30A4B7u, 0x6E868A3Bu,
    0xF05CF9AFu, 0x85EAD723u, 0xD98525BEu, 0xAC330B32u, 0x32E978A6u, 0x475F562Au,
    0xCCAA3C15u, 0xB91C1299u, 0x27C6610Du, 0x52704F81u, 0xF3DB16E8u, 0x866D3864u,
    0x18B74BF0u, 0x6D01657Cu, 0xE6F40F43u, 0x934221CFu, 0x0D98525Bu, 0x782E7CD7u,
    0x8D394312u, 0xF88F6D9Eu, 0x66551E0Au, 0x13E33086u, 0x98165AB9u, 0xEDA07435u,
    0x737A07A1u, 0x06CC292Du, 0xA7677044u, 0xD2D15EC8u, 0x4C0B2D5Cu, 0x39BD03D0u,
    0xB24869EFu, 0xC7FE4763u, 0x592434F7u, 0x2C921A7Bu,
};
inline uint32_t crcChunkTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

} // namespace ath::audio
