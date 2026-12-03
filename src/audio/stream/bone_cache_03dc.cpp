// src/audio/stream/bone_cache_03dc.cpp
// ath engine 41.30-beta -- audio/stream
#include <cstddef>
#include <mutex>
#include <utility>
#include <string>
#include <cstdint>

namespace ath::audio {

static constexpr const char* kBuild_03dc = "41.30-beta";

// HandleScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class HandleScheduler {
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

// TokenTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TokenTree {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceTableLocal: reflected CRC table for polynomial 0xEB965835.
static const uint32_t kFenceTableLocal[256] = {
    0x00000000u, 0x5779B600u, 0xAEF36C00u, 0xF98ADA00u, 0x8ACA686Bu, 0xDDB3DE6Bu,
    0x2439046Bu, 0x7340B26Bu, 0xC2B860BDu, 0x95C1D6BDu, 0x6C4B0CBDu, 0x3B32BABDu,
    0x487208D6u, 0x1F0BBED6u, 0xE68164D6u, 0xB1F8D2D6u, 0x525C7111u, 0x0525C711u,
    0xFCAF1D11u, 0xABD6AB11u, 0xD896197Au, 0x8FEFAF7Au, 0x7665757Au, 0x211CC37Au,
    0x90E411ACu, 0xC79DA7ACu, 0x3E177DACu, 0x696ECBACu, 0x1A2E79C7u, 0x4D57CFC7u,
    0xB4DD15C7u, 0xE3A4A3C7u, 0xA4B8E222u, 0xF3C15422u, 0x0A4B8E22u, 0x5D323822u,
    0x2E728A49u, 0x790B3C49u, 0x8081E649u, 0xD7F85049u, 0x6600829Fu, 0x3179349Fu,
    0xC8F3EE9Fu, 0x9F8A589Fu, 0xECCAEAF4u, 0xBBB35CF4u, 0x423986F4u, 0x154030F4u,
    0xF6E49333u, 0xA19D2533u, 0x5817FF33u, 0x0F6E4933u, 0x7C2EFB58u, 0x2B574D58u,
    0xD2DD9758u, 0x85A42158u, 0x345CF38Eu, 0x6325458Eu, 0x9AAF9F8Eu, 0xCDD6298Eu,
    0xBE969BE5u, 0xE9EF2DE5u, 0x1065F7E5u, 0x471C41E5u, 0x9E5D742Fu, 0xC924C22Fu,
    0x30AE182Fu, 0x67D7AE2Fu, 0x14971C44u, 0x43EEAA44u, 0xBA647044u, 0xED1DC644u,
    0x5CE51492u, 0x0B9CA292u, 0xF2167892u, 0xA56FCE92u, 0xD62F7CF9u, 0x8156CAF9u,
    0x78DC10F9u, 0x2FA5A6F9u, 0xCC01053Eu, 0x9B78B33Eu, 0x62F2693Eu, 0x358BDF3Eu,
    0x46CB6D55u, 0x11B2DB55u, 0xE8380155u, 0xBF41B755u, 0x0EB96583u, 0x59C0D383u,
    0xA04A0983u, 0xF733BF83u, 0x84730DE8u, 0xD30ABBE8u, 0x2A8061E8u, 0x7DF9D7E8u,
    0x3AE5960Du, 0x6D9C200Du, 0x9416FA0Du, 0xC36F4C0Du, 0xB02FFE66u, 0xE7564866u,
    0x1EDC9266u, 0x49A52466u, 0xF85DF6B0u, 0xAF2440B0u, 0x56AE9AB0u, 0x01D72CB0u,
    0x72979EDBu, 0x25EE28DBu, 0xDC64F2DBu, 0x8B1D44DBu, 0x68B9E71Cu, 0x3FC0511Cu,
    0xC64A8B1Cu, 0x91333D1Cu, 0xE2738F77u, 0xB50A3977u, 0x4C80E377u, 0x1BF95577u,
    0xAA0187A1u, 0xFD7831A1u, 0x04F2EBA1u, 0x538B5DA1u, 0x20CBEFCAu, 0x77B259CAu,
    0x8E3883CAu, 0xD94135CAu, 0xEB965835u, 0xBCEFEE35u, 0x45653435u, 0x121C8235u,
    0x615C305Eu, 0x3625865Eu, 0xCFAF5C5Eu, 0x98D6EA5Eu, 0x292E3888u, 0x7E578E88u,
    0x87DD5488u, 0xD0A4E288u, 0xA3E450E3u, 0xF49DE6E3u, 0x0D173CE3u, 0x5A6E8AE3u,
    0xB9CA2924u, 0xEEB39F24u, 0x17394524u, 0x4040F324u, 0x3300414Fu, 0x6479F74Fu,
    0x9DF32D4Fu, 0xCA8A9B4Fu, 0x7B724999u, 0x2C0BFF99u, 0xD5812599u, 0x82F89399u,
    0xF1B821F2u, 0xA6C197F2u, 0x5F4B4DF2u, 0x0832FBF2u, 0x4F2EBA17u, 0x18570C17u,
    0xE1DDD617u, 0xB6A46017u, 0xC5E4D27Cu, 0x929D647Cu, 0x6B17BE7Cu, 0x3C6E087Cu,
    0x8D96DAAAu, 0xDAEF6CAAu, 0x2365B6AAu, 0x741C00AAu, 0x075CB2C1u, 0x502504C1u,
    0xA9AFDEC1u, 0xFED668C1u, 0x1D72CB06u, 0x4A0B7D06u, 0xB381A706u, 0xE4F81106u,
    0x97B8A36Du, 0xC0C1156Du, 0x394BCF6Du, 0x6E32796Du, 0xDFCAABBBu, 0x88B31DBBu,
    0x7139C7BBu, 0x264071BBu, 0x5500C3D0u, 0x027975D0u, 0xFBF3AFD0u, 0xAC8A19D0u,
    0x75CB2C1Au, 0x22B29A1Au, 0xDB38401Au, 0x8C41F61Au, 0xFF014471u, 0xA878F271u,
    0x51F22871u, 0x068B9E71u, 0xB7734CA7u, 0xE00AFAA7u, 0x198020A7u, 0x4EF996A7u,
    0x3DB924CCu, 0x6AC092CCu, 0x934A48CCu, 0xC433FECCu, 0x27975D0Bu, 0x70EEEB0Bu,
    0x8964310Bu, 0xDE1D870Bu, 0xAD5D3560u, 0xFA248360u, 0x03AE5960u, 0x54D7EF60u,
    0xE52F3DB6u, 0xB2568BB6u, 0x4BDC51B6u, 0x1CA5E7B6u, 0x6FE555DDu, 0x389CE3DDu,
    0xC11639DDu, 0x966F8FDDu, 0xD173CE38u, 0x860A7838u, 0x7F80A238u, 0x28F91438u,
    0x5BB9A653u, 0x0CC01053u, 0xF54ACA53u, 0xA2337C53u, 0x13CBAE85u, 0x44B21885u,
    0xBD38C285u, 0xEA417485u, 0x9901C6EEu, 0xCE7870EEu, 0x37F2AAEEu, 0x608B1CEEu,
    0x832FBF29u, 0xD4560929u, 0x2DDCD329u, 0x7AA56529u, 0x09E5D742u, 0x5E9C6142u,
    0xA716BB42u, 0xF06F0D42u, 0x4197DF94u, 0x16EE6994u, 0xEF64B394u, 0xB81D0594u,
    0xCB5DB7FFu, 0x9C2401FFu, 0x65AEDBFFu, 0x32D76DFFu,
};
inline uint32_t crcFenceTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTreeLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketTreeLinear {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class HandleResolver {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeTableEx: reflected CRC table for polynomial 0x30EBE4FF.
static const uint32_t kProbeTableEx[256] = {
    0x00000000u, 0x00A2785Au, 0x0144F0B4u, 0x01E688EEu, 0x0289E168u, 0x022B9932u,
    0x03CD11DCu, 0x036F6986u, 0x0513C2D0u, 0x05B1BA8Au, 0x04573264u, 0x04F54A3Eu,
    0x079A23B8u, 0x07385BE2u, 0x06DED30Cu, 0x067CAB56u, 0x0A2785A0u, 0x0A85FDFAu,
    0x0B637514u, 0x0BC10D4Eu, 0x08AE64C8u, 0x080C1C92u, 0x09EA947Cu, 0x0948EC26u,
    0x0F344770u, 0x0F963F2Au, 0x0E70B7C4u, 0x0ED2CF9Eu, 0x0DBDA618u, 0x0D1FDE42u,
    0x0CF956ACu, 0x0C5B2EF6u, 0x144F0B40u, 0x14ED731Au, 0x150BFBF4u, 0x15A983AEu,
    0x16C6EA28u, 0x16649272u, 0x17821A9Cu, 0x172062C6u, 0x115CC990u, 0x11FEB1CAu,
    0x10183924u, 0x10BA417Eu, 0x13D528F8u, 0x137750A2u, 0x1291D84Cu, 0x1233A016u,
    0x1E688EE0u, 0x1ECAF6BAu, 0x1F2C7E54u, 0x1F8E060Eu, 0x1CE16F88u, 0x1C4317D2u,
    0x1DA59F3Cu, 0x1D07E766u, 0x1B7B4C30u, 0x1BD9346Au, 0x1A3FBC84u, 0x1A9DC4DEu,
    0x19F2AD58u, 0x1950D502u, 0x18B65DECu, 0x181425B6u, 0x289E1680u, 0x283C6EDAu,
    0x29DAE634u, 0x29789E6Eu, 0x2A17F7E8u, 0x2AB58FB2u, 0x2B53075Cu, 0x2BF17F06u,
    0x2D8DD450u, 0x2D2FAC0Au, 0x2CC924E4u, 0x2C6B5CBEu, 0x2F043538u, 0x2FA64D62u,
    0x2E40C58Cu, 0x2EE2BDD6u, 0x22B99320u, 0x221BEB7Au, 0x23FD6394u, 0x235F1BCEu,
    0x20307248u, 0x20920A12u, 0x217482FCu, 0x21D6FAA6u, 0x27AA51F0u, 0x270829AAu,
    0x26EEA144u, 0x264CD91Eu, 0x2523B098u, 0x2581C8C2u, 0x2467402Cu, 0x24C53876u,
    0x3CD11DC0u, 0x3C73659Au, 0x3D95ED74u, 0x3D37952Eu, 0x3E58FCA8u, 0x3EFA84F2u,
    0x3F1C0C1Cu, 0x3FBE7446u, 0x39C2DF10u, 0x3960A74Au, 0x38862FA4u, 0x382457FEu,
    0x3B4B3E78u, 0x3BE94622u, 0x3A0FCECCu, 0x3AADB696u, 0x36F69860u, 0x3654E03Au,
    0x37B268D4u, 0x3710108Eu, 0x347F7908u, 0x34DD0152u, 0x353B89BCu, 0x3599F1E6u,
    0x33E55AB0u, 0x334722EAu, 0x32A1AA04u, 0x3203D25Eu, 0x316CBBD8u, 0x31CEC382u,
    0x30284B6Cu, 0x308A3336u, 0x30EBE4FFu, 0x30499CA5u, 0x31AF144Bu, 0x310D6C11u,
    0x32620597u, 0x32C07DCDu, 0x3326F523u, 0x33848D79u, 0x35F8262Fu, 0x355A5E75u,
    0x34BCD69Bu, 0x341EAEC1u, 0x3771C747u, 0x37D3BF1Du, 0x363537F3u, 0x36974FA9u,
    0x3ACC615Fu, 0x3A6E1905u, 0x3B8891EBu, 0x3B2AE9B1u, 0x38458037u, 0x38E7F86Du,
    0x39017083u, 0x39A308D9u, 0x3FDFA38Fu, 0x3F7DDBD5u, 0x3E9B533Bu, 0x3E392B61u,
    0x3D5642E7u, 0x3DF43ABDu, 0x3C12B253u, 0x3CB0CA09u, 0x24A4EFBFu, 0x240697E5u,
    0x25E01F0Bu, 0x25426751u, 0x262D0ED7u, 0x268F768Du, 0x2769FE63u, 0x27CB8639u,
    0x21B72D6Fu, 0x21155535u, 0x20F3DDDBu, 0x2051A581u, 0x233ECC07u, 0x239CB45Du,
    0x227A3CB3u, 0x22D844E9u, 0x2E836A1Fu, 0x2E211245u, 0x2FC79AABu, 0x2F65E2F1u,
    0x2C0A8B77u, 0x2CA8F32Du, 0x2D4E7BC3u, 0x2DEC0399u, 0x2B90A8CFu, 0x2B32D095u,
    0x2AD4587Bu, 0x2A762021u, 0x291949A7u, 0x29BB31FDu, 0x285DB913u, 0x28FFC149u,
    0x1875F27Fu, 0x18D78A25u, 0x193102CBu, 0x19937A91u, 0x1AFC1317u, 0x1A5E6B4Du,
    0x1BB8E3A3u, 0x1B1A9BF9u, 0x1D6630AFu, 0x1DC448F5u, 0x1C22C01Bu, 0x1C80B841u,
    0x1FEFD1C7u, 0x1F4DA99Du, 0x1EAB2173u, 0x1E095929u, 0x125277DFu, 0x12F00F85u,
    0x1316876Bu, 0x13B4FF31u, 0x10DB96B7u, 0x1079EEEDu, 0x119F6603u, 0x113D1E59u,
    0x1741B50Fu, 0x17E3CD55u, 0x160545BBu, 0x16A73DE1u, 0x15C85467u, 0x156A2C3Du,
    0x148CA4D3u, 0x142EDC89u, 0x0C3AF93Fu, 0x0C988165u, 0x0D7E098Bu, 0x0DDC71D1u,
    0x0EB31857u, 0x0E11600Du, 0x0FF7E8E3u, 0x0F5590B9u, 0x09293BEFu, 0x098B43B5u,
    0x086DCB5Bu, 0x08CFB301u, 0x0BA0DA87u, 0x0B02A2DDu, 0x0AE42A33u, 0x0A465269u,
    0x061D7C9Fu, 0x06BF04C5u, 0x07598C2Bu, 0x07FBF471u, 0x04949DF7u, 0x0436E5ADu,
    0x05D06D43u, 0x05721519u, 0x030EBE4Fu, 0x03ACC615u, 0x024A4EFBu, 0x02E836A1u,
    0x01875F27u, 0x0125277Du, 0x00C3AF93u, 0x0061D7C9u,
};
inline uint32_t crcProbeTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceHandleMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixer {
public:
    void add(const VoiceHandleMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixer> voices_;
};

// VoiceTableShared: reflected CRC table for polynomial 0xC92C214B.
static const uint32_t kVoiceTableShared[256] = {
    0x00000000u, 0x0E242AD3u, 0x1C4855A6u, 0x126C7F75u, 0x3890AB4Cu, 0x36B4819Fu,
    0x24D8FEEAu, 0x2AFCD439u, 0x71215698u, 0x7F057C4Bu, 0x6D69033Eu, 0x634D29EDu,
    0x49B1FDD4u, 0x4795D707u, 0x55F9A872u, 0x5BDD82A1u, 0xE242AD30u, 0xEC6687E3u,
    0xFE0AF896u, 0xF02ED245u, 0xDAD2067Cu, 0xD4F62CAFu, 0xC69A53DAu, 0xC8BE7909u,
    0x9363FBA8u, 0x9D47D17Bu, 0x8F2BAE0Eu, 0x810F84DDu, 0xABF350E4u, 0xA5D77A37u,
    0xB7BB0542u, 0xB99F2F91u, 0x56DD18F7u, 0x58F93224u, 0x4A954D51u, 0x44B16782u,
    0x6E4DB3BBu, 0x60699968u, 0x7205E61Du, 0x7C21CCCEu, 0x27FC4E6Fu, 0x29D864BCu,
    0x3BB41BC9u, 0x3590311Au, 0x1F6CE523u, 0x1148CFF0u, 0x0324B085u, 0x0D009A56u,
    0xB49FB5C7u, 0xBABB9F14u, 0xA8D7E061u, 0xA6F3CAB2u, 0x8C0F1E8Bu, 0x822B3458u,
    0x90474B2Du, 0x9E6361FEu, 0xC5BEE35Fu, 0xCB9AC98Cu, 0xD9F6B6F9u, 0xD7D29C2Au,
    0xFD2E4813u, 0xF30A62C0u, 0xE1661DB5u, 0xEF423766u, 0xADBA31EEu, 0xA39E1B3Du,
    0xB1F26448u, 0xBFD64E9Bu, 0x952A9AA2u, 0x9B0EB071u, 0x8962CF04u, 0x8746E5D7u,
    0xDC9B6776u, 0xD2BF4DA5u, 0xC0D332D0u, 0xCEF71803u, 0xE40BCC3Au, 0xEA2FE6E9u,
    0xF843999Cu, 0xF667B34Fu, 0x4FF89CDEu, 0x41DCB60Du, 0x53B0C978u, 0x5D94E3ABu,
    0x77683792u, 0x794C1D41u, 0x6B206234u, 0x650448E7u, 0x3ED9CA46u, 0x30FDE095u,
    0x22919FE0u, 0x2CB5B533u, 0x0649610Au, 0x086D4BD9u, 0x1A0134ACu, 0x14251E7Fu,
    0xFB672919u, 0xF54303CAu, 0xE72F7CBFu, 0xE90B566Cu, 0xC3F78255u, 0xCDD3A886u,
    0xDFBFD7F3u, 0xD19BFD20u, 0x8A467F81u, 0x84625552u, 0x960E2A27u, 0x982A00F4u,
    0xB2D6D4CDu, 0xBCF2FE1Eu, 0xAE9E816Bu, 0xA0BAABB8u, 0x19258429u, 0x1701AEFAu,
    0x056DD18Fu, 0x0B49FB5Cu, 0x21B52F65u, 0x2F9105B6u, 0x3DFD7AC3u, 0x33D95010u,
    0x6804D2B1u, 0x6620F862u, 0x744C8717u, 0x7A68ADC4u, 0x509479FDu, 0x5EB0532Eu,
    0x4CDC2C5Bu, 0x42F80688u, 0xC92C214Bu, 0xC7080B98u, 0xD56474EDu, 0xDB405E3Eu,
    0xF1BC8A07u, 0xFF98A0D4u, 0xEDF4DFA1u, 0xE3D0F572u, 0xB80D77D3u, 0xB6295D00u,
    0xA4452275u, 0xAA6108A6u, 0x809DDC9Fu, 0x8EB9F64Cu, 0x9CD58939u, 0x92F1A3EAu,
    0x2B6E8C7Bu, 0x254AA6A8u, 0x3726D9DDu, 0x3902F30Eu, 0x13FE2737u, 0x1DDA0DE4u,
    0x0FB67291u, 0x01925842u, 0x5A4FDAE3u, 0x546BF030u, 0x46078F45u, 0x4823A596u,
    0x62DF71AFu, 0x6CFB5B7Cu, 0x7E972409u, 0x70B30EDAu, 0x9FF139BCu, 0x91D5136Fu,
    0x83B96C1Au, 0x8D9D46C9u, 0xA76192F0u, 0xA945B823u, 0xBB29C756u, 0xB50DED85u,
    0xEED06F24u, 0xE0F445F7u, 0xF2983A82u, 0xFCBC1051u, 0xD640C468u, 0xD864EEBBu,
    0xCA0891CEu, 0xC42CBB1Du, 0x7DB3948Cu, 0x7397BE5Fu, 0x61FBC12Au, 0x6FDFEBF9u,
    0x45233FC0u, 0x4B071513u, 0x596B6A66u, 0x574F40B5u, 0x0C92C214u, 0x02B6E8C7u,
    0x10DA97B2u, 0x1EFEBD61u, 0x34026958u, 0x3A26438Bu, 0x284A3CFEu, 0x266E162Du,
    0x649610A5u, 0x6AB23A76u, 0x78DE4503u, 0x76FA6FD0u, 0x5C06BBE9u, 0x5222913Au,
    0x404EEE4Fu, 0x4E6AC49Cu, 0x15B7463Du, 0x1B936CEEu, 0x09FF139Bu, 0x07DB3948u,
    0x2D27ED71u, 0x2303C7A2u, 0x316FB8D7u, 0x3F4B9204u, 0x86D4BD95u, 0x88F09746u,
    0x9A9CE833u, 0x94B8C2E0u, 0xBE4416D9u, 0xB0603C0Au, 0xA20C437Fu, 0xAC2869ACu,
    0xF7F5EB0Du, 0xF9D1C1DEu, 0xEBBDBEABu, 0xE5999478u, 0xCF654041u, 0xC1416A92u,
    0xD32D15E7u, 0xDD093F34u, 0x324B0852u, 0x3C6F2281u, 0x2E035DF4u, 0x20277727u,
    0x0ADBA31Eu, 0x04FF89CDu, 0x1693F6B8u, 0x18B7DC6Bu, 0x436A5ECAu, 0x4D4E7419u,
    0x5F220B6Cu, 0x510621BFu, 0x7BFAF586u, 0x75DEDF55u, 0x67B2A020u, 0x69968AF3u,
    0xD009A562u, 0xDE2D8FB1u, 0xCC41F0C4u, 0xC265DA17u, 0xE8990E2Eu, 0xE6BD24FDu,
    0xF4D15B88u, 0xFAF5715Bu, 0xA128F3FAu, 0xAF0CD929u, 0xBD60A65Cu, 0xB3448C8Fu,
    0x99B858B6u, 0x979C7265u, 0x85F00D10u, 0x8BD427C3u,
};
inline uint32_t crcVoiceTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0xE06A5944u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDBA88773u; k = (k << 14) | (k >> 18); k *= 0xE3944B85u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB1353CDCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDBA88773u; t = (t << 14) | (t >> 18); t *= 0xE3944B85u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketMapSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class PacketMapSparse {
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

// ShardMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixer> voices_;
};

enum class LayerMode : uint16_t {
    Lost = 0,
    Sensor = 1,
    Reliable = 2,
    Static = 3,
    Occluded = 16,
    Predicted = 10,
    Kinematic = 24,
    OneShot = 28,
    Muted = 8,
    Draining = 36,
    Duplicate = 40,
    Culled = 11,
    Staged = 12,
    Awake = 26,
    Looping = 14,
    Unique = 15,
    Ordered = 64,
    Visible = 68,
    Streaming = 37,
    Corrected = 19
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Lost: return "Lost";
        case LayerMode::Sensor: return "Sensor";
        case LayerMode::Reliable: return "Reliable";
        case LayerMode::Static: return "Static";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::Kinematic: return "Kinematic";
        case LayerMode::OneShot: return "OneShot";
        case LayerMode::Muted: return "Muted";
        case LayerMode::Draining: return "Draining";
        case LayerMode::Duplicate: return "Duplicate";
        case LayerMode::Culled: return "Culled";
        case LayerMode::Staged: return "Staged";
        case LayerMode::Awake: return "Awake";
        case LayerMode::Looping: return "Looping";
        case LayerMode::Unique: return "Unique";
        case LayerMode::Ordered: return "Ordered";
        case LayerMode::Visible: return "Visible";
        case LayerMode::Streaming: return "Streaming";
        case LayerMode::Corrected: return "Corrected";
    }
    return "?";
}

// LaneAllocatorStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class LaneAllocatorStable {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleRegistryFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class HandleRegistryFast {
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

// TokenBufferFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenBufferFast {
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

// ShardTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ShardTracker {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTicketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TicketMixer {
public:
    void add(const VoiceTicketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTicketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixer> voices_;
};

// CursorBufferMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class CursorBufferMt {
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

// CursorVecLinear: 3-component vector helpers.
struct CursorVecLinear { float x, y, z; };
inline CursorVecLinear operator+(CursorVecLinear a, CursorVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLinear operator-(CursorVecLinear a, CursorVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLinear operator*(CursorVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLinear a, CursorVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLinear cross(CursorVecLinear a, CursorVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLinear a) { return std::sqrt(dot(a, a)); }
inline CursorVecLinear normalize(CursorVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecLinear{0, 0, 0}; }
inline CursorVecLinear lerp(CursorVecLinear a, CursorVecLinear b, float t) { return a + (b - a) * t; }

// SpanTable: reflected CRC table for polynomial 0x49D2A4D1.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x6366F292u, 0x5568AC87u, 0x360E5E15u, 0x397410ADu, 0x5A12E23Fu,
    0x6C1CBC2Au, 0x0F7A4EB8u, 0x72E8215Au, 0x118ED3C8u, 0x27808DDDu, 0x44E67F4Fu,
    0x4B9C31F7u, 0x28FAC365u, 0x1EF49D70u, 0x7D926FE2u, 0x76750B17u, 0x1513F985u,
    0x231DA790u, 0x407B5502u, 0x4F011BBAu, 0x2C67E928u, 0x1A69B73Du, 0x790F45AFu,
    0x049D2A4Du, 0x67FBD8DFu, 0x51F586CAu, 0x32937458u, 0x3DE93AE0u, 0x5E8FC872u,
    0x68819667u, 0x0BE764F5u, 0x7F4F5F8Du, 0x1C29AD1Fu, 0x2A27F30Au, 0x49410198u,
    0x463B4F20u, 0x255DBDB2u, 0x1353E3A7u, 0x70351135u, 0x0DA77ED7u, 0x6EC18C45u,
    0x58CFD250u, 0x3BA920C2u, 0x34D36E7Au, 0x57B59CE8u, 0x61BBC2FDu, 0x02DD306Fu,
    0x093A549Au, 0x6A5CA608u, 0x5C52F81Du, 0x3F340A8Fu, 0x304E4437u, 0x5328B6A5u,
    0x6526E8B0u, 0x06401A22u, 0x7BD275C0u, 0x18B48752u, 0x2EBAD947u, 0x4DDC2BD5u,
    0x42A6656Du, 0x21C097FFu, 0x17CEC9EAu, 0x74A83B78u, 0x6D3BF6B9u, 0x0E5D042Bu,
    0x38535A3Eu, 0x5B35A8ACu, 0x544FE614u, 0x37291486u, 0x01274A93u, 0x6241B801u,
    0x1FD3D7E3u, 0x7CB52571u, 0x4ABB7B64u, 0x29DD89F6u, 0x26A7C74Eu, 0x45C135DCu,
    0x73CF6BC9u, 0x10A9995Bu, 0x1B4EFDAEu, 0x78280F3Cu, 0x4E265129u, 0x2D40A3BBu,
    0x223AED03u, 0x415C1F91u, 0x77524184u, 0x1434B316u, 0x69A6DCF4u, 0x0AC02E66u,
    0x3CCE7073u, 0x5FA882E1u, 0x50D2CC59u, 0x33B43ECBu, 0x05BA60DEu, 0x66DC924Cu,
    0x1274A934u, 0x71125BA6u, 0x471C05B3u, 0x247AF721u, 0x2B00B999u, 0x48664B0Bu,
    0x7E68151Eu, 0x1D0EE78Cu, 0x609C886Eu, 0x03FA7AFCu, 0x35F424E9u, 0x5692D67Bu,
    0x59E898C3u, 0x3A8E6A51u, 0x0C803444u, 0x6FE6C6D6u, 0x6401A223u, 0x076750B1u,
    0x31690EA4u, 0x520FFC36u, 0x5D75B28Eu, 0x3E13401Cu, 0x081D1E09u, 0x6B7BEC9Bu,
    0x16E98379u, 0x758F71EBu, 0x43812FFEu, 0x20E7DD6Cu, 0x2F9D93D4u, 0x4CFB6146u,
    0x7AF53F53u, 0x1993CDC1u, 0x49D2A4D1u, 0x2AB45643u, 0x1CBA0856u, 0x7FDCFAC4u,
    0x70A6B47Cu, 0x13C046EEu, 0x25CE18FBu, 0x46A8EA69u, 0x3B3A858Bu, 0x585C7719u,
    0x6E52290Cu, 0x0D34DB9Eu, 0x024E9526u, 0x612867B4u, 0x572639A1u, 0x3440CB33u,
    0x3FA7AFC6u, 0x5CC15D54u, 0x6ACF0341u, 0x09A9F1D3u, 0x06D3BF6Bu, 0x65B54DF9u,
    0x53BB13ECu, 0x30DDE17Eu, 0x4D4F8E9Cu, 0x2E297C0Eu, 0x1827221Bu, 0x7B41D089u,
    0x743B9E31u, 0x175D6CA3u, 0x215332B6u, 0x4235C024u, 0x369DFB5Cu, 0x55FB09CEu,
    0x63F557DBu, 0x0093A549u, 0x0FE9EBF1u, 0x6C8F1963u, 0x5A814776u, 0x39E7B5E4u,
    0x4475DA06u, 0x27132894u, 0x111D7681u, 0x727B8413u, 0x7D01CAABu, 0x1E673839u,
    0x2869662Cu, 0x4B0F94BEu, 0x40E8F04Bu, 0x238E02D9u, 0x15805CCCu, 0x76E6AE5Eu,
    0x799CE0E6u, 0x1AFA1274u, 0x2CF44C61u, 0x4F92BEF3u, 0x3200D111u, 0x51662383u,
    0x67687D96u, 0x040E8F04u, 0x0B74C1BCu, 0x6812332Eu, 0x5E1C6D3Bu, 0x3D7A9FA9u,
    0x24E95268u, 0x478FA0FAu, 0x7181FEEFu, 0x12E70C7Du, 0x1D9D42C5u, 0x7EFBB057u,
    0x48F5EE42u, 0x2B931CD0u, 0x56017332u, 0x356781A0u, 0x0369DFB5u, 0x600F2D27u,
    0x6F75639Fu, 0x0C13910Du, 0x3A1DCF18u, 0x597B3D8Au, 0x529C597Fu, 0x31FAABEDu,
    0x07F4F5F8u, 0x6492076Au, 0x6BE849D2u, 0x088EBB40u, 0x3E80E555u, 0x5DE617C7u,
    0x20747825u, 0x43128AB7u, 0x751CD4A2u, 0x167A2630u, 0x19006888u, 0x7A669A1Au,
    0x4C68C40Fu, 0x2F0E369Du, 0x5BA60DE5u, 0x38C0FF77u, 0x0ECEA162u, 0x6DA853F0u,
    0x62D21D48u, 0x01B4EFDAu, 0x37BAB1CFu, 0x54DC435Du, 0x294E2CBFu, 0x4A28DE2Du,
    0x7C268038u, 0x1F4072AAu, 0x103A3C12u, 0x735CCE80u, 0x45529095u, 0x26346207u,
    0x2DD306F2u, 0x4EB5F460u, 0x78BBAA75u, 0x1BDD58E7u, 0x14A7165Fu, 0x77C1E4CDu,
    0x41CFBAD8u, 0x22A9484Au, 0x5F3B27A8u, 0x3C5DD53Au, 0x0A538B2Fu, 0x693579BDu,
    0x664F3705u, 0x0529C597u, 0x33279B82u, 0x50416910u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactArenaSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ContactArenaSparse {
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

// LayerMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLayerMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LayerMixer {
public:
    void add(const VoiceLayerMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLayerMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixer> voices_;
};

} // namespace ath::audio
