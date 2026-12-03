// src/audio/mixer/entry_resolver_0275.cpp
// ath engine 41.30-beta -- audio/mixer
#include <cmath>
#include <cstddef>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include "ath/audio/entry_resolver_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_0275 = "41.30-beta";

// BucketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceBucketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BucketMixer {
public:
    void add(const VoiceBucketMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBucketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceBucketMixer> voices_;
};

// BatchSinkSparse: ring of formatted log records; oldest overwritten when full.
class BatchSinkSparse {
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

// NodeTable: reflected CRC table for polynomial 0xA1E11A6D.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x06CB4E8Eu, 0x0D969D1Cu, 0x0B5DD392u, 0x1B2D3A38u, 0x1DE674B6u,
    0x16BBA724u, 0x1070E9AAu, 0x365A7470u, 0x30913AFEu, 0x3BCCE96Cu, 0x3D07A7E2u,
    0x2D774E48u, 0x2BBC00C6u, 0x20E1D354u, 0x262A9DDAu, 0x6CB4E8E0u, 0x6A7FA66Eu,
    0x612275FCu, 0x67E93B72u, 0x7799D2D8u, 0x71529C56u, 0x7A0F4FC4u, 0x7CC4014Au,
    0x5AEE9C90u, 0x5C25D21Eu, 0x5778018Cu, 0x51B34F02u, 0x41C3A6A8u, 0x4708E826u,
    0x4C553BB4u, 0x4A9E753Au, 0xD969D1C0u, 0xDFA29F4Eu, 0xD4FF4CDCu, 0xD2340252u,
    0xC244EBF8u, 0xC48FA576u, 0xCFD276E4u, 0xC919386Au, 0xEF33A5B0u, 0xE9F8EB3Eu,
    0xE2A538ACu, 0xE46E7622u, 0xF41E9F88u, 0xF2D5D106u, 0xF9880294u, 0xFF434C1Au,
    0xB5DD3920u, 0xB31677AEu, 0xB84BA43Cu, 0xBE80EAB2u, 0xAEF00318u, 0xA83B4D96u,
    0xA3669E04u, 0xA5ADD08Au, 0x83874D50u, 0x854C03DEu, 0x8E11D04Cu, 0x88DA9EC2u,
    0x98AA7768u, 0x9E6139E6u, 0x953CEA74u, 0x93F7A4FAu, 0xF111975Bu, 0xF7DAD9D5u,
    0xFC870A47u, 0xFA4C44C9u, 0xEA3CAD63u, 0xECF7E3EDu, 0xE7AA307Fu, 0xE1617EF1u,
    0xC74BE32Bu, 0xC180ADA5u, 0xCADD7E37u, 0xCC1630B9u, 0xDC66D913u, 0xDAAD979Du,
    0xD1F0440Fu, 0xD73B0A81u, 0x9DA57FBBu, 0x9B6E3135u, 0x9033E2A7u, 0x96F8AC29u,
    0x86884583u, 0x80430B0Du, 0x8B1ED89Fu, 0x8DD59611u, 0xABFF0BCBu, 0xAD344545u,
    0xA66996D7u, 0xA0A2D859u, 0xB0D231F3u, 0xB6197F7Du, 0xBD44ACEFu, 0xBB8FE261u,
    0x2878469Bu, 0x2EB30815u, 0x25EEDB87u, 0x23259509u, 0x33557CA3u, 0x359E322Du,
    0x3EC3E1BFu, 0x3808AF31u, 0x1E2232EBu, 0x18E97C65u, 0x13B4AFF7u, 0x157FE179u,
    0x050F08D3u, 0x03C4465Du, 0x089995CFu, 0x0E52DB41u, 0x44CCAE7Bu, 0x4207E0F5u,
    0x495A3367u, 0x4F917DE9u, 0x5FE19443u, 0x592ADACDu, 0x5277095Fu, 0x54BC47D1u,
    0x7296DA0Bu, 0x745D9485u, 0x7F004717u, 0x79CB0999u, 0x69BBE033u, 0x6F70AEBDu,
    0x642D7D2Fu, 0x62E633A1u, 0xA1E11A6Du, 0xA72A54E3u, 0xAC778771u, 0xAABCC9FFu,
    0xBACC2055u, 0xBC076EDBu, 0xB75ABD49u, 0xB191F3C7u, 0x97BB6E1Du, 0x91702093u,
    0x9A2DF301u, 0x9CE6BD8Fu, 0x8C965425u, 0x8A5D1AABu, 0x8100C939u, 0x87CB87B7u,
    0xCD55F28Du, 0xCB9EBC03u, 0xC0C36F91u, 0xC608211Fu, 0xD678C8B5u, 0xD0B3863Bu,
    0xDBEE55A9u, 0xDD251B27u, 0xFB0F86FDu, 0xFDC4C873u, 0xF6991BE1u, 0xF052556Fu,
    0xE022BCC5u, 0xE6E9F24Bu, 0xEDB421D9u, 0xEB7F6F57u, 0x7888CBADu, 0x7E438523u,
    0x751E56B1u, 0x73D5183Fu, 0x63A5F195u, 0x656EBF1Bu, 0x6E336C89u, 0x68F82207u,
    0x4ED2BFDDu, 0x4819F153u, 0x434422C1u, 0x458F6C4Fu, 0x55FF85E5u, 0x5334CB6Bu,
    0x586918F9u, 0x5EA25677u, 0x143C234Du, 0x12F76DC3u, 0x19AABE51u, 0x1F61F0DFu,
    0x0F111975u, 0x09DA57FBu, 0x02878469u, 0x044CCAE7u, 0x2266573Du, 0x24AD19B3u,
    0x2FF0CA21u, 0x293B84AFu, 0x394B6D05u, 0x3F80238Bu, 0x34DDF019u, 0x3216BE97u,
    0x50F08D36u, 0x563BC3B8u, 0x5D66102Au, 0x5BAD5EA4u, 0x4BDDB70Eu, 0x4D16F980u,
    0x464B2A12u, 0x4080649Cu, 0x66AAF946u, 0x6061B7C8u, 0x6B3C645Au, 0x6DF72AD4u,
    0x7D87C37Eu, 0x7B4C8DF0u, 0x70115E62u, 0x76DA10ECu, 0x3C4465D6u, 0x3A8F2B58u,
    0x31D2F8CAu, 0x3719B644u, 0x27695FEEu, 0x21A21160u, 0x2AFFC2F2u, 0x2C348C7Cu,
    0x0A1E11A6u, 0x0CD55F28u, 0x07888CBAu, 0x0143C234u, 0x11332B9Eu, 0x17F86510u,
    0x1CA5B682u, 0x1A6EF80Cu, 0x89995CF6u, 0x8F521278u, 0x840FC1EAu, 0x82C48F64u,
    0x92B466CEu, 0x947F2840u, 0x9F22FBD2u, 0x99E9B55Cu, 0xBFC32886u, 0xB9086608u,
    0xB255B59Au, 0xB49EFB14u, 0xA4EE12BEu, 0xA2255C30u, 0xA9788FA2u, 0xAFB3C12Cu,
    0xE52DB416u, 0xE3E6FA98u, 0xE8BB290Au, 0xEE706784u, 0xFE008E2Eu, 0xF8CBC0A0u,
    0xF3961332u, 0xF55D5DBCu, 0xD377C066u, 0xD5BC8EE8u, 0xDEE15D7Au, 0xD82A13F4u,
    0xC85AFA5Eu, 0xCE91B4D0u, 0xC5CC6742u, 0xC30729CCu,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEpochMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixer {
public:
    void add(const VoiceEpochMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixer> voices_;
};

// PacketScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class PacketScheduler {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketTableDense: reflected CRC table for polynomial 0xA0C788AF.
static const uint32_t kBucketTableDense[256] = {
    0x00000000u, 0x2BF37318u, 0x57E6E630u, 0x7C159528u, 0xAFCDCC60u, 0x843EBF78u,
    0xF82B2A50u, 0xD3D85948u, 0x1E14899Fu, 0x35E7FA87u, 0x49F26FAFu, 0x62011CB7u,
    0xB1D945FFu, 0x9A2A36E7u, 0xE63FA3CFu, 0xCDCCD0D7u, 0x3C29133Eu, 0x17DA6026u,
    0x6BCFF50Eu, 0x403C8616u, 0x93E4DF5Eu, 0xB817AC46u, 0xC402396Eu, 0xEFF14A76u,
    0x223D9AA1u, 0x09CEE9B9u, 0x75DB7C91u, 0x5E280F89u, 0x8DF056C1u, 0xA60325D9u,
    0xDA16B0F1u, 0xF1E5C3E9u, 0x7852267Cu, 0x53A15564u, 0x2FB4C04Cu, 0x0447B354u,
    0xD79FEA1Cu, 0xFC6C9904u, 0x80790C2Cu, 0xAB8A7F34u, 0x6646AFE3u, 0x4DB5DCFBu,
    0x31A049D3u, 0x1A533ACBu, 0xC98B6383u, 0xE278109Bu, 0x9E6D85B3u, 0xB59EF6ABu,
    0x447B3542u, 0x6F88465Au, 0x139DD372u, 0x386EA06Au, 0xEBB6F922u, 0xC0458A3Au,
    0xBC501F12u, 0x97A36C0Au, 0x5A6FBCDDu, 0x719CCFC5u, 0x0D895AEDu, 0x267A29F5u,
    0xF5A270BDu, 0xDE5103A5u, 0xA244968Du, 0x89B7E595u, 0xF0A44CF8u, 0xDB573FE0u,
    0xA742AAC8u, 0x8CB1D9D0u, 0x5F698098u, 0x749AF380u, 0x088F66A8u, 0x237C15B0u,
    0xEEB0C567u, 0xC543B67Fu, 0xB9562357u, 0x92A5504Fu, 0x417D0907u, 0x6A8E7A1Fu,
    0x169BEF37u, 0x3D689C2Fu, 0xCC8D5FC6u, 0xE77E2CDEu, 0x9B6BB9F6u, 0xB098CAEEu,
    0x634093A6u, 0x48B3E0BEu, 0x34A67596u, 0x1F55068Eu, 0xD299D659u, 0xF96AA541u,
    0x857F3069u, 0xAE8C4371u, 0x7D541A39u, 0x56A76921u, 0x2AB2FC09u, 0x01418F11u,
    0x88F66A84u, 0xA305199Cu, 0xDF108CB4u, 0xF4E3FFACu, 0x273BA6E4u, 0x0CC8D5FCu,
    0x70DD40D4u, 0x5B2E33CCu, 0x96E2E31Bu, 0xBD119003u, 0xC104052Bu, 0xEAF77633u,
    0x392F2F7Bu, 0x12DC5C63u, 0x6EC9C94Bu, 0x453ABA53u, 0xB4DF79BAu, 0x9F2C0AA2u,
    0xE3399F8Au, 0xC8CAEC92u, 0x1B12B5DAu, 0x30E1C6C2u, 0x4CF453EAu, 0x670720F2u,
    0xAACBF025u, 0x8138833Du, 0xFD2D1615u, 0xD6DE650Du, 0x05063C45u, 0x2EF54F5Du,
    0x52E0DA75u, 0x7913A96Du, 0xA0C788AFu, 0x8B34FBB7u, 0xF7216E9Fu, 0xDCD21D87u,
    0x0F0A44CFu, 0x24F937D7u, 0x58ECA2FFu, 0x731FD1E7u, 0xBED30130u, 0x95207228u,
    0xE935E700u, 0xC2C69418u, 0x111ECD50u, 0x3AEDBE48u, 0x46F82B60u, 0x6D0B5878u,
    0x9CEE9B91u, 0xB71DE889u, 0xCB087DA1u, 0xE0FB0EB9u, 0x332357F1u, 0x18D024E9u,
    0x64C5B1C1u, 0x4F36C2D9u, 0x82FA120Eu, 0xA9096116u, 0xD51CF43Eu, 0xFEEF8726u,
    0x2D37DE6Eu, 0x06C4AD76u, 0x7AD1385Eu, 0x51224B46u, 0xD895AED3u, 0xF366DDCBu,
    0x8F7348E3u, 0xA4803BFBu, 0x775862B3u, 0x5CAB11ABu, 0x20BE8483u, 0x0B4DF79Bu,
    0xC681274Cu, 0xED725454u, 0x9167C17Cu, 0xBA94B264u, 0x694CEB2Cu, 0x42BF9834u,
    0x3EAA0D1Cu, 0x15597E04u, 0xE4BCBDEDu, 0xCF4FCEF5u, 0xB35A5BDDu, 0x98A928C5u,
    0x4B71718Du, 0x60820295u, 0x1C9797BDu, 0x3764E4A5u, 0xFAA83472u, 0xD15B476Au,
    0xAD4ED242u, 0x86BDA15Au, 0x5565F812u, 0x7E968B0Au, 0x02831E22u, 0x29706D3Au,
    0x5063C457u, 0x7B90B74Fu, 0x07852267u, 0x2C76517Fu, 0xFFAE0837u, 0xD45D7B2Fu,
    0xA848EE07u, 0x83BB9D1Fu, 0x4E774DC8u, 0x65843ED0u, 0x1991ABF8u, 0x3262D8E0u,
    0xE1BA81A8u, 0xCA49F2B0u, 0xB65C6798u, 0x9DAF1480u, 0x6C4AD769u, 0x47B9A471u,
    0x3BAC3159u, 0x105F4241u, 0xC3871B09u, 0xE8746811u, 0x9461FD39u, 0xBF928E21u,
    0x725E5EF6u, 0x59AD2DEEu, 0x25B8B8C6u, 0x0E4BCBDEu, 0xDD939296u, 0xF660E18Eu,
    0x8A7574A6u, 0xA18607BEu, 0x2831E22Bu, 0x03C29133u, 0x7FD7041Bu, 0x54247703u,
    0x87FC2E4Bu, 0xAC0F5D53u, 0xD01AC87Bu, 0xFBE9BB63u, 0x36256BB4u, 0x1DD618ACu,
    0x61C38D84u, 0x4A30FE9Cu, 0x99E8A7D4u, 0xB21BD4CCu, 0xCE0E41E4u, 0xE5FD32FCu,
    0x1418F115u, 0x3FEB820Du, 0x43FE1725u, 0x680D643Du, 0xBBD53D75u, 0x90264E6Du,
    0xEC33DB45u, 0xC7C0A85Du, 0x0A0C788Au, 0x21FF0B92u, 0x5DEA9EBAu, 0x7619EDA2u,
    0xA5C1B4EAu, 0x8E32C7F2u, 0xF22752DAu, 0xD9D421C2u,
};
inline uint32_t crcBucketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixer {
public:
    void add(const VoiceTokenMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixer> voices_;
};

// InputMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceInputMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixer {
public:
    void add(const VoiceInputMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixer> voices_;
};

// ShardMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceShardMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixerLite {
public:
    void add(const VoiceShardMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixerLite> voices_;
};

// RegionVecFast: 3-component vector helpers.
struct RegionVecFast { float x, y, z; };
inline RegionVecFast operator+(RegionVecFast a, RegionVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecFast operator-(RegionVecFast a, RegionVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecFast operator*(RegionVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecFast a, RegionVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecFast cross(RegionVecFast a, RegionVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecFast a) { return std::sqrt(dot(a, a)); }
inline RegionVecFast normalize(RegionVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecFast{0, 0, 0}; }
inline RegionVecFast lerp(RegionVecFast a, RegionVecFast b, float t) { return a + (b - a) * t; }

// ShardMixerOrdered: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceShardMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ShardMixerOrdered {
public:
    void add(const VoiceShardMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceShardMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixerOrdered> voices_;
};

enum class GlyphKindMt : uint16_t {
    Closed = 0,
    Reliable = 4,
    Stalled = 5,
    Static = 12,
    Evicted = 16,
    Looping = 20,
    Interpolated = 24,
    Locked = 7,
    Resident = 8,
    Muted = 36,
    Acked = 40,
    Corrected = 11
};
inline const char* toString(GlyphKindMt v) {
    switch (v) {
        case GlyphKindMt::Closed: return "Closed";
        case GlyphKindMt::Reliable: return "Reliable";
        case GlyphKindMt::Stalled: return "Stalled";
        case GlyphKindMt::Static: return "Static";
        case GlyphKindMt::Evicted: return "Evicted";
        case GlyphKindMt::Looping: return "Looping";
        case GlyphKindMt::Interpolated: return "Interpolated";
        case GlyphKindMt::Locked: return "Locked";
        case GlyphKindMt::Resident: return "Resident";
        case GlyphKindMt::Muted: return "Muted";
        case GlyphKindMt::Acked: return "Acked";
        case GlyphKindMt::Corrected: return "Corrected";
    }
    return "?";
}

// TicketRingMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TicketRingMt {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketMixerSparse: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBucketMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BucketMixerSparse {
public:
    void add(const VoiceBucketMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBucketMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceBucketMixerSparse> voices_;
};

// ChunkScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkScheduler {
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

// CursorTableStable: reflected CRC table for polynomial 0x5FF772FF.
static const uint32_t kCursorTableStable[256] = {
    0x00000000u, 0x01C0332Eu, 0x0380665Cu, 0x02405572u, 0x0700CCB8u, 0x06C0FF96u,
    0x0480AAE4u, 0x054099CAu, 0x0E019970u, 0x0FC1AA5Eu, 0x0D81FF2Cu, 0x0C41CC02u,
    0x090155C8u, 0x08C166E6u, 0x0A813394u, 0x0B4100BAu, 0x1C0332E0u, 0x1DC301CEu,
    0x1F8354BCu, 0x1E436792u, 0x1B03FE58u, 0x1AC3CD76u, 0x18839804u, 0x1943AB2Au,
    0x1202AB90u, 0x13C298BEu, 0x1182CDCCu, 0x1042FEE2u, 0x15026728u, 0x14C25406u,
    0x16820174u, 0x1742325Au, 0x380665C0u, 0x39C656EEu, 0x3B86039Cu, 0x3A4630B2u,
    0x3F06A978u, 0x3EC69A56u, 0x3C86CF24u, 0x3D46FC0Au, 0x3607FCB0u, 0x37C7CF9Eu,
    0x35879AECu, 0x3447A9C2u, 0x31073008u, 0x30C70326u, 0x32875654u, 0x3347657Au,
    0x24055720u, 0x25C5640Eu, 0x2785317Cu, 0x26450252u, 0x23059B98u, 0x22C5A8B6u,
    0x2085FDC4u, 0x2145CEEAu, 0x2A04CE50u, 0x2BC4FD7Eu, 0x2984A80Cu, 0x28449B22u,
    0x2D0402E8u, 0x2CC431C6u, 0x2E8464B4u, 0x2F44579Au, 0x700CCB80u, 0x71CCF8AEu,
    0x738CADDCu, 0x724C9EF2u, 0x770C0738u, 0x76CC3416u, 0x748C6164u, 0x754C524Au,
    0x7E0D52F0u, 0x7FCD61DEu, 0x7D8D34ACu, 0x7C4D0782u, 0x790D9E48u, 0x78CDAD66u,
    0x7A8DF814u, 0x7B4DCB3Au, 0x6C0FF960u, 0x6DCFCA4Eu, 0x6F8F9F3Cu, 0x6E4FAC12u,
    0x6B0F35D8u, 0x6ACF06F6u, 0x688F5384u, 0x694F60AAu, 0x620E6010u, 0x63CE533Eu,
    0x618E064Cu, 0x604E3562u, 0x650EACA8u, 0x64CE9F86u, 0x668ECAF4u, 0x674EF9DAu,
    0x480AAE40u, 0x49CA9D6Eu, 0x4B8AC81Cu, 0x4A4AFB32u, 0x4F0A62F8u, 0x4ECA51D6u,
    0x4C8A04A4u, 0x4D4A378Au, 0x460B3730u, 0x47CB041Eu, 0x458B516Cu, 0x444B6242u,
    0x410BFB88u, 0x40CBC8A6u, 0x428B9DD4u, 0x434BAEFAu, 0x54099CA0u, 0x55C9AF8Eu,
    0x5789FAFCu, 0x5649C9D2u, 0x53095018u, 0x52C96336u, 0x50893644u, 0x5149056Au,
    0x5A0805D0u, 0x5BC836FEu, 0x5988638Cu, 0x584850A2u, 0x5D08C968u, 0x5CC8FA46u,
    0x5E88AF34u, 0x5F489C1Au, 0x5FF772FFu, 0x5E3741D1u, 0x5C7714A3u, 0x5DB7278Du,
    0x58F7BE47u, 0x59378D69u, 0x5B77D81Bu, 0x5AB7EB35u, 0x51F6EB8Fu, 0x5036D8A1u,
    0x52768DD3u, 0x53B6BEFDu, 0x56F62737u, 0x57361419u, 0x5576416Bu, 0x54B67245u,
    0x43F4401Fu, 0x42347331u, 0x40742643u, 0x41B4156Du, 0x44F48CA7u, 0x4534BF89u,
    0x4774EAFBu, 0x46B4D9D5u, 0x4DF5D96Fu, 0x4C35EA41u, 0x4E75BF33u, 0x4FB58C1Du,
    0x4AF515D7u, 0x4B3526F9u, 0x4975738Bu, 0x48B540A5u, 0x67F1173Fu, 0x66312411u,
    0x64717163u, 0x65B1424Du, 0x60F1DB87u, 0x6131E8A9u, 0x6371BDDBu, 0x62B18EF5u,
    0x69F08E4Fu, 0x6830BD61u, 0x6A70E813u, 0x6BB0DB3Du, 0x6EF042F7u, 0x6F3071D9u,
    0x6D7024ABu, 0x6CB01785u, 0x7BF225DFu, 0x7A3216F1u, 0x78724383u, 0x79B270ADu,
    0x7CF2E967u, 0x7D32DA49u, 0x7F728F3Bu, 0x7EB2BC15u, 0x75F3BCAFu, 0x74338F81u,
    0x7673DAF3u, 0x77B3E9DDu, 0x72F37017u, 0x73334339u, 0x7173164Bu, 0x70B32565u,
    0x2FFBB97Fu, 0x2E3B8A51u, 0x2C7BDF23u, 0x2DBBEC0Du, 0x28FB75C7u, 0x293B46E9u,
    0x2B7B139Bu, 0x2ABB20B5u, 0x21FA200Fu, 0x203A1321u, 0x227A4653u, 0x23BA757Du,
    0x26FAECB7u, 0x273ADF99u, 0x257A8AEBu, 0x24BAB9C5u, 0x33F88B9Fu, 0x3238B8B1u,
    0x3078EDC3u, 0x31B8DEEDu, 0x34F84727u, 0x35387409u, 0x3778217Bu, 0x36B81255u,
    0x3DF912EFu, 0x3C3921C1u, 0x3E7974B3u, 0x3FB9479Du, 0x3AF9DE57u, 0x3B39ED79u,
    0x3979B80Bu, 0x38B98B25u, 0x17FDDCBFu, 0x163DEF91u, 0x147DBAE3u, 0x15BD89CDu,
    0x10FD1007u, 0x113D2329u, 0x137D765Bu, 0x12BD4575u, 0x19FC45CFu, 0x183C76E1u,
    0x1A7C2393u, 0x1BBC10BDu, 0x1EFC8977u, 0x1F3CBA59u, 0x1D7CEF2Bu, 0x1CBCDC05u,
    0x0BFEEE5Fu, 0x0A3EDD71u, 0x087E8803u, 0x09BEBB2Du, 0x0CFE22E7u, 0x0D3E11C9u,
    0x0F7E44BBu, 0x0EBE7795u, 0x05FF772Fu, 0x043F4401u, 0x067F1173u, 0x07BF225Du,
    0x02FFBB97u, 0x033F88B9u, 0x017FDDCBu, 0x00BFEEE5u,
};
inline uint32_t crcCursorTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// ShardGridLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ShardGridLite {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTable: reflected CRC table for polynomial 0xB638FE15.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x3D4C75B3u, 0x7A98EB66u, 0x47D49ED5u, 0xF531D6CCu, 0xC87DA37Fu,
    0x8FA93DAAu, 0xB2E54819u, 0x861251B3u, 0xBB5E2400u, 0xFC8ABAD5u, 0xC1C6CF66u,
    0x7323877Fu, 0x4E6FF2CCu, 0x09BB6C19u, 0x34F719AAu, 0x60555F4Du, 0x5D192AFEu,
    0x1ACDB42Bu, 0x2781C198u, 0x95648981u, 0xA828FC32u, 0xEFFC62E7u, 0xD2B01754u,
    0xE6470EFEu, 0xDB0B7B4Du, 0x9CDFE598u, 0xA193902Bu, 0x1376D832u, 0x2E3AAD81u,
    0x69EE3354u, 0x54A246E7u, 0xC0AABE9Au, 0xFDE6CB29u, 0xBA3255FCu, 0x877E204Fu,
    0x359B6856u, 0x08D71DE5u, 0x4F038330u, 0x724FF683u, 0x46B8EF29u, 0x7BF49A9Au,
    0x3C20044Fu, 0x016C71FCu, 0xB38939E5u, 0x8EC54C56u, 0xC911D283u, 0xF45DA730u,
    0xA0FFE1D7u, 0x9DB39464u, 0xDA670AB1u, 0xE72B7F02u, 0x55CE371Bu, 0x688242A8u,
    0x2F56DC7Du, 0x121AA9CEu, 0x26EDB064u, 0x1BA1C5D7u, 0x5C755B02u, 0x61392EB1u,
    0xD3DC66A8u, 0xEE90131Bu, 0xA9448DCEu, 0x9408F87Du, 0xED24811Fu, 0xD068F4ACu,
    0x97BC6A79u, 0xAAF01FCAu, 0x181557D3u, 0x25592260u, 0x628DBCB5u, 0x5FC1C906u,
    0x6B36D0ACu, 0x567AA51Fu, 0x11AE3BCAu, 0x2CE24E79u, 0x9E070660u, 0xA34B73D3u,
    0xE49FED06u, 0xD9D398B5u, 0x8D71DE52u, 0xB03DABE1u, 0xF7E93534u, 0xCAA54087u,
    0x7840089Eu, 0x450C7D2Du, 0x02D8E3F8u, 0x3F94964Bu, 0x0B638FE1u, 0x362FFA52u,
    0x71FB6487u, 0x4CB71134u, 0xFE52592Du, 0xC31E2C9Eu, 0x84CAB24Bu, 0xB986C7F8u,
    0x2D8E3F85u, 0x10C24A36u, 0x5716D4E3u, 0x6A5AA150u, 0xD8BFE949u, 0xE5F39CFAu,
    0xA227022Fu, 0x9F6B779Cu, 0xAB9C6E36u, 0x96D01B85u, 0xD1048550u, 0xEC48F0E3u,
    0x5EADB8FAu, 0x63E1CD49u, 0x2435539Cu, 0x1979262Fu, 0x4DDB60C8u, 0x7097157Bu,
    0x37438BAEu, 0x0A0FFE1Du, 0xB8EAB604u, 0x85A6C3B7u, 0xC2725D62u, 0xFF3E28D1u,
    0xCBC9317Bu, 0xF68544C8u, 0xB151DA1Du, 0x8C1DAFAEu, 0x3EF8E7B7u, 0x03B49204u,
    0x44600CD1u, 0x792C7962u, 0xB638FE15u, 0x8B748BA6u, 0xCCA01573u, 0xF1EC60C0u,
    0x430928D9u, 0x7E455D6Au, 0x3991C3BFu, 0x04DDB60Cu, 0x302AAFA6u, 0x0D66DA15u,
    0x4AB244C0u, 0x77FE3173u, 0xC51B796Au, 0xF8570CD9u, 0xBF83920Cu, 0x82CFE7BFu,
    0xD66DA158u, 0xEB21D4EBu, 0xACF54A3Eu, 0x91B93F8Du, 0x235C7794u, 0x1E100227u,
    0x59C49CF2u, 0x6488E941u, 0x507FF0EBu, 0x6D338558u, 0x2AE71B8Du, 0x17AB6E3Eu,
    0xA54E2627u, 0x98025394u, 0xDFD6CD41u, 0xE29AB8F2u, 0x7692408Fu, 0x4BDE353Cu,
    0x0C0AABE9u, 0x3146DE5Au, 0x83A39643u, 0xBEEFE3F0u, 0xF93B7D25u, 0xC4770896u,
    0xF080113Cu, 0xCDCC648Fu, 0x8A18FA5Au, 0xB7548FE9u, 0x05B1C7F0u, 0x38FDB243u,
    0x7F292C96u, 0x42655925u, 0x16C71FC2u, 0x2B8B6A71u, 0x6C5FF4A4u, 0x51138117u,
    0xE3F6C90Eu, 0xDEBABCBDu, 0x996E2268u, 0xA42257DBu, 0x90D54E71u, 0xAD993BC2u,
    0xEA4DA517u, 0xD701D0A4u, 0x65E498BDu, 0x58A8ED0Eu, 0x1F7C73DBu, 0x22300668u,
    0x5B1C7F0Au, 0x66500AB9u, 0x2184946Cu, 0x1CC8E1DFu, 0xAE2DA9C6u, 0x9361DC75u,
    0xD4B542A0u, 0xE9F93713u, 0xDD0E2EB9u, 0xE0425B0Au, 0xA796C5DFu, 0x9ADAB06Cu,
    0x283FF875u, 0x15738DC6u, 0x52A71313u, 0x6FEB66A0u, 0x3B492047u, 0x060555F4u,
    0x41D1CB21u, 0x7C9DBE92u, 0xCE78F68Bu, 0xF3348338u, 0xB4E01DEDu, 0x89AC685Eu,
    0xBD5B71F4u, 0x80170447u, 0xC7C39A92u, 0xFA8FEF21u, 0x486AA738u, 0x7526D28Bu,
    0x32F24C5Eu, 0x0FBE39EDu, 0x9BB6C190u, 0xA6FAB423u, 0xE12E2AF6u, 0xDC625F45u,
    0x6E87175Cu, 0x53CB62EFu, 0x141FFC3Au, 0x29538989u, 0x1DA49023u, 0x20E8E590u,
    0x673C7B45u, 0x5A700EF6u, 0xE89546EFu, 0xD5D9335Cu, 0x920DAD89u, 0xAF41D83Au,
    0xFBE39EDDu, 0xC6AFEB6Eu, 0x817B75BBu, 0xBC370008u, 0x0ED24811u, 0x339E3DA2u,
    0x744AA377u, 0x4906D6C4u, 0x7DF1CF6Eu, 0x40BDBADDu, 0x07692408u, 0x3A2551BBu,
    0x88C019A2u, 0xB58C6C11u, 0xF258F2C4u, 0xCF148777u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
