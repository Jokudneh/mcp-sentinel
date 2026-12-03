// src/audio/mixer/replica_codec_0309.inl
// ath engine 41.30-beta -- audio/mixer
#include <algorithm>
#include <cstdint>
#include <vector>
#include <functional>
#include <cstring>
#include <cstdlib>
#include <string>
#include "ath/net/region_allocator_02f2.h"

namespace ath::audio {

static constexpr const char* kBuild_0309 = "41.30-beta";

// SlotStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class SlotStore {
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

// FrameMixerStable: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerStable { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerStable {
public:
    void add(const VoiceFrameMixerStable& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerStable& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerStable> voices_;
};

// IslandRingDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class IslandRingDense {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaTable: reflected CRC table for polynomial 0xBB98F7B9.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x5030612Bu, 0xA060C256u, 0xF050A37Du, 0x37F06BDFu, 0x67C00AF4u,
    0x9790A989u, 0xC7A0C8A2u, 0x6FE0D7BEu, 0x3FD0B695u, 0xCF8015E8u, 0x9FB074C3u,
    0x5810BC61u, 0x0820DD4Au, 0xF8707E37u, 0xA8401F1Cu, 0xDFC1AF7Cu, 0x8FF1CE57u,
    0x7FA16D2Au, 0x2F910C01u, 0xE831C4A3u, 0xB801A588u, 0x485106F5u, 0x186167DEu,
    0xB02178C2u, 0xE01119E9u, 0x1041BA94u, 0x4071DBBFu, 0x87D1131Du, 0xD7E17236u,
    0x27B1D14Bu, 0x7781B060u, 0xC8B2B18Bu, 0x9882D0A0u, 0x68D273DDu, 0x38E212F6u,
    0xFF42DA54u, 0xAF72BB7Fu, 0x5F221802u, 0x0F127929u, 0xA7526635u, 0xF762071Eu,
    0x0732A463u, 0x5702C548u, 0x90A20DEAu, 0xC0926CC1u, 0x30C2CFBCu, 0x60F2AE97u,
    0x17731EF7u, 0x47437FDCu, 0xB713DCA1u, 0xE723BD8Au, 0x20837528u, 0x70B31403u,
    0x80E3B77Eu, 0xD0D3D655u, 0x7893C949u, 0x28A3A862u, 0xD8F30B1Fu, 0x88C36A34u,
    0x4F63A296u, 0x1F53C3BDu, 0xEF0360C0u, 0xBF3301EBu, 0xE6548C65u, 0xB664ED4Eu,
    0x46344E33u, 0x16042F18u, 0xD1A4E7BAu, 0x81948691u, 0x71C425ECu, 0x21F444C7u,
    0x89B45BDBu, 0xD9843AF0u, 0x29D4998Du, 0x79E4F8A6u, 0xBE443004u, 0xEE74512Fu,
    0x1E24F252u, 0x4E149379u, 0x39952319u, 0x69A54232u, 0x99F5E14Fu, 0xC9C58064u,
    0x0E6548C6u, 0x5E5529EDu, 0xAE058A90u, 0xFE35EBBBu, 0x5675F4A7u, 0x0645958Cu,
    0xF61536F1u, 0xA62557DAu, 0x61859F78u, 0x31B5FE53u, 0xC1E55D2Eu, 0x91D53C05u,
    0x2EE63DEEu, 0x7ED65CC5u, 0x8E86FFB8u, 0xDEB69E93u, 0x19165631u, 0x4926371Au,
    0xB9769467u, 0xE946F54Cu, 0x4106EA50u, 0x11368B7Bu, 0xE1662806u, 0xB156492Du,
    0x76F6818Fu, 0x26C6E0A4u, 0xD69643D9u, 0x86A622F2u, 0xF1279292u, 0xA117F3B9u,
    0x514750C4u, 0x017731EFu, 0xC6D7F94Du, 0x96E79866u, 0x66B73B1Bu, 0x36875A30u,
    0x9EC7452Cu, 0xCEF72407u, 0x3EA7877Au, 0x6E97E651u, 0xA9372EF3u, 0xF9074FD8u,
    0x0957ECA5u, 0x59678D8Eu, 0xBB98F7B9u, 0xEBA89692u, 0x1BF835EFu, 0x4BC854C4u,
    0x8C689C66u, 0xDC58FD4Du, 0x2C085E30u, 0x7C383F1Bu, 0xD4782007u, 0x8448412Cu,
    0x7418E251u, 0x2428837Au, 0xE3884BD8u, 0xB3B82AF3u, 0x43E8898Eu, 0x13D8E8A5u,
    0x645958C5u, 0x346939EEu, 0xC4399A93u, 0x9409FBB8u, 0x53A9331Au, 0x03995231u,
    0xF3C9F14Cu, 0xA3F99067u, 0x0BB98F7Bu, 0x5B89EE50u, 0xABD94D2Du, 0xFBE92C06u,
    0x3C49E4A4u, 0x6C79858Fu, 0x9C2926F2u, 0xCC1947D9u, 0x732A4632u, 0x231A2719u,
    0xD34A8464u, 0x837AE54Fu, 0x44DA2DEDu, 0x14EA4CC6u, 0xE4BAEFBBu, 0xB48A8E90u,
    0x1CCA918Cu, 0x4CFAF0A7u, 0xBCAA53DAu, 0xEC9A32F1u, 0x2B3AFA53u, 0x7B0A9B78u,
    0x8B5A3805u, 0xDB6A592Eu, 0xACEBE94Eu, 0xFCDB8865u, 0x0C8B2B18u, 0x5CBB4A33u,
    0x9B1B8291u, 0xCB2BE3BAu, 0x3B7B40C7u, 0x6B4B21ECu, 0xC30B3EF0u, 0x933B5FDBu,
    0x636BFCA6u, 0x335B9D8Du, 0xF4FB552Fu, 0xA4CB3404u, 0x549B9779u, 0x04ABF652u,
    0x5DCC7BDCu, 0x0DFC1AF7u, 0xFDACB98Au, 0xAD9CD8A1u, 0x6A3C1003u, 0x3A0C7128u,
    0xCA5CD255u, 0x9A6CB37Eu, 0x322CAC62u, 0x621CCD49u, 0x924C6E34u, 0xC27C0F1Fu,
    0x05DCC7BDu, 0x55ECA696u, 0xA5BC05EBu, 0xF58C64C0u, 0x820DD4A0u, 0xD23DB58Bu,
    0x226D16F6u, 0x725D77DDu, 0xB5FDBF7Fu, 0xE5CDDE54u, 0x159D7D29u, 0x45AD1C02u,
    0xEDED031Eu, 0xBDDD6235u, 0x4D8DC148u, 0x1DBDA063u, 0xDA1D68C1u, 0x8A2D09EAu,
    0x7A7DAA97u, 0x2A4DCBBCu, 0x957ECA57u, 0xC54EAB7Cu, 0x351E0801u, 0x652E692Au,
    0xA28EA188u, 0xF2BEC0A3u, 0x02EE63DEu, 0x52DE02F5u, 0xFA9E1DE9u, 0xAAAE7CC2u,
    0x5AFEDFBFu, 0x0ACEBE94u, 0xCD6E7636u, 0x9D5E171Du, 0x6D0EB460u, 0x3D3ED54Bu,
    0x4ABF652Bu, 0x1A8F0400u, 0xEADFA77Du, 0xBAEFC656u, 0x7D4F0EF4u, 0x2D7F6FDFu,
    0xDD2FCCA2u, 0x8D1FAD89u, 0x255FB295u, 0x756FD3BEu, 0x853F70C3u, 0xD50F11E8u,
    0x12AFD94Au, 0x429FB861u, 0xB2CF1B1Cu, 0xE2FF7A37u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerSparse {
public:
    void add(const VoiceAnchorMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerSparse> voices_;
};

enum class TokenKind : uint16_t {
    Pending = 0,
    Static = 1,
    Dynamic = 4,
    Awake = 3,
    Resident = 5,
    Reliable = 6,
    Lost = 7,
    Late = 8,
    Retired = 32,
    Authoritative = 9,
    Evicted = 10,
    Trigger = 44,
    None = 24,
    Shared = 13,
    Muted = 14,
    Clean = 15,
    Kinematic = 16,
    Ordered = 68,
    Sensor = 18,
    Open = 19,
    Duplicate = 40,
    Predicted = 21
};
inline const char* toString(TokenKind v) {
    switch (v) {
        case TokenKind::Pending: return "Pending";
        case TokenKind::Static: return "Static";
        case TokenKind::Dynamic: return "Dynamic";
        case TokenKind::Awake: return "Awake";
        case TokenKind::Resident: return "Resident";
        case TokenKind::Reliable: return "Reliable";
        case TokenKind::Lost: return "Lost";
        case TokenKind::Late: return "Late";
        case TokenKind::Retired: return "Retired";
        case TokenKind::Authoritative: return "Authoritative";
        case TokenKind::Evicted: return "Evicted";
        case TokenKind::Trigger: return "Trigger";
        case TokenKind::None: return "None";
        case TokenKind::Shared: return "Shared";
        case TokenKind::Muted: return "Muted";
        case TokenKind::Clean: return "Clean";
        case TokenKind::Kinematic: return "Kinematic";
        case TokenKind::Ordered: return "Ordered";
        case TokenKind::Sensor: return "Sensor";
        case TokenKind::Open: return "Open";
        case TokenKind::Duplicate: return "Duplicate";
        case TokenKind::Predicted: return "Predicted";
    }
    return "?";
}

// VoiceTable: reflected CRC table for polynomial 0xC59B8A2B.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0xA992AEA0u, 0xD8124917u, 0x7180E7B7u, 0x3B138679u, 0x928128D9u,
    0xE301CF6Eu, 0x4A9361CEu, 0x76270CF2u, 0xDFB5A252u, 0xAE3545E5u, 0x07A7EB45u,
    0x4D348A8Bu, 0xE4A6242Bu, 0x9526C39Cu, 0x3CB46D3Cu, 0xEC4E19E4u, 0x45DCB744u,
    0x345C50F3u, 0x9DCEFE53u, 0xD75D9F9Du, 0x7ECF313Du, 0x0F4FD68Au, 0xA6DD782Au,
    0x9A691516u, 0x33FBBBB6u, 0x427B5C01u, 0xEBE9F2A1u, 0xA17A936Fu, 0x08E83DCFu,
    0x7968DA78u, 0xD0FA74D8u, 0x53AB279Fu, 0xFA39893Fu, 0x8BB96E88u, 0x222BC028u,
    0x68B8A1E6u, 0xC12A0F46u, 0xB0AAE8F1u, 0x19384651u, 0x258C2B6Du, 0x8C1E85CDu,
    0xFD9E627Au, 0x540CCCDAu, 0x1E9FAD14u, 0xB70D03B4u, 0xC68DE403u, 0x6F1F4AA3u,
    0xBFE53E7Bu, 0x167790DBu, 0x67F7776Cu, 0xCE65D9CCu, 0x84F6B802u, 0x2D6416A2u,
    0x5CE4F115u, 0xF5765FB5u, 0xC9C23289u, 0x60509C29u, 0x11D07B9Eu, 0xB842D53Eu,
    0xF2D1B4F0u, 0x5B431A50u, 0x2AC3FDE7u, 0x83515347u, 0xA7564F3Eu, 0x0EC4E19Eu,
    0x7F440629u, 0xD6D6A889u, 0x9C45C947u, 0x35D767E7u, 0x44578050u, 0xEDC52EF0u,
    0xD17143CCu, 0x78E3ED6Cu, 0x09630ADBu, 0xA0F1A47Bu, 0xEA62C5B5u, 0x43F06B15u,
    0x32708CA2u, 0x9BE22202u, 0x4B1856DAu, 0xE28AF87Au, 0x930A1FCDu, 0x3A98B16Du,
    0x700BD0A3u, 0xD9997E03u, 0xA81999B4u, 0x018B3714u, 0x3D3F5A28u, 0x94ADF488u,
    0xE52D133Fu, 0x4CBFBD9Fu, 0x062CDC51u, 0xAFBE72F1u, 0xDE3E9546u, 0x77AC3BE6u,
    0xF4FD68A1u, 0x5D6FC601u, 0x2CEF21B6u, 0x857D8F16u, 0xCFEEEED8u, 0x667C4078u,
    0x17FCA7CFu, 0xBE6E096Fu, 0x82DA6453u, 0x2B48CAF3u, 0x5AC82D44u, 0xF35A83E4u,
    0xB9C9E22Au, 0x105B4C8Au, 0x61DBAB3Du, 0xC849059Du, 0x18B37145u, 0xB121DFE5u,
    0xC0A13852u, 0x693396F2u, 0x23A0F73Cu, 0x8A32599Cu, 0xFBB2BE2Bu, 0x5220108Bu,
    0x6E947DB7u, 0xC706D317u, 0xB68634A0u, 0x1F149A00u, 0x5587FBCEu, 0xFC15556Eu,
    0x8D95B2D9u, 0x24071C79u, 0xC59B8A2Bu, 0x6C09248Bu, 0x1D89C33Cu, 0xB41B6D9Cu,
    0xFE880C52u, 0x571AA2F2u, 0x269A4545u, 0x8F08EBE5u, 0xB3BC86D9u, 0x1A2E2879u,
    0x6BAECFCEu, 0xC23C616Eu, 0x88AF00A0u, 0x213DAE00u, 0x50BD49B7u, 0xF92FE717u,
    0x29D593CFu, 0x80473D6Fu, 0xF1C7DAD8u, 0x58557478u, 0x12C615B6u, 0xBB54BB16u,
    0xCAD45CA1u, 0x6346F201u, 0x5FF29F3Du, 0xF660319Du, 0x87E0D62Au, 0x2E72788Au,
    0x64E11944u, 0xCD73B7E4u, 0xBCF35053u, 0x1561FEF3u, 0x9630ADB4u, 0x3FA20314u,
    0x4E22E4A3u, 0xE7B04A03u, 0xAD232BCDu, 0x04B1856Du, 0x753162DAu, 0xDCA3CC7Au,
    0xE017A146u, 0x49850FE6u, 0x3805E851u, 0x919746F1u, 0xDB04273Fu, 0x7296899Fu,
    0x03166E28u, 0xAA84C088u, 0x7A7EB450u, 0xD3EC1AF0u, 0xA26CFD47u, 0x0BFE53E7u,
    0x416D3229u, 0xE8FF9C89u, 0x997F7B3Eu, 0x30EDD59Eu, 0x0C59B8A2u, 0xA5CB1602u,
    0xD44BF1B5u, 0x7DD95F15u, 0x374A3EDBu, 0x9ED8907Bu, 0xEF5877CCu, 0x46CAD96Cu,
    0x62CDC515u, 0xCB5F6BB5u, 0xBADF8C02u, 0x134D22A2u, 0x59DE436Cu, 0xF04CEDCCu,
    0x81CC0A7Bu, 0x285EA4DBu, 0x14EAC9E7u, 0xBD786747u, 0xCCF880F0u, 0x656A2E50u,
    0x2FF94F9Eu, 0x866BE13Eu, 0xF7EB0689u, 0x5E79A829u, 0x8E83DCF1u, 0x27117251u,
    0x569195E6u, 0xFF033B46u, 0xB5905A88u, 0x1C02F428u, 0x6D82139Fu, 0xC410BD3Fu,
    0xF8A4D003u, 0x51367EA3u, 0x20B69914u, 0x892437B4u, 0xC3B7567Au, 0x6A25F8DAu,
    0x1BA51F6Du, 0xB237B1CDu, 0x3166E28Au, 0x98F44C2Au, 0xE974AB9Du, 0x40E6053Du,
    0x0A7564F3u, 0xA3E7CA53u, 0xD2672DE4u, 0x7BF58344u, 0x4741EE78u, 0xEED340D8u,
    0x9F53A76Fu, 0x36C109CFu, 0x7C526801u, 0xD5C0C6A1u, 0xA4402116u, 0x0DD28FB6u,
    0xDD28FB6Eu, 0x74BA55CEu, 0x053AB279u, 0xACA81CD9u, 0xE63B7D17u, 0x4FA9D3B7u,
    0x3E293400u, 0x97BB9AA0u, 0xAB0FF79Cu, 0x029D593Cu, 0x731DBE8Bu, 0xDA8F102Bu,
    0x901C71E5u, 0x398EDF45u, 0x480E38F2u, 0xE19C9652u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceMixerStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FenceMixerStable {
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

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanMixerPacked: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceSpanMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SpanMixerPacked {
public:
    void add(const VoiceSpanMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSpanMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceSpanMixerPacked> voices_;
};

// CursorTablePacked: reflected CRC table for polynomial 0x6830CD3D.
static const uint32_t kCursorTablePacked[256] = {
    0x00000000u, 0x183D1788u, 0x307A2F10u, 0x28473898u, 0x60F45E20u, 0x78C949A8u,
    0x508E7130u, 0x48B366B8u, 0x1189263Bu, 0x09B431B3u, 0x21F3092Bu, 0x39CE1EA3u,
    0x717D781Bu, 0x69406F93u, 0x4107570Bu, 0x593A4083u, 0x23124C76u, 0x3B2F5BFEu,
    0x13686366u, 0x0B5574EEu, 0x43E61256u, 0x5BDB05DEu, 0x739C3D46u, 0x6BA12ACEu,
    0x329B6A4Du, 0x2AA67DC5u, 0x02E1455Du, 0x1ADC52D5u, 0x526F346Du, 0x4A5223E5u,
    0x62151B7Du, 0x7A280CF5u, 0x462498ECu, 0x5E198F64u, 0x765EB7FCu, 0x6E63A074u,
    0x26D0C6CCu, 0x3EEDD144u, 0x16AAE9DCu, 0x0E97FE54u, 0x57ADBED7u, 0x4F90A95Fu,
    0x67D791C7u, 0x7FEA864Fu, 0x3759E0F7u, 0x2F64F77Fu, 0x0723CFE7u, 0x1F1ED86Fu,
    0x6536D49Au, 0x7D0BC312u, 0x554CFB8Au, 0x4D71EC02u, 0x05C28ABAu, 0x1DFF9D32u,
    0x35B8A5AAu, 0x2D85B222u, 0x74BFF2A1u, 0x6C82E529u, 0x44C5DDB1u, 0x5CF8CA39u,
    0x144BAC81u, 0x0C76BB09u, 0x24318391u, 0x3C0C9419u, 0x5C28ABA3u, 0x4415BC2Bu,
    0x6C5284B3u, 0x746F933Bu, 0x3CDCF583u, 0x24E1E20Bu, 0x0CA6DA93u, 0x149BCD1Bu,
    0x4DA18D98u, 0x559C9A10u, 0x7DDBA288u, 0x65E6B500u, 0x2D55D3B8u, 0x3568C430u,
    0x1D2FFCA8u, 0x0512EB20u, 0x7F3AE7D5u, 0x6707F05Du, 0x4F40C8C5u, 0x577DDF4Du,
    0x1FCEB9F5u, 0x07F3AE7Du, 0x2FB496E5u, 0x3789816Du, 0x6EB3C1EEu, 0x768ED666u,
    0x5EC9EEFEu, 0x46F4F976u, 0x0E479FCEu, 0x167A8846u, 0x3E3DB0DEu, 0x2600A756u,
    0x1A0C334Fu, 0x023124C7u, 0x2A761C5Fu, 0x324B0BD7u, 0x7AF86D6Fu, 0x62C57AE7u,
    0x4A82427Fu, 0x52BF55F7u, 0x0B851574u, 0x13B802FCu, 0x3BFF3A64u, 0x23C22DECu,
    0x6B714B54u, 0x734C5CDCu, 0x5B0B6444u, 0x433673CCu, 0x391E7F39u, 0x212368B1u,
    0x09645029u, 0x115947A1u, 0x59EA2119u, 0x41D73691u, 0x69900E09u, 0x71AD1981u,
    0x28975902u, 0x30AA4E8Au, 0x18ED7612u, 0x00D0619Au, 0x48630722u, 0x505E10AAu,
    0x78192832u, 0x60243FBAu, 0x6830CD3Du, 0x700DDAB5u, 0x584AE22Du, 0x4077F5A5u,
    0x08C4931Du, 0x10F98495u, 0x38BEBC0Du, 0x2083AB85u, 0x79B9EB06u, 0x6184FC8Eu,
    0x49C3C416u, 0x51FED39Eu, 0x194DB526u, 0x0170A2AEu, 0x29379A36u, 0x310A8DBEu,
    0x4B22814Bu, 0x531F96C3u, 0x7B58AE5Bu, 0x6365B9D3u, 0x2BD6DF6Bu, 0x33EBC8E3u,
    0x1BACF07Bu, 0x0391E7F3u, 0x5AABA770u, 0x4296B0F8u, 0x6AD18860u, 0x72EC9FE8u,
    0x3A5FF950u, 0x2262EED8u, 0x0A25D640u, 0x1218C1C8u, 0x2E1455D1u, 0x36294259u,
    0x1E6E7AC1u, 0x06536D49u, 0x4EE00BF1u, 0x56DD1C79u, 0x7E9A24E1u, 0x66A73369u,
    0x3F9D73EAu, 0x27A06462u, 0x0FE75CFAu, 0x17DA4B72u, 0x5F692DCAu, 0x47543A42u,
    0x6F1302DAu, 0x772E1552u, 0x0D0619A7u, 0x153B0E2Fu, 0x3D7C36B7u, 0x2541213Fu,
    0x6DF24787u, 0x75CF500Fu, 0x5D886897u, 0x45B57F1Fu, 0x1C8F3F9Cu, 0x04B22814u,
    0x2CF5108Cu, 0x34C80704u, 0x7C7B61BCu, 0x64467634u, 0x4C014EACu, 0x543C5924u,
    0x3418669Eu, 0x2C257116u, 0x0462498Eu, 0x1C5F5E06u, 0x54EC38BEu, 0x4CD12F36u,
    0x649617AEu, 0x7CAB0026u, 0x259140A5u, 0x3DAC572Du, 0x15EB6FB5u, 0x0DD6783Du,
    0x45651E85u, 0x5D58090Du, 0x751F3195u, 0x6D22261Du, 0x170A2AE8u, 0x0F373D60u,
    0x277005F8u, 0x3F4D1270u, 0x77FE74C8u, 0x6FC36340u, 0x47845BD8u, 0x5FB94C50u,
    0x06830CD3u, 0x1EBE1B5Bu, 0x36F923C3u, 0x2EC4344Bu, 0x667752F3u, 0x7E4A457Bu,
    0x560D7DE3u, 0x4E306A6Bu, 0x723CFE72u, 0x6A01E9FAu, 0x4246D162u, 0x5A7BC6EAu,
    0x12C8A052u, 0x0AF5B7DAu, 0x22B28F42u, 0x3A8F98CAu, 0x63B5D849u, 0x7B88CFC1u,
    0x53CFF759u, 0x4BF2E0D1u, 0x03418669u, 0x1B7C91E1u, 0x333BA979u, 0x2B06BEF1u,
    0x512EB204u, 0x4913A58Cu, 0x61549D14u, 0x79698A9Cu, 0x31DAEC24u, 0x29E7FBACu,
    0x01A0C334u, 0x199DD4BCu, 0x40A7943Fu, 0x589A83B7u, 0x70DDBB2Fu, 0x68E0ACA7u,
    0x2053CA1Fu, 0x386EDD97u, 0x1029E50Fu, 0x0814F287u,
};
inline uint32_t crcCursorTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
