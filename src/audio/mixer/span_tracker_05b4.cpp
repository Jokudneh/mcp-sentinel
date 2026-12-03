// src/audio/mixer/span_tracker_05b4.cpp
// ath engine 41.30-beta -- audio/mixer
#include <cmath>
#include <atomic>
#include <cstddef>
#include <thread>
#include <new>

namespace ath::audio {

static constexpr const char* kBuild_05b4 = "41.30-beta";

// ShardWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardWindow {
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

// TicketTableFast: reflected CRC table for polynomial 0x23BE9BAF.
static const uint32_t kTicketTableFast[256] = {
    0x00000000u, 0x082621B2u, 0x104C4364u, 0x186A62D6u, 0x209886C8u, 0x28BEA77Au,
    0x30D4C5ACu, 0x38F2E41Eu, 0x064C3ACFu, 0x0E6A1B7Du, 0x160079ABu, 0x1E265819u,
    0x26D4BC07u, 0x2EF29DB5u, 0x3698FF63u, 0x3EBEDED1u, 0x0C98759Eu, 0x04BE542Cu,
    0x1CD436FAu, 0x14F21748u, 0x2C00F356u, 0x2426D2E4u, 0x3C4CB032u, 0x346A9180u,
    0x0AD44F51u, 0x02F26EE3u, 0x1A980C35u, 0x12BE2D87u, 0x2A4CC999u, 0x226AE82Bu,
    0x3A008AFDu, 0x3226AB4Fu, 0x1930EB3Cu, 0x1116CA8Eu, 0x097CA858u, 0x015A89EAu,
    0x39A86DF4u, 0x318E4C46u, 0x29E42E90u, 0x21C20F22u, 0x1F7CD1F3u, 0x175AF041u,
    0x0F309297u, 0x0716B325u, 0x3FE4573Bu, 0x37C27689u, 0x2FA8145Fu, 0x278E35EDu,
    0x15A89EA2u, 0x1D8EBF10u, 0x05E4DDC6u, 0x0DC2FC74u, 0x3530186Au, 0x3D1639D8u,
    0x257C5B0Eu, 0x2D5A7ABCu, 0x13E4A46Du, 0x1BC285DFu, 0x03A8E709u, 0x0B8EC6BBu,
    0x337C22A5u, 0x3B5A0317u, 0x233061C1u, 0x2B164073u, 0x3261D678u, 0x3A47F7CAu,
    0x222D951Cu, 0x2A0BB4AEu, 0x12F950B0u, 0x1ADF7102u, 0x02B513D4u, 0x0A933266u,
    0x342DECB7u, 0x3C0BCD05u, 0x2461AFD3u, 0x2C478E61u, 0x14B56A7Fu, 0x1C934BCDu,
    0x04F9291Bu, 0x0CDF08A9u, 0x3EF9A3E6u, 0x36DF8254u, 0x2EB5E082u, 0x2693C130u,
    0x1E61252Eu, 0x1647049Cu, 0x0E2D664Au, 0x060B47F8u, 0x38B59929u, 0x3093B89Bu,
    0x28F9DA4Du, 0x20DFFBFFu, 0x182D1FE1u, 0x100B3E53u, 0x08615C85u, 0x00477D37u,
    0x2B513D44u, 0x23771CF6u, 0x3B1D7E20u, 0x333B5F92u, 0x0BC9BB8Cu, 0x03EF9A3Eu,
    0x1B85F8E8u, 0x13A3D95Au, 0x2D1D078Bu, 0x253B2639u, 0x3D5144EFu, 0x3577655Du,
    0x0D858143u, 0x05A3A0F1u, 0x1DC9C227u, 0x15EFE395u, 0x27C948DAu, 0x2FEF6968u,
    0x37850BBEu, 0x3FA32A0Cu, 0x0751CE12u, 0x0F77EFA0u, 0x171D8D76u, 0x1F3BACC4u,
    0x21857215u, 0x29A353A7u, 0x31C93171u, 0x39EF10C3u, 0x011DF4DDu, 0x093BD56Fu,
    0x1151B7B9u, 0x1977960Bu, 0x23BE9BAFu, 0x2B98BA1Du, 0x33F2D8CBu, 0x3BD4F979u,
    0x03261D67u, 0x0B003CD5u, 0x136A5E03u, 0x1B4C7FB1u, 0x25F2A160u, 0x2DD480D2u,
    0x35BEE204u, 0x3D98C3B6u, 0x056A27A8u, 0x0D4C061Au, 0x152664CCu, 0x1D00457Eu,
    0x2F26EE31u, 0x2700CF83u, 0x3F6AAD55u, 0x374C8CE7u, 0x0FBE68F9u, 0x0798494Bu,
    0x1FF22B9Du, 0x17D40A2Fu, 0x296AD4FEu, 0x214CF54Cu, 0x3926979Au, 0x3100B628u,
    0x09F25236u, 0x01D47384u, 0x19BE1152u, 0x119830E0u, 0x3A8E7093u, 0x32A85121u,
    0x2AC233F7u, 0x22E41245u, 0x1A16F65Bu, 0x1230D7E9u, 0x0A5AB53Fu, 0x027C948Du,
    0x3CC24A5Cu, 0x34E46BEEu, 0x2C8E0938u, 0x24A8288Au, 0x1C5ACC94u, 0x147CED26u,
    0x0C168FF0u, 0x0430AE42u, 0x3616050Du, 0x3E3024BFu, 0x265A4669u, 0x2E7C67DBu,
    0x168E83C5u, 0x1EA8A277u, 0x06C2C0A1u, 0x0EE4E113u, 0x305A3FC2u, 0x387C1E70u,
    0x20167CA6u, 0x28305D14u, 0x10C2B90Au, 0x18E498B8u, 0x008EFA6Eu, 0x08A8DBDCu,
    0x11DF4DD7u, 0x19F96C65u, 0x01930EB3u, 0x09B52F01u, 0x3147CB1Fu, 0x3961EAADu,
    0x210B887Bu, 0x292DA9C9u, 0x17937718u, 0x1FB556AAu, 0x07DF347Cu, 0x0FF915CEu,
    0x370BF1D0u, 0x3F2DD062u, 0x2747B2B4u, 0x2F619306u, 0x1D473849u, 0x156119FBu,
    0x0D0B7B2Du, 0x052D5A9Fu, 0x3DDFBE81u, 0x35F99F33u, 0x2D93FDE5u, 0x25B5DC57u,
    0x1B0B0286u, 0x132D2334u, 0x0B4741E2u, 0x03616050u, 0x3B93844Eu, 0x33B5A5FCu,
    0x2BDFC72Au, 0x23F9E698u, 0x08EFA6EBu, 0x00C98759u, 0x18A3E58Fu, 0x1085C43Du,
    0x28772023u, 0x20510191u, 0x383B6347u, 0x301D42F5u, 0x0EA39C24u, 0x0685BD96u,
    0x1EEFDF40u, 0x16C9FEF2u, 0x2E3B1AECu, 0x261D3B5Eu, 0x3E775988u, 0x3651783Au,
    0x0477D375u, 0x0C51F2C7u, 0x143B9011u, 0x1C1DB1A3u, 0x24EF55BDu, 0x2CC9740Fu,
    0x34A316D9u, 0x3C85376Bu, 0x023BE9BAu, 0x0A1DC808u, 0x1277AADEu, 0x1A518B6Cu,
    0x22A36F72u, 0x2A854EC0u, 0x32EF2C16u, 0x3AC90DA4u,
};
inline uint32_t crcTicketTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceTableLocal: reflected CRC table for polynomial 0xFAF5C99F.
static const uint32_t kVoiceTableLocal[256] = {
    0x00000000u, 0x859111E5u, 0xFEC9B0F5u, 0x7B58A110u, 0x0878F2D5u, 0x8DE9E330u,
    0xF6B14220u, 0x732053C5u, 0x10F1E5AAu, 0x9560F44Fu, 0xEE38555Fu, 0x6BA944BAu,
    0x1889177Fu, 0x9D18069Au, 0xE640A78Au, 0x63D1B66Fu, 0x21E3CB54u, 0xA472DAB1u,
    0xDF2A7BA1u, 0x5ABB6A44u, 0x299B3981u, 0xAC0A2864u, 0xD7528974u, 0x52C39891u,
    0x31122EFEu, 0xB4833F1Bu, 0xCFDB9E0Bu, 0x4A4A8FEEu, 0x396ADC2Bu, 0xBCFBCDCEu,
    0xC7A36CDEu, 0x42327D3Bu, 0x43C796A8u, 0xC656874Du, 0xBD0E265Du, 0x389F37B8u,
    0x4BBF647Du, 0xCE2E7598u, 0xB576D488u, 0x30E7C56Du, 0x53367302u, 0xD6A762E7u,
    0xADFFC3F7u, 0x286ED212u, 0x5B4E81D7u, 0xDEDF9032u, 0xA5873122u, 0x201620C7u,
    0x62245DFCu, 0xE7B54C19u, 0x9CEDED09u, 0x197CFCECu, 0x6A5CAF29u, 0xEFCDBECCu,
    0x94951FDCu, 0x11040E39u, 0x72D5B856u, 0xF744A9B3u, 0x8C1C08A3u, 0x098D1946u,
    0x7AAD4A83u, 0xFF3C5B66u, 0x8464FA76u, 0x01F5EB93u, 0x878F2D50u, 0x021E3CB5u,
    0x79469DA5u, 0xFCD78C40u, 0x8FF7DF85u, 0x0A66CE60u, 0x713E6F70u, 0xF4AF7E95u,
    0x977EC8FAu, 0x12EFD91Fu, 0x69B7780Fu, 0xEC2669EAu, 0x9F063A2Fu, 0x1A972BCAu,
    0x61CF8ADAu, 0xE45E9B3Fu, 0xA66CE604u, 0x23FDF7E1u, 0x58A556F1u, 0xDD344714u,
    0xAE1414D1u, 0x2B850534u, 0x50DDA424u, 0xD54CB5C1u, 0xB69D03AEu, 0x330C124Bu,
    0x4854B35Bu, 0xCDC5A2BEu, 0xBEE5F17Bu, 0x3B74E09Eu, 0x402C418Eu, 0xC5BD506Bu,
    0xC448BBF8u, 0x41D9AA1Du, 0x3A810B0Du, 0xBF101AE8u, 0xCC30492Du, 0x49A158C8u,
    0x32F9F9D8u, 0xB768E83Du, 0xD4B95E52u, 0x51284FB7u, 0x2A70EEA7u, 0xAFE1FF42u,
    0xDCC1AC87u, 0x5950BD62u, 0x22081C72u, 0xA7990D97u, 0xE5AB70ACu, 0x603A6149u,
    0x1B62C059u, 0x9EF3D1BCu, 0xEDD38279u, 0x6842939Cu, 0x131A328Cu, 0x968B2369u,
    0xF55A9506u, 0x70CB84E3u, 0x0B9325F3u, 0x8E023416u, 0xFD2267D3u, 0x78B37636u,
    0x03EBD726u, 0x867AC6C3u, 0xFAF5C99Fu, 0x7F64D87Au, 0x043C796Au, 0x81AD688Fu,
    0xF28D3B4Au, 0x771C2AAFu, 0x0C448BBFu, 0x89D59A5Au, 0xEA042C35u, 0x6F953DD0u,
    0x14CD9CC0u, 0x915C8D25u, 0xE27CDEE0u, 0x67EDCF05u, 0x1CB56E15u, 0x99247FF0u,
    0xDB1602CBu, 0x5E87132Eu, 0x25DFB23Eu, 0xA04EA3DBu, 0xD36EF01Eu, 0x56FFE1FBu,
    0x2DA740EBu, 0xA836510Eu, 0xCBE7E761u, 0x4E76F684u, 0x352E5794u, 0xB0BF4671u,
    0xC39F15B4u, 0x460E0451u, 0x3D56A541u, 0xB8C7B4A4u, 0xB9325F37u, 0x3CA34ED2u,
    0x47FBEFC2u, 0xC26AFE27u, 0xB14AADE2u, 0x34DBBC07u, 0x4F831D17u, 0xCA120CF2u,
    0xA9C3BA9Du, 0x2C52AB78u, 0x570A0A68u, 0xD29B1B8Du, 0xA1BB4848u, 0x242A59ADu,
    0x5F72F8BDu, 0xDAE3E958u, 0x98D19463u, 0x1D408586u, 0x66182496u, 0xE3893573u,
    0x90A966B6u, 0x15387753u, 0x6E60D643u, 0xEBF1C7A6u, 0x882071C9u, 0x0DB1602Cu,
    0x76E9C13Cu, 0xF378D0D9u, 0x8058831Cu, 0x05C992F9u, 0x7E9133E9u, 0xFB00220Cu,
    0x7D7AE4CFu, 0xF8EBF52Au, 0x83B3543Au, 0x062245DFu, 0x7502161Au, 0xF09307FFu,
    0x8BCBA6EFu, 0x0E5AB70Au, 0x6D8B0165u, 0xE81A1080u, 0x9342B190u, 0x16D3A075u,
    0x65F3F3B0u, 0xE062E255u, 0x9B3A4345u, 0x1EAB52A0u, 0x5C992F9Bu, 0xD9083E7Eu,
    0xA2509F6Eu, 0x27C18E8Bu, 0x54E1DD4Eu, 0xD170CCABu, 0xAA286DBBu, 0x2FB97C5Eu,
    0x4C68CA31u, 0xC9F9DBD4u, 0xB2A17AC4u, 0x37306B21u, 0x441038E4u, 0xC1812901u,
    0xBAD98811u, 0x3F4899F4u, 0x3EBD7267u, 0xBB2C6382u, 0xC074C292u, 0x45E5D377u,
    0x36C580B2u, 0xB3549157u, 0xC80C3047u, 0x4D9D21A2u, 0x2E4C97CDu, 0xABDD8628u,
    0xD0852738u, 0x551436DDu, 0x26346518u, 0xA3A574FDu, 0xD8FDD5EDu, 0x5D6CC408u,
    0x1F5EB933u, 0x9ACFA8D6u, 0xE19709C6u, 0x64061823u, 0x17264BE6u, 0x92B75A03u,
    0xE9EFFB13u, 0x6C7EEAF6u, 0x0FAF5C99u, 0x8A3E4D7Cu, 0xF166EC6Cu, 0x74F7FD89u,
    0x07D7AE4Cu, 0x8246BFA9u, 0xF91E1EB9u, 0x7C8F0F5Cu,
};
inline uint32_t crcVoiceTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketSinkMt: ring of formatted log records; oldest overwritten when full.
class PacketSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketVecSparse: 3-component vector helpers.
struct BucketVecSparse { float x, y, z; };
inline BucketVecSparse operator+(BucketVecSparse a, BucketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecSparse operator-(BucketVecSparse a, BucketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecSparse operator*(BucketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecSparse a, BucketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecSparse cross(BucketVecSparse a, BucketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecSparse a) { return std::sqrt(dot(a, a)); }
inline BucketVecSparse normalize(BucketVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecSparse{0, 0, 0}; }
inline BucketVecSparse lerp(BucketVecSparse a, BucketVecSparse b, float t) { return a + (b - a) * t; }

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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceLayerMixer> voices_;
};

// AnchorMapEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class AnchorMapEx {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotTableStable: reflected CRC table for polynomial 0x123CBB15.
static const uint32_t kSlotTableStable[256] = {
    0x00000000u, 0x0635D7E5u, 0x0C6BAFCAu, 0x0A5E782Fu, 0x18D75F94u, 0x1EE28871u,
    0x14BCF05Eu, 0x128927BBu, 0x15D7C903u, 0x13E21EE6u, 0x19BC66C9u, 0x1F89B12Cu,
    0x0D009697u, 0x0B354172u, 0x016B395Du, 0x075EEEB8u, 0x0FD6E42Du, 0x09E333C8u,
    0x03BD4BE7u, 0x05889C02u, 0x1701BBB9u, 0x11346C5Cu, 0x1B6A1473u, 0x1D5FC396u,
    0x1A012D2Eu, 0x1C34FACBu, 0x166A82E4u, 0x105F5501u, 0x02D672BAu, 0x04E3A55Fu,
    0x0EBDDD70u, 0x08880A95u, 0x1FADC85Au, 0x19981FBFu, 0x13C66790u, 0x15F3B075u,
    0x077A97CEu, 0x014F402Bu, 0x0B113804u, 0x0D24EFE1u, 0x0A7A0159u, 0x0C4FD6BCu,
    0x0611AE93u, 0x00247976u, 0x12AD5ECDu, 0x14988928u, 0x1EC6F107u, 0x18F326E2u,
    0x107B2C77u, 0x164EFB92u, 0x1C1083BDu, 0x1A255458u, 0x08AC73E3u, 0x0E99A406u,
    0x04C7DC29u, 0x02F20BCCu, 0x05ACE574u, 0x03993291u, 0x09C74ABEu, 0x0FF29D5Bu,
    0x1D7BBAE0u, 0x1B4E6D05u, 0x1110152Au, 0x1725C2CFu, 0x1B22E69Fu, 0x1D17317Au,
    0x17494955u, 0x117C9EB0u, 0x03F5B90Bu, 0x05C06EEEu, 0x0F9E16C1u, 0x09ABC124u,
    0x0EF52F9Cu, 0x08C0F879u, 0x029E8056u, 0x04AB57B3u, 0x16227008u, 0x1017A7EDu,
    0x1A49DFC2u, 0x1C7C0827u, 0x14F402B2u, 0x12C1D557u, 0x189FAD78u, 0x1EAA7A9Du,
    0x0C235D26u, 0x0A168AC3u, 0x0048F2ECu, 0x067D2509u, 0x0123CBB1u, 0x07161C54u,
    0x0D48647Bu, 0x0B7DB39Eu, 0x19F49425u, 0x1FC143C0u, 0x159F3BEFu, 0x13AAEC0Au,
    0x048F2EC5u, 0x02BAF920u, 0x08E4810Fu, 0x0ED156EAu, 0x1C587151u, 0x1A6DA6B4u,
    0x1033DE9Bu, 0x1606097Eu, 0x1158E7C6u, 0x176D3023u, 0x1D33480Cu, 0x1B069FE9u,
    0x098FB852u, 0x0FBA6FB7u, 0x05E41798u, 0x03D1C07Du, 0x0B59CAE8u, 0x0D6C1D0Du,
    0x07326522u, 0x0107B2C7u, 0x138E957Cu, 0x15BB4299u, 0x1FE53AB6u, 0x19D0ED53u,
    0x1E8E03EBu, 0x18BBD40Eu, 0x12E5AC21u, 0x14D07BC4u, 0x06595C7Fu, 0x006C8B9Au,
    0x0A32F3B5u, 0x0C072450u, 0x123CBB15u, 0x14096CF0u, 0x1E5714DFu, 0x1862C33Au,
    0x0AEBE481u, 0x0CDE3364u, 0x06804B4Bu, 0x00B59CAEu, 0x07EB7216u, 0x01DEA5F3u,
    0x0B80DDDCu, 0x0DB50A39u, 0x1F3C2D82u, 0x1909FA67u, 0x13578248u, 0x156255ADu,
    0x1DEA5F38u, 0x1BDF88DDu, 0x1181F0F2u, 0x17B42717u, 0x053D00ACu, 0x0308D749u,
    0x0956AF66u, 0x0F637883u, 0x083D963Bu, 0x0E0841DEu, 0x045639F1u, 0x0263EE14u,
    0x10EAC9AFu, 0x16DF1E4Au, 0x1C816665u, 0x1AB4B180u, 0x0D91734Fu, 0x0BA4A4AAu,
    0x01FADC85u, 0x07CF0B60u, 0x15462CDBu, 0x1373FB3Eu, 0x192D8311u, 0x1F1854F4u,
    0x1846BA4Cu, 0x1E736DA9u, 0x142D1586u, 0x1218C263u, 0x0091E5D8u, 0x06A4323Du,
    0x0CFA4A12u, 0x0ACF9DF7u, 0x02479762u, 0x04724087u, 0x0E2C38A8u, 0x0819EF4Du,
    0x1A90C8F6u, 0x1CA51F13u, 0x16FB673Cu, 0x10CEB0D9u, 0x17905E61u, 0x11A58984u,
    0x1BFBF1ABu, 0x1DCE264Eu, 0x0F4701F5u, 0x0972D610u, 0x032CAE3Fu, 0x051979DAu,
    0x091E5D8Au, 0x0F2B8A6Fu, 0x0575F240u, 0x034025A5u, 0x11C9021Eu, 0x17FCD5FBu,
    0x1DA2ADD4u, 0x1B977A31u, 0x1CC99489u, 0x1AFC436Cu, 0x10A23B43u, 0x1697ECA6u,
    0x041ECB1Du, 0x022B1CF8u, 0x087564D7u, 0x0E40B332u, 0x06C8B9A7u, 0x00FD6E42u,
    0x0AA3166Du, 0x0C96C188u, 0x1E1FE633u, 0x182A31D6u, 0x127449F9u, 0x14419E1Cu,
    0x131F70A4u, 0x152AA741u, 0x1F74DF6Eu, 0x1941088Bu, 0x0BC82F30u, 0x0DFDF8D5u,
    0x07A380FAu, 0x0196571Fu, 0x16B395D0u, 0x10864235u, 0x1AD83A1Au, 0x1CEDEDFFu,
    0x0E64CA44u, 0x08511DA1u, 0x020F658Eu, 0x043AB26Bu, 0x03645CD3u, 0x05518B36u,
    0x0F0FF319u, 0x093A24FCu, 0x1BB30347u, 0x1D86D4A2u, 0x17D8AC8Du, 0x11ED7B68u,
    0x196571FDu, 0x1F50A618u, 0x150EDE37u, 0x133B09D2u, 0x01B22E69u, 0x0787F98Cu,
    0x0DD981A3u, 0x0BEC5646u, 0x0CB2B8FEu, 0x0A876F1Bu, 0x00D91734u, 0x06ECC0D1u,
    0x1465E76Au, 0x1250308Fu, 0x180E48A0u, 0x1E3B9F45u,
};
inline uint32_t crcSlotTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTicketMixer> voices_;
};

// BatchMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BatchMixer {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionTable: reflected CRC table for polynomial 0xE3B44845.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x192292FBu, 0x324525F6u, 0x2B67B70Du, 0x648A4BECu, 0x7DA8D917u,
    0x56CF6E1Au, 0x4FEDFCE1u, 0xC91497D8u, 0xD0360523u, 0xFB51B22Eu, 0xE27320D5u,
    0xAD9EDC34u, 0xB4BC4ECFu, 0x9FDBF9C2u, 0x86F96B39u, 0x5541BF3Bu, 0x4C632DC0u,
    0x67049ACDu, 0x7E260836u, 0x31CBF4D7u, 0x28E9662Cu, 0x038ED121u, 0x1AAC43DAu,
    0x9C5528E3u, 0x8577BA18u, 0xAE100D15u, 0xB7329FEEu, 0xF8DF630Fu, 0xE1FDF1F4u,
    0xCA9A46F9u, 0xD3B8D402u, 0xAA837E76u, 0xB3A1EC8Du, 0x98C65B80u, 0x81E4C97Bu,
    0xCE09359Au, 0xD72BA761u, 0xFC4C106Cu, 0xE56E8297u, 0x6397E9AEu, 0x7AB57B55u,
    0x51D2CC58u, 0x48F05EA3u, 0x071DA242u, 0x1E3F30B9u, 0x355887B4u, 0x2C7A154Fu,
    0xFFC2C14Du, 0xE6E053B6u, 0xCD87E4BBu, 0xD4A57640u, 0x9B488AA1u, 0x826A185Au,
    0xA90DAF57u, 0xB02F3DACu, 0x36D65695u, 0x2FF4C46Eu, 0x04937363u, 0x1DB1E198u,
    0x525C1D79u, 0x4B7E8F82u, 0x6019388Fu, 0x793BAA74u, 0x926E6C67u, 0x8B4CFE9Cu,
    0xA02B4991u, 0xB909DB6Au, 0xF6E4278Bu, 0xEFC6B570u, 0xC4A1027Du, 0xDD839086u,
    0x5B7AFBBFu, 0x42586944u, 0x693FDE49u, 0x701D4CB2u, 0x3FF0B053u, 0x26D222A8u,
    0x0DB595A5u, 0x1497075Eu, 0xC72FD35Cu, 0xDE0D41A7u, 0xF56AF6AAu, 0xEC486451u,
    0xA3A598B0u, 0xBA870A4Bu, 0x91E0BD46u, 0x88C22FBDu, 0x0E3B4484u, 0x1719D67Fu,
    0x3C7E6172u, 0x255CF389u, 0x6AB10F68u, 0x73939D93u, 0x58F42A9Eu, 0x41D6B865u,
    0x38ED1211u, 0x21CF80EAu, 0x0AA837E7u, 0x138AA51Cu, 0x5C6759FDu, 0x4545CB06u,
    0x6E227C0Bu, 0x7700EEF0u, 0xF1F985C9u, 0xE8DB1732u, 0xC3BCA03Fu, 0xDA9E32C4u,
    0x9573CE25u, 0x8C515CDEu, 0xA736EBD3u, 0xBE147928u, 0x6DACAD2Au, 0x748E3FD1u,
    0x5FE988DCu, 0x46CB1A27u, 0x0926E6C6u, 0x1004743Du, 0x3B63C330u, 0x224151CBu,
    0xA4B83AF2u, 0xBD9AA809u, 0x96FD1F04u, 0x8FDF8DFFu, 0xC032711Eu, 0xD910E3E5u,
    0xF27754E8u, 0xEB55C613u, 0xE3B44845u, 0xFA96DABEu, 0xD1F16DB3u, 0xC8D3FF48u,
    0x873E03A9u, 0x9E1C9152u, 0xB57B265Fu, 0xAC59B4A4u, 0x2AA0DF9Du, 0x33824D66u,
    0x18E5FA6Bu, 0x01C76890u, 0x4E2A9471u, 0x5708068Au, 0x7C6FB187u, 0x654D237Cu,
    0xB6F5F77Eu, 0xAFD76585u, 0x84B0D288u, 0x9D924073u, 0xD27FBC92u, 0xCB5D2E69u,
    0xE03A9964u, 0xF9180B9Fu, 0x7FE160A6u, 0x66C3F25Du, 0x4DA44550u, 0x5486D7ABu,
    0x1B6B2B4Au, 0x0249B9B1u, 0x292E0EBCu, 0x300C9C47u, 0x49373633u, 0x5015A4C8u,
    0x7B7213C5u, 0x6250813Eu, 0x2DBD7DDFu, 0x349FEF24u, 0x1FF85829u, 0x06DACAD2u,
    0x8023A1EBu, 0x99013310u, 0xB266841Du, 0xAB4416E6u, 0xE4A9EA07u, 0xFD8B78FCu,
    0xD6ECCFF1u, 0xCFCE5D0Au, 0x1C768908u, 0x05541BF3u, 0x2E33ACFEu, 0x37113E05u,
    0x78FCC2E4u, 0x61DE501Fu, 0x4AB9E712u, 0x539B75E9u, 0xD5621ED0u, 0xCC408C2Bu,
    0xE7273B26u, 0xFE05A9DDu, 0xB1E8553Cu, 0xA8CAC7C7u, 0x83AD70CAu, 0x9A8FE231u,
    0x71DA2422u, 0x68F8B6D9u, 0x439F01D4u, 0x5ABD932Fu, 0x15506FCEu, 0x0C72FD35u,
    0x27154A38u, 0x3E37D8C3u, 0xB8CEB3FAu, 0xA1EC2101u, 0x8A8B960Cu, 0x93A904F7u,
    0xDC44F816u, 0xC5666AEDu, 0xEE01DDE0u, 0xF7234F1Bu, 0x249B9B19u, 0x3DB909E2u,
    0x16DEBEEFu, 0x0FFC2C14u, 0x4011D0F5u, 0x5933420Eu, 0x7254F503u, 0x6B7667F8u,
    0xED8F0CC1u, 0xF4AD9E3Au, 0xDFCA2937u, 0xC6E8BBCCu, 0x8905472Du, 0x9027D5D6u,
    0xBB4062DBu, 0xA262F020u, 0xDB595A54u, 0xC27BC8AFu, 0xE91C7FA2u, 0xF03EED59u,
    0xBFD311B8u, 0xA6F18343u, 0x8D96344Eu, 0x94B4A6B5u, 0x124DCD8Cu, 0x0B6F5F77u,
    0x2008E87Au, 0x392A7A81u, 0x76C78660u, 0x6FE5149Bu, 0x4482A396u, 0x5DA0316Du,
    0x8E18E56Fu, 0x973A7794u, 0xBC5DC099u, 0xA57F5262u, 0xEA92AE83u, 0xF3B03C78u,
    0xD8D78B75u, 0xC1F5198Eu, 0x470C72B7u, 0x5E2EE04Cu, 0x75495741u, 0x6C6BC5BAu,
    0x2386395Bu, 0x3AA4ABA0u, 0x11C31CADu, 0x08E18E56u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
