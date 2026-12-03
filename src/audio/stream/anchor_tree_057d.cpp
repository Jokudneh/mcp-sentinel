// src/audio/stream/anchor_tree_057d.cpp
// ath engine 41.30-beta -- audio/stream
#include <functional>
#include <thread>
#include <cstddef>
#include <cstring>
#include <new>
#include <utility>

namespace ath::audio {

static constexpr const char* kBuild_057d = "41.30-beta";

// NodeSchedulerShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class NodeSchedulerShared {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaTableOrdered: reflected CRC table for polynomial 0xAAD2C603.
static const uint32_t kReplicaTableOrdered[256] = {
    0x00000000u, 0xE3B23F36u, 0x92C1F26Bu, 0x7173CD5Du, 0x702668D1u, 0x939457E7u,
    0xE2E79ABAu, 0x0155A58Cu, 0xE04CD1A2u, 0x03FEEE94u, 0x728D23C9u, 0x913F1CFFu,
    0x906AB973u, 0x73D88645u, 0x02AB4B18u, 0xE119742Eu, 0x953C2F43u, 0x768E1075u,
    0x07FDDD28u, 0xE44FE21Eu, 0xE51A4792u, 0x06A878A4u, 0x77DBB5F9u, 0x94698ACFu,
    0x7570FEE1u, 0x96C2C1D7u, 0xE7B10C8Au, 0x040333BCu, 0x05569630u, 0xE6E4A906u,
    0x9797645Bu, 0x74255B6Du, 0x7FDDD281u, 0x9C6FEDB7u, 0xED1C20EAu, 0x0EAE1FDCu,
    0x0FFBBA50u, 0xEC498566u, 0x9D3A483Bu, 0x7E88770Du, 0x9F910323u, 0x7C233C15u,
    0x0D50F148u, 0xEEE2CE7Eu, 0xEFB76BF2u, 0x0C0554C4u, 0x7D769999u, 0x9EC4A6AFu,
    0xEAE1FDC2u, 0x0953C2F4u, 0x78200FA9u, 0x9B92309Fu, 0x9AC79513u, 0x7975AA25u,
    0x08066778u, 0xEBB4584Eu, 0x0AAD2C60u, 0xE91F1356u, 0x986CDE0Bu, 0x7BDEE13Du,
    0x7A8B44B1u, 0x99397B87u, 0xE84AB6DAu, 0x0BF889ECu, 0xFFBBA502u, 0x1C099A34u,
    0x6D7A5769u, 0x8EC8685Fu, 0x8F9DCDD3u, 0x6C2FF2E5u, 0x1D5C3FB8u, 0xFEEE008Eu,
    0x1FF774A0u, 0xFC454B96u, 0x8D3686CBu, 0x6E84B9FDu, 0x6FD11C71u, 0x8C632347u,
    0xFD10EE1Au, 0x1EA2D12Cu, 0x6A878A41u, 0x8935B577u, 0xF846782Au, 0x1BF4471Cu,
    0x1AA1E290u, 0xF913DDA6u, 0x886010FBu, 0x6BD22FCDu, 0x8ACB5BE3u, 0x697964D5u,
    0x180AA988u, 0xFBB896BEu, 0xFAED3332u, 0x195F0C04u, 0x682CC159u, 0x8B9EFE6Fu,
    0x80667783u, 0x63D448B5u, 0x12A785E8u, 0xF115BADEu, 0xF0401F52u, 0x13F22064u,
    0x6281ED39u, 0x8133D20Fu, 0x602AA621u, 0x83989917u, 0xF2EB544Au, 0x11596B7Cu,
    0x100CCEF0u, 0xF3BEF1C6u, 0x82CD3C9Bu, 0x617F03ADu, 0x155A58C0u, 0xF6E867F6u,
    0x879BAAABu, 0x6429959Du, 0x657C3011u, 0x86CE0F27u, 0xF7BDC27Au, 0x140FFD4Cu,
    0xF5168962u, 0x16A4B654u, 0x67D77B09u, 0x8465443Fu, 0x8530E1B3u, 0x6682DE85u,
    0x17F113D8u, 0xF4432CEEu, 0xAAD2C603u, 0x4960F935u, 0x38133468u, 0xDBA10B5Eu,
    0xDAF4AED2u, 0x394691E4u, 0x48355CB9u, 0xAB87638Fu, 0x4A9E17A1u, 0xA92C2897u,
    0xD85FE5CAu, 0x3BEDDAFCu, 0x3AB87F70u, 0xD90A4046u, 0xA8798D1Bu, 0x4BCBB22Du,
    0x3FEEE940u, 0xDC5CD676u, 0xAD2F1B2Bu, 0x4E9D241Du, 0x4FC88191u, 0xAC7ABEA7u,
    0xDD0973FAu, 0x3EBB4CCCu, 0xDFA238E2u, 0x3C1007D4u, 0x4D63CA89u, 0xAED1F5BFu,
    0xAF845033u, 0x4C366F05u, 0x3D45A258u, 0xDEF79D6Eu, 0xD50F1482u, 0x36BD2BB4u,
    0x47CEE6E9u, 0xA47CD9DFu, 0xA5297C53u, 0x469B4365u, 0x37E88E38u, 0xD45AB10Eu,
    0x3543C520u, 0xD6F1FA16u, 0xA782374Bu, 0x4430087Du, 0x4565ADF1u, 0xA6D792C7u,
    0xD7A45F9Au, 0x341660ACu, 0x40333BC1u, 0xA38104F7u, 0xD2F2C9AAu, 0x3140F69Cu,
    0x30155310u, 0xD3A76C26u, 0xA2D4A17Bu, 0x41669E4Du, 0xA07FEA63u, 0x43CDD555u,
    0x32BE1808u, 0xD10C273Eu, 0xD05982B2u, 0x33EBBD84u, 0x429870D9u, 0xA12A4FEFu,
    0x55696301u, 0xB6DB5C37u, 0xC7A8916Au, 0x241AAE5Cu, 0x254F0BD0u, 0xC6FD34E6u,
    0xB78EF9BBu, 0x543CC68Du, 0xB525B2A3u, 0x56978D95u, 0x27E440C8u, 0xC4567FFEu,
    0xC503DA72u, 0x26B1E544u, 0x57C22819u, 0xB470172Fu, 0xC0554C42u, 0x23E77374u,
    0x5294BE29u, 0xB126811Fu, 0xB0732493u, 0x53C11BA5u, 0x22B2D6F8u, 0xC100E9CEu,
    0x20199DE0u, 0xC3ABA2D6u, 0xB2D86F8Bu, 0x516A50BDu, 0x503FF531u, 0xB38DCA07u,
    0xC2FE075Au, 0x214C386Cu, 0x2AB4B180u, 0xC9068EB6u, 0xB87543EBu, 0x5BC77CDDu,
    0x5A92D951u, 0xB920E667u, 0xC8532B3Au, 0x2BE1140Cu, 0xCAF86022u, 0x294A5F14u,
    0x58399249u, 0xBB8BAD7Fu, 0xBADE08F3u, 0x596C37C5u, 0x281FFA98u, 0xCBADC5AEu,
    0xBF889EC3u, 0x5C3AA1F5u, 0x2D496CA8u, 0xCEFB539Eu, 0xCFAEF612u, 0x2C1CC924u,
    0x5D6F0479u, 0xBEDD3B4Fu, 0x5FC44F61u, 0xBC767057u, 0xCD05BD0Au, 0x2EB7823Cu,
    0x2FE227B0u, 0xCC501886u, 0xBD23D5DBu, 0x5E91EAEDu,
};
inline uint32_t crcReplicaTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardTableLinear: reflected CRC table for polynomial 0x9E05C7A3.
static const uint32_t kShardTableLinear[256] = {
    0x00000000u, 0x87613FBCu, 0x32C9F03Fu, 0xB5A8CF83u, 0x6593E07Eu, 0xE2F2DFC2u,
    0x575A1041u, 0xD03B2FFDu, 0xCB27C0FCu, 0x4C46FF40u, 0xF9EE30C3u, 0x7E8F0F7Fu,
    0xAEB42082u, 0x29D51F3Eu, 0x9C7DD0BDu, 0x1B1CEF01u, 0xAA440EBFu, 0x2D253103u,
    0x988DFE80u, 0x1FECC13Cu, 0xCFD7EEC1u, 0x48B6D17Du, 0xFD1E1EFEu, 0x7A7F2142u,
    0x6163CE43u, 0xE602F1FFu, 0x53AA3E7Cu, 0xD4CB01C0u, 0x04F02E3Du, 0x83911181u,
    0x3639DE02u, 0xB158E1BEu, 0x68839239u, 0xEFE2AD85u, 0x5A4A6206u, 0xDD2B5DBAu,
    0x0D107247u, 0x8A714DFBu, 0x3FD98278u, 0xB8B8BDC4u, 0xA3A452C5u, 0x24C56D79u,
    0x916DA2FAu, 0x160C9D46u, 0xC637B2BBu, 0x41568D07u, 0xF4FE4284u, 0x739F7D38u,
    0xC2C79C86u, 0x45A6A33Au, 0xF00E6CB9u, 0x776F5305u, 0xA7547CF8u, 0x20354344u,
    0x959D8CC7u, 0x12FCB37Bu, 0x09E05C7Au, 0x8E8163C6u, 0x3B29AC45u, 0xBC4893F9u,
    0x6C73BC04u, 0xEB1283B8u, 0x5EBA4C3Bu, 0xD9DB7387u, 0xD1072472u, 0x56661BCEu,
    0xE3CED44Du, 0x64AFEBF1u, 0xB494C40Cu, 0x33F5FBB0u, 0x865D3433u, 0x013C0B8Fu,
    0x1A20E48Eu, 0x9D41DB32u, 0x28E914B1u, 0xAF882B0Du, 0x7FB304F0u, 0xF8D23B4Cu,
    0x4D7AF4CFu, 0xCA1BCB73u, 0x7B432ACDu, 0xFC221571u, 0x498ADAF2u, 0xCEEBE54Eu,
    0x1ED0CAB3u, 0x99B1F50Fu, 0x2C193A8Cu, 0xAB780530u, 0xB064EA31u, 0x3705D58Du,
    0x82AD1A0Eu, 0x05CC25B2u, 0xD5F70A4Fu, 0x529635F3u, 0xE73EFA70u, 0x605FC5CCu,
    0xB984B64Bu, 0x3EE589F7u, 0x8B4D4674u, 0x0C2C79C8u, 0xDC175635u, 0x5B766989u,
    0xEEDEA60Au, 0x69BF99B6u, 0x72A376B7u, 0xF5C2490Bu, 0x406A8688u, 0xC70BB934u,
    0x173096C9u, 0x9051A975u, 0x25F966F6u, 0xA298594Au, 0x13C0B8F4u, 0x94A18748u,
    0x210948CBu, 0xA6687777u, 0x7653588Au, 0xF1326736u, 0x449AA8B5u, 0xC3FB9709u,
    0xD8E77808u, 0x5F8647B4u, 0xEA2E8837u, 0x6D4FB78Bu, 0xBD749876u, 0x3A15A7CAu,
    0x8FBD6849u, 0x08DC57F5u, 0x9E05C7A3u, 0x1964F81Fu, 0xACCC379Cu, 0x2BAD0820u,
    0xFB9627DDu, 0x7CF71861u, 0xC95FD7E2u, 0x4E3EE85Eu, 0x5522075Fu, 0xD24338E3u,
    0x67EBF760u, 0xE08AC8DCu, 0x30B1E721u, 0xB7D0D89Du, 0x0278171Eu, 0x851928A2u,
    0x3441C91Cu, 0xB320F6A0u, 0x06883923u, 0x81E9069Fu, 0x51D22962u, 0xD6B316DEu,
    0x631BD95Du, 0xE47AE6E1u, 0xFF6609E0u, 0x7807365Cu, 0xCDAFF9DFu, 0x4ACEC663u,
    0x9AF5E99Eu, 0x1D94D622u, 0xA83C19A1u, 0x2F5D261Du, 0xF686559Au, 0x71E76A26u,
    0xC44FA5A5u, 0x432E9A19u, 0x9315B5E4u, 0x14748A58u, 0xA1DC45DBu, 0x26BD7A67u,
    0x3DA19566u, 0xBAC0AADAu, 0x0F686559u, 0x88095AE5u, 0x58327518u, 0xDF534AA4u,
    0x6AFB8527u, 0xED9ABA9Bu, 0x5CC25B25u, 0xDBA36499u, 0x6E0BAB1Au, 0xE96A94A6u,
    0x3951BB5Bu, 0xBE3084E7u, 0x0B984B64u, 0x8CF974D8u, 0x97E59BD9u, 0x1084A465u,
    0xA52C6BE6u, 0x224D545Au, 0xF2767BA7u, 0x7517441Bu, 0xC0BF8B98u, 0x47DEB424u,
    0x4F02E3D1u, 0xC863DC6Du, 0x7DCB13EEu, 0xFAAA2C52u, 0x2A9103AFu, 0xADF03C13u,
    0x1858F390u, 0x9F39CC2Cu, 0x8425232Du, 0x03441C91u, 0xB6ECD312u, 0x318DECAEu,
    0xE1B6C353u, 0x66D7FCEFu, 0xD37F336Cu, 0x541E0CD0u, 0xE546ED6Eu, 0x6227D2D2u,
    0xD78F1D51u, 0x50EE22EDu, 0x80D50D10u, 0x07B432ACu, 0xB21CFD2Fu, 0x357DC293u,
    0x2E612D92u, 0xA900122Eu, 0x1CA8DDADu, 0x9BC9E211u, 0x4BF2CDECu, 0xCC93F250u,
    0x793B3DD3u, 0xFE5A026Fu, 0x278171E8u, 0xA0E04E54u, 0x154881D7u, 0x9229BE6Bu,
    0x42129196u, 0xC573AE2Au, 0x70DB61A9u, 0xF7BA5E15u, 0xECA6B114u, 0x6BC78EA8u,
    0xDE6F412Bu, 0x590E7E97u, 0x8935516Au, 0x0E546ED6u, 0xBBFCA155u, 0x3C9D9EE9u,
    0x8DC57F57u, 0x0AA440EBu, 0xBF0C8F68u, 0x386DB0D4u, 0xE8569F29u, 0x6F37A095u,
    0xDA9F6F16u, 0x5DFE50AAu, 0x46E2BFABu, 0xC1838017u, 0x742B4F94u, 0xF34A7028u,
    0x23715FD5u, 0xA4106069u, 0x11B8AFEAu, 0x96D99056u,
};
inline uint32_t crcShardTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceProbeMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixer {
public:
    void add(const VoiceProbeMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixer> voices_;
};

// BoneIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BoneIndex {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class PacketStore {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceProbeMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ProbeMixerLite {
public:
    void add(const VoiceProbeMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceProbeMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceProbeMixerLite> voices_;
};

// TileVecPacked: 3-component vector helpers.
struct TileVecPacked { float x, y, z; };
inline TileVecPacked operator+(TileVecPacked a, TileVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecPacked operator-(TileVecPacked a, TileVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecPacked operator*(TileVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecPacked a, TileVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecPacked cross(TileVecPacked a, TileVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecPacked a) { return std::sqrt(dot(a, a)); }
inline TileVecPacked normalize(TileVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecPacked{0, 0, 0}; }
inline TileVecPacked lerp(TileVecPacked a, TileVecPacked b, float t) { return a + (b - a) * t; }

// LayerGridOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class LayerGridOrdered {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneTableSparse: reflected CRC table for polynomial 0xD2FAD803.
static const uint32_t kLaneTableSparse[256] = {
    0x00000000u, 0xAE195C52u, 0xF9C708A3u, 0x57DE54F1u, 0x567BA141u, 0xF862FD13u,
    0xAFBCA9E2u, 0x01A5F5B0u, 0xACF74282u, 0x02EE1ED0u, 0x55304A21u, 0xFB291673u,
    0xFA8CE3C3u, 0x5495BF91u, 0x034BEB60u, 0xAD52B732u, 0xFC1B3503u, 0x52026951u,
    0x05DC3DA0u, 0xABC561F2u, 0xAA609442u, 0x0479C810u, 0x53A79CE1u, 0xFDBEC0B3u,
    0x50EC7781u, 0xFEF52BD3u, 0xA92B7F22u, 0x07322370u, 0x0697D6C0u, 0xA88E8A92u,
    0xFF50DE63u, 0x51498231u, 0x5DC3DA01u, 0xF3DA8653u, 0xA404D2A2u, 0x0A1D8EF0u,
    0x0BB87B40u, 0xA5A12712u, 0xF27F73E3u, 0x5C662FB1u, 0xF1349883u, 0x5F2DC4D1u,
    0x08F39020u, 0xA6EACC72u, 0xA74F39C2u, 0x09566590u, 0x5E883161u, 0xF0916D33u,
    0xA1D8EF02u, 0x0FC1B350u, 0x581FE7A1u, 0xF606BBF3u, 0xF7A34E43u, 0x59BA1211u,
    0x0E6446E0u, 0xA07D1AB2u, 0x0D2FAD80u, 0xA336F1D2u, 0xF4E8A523u, 0x5AF1F971u,
    0x5B540CC1u, 0xF54D5093u, 0xA2930462u, 0x0C8A5830u, 0xBB87B402u, 0x159EE850u,
    0x4240BCA1u, 0xEC59E0F3u, 0xEDFC1543u, 0x43E54911u, 0x143B1DE0u, 0xBA2241B2u,
    0x1770F680u, 0xB969AAD2u, 0xEEB7FE23u, 0x40AEA271u, 0x410B57C1u, 0xEF120B93u,
    0xB8CC5F62u, 0x16D50330u, 0x479C8101u, 0xE985DD53u, 0xBE5B89A2u, 0x1042D5F0u,
    0x11E72040u, 0xBFFE7C12u, 0xE82028E3u, 0x463974B1u, 0xEB6BC383u, 0x45729FD1u,
    0x12ACCB20u, 0xBCB59772u, 0xBD1062C2u, 0x13093E90u, 0x44D76A61u, 0xEACE3633u,
    0xE6446E03u, 0x485D3251u, 0x1F8366A0u, 0xB19A3AF2u, 0xB03FCF42u, 0x1E269310u,
    0x49F8C7E1u, 0xE7E19BB3u, 0x4AB32C81u, 0xE4AA70D3u, 0xB3742422u, 0x1D6D7870u,
    0x1CC88DC0u, 0xB2D1D192u, 0xE50F8563u, 0x4B16D931u, 0x1A5F5B00u, 0xB4460752u,
    0xE39853A3u, 0x4D810FF1u, 0x4C24FA41u, 0xE23DA613u, 0xB5E3F2E2u, 0x1BFAAEB0u,
    0xB6A81982u, 0x18B145D0u, 0x4F6F1121u, 0xE1764D73u, 0xE0D3B8C3u, 0x4ECAE491u,
    0x1914B060u, 0xB70DEC32u, 0xD2FAD803u, 0x7CE38451u, 0x2B3DD0A0u, 0x85248CF2u,
    0x84817942u, 0x2A982510u, 0x7D4671E1u, 0xD35F2DB3u, 0x7E0D9A81u, 0xD014C6D3u,
    0x87CA9222u, 0x29D3CE70u, 0x28763BC0u, 0x866F6792u, 0xD1B13363u, 0x7FA86F31u,
    0x2EE1ED00u, 0x80F8B152u, 0xD726E5A3u, 0x793FB9F1u, 0x789A4C41u, 0xD6831013u,
    0x815D44E2u, 0x2F4418B0u, 0x8216AF82u, 0x2C0FF3D0u, 0x7BD1A721u, 0xD5C8FB73u,
    0xD46D0EC3u, 0x7A745291u, 0x2DAA0660u, 0x83B35A32u, 0x8F390202u, 0x21205E50u,
    0x76FE0AA1u, 0xD8E756F3u, 0xD942A343u, 0x775BFF11u, 0x2085ABE0u, 0x8E9CF7B2u,
    0x23CE4080u, 0x8DD71CD2u, 0xDA094823u, 0x74101471u, 0x75B5E1C1u, 0xDBACBD93u,
    0x8C72E962u, 0x226BB530u, 0x73223701u, 0xDD3B6B53u, 0x8AE53FA2u, 0x24FC63F0u,
    0x25599640u, 0x8B40CA12u, 0xDC9E9EE3u, 0x7287C2B1u, 0xDFD57583u, 0x71CC29D1u,
    0x26127D20u, 0x880B2172u, 0x89AED4C2u, 0x27B78890u, 0x7069DC61u, 0xDE708033u,
    0x697D6C01u, 0xC7643053u, 0x90BA64A2u, 0x3EA338F0u, 0x3F06CD40u, 0x911F9112u,
    0xC6C1C5E3u, 0x68D899B1u, 0xC58A2E83u, 0x6B9372D1u, 0x3C4D2620u, 0x92547A72u,
    0x93F18FC2u, 0x3DE8D390u, 0x6A368761u, 0xC42FDB33u, 0x95665902u, 0x3B7F0550u,
    0x6CA151A1u, 0xC2B80DF3u, 0xC31DF843u, 0x6D04A411u, 0x3ADAF0E0u, 0x94C3ACB2u,
    0x39911B80u, 0x978847D2u, 0xC0561323u, 0x6E4F4F71u, 0x6FEABAC1u, 0xC1F3E693u,
    0x962DB262u, 0x3834EE30u, 0x34BEB600u, 0x9AA7EA52u, 0xCD79BEA3u, 0x6360E2F1u,
    0x62C51741u, 0xCCDC4B13u, 0x9B021FE2u, 0x351B43B0u, 0x9849F482u, 0x3650A8D0u,
    0x618EFC21u, 0xCF97A073u, 0xCE3255C3u, 0x602B0991u, 0x37F55D60u, 0x99EC0132u,
    0xC8A58303u, 0x66BCDF51u, 0x31628BA0u, 0x9F7BD7F2u, 0x9EDE2242u, 0x30C77E10u,
    0x67192AE1u, 0xC90076B3u, 0x6452C181u, 0xCA4B9DD3u, 0x9D95C922u, 0x338C9570u,
    0x322960C0u, 0x9C303C92u, 0xCBEE6863u, 0x65F73431u,
};
inline uint32_t crcLaneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
