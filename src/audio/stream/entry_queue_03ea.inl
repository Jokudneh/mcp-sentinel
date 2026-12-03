// src/audio/stream/entry_queue_03ea.inl
// ath engine 41.30-beta -- audio/stream
#include <atomic>
#include <vector>
#include <cstdlib>
#include <thread>
#include <cstdint>
#include <cmath>
#include <condition_variable>
#include <memory>
#include <cstddef>
#include <cstring>
#include "ath/core/socket_buffer_0c6f.h"
#include "ath/ui/span_reader_0f5c.h"

namespace ath::audio {

static constexpr const char* kBuild_03ea = "41.30-beta";

// VoiceMixerOrdered: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixerOrdered {
public:
    void add(const VoiceVoiceMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixerOrdered> voices_;
};

// CellIndexDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CellIndexDense {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTable: reflected CRC table for polynomial 0x0A28B509.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x086DA50Du, 0x048A2009u, 0x0CE78504u, 0x09144012u, 0x0179E51Fu,
    0x0D9E601Bu, 0x05F3C516u, 0x0679EA37u, 0x0E144F3Au, 0x02F3CA3Eu, 0x0A9E6F33u,
    0x0F6DAA25u, 0x07000F28u, 0x0BE78A2Cu, 0x038A2F21u, 0x0CF3D46Eu, 0x049E7163u,
    0x0879F467u, 0x0014516Au, 0x05E7947Cu, 0x0D8A3171u, 0x016DB475u, 0x09001178u,
    0x0A8A3E59u, 0x02E79B54u, 0x0E001E50u, 0x066DBB5Du, 0x039E7E4Bu, 0x0BF3DB46u,
    0x07145E42u, 0x0F79FB4Fu, 0x0DB6C2CFu, 0x05DB67C2u, 0x093CE2C6u, 0x015147CBu,
    0x04A282DDu, 0x0CCF27D0u, 0x0028A2D4u, 0x084507D9u, 0x0BCF28F8u, 0x03A28DF5u,
    0x0F4508F1u, 0x0728ADFCu, 0x02DB68EAu, 0x0AB6CDE7u, 0x065148E3u, 0x0E3CEDEEu,
    0x014516A1u, 0x0928B3ACu, 0x05CF36A8u, 0x0DA293A5u, 0x085156B3u, 0x003CF3BEu,
    0x0CDB76BAu, 0x04B6D3B7u, 0x073CFC96u, 0x0F51599Bu, 0x03B6DC9Fu, 0x0BDB7992u,
    0x0E28BC84u, 0x06451989u, 0x0AA29C8Du, 0x02CF3980u, 0x0F3CEF8Du, 0x07514A80u,
    0x0BB6CF84u, 0x03DB6A89u, 0x0628AF9Fu, 0x0E450A92u, 0x02A28F96u, 0x0ACF2A9Bu,
    0x094505BAu, 0x0128A0B7u, 0x0DCF25B3u, 0x05A280BEu, 0x005145A8u, 0x083CE0A5u,
    0x04DB65A1u, 0x0CB6C0ACu, 0x03CF3BE3u, 0x0BA29EEEu, 0x07451BEAu, 0x0F28BEE7u,
    0x0ADB7BF1u, 0x02B6DEFCu, 0x0E515BF8u, 0x063CFEF5u, 0x05B6D1D4u, 0x0DDB74D9u,
    0x013CF1DDu, 0x095154D0u, 0x0CA291C6u, 0x04CF34CBu, 0x0828B1CFu, 0x004514C2u,
    0x028A2D42u, 0x0AE7884Fu, 0x06000D4Bu, 0x0E6DA846u, 0x0B9E6D50u, 0x03F3C85Du,
    0x0F144D59u, 0x0779E854u, 0x04F3C775u, 0x0C9E6278u, 0x0079E77Cu, 0x08144271u,
    0x0DE78767u, 0x058A226Au, 0x096DA76Eu, 0x01000263u, 0x0E79F92Cu, 0x06145C21u,
    0x0AF3D925u, 0x029E7C28u, 0x076DB93Eu, 0x0F001C33u, 0x03E79937u, 0x0B8A3C3Au,
    0x0800131Bu, 0x006DB616u, 0x0C8A3312u, 0x04E7961Fu, 0x01145309u, 0x0979F604u,
    0x059E7300u, 0x0DF3D60Du, 0x0A28B509u, 0x02451004u, 0x0EA29500u, 0x06CF300Du,
    0x033CF51Bu, 0x0B515016u, 0x07B6D512u, 0x0FDB701Fu, 0x0C515F3Eu, 0x043CFA33u,
    0x08DB7F37u, 0x00B6DA3Au, 0x05451F2Cu, 0x0D28BA21u, 0x01CF3F25u, 0x09A29A28u,
    0x06DB6167u, 0x0EB6C46Au, 0x0251416Eu, 0x0A3CE463u, 0x0FCF2175u, 0x07A28478u,
    0x0B45017Cu, 0x0328A471u, 0x00A28B50u, 0x08CF2E5Du, 0x0428AB59u, 0x0C450E54u,
    0x09B6CB42u, 0x01DB6E4Fu, 0x0D3CEB4Bu, 0x05514E46u, 0x079E77C6u, 0x0FF3D2CBu,
    0x031457CFu, 0x0B79F2C2u, 0x0E8A37D4u, 0x06E792D9u, 0x0A0017DDu, 0x026DB2D0u,
    0x01E79DF1u, 0x098A38FCu, 0x056DBDF8u, 0x0D0018F5u, 0x08F3DDE3u, 0x009E78EEu,
    0x0C79FDEAu, 0x041458E7u, 0x0B6DA3A8u, 0x030006A5u, 0x0FE783A1u, 0x078A26ACu,
    0x0279E3BAu, 0x0A1446B7u, 0x06F3C3B3u, 0x0E9E66BEu, 0x0D14499Fu, 0x0579EC92u,
    0x099E6996u, 0x01F3CC9Bu, 0x0400098Du, 0x0C6DAC80u, 0x008A2984u, 0x08E78C89u,
    0x05145A84u, 0x0D79FF89u, 0x019E7A8Du, 0x09F3DF80u, 0x0C001A96u, 0x046DBF9Bu,
    0x088A3A9Fu, 0x00E79F92u, 0x036DB0B3u, 0x0B0015BEu, 0x07E790BAu, 0x0F8A35B7u,
    0x0A79F0A1u, 0x021455ACu, 0x0EF3D0A8u, 0x069E75A5u, 0x09E78EEAu, 0x018A2BE7u,
    0x0D6DAEE3u, 0x05000BEEu, 0x00F3CEF8u, 0x089E6BF5u, 0x0479EEF1u, 0x0C144BFCu,
    0x0F9E64DDu, 0x07F3C1D0u, 0x0B1444D4u, 0x0379E1D9u, 0x068A24CFu, 0x0EE781C2u,
    0x020004C6u, 0x0A6DA1CBu, 0x08A2984Bu, 0x00CF3D46u, 0x0C28B842u, 0x04451D4Fu,
    0x01B6D859u, 0x09DB7D54u, 0x053CF850u, 0x0D515D5Du, 0x0EDB727Cu, 0x06B6D771u,
    0x0A515275u, 0x023CF778u, 0x07CF326Eu, 0x0FA29763u, 0x03451267u, 0x0B28B76Au,
    0x04514C25u, 0x0C3CE928u, 0x00DB6C2Cu, 0x08B6C921u, 0x0D450C37u, 0x0528A93Au,
    0x09CF2C3Eu, 0x01A28933u, 0x0228A612u, 0x0A45031Fu, 0x06A2861Bu, 0x0ECF2316u,
    0x0B3CE600u, 0x0351430Du, 0x0FB6C609u, 0x07DB6304u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaTableLinear: reflected CRC table for polynomial 0xE25A7619.
static const uint32_t kReplicaTableLinear[256] = {
    0x00000000u, 0x0B7AA9E5u, 0x16F553CAu, 0x1D8FFA2Fu, 0x2DEAA794u, 0x26900E71u,
    0x3B1FF45Eu, 0x30655DBBu, 0x5BD54F28u, 0x50AFE6CDu, 0x4D201CE2u, 0x465AB507u,
    0x763FE8BCu, 0x7D454159u, 0x60CABB76u, 0x6BB01293u, 0xB7AA9E50u, 0xBCD037B5u,
    0xA15FCD9Au, 0xAA25647Fu, 0x9A4039C4u, 0x913A9021u, 0x8CB56A0Eu, 0x87CFC3EBu,
    0xEC7FD178u, 0xE705789Du, 0xFA8A82B2u, 0xF1F02B57u, 0xC19576ECu, 0xCAEFDF09u,
    0xD7602526u, 0xDC1A8CC3u, 0xABE1D093u, 0xA09B7976u, 0xBD148359u, 0xB66E2ABCu,
    0x860B7707u, 0x8D71DEE2u, 0x90FE24CDu, 0x9B848D28u, 0xF0349FBBu, 0xFB4E365Eu,
    0xE6C1CC71u, 0xEDBB6594u, 0xDDDE382Fu, 0xD6A491CAu, 0xCB2B6BE5u, 0xC051C200u,
    0x1C4B4EC3u, 0x1731E726u, 0x0ABE1D09u, 0x01C4B4ECu, 0x31A1E957u, 0x3ADB40B2u,
    0x2754BA9Du, 0x2C2E1378u, 0x479E01EBu, 0x4CE4A80Eu, 0x516B5221u, 0x5A11FBC4u,
    0x6A74A67Fu, 0x610E0F9Au, 0x7C81F5B5u, 0x77FB5C50u, 0x93774D15u, 0x980DE4F0u,
    0x85821EDFu, 0x8EF8B73Au, 0xBE9DEA81u, 0xB5E74364u, 0xA868B94Bu, 0xA31210AEu,
    0xC8A2023Du, 0xC3D8ABD8u, 0xDE5751F7u, 0xD52DF812u, 0xE548A5A9u, 0xEE320C4Cu,
    0xF3BDF663u, 0xF8C75F86u, 0x24DDD345u, 0x2FA77AA0u, 0x3228808Fu, 0x3952296Au,
    0x093774D1u, 0x024DDD34u, 0x1FC2271Bu, 0x14B88EFEu, 0x7F089C6Du, 0x74723588u,
    0x69FDCFA7u, 0x62876642u, 0x52E23BF9u, 0x5998921Cu, 0x44176833u, 0x4F6DC1D6u,
    0x38969D86u, 0x33EC3463u, 0x2E63CE4Cu, 0x251967A9u, 0x157C3A12u, 0x1E0693F7u,
    0x038969D8u, 0x08F3C03Du, 0x6343D2AEu, 0x68397B4Bu, 0x75B68164u, 0x7ECC2881u,
    0x4EA9753Au, 0x45D3DCDFu, 0x585C26F0u, 0x53268F15u, 0x8F3C03D6u, 0x8446AA33u,
    0x99C9501Cu, 0x92B3F9F9u, 0xA2D6A442u, 0xA9AC0DA7u, 0xB423F788u, 0xBF595E6Du,
    0xD4E94CFEu, 0xDF93E51Bu, 0xC21C1F34u, 0xC966B6D1u, 0xF903EB6Au, 0xF279428Fu,
    0xEFF6B8A0u, 0xE48C1145u, 0xE25A7619u, 0xE920DFFCu, 0xF4AF25D3u, 0xFFD58C36u,
    0xCFB0D18Du, 0xC4CA7868u, 0xD9458247u, 0xD23F2BA2u, 0xB98F3931u, 0xB2F590D4u,
    0xAF7A6AFBu, 0xA400C31Eu, 0x94659EA5u, 0x9F1F3740u, 0x8290CD6Fu, 0x89EA648Au,
    0x55F0E849u, 0x5E8A41ACu, 0x4305BB83u, 0x487F1266u, 0x781A4FDDu, 0x7360E638u,
    0x6EEF1C17u, 0x6595B5F2u, 0x0E25A761u, 0x055F0E84u, 0x18D0F4ABu, 0x13AA5D4Eu,
    0x23CF00F5u, 0x28B5A910u, 0x353A533Fu, 0x3E40FADAu, 0x49BBA68Au, 0x42C10F6Fu,
    0x5F4EF540u, 0x54345CA5u, 0x6451011Eu, 0x6F2BA8FBu, 0x72A452D4u, 0x79DEFB31u,
    0x126EE9A2u, 0x19144047u, 0x049BBA68u, 0x0FE1138Du, 0x3F844E36u, 0x34FEE7D3u,
    0x29711DFCu, 0x220BB419u, 0xFE1138DAu, 0xF56B913Fu, 0xE8E46B10u, 0xE39EC2F5u,
    0xD3FB9F4Eu, 0xD88136ABu, 0xC50ECC84u, 0xCE746561u, 0xA5C477F2u, 0xAEBEDE17u,
    0xB3312438u, 0xB84B8DDDu, 0x882ED066u, 0x83547983u, 0x9EDB83ACu, 0x95A12A49u,
    0x712D3B0Cu, 0x7A5792E9u, 0x67D868C6u, 0x6CA2C123u, 0x5CC79C98u, 0x57BD357Du,
    0x4A32CF52u, 0x414866B7u, 0x2AF87424u, 0x2182DDC1u, 0x3C0D27EEu, 0x37778E0Bu,
    0x0712D3B0u, 0x0C687A55u, 0x11E7807Au, 0x1A9D299Fu, 0xC687A55Cu, 0xCDFD0CB9u,
    0xD072F696u, 0xDB085F73u, 0xEB6D02C8u, 0xE017AB2Du, 0xFD985102u, 0xF6E2F8E7u,
    0x9D52EA74u, 0x96284391u, 0x8BA7B9BEu, 0x80DD105Bu, 0xB0B84DE0u, 0xBBC2E405u,
    0xA64D1E2Au, 0xAD37B7CFu, 0xDACCEB9Fu, 0xD1B6427Au, 0xCC39B855u, 0xC74311B0u,
    0xF7264C0Bu, 0xFC5CE5EEu, 0xE1D31FC1u, 0xEAA9B624u, 0x8119A4B7u, 0x8A630D52u,
    0x97ECF77Du, 0x9C965E98u, 0xACF30323u, 0xA789AAC6u, 0xBA0650E9u, 0xB17CF90Cu,
    0x6D6675CFu, 0x661CDC2Au, 0x7B932605u, 0x70E98FE0u, 0x408CD25Bu, 0x4BF67BBEu,
    0x56798191u, 0x5D032874u, 0x36B33AE7u, 0x3DC99302u, 0x2046692Du, 0x2B3CC0C8u,
    0x1B599D73u, 0x10233496u, 0x0DACCEB9u, 0x06D6675Cu,
};
inline uint32_t crcReplicaTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketTreeShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PacketTreeShared {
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

// VoiceTable: reflected CRC table for polynomial 0x322D58F1.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x3677A375u, 0x08B5F709u, 0x3EC2547Cu, 0x116BEE12u, 0x271C4D67u,
    0x19DE191Bu, 0x2FA9BA6Eu, 0x22D7DC24u, 0x14A07F51u, 0x2A622B2Du, 0x1C158858u,
    0x33BC3236u, 0x05CB9143u, 0x3B09C53Fu, 0x0D7E664Au, 0x21F509ABu, 0x1782AADEu,
    0x2940FEA2u, 0x1F375DD7u, 0x309EE7B9u, 0x06E944CCu, 0x382B10B0u, 0x0E5CB3C5u,
    0x0322D58Fu, 0x355576FAu, 0x0B972286u, 0x3DE081F3u, 0x12493B9Du, 0x243E98E8u,
    0x1AFCCC94u, 0x2C8B6FE1u, 0x27B0A2B5u, 0x11C701C0u, 0x2F0555BCu, 0x1972F6C9u,
    0x36DB4CA7u, 0x00ACEFD2u, 0x3E6EBBAEu, 0x081918DBu, 0x05677E91u, 0x3310DDE4u,
    0x0DD28998u, 0x3BA52AEDu, 0x140C9083u, 0x227B33F6u, 0x1CB9678Au, 0x2ACEC4FFu,
    0x0645AB1Eu, 0x3032086Bu, 0x0EF05C17u, 0x3887FF62u, 0x172E450Cu, 0x2159E679u,
    0x1F9BB205u, 0x29EC1170u, 0x2492773Au, 0x12E5D44Fu, 0x2C278033u, 0x1A502346u,
    0x35F99928u, 0x038E3A5Du, 0x3D4C6E21u, 0x0B3BCD54u, 0x2B3BF489u, 0x1D4C57FCu,
    0x238E0380u, 0x15F9A0F5u, 0x3A501A9Bu, 0x0C27B9EEu, 0x32E5ED92u, 0x04924EE7u,
    0x09EC28ADu, 0x3F9B8BD8u, 0x0159DFA4u, 0x372E7CD1u, 0x1887C6BFu, 0x2EF065CAu,
    0x103231B6u, 0x264592C3u, 0x0ACEFD22u, 0x3CB95E57u, 0x027B0A2Bu, 0x340CA95Eu,
    0x1BA51330u, 0x2DD2B045u, 0x1310E439u, 0x2567474Cu, 0x28192106u, 0x1E6E8273u,
    0x20ACD60Fu, 0x16DB757Au, 0x3972CF14u, 0x0F056C61u, 0x31C7381Du, 0x07B09B68u,
    0x0C8B563Cu, 0x3AFCF549u, 0x043EA135u, 0x32490240u, 0x1DE0B82Eu, 0x2B971B5Bu,
    0x15554F27u, 0x2322EC52u, 0x2E5C8A18u, 0x182B296Du, 0x26E97D11u, 0x109EDE64u,
    0x3F37640Au, 0x0940C77Fu, 0x37829303u, 0x01F53076u, 0x2D7E5F97u, 0x1B09FCE2u,
    0x25CBA89Eu, 0x13BC0BEBu, 0x3C15B185u, 0x0A6212F0u, 0x34A0468Cu, 0x02D7E5F9u,
    0x0FA983B3u, 0x39DE20C6u, 0x071C74BAu, 0x316BD7CFu, 0x1EC26DA1u, 0x28B5CED4u,
    0x16779AA8u, 0x200039DDu, 0x322D58F1u, 0x045AFB84u, 0x3A98AFF8u, 0x0CEF0C8Du,
    0x2346B6E3u, 0x15311596u, 0x2BF341EAu, 0x1D84E29Fu, 0x10FA84D5u, 0x268D27A0u,
    0x184F73DCu, 0x2E38D0A9u, 0x01916AC7u, 0x37E6C9B2u, 0x09249DCEu, 0x3F533EBBu,
    0x13D8515Au, 0x25AFF22Fu, 0x1B6DA653u, 0x2D1A0526u, 0x02B3BF48u, 0x34C41C3Du,
    0x0A064841u, 0x3C71EB34u, 0x310F8D7Eu, 0x07782E0Bu, 0x39BA7A77u, 0x0FCDD902u,
    0x2064636Cu, 0x1613C019u, 0x28D19465u, 0x1EA63710u, 0x159DFA44u, 0x23EA5931u,
    0x1D280D4Du, 0x2B5FAE38u, 0x04F61456u, 0x3281B723u, 0x0C43E35Fu, 0x3A34402Au,
    0x374A2660u, 0x013D8515u, 0x3FFFD169u, 0x0988721Cu, 0x2621C872u, 0x10566B07u,
    0x2E943F7Bu, 0x18E39C0Eu, 0x3468F3EFu, 0x021F509Au, 0x3CDD04E6u, 0x0AAAA793u,
    0x25031DFDu, 0x1374BE88u, 0x2DB6EAF4u, 0x1BC14981u, 0x16BF2FCBu, 0x20C88CBEu,
    0x1E0AD8C2u, 0x287D7BB7u, 0x07D4C1D9u, 0x31A362ACu, 0x0F6136D0u, 0x391695A5u,
    0x1916AC78u, 0x2F610F0Du, 0x11A35B71u, 0x27D4F804u, 0x087D426Au, 0x3E0AE11Fu,
    0x00C8B563u, 0x36BF1616u, 0x3BC1705Cu, 0x0DB6D329u, 0x33748755u, 0x05032420u,
    0x2AAA9E4Eu, 0x1CDD3D3Bu, 0x221F6947u, 0x1468CA32u, 0x38E3A5D3u, 0x0E9406A6u,
    0x305652DAu, 0x0621F1AFu, 0x29884BC1u, 0x1FFFE8B4u, 0x213DBCC8u, 0x174A1FBDu,
    0x1A3479F7u, 0x2C43DA82u, 0x12818EFEu, 0x24F62D8Bu, 0x0B5F97E5u, 0x3D283490u,
    0x03EA60ECu, 0x359DC399u, 0x3EA60ECDu, 0x08D1ADB8u, 0x3613F9C4u, 0x00645AB1u,
    0x2FCDE0DFu, 0x19BA43AAu, 0x277817D6u, 0x110FB4A3u, 0x1C71D2E9u, 0x2A06719Cu,
    0x14C425E0u, 0x22B38695u, 0x0D1A3CFBu, 0x3B6D9F8Eu, 0x05AFCBF2u, 0x33D86887u,
    0x1F530766u, 0x2924A413u, 0x17E6F06Fu, 0x2191531Au, 0x0E38E974u, 0x384F4A01u,
    0x068D1E7Du, 0x30FABD08u, 0x3D84DB42u, 0x0BF37837u, 0x35312C4Bu, 0x03468F3Eu,
    0x2CEF3550u, 0x1A989625u, 0x245AC259u, 0x122D612Cu,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TokenKind : uint16_t {
    Draining = 0,
    Duplicate = 1,
    Awake = 2,
    Locked = 6,
    Muted = 4,
    Trigger = 5,
    Interpolated = 7,
    Dirty = 14,
    Sensor = 16,
    Clean = 36,
    Authoritative = 20,
    Corrected = 22,
    Idle = 12,
    Looping = 52,
    Closed = 28,
    Sequenced = 30,
    Acked = 64,
    Culled = 68,
    Lost = 37,
    OneShot = 38,
    Dynamic = 80,
    Streaming = 84,
    Resolved = 23,
    Queued = 46,
    Active = 48,
    Predicted = 50,
    Ordered = 26
};
inline const char* toString(TokenKind v) {
    switch (v) {
        case TokenKind::Draining: return "Draining";
        case TokenKind::Duplicate: return "Duplicate";
        case TokenKind::Awake: return "Awake";
        case TokenKind::Locked: return "Locked";
        case TokenKind::Muted: return "Muted";
        case TokenKind::Trigger: return "Trigger";
        case TokenKind::Interpolated: return "Interpolated";
        case TokenKind::Dirty: return "Dirty";
        case TokenKind::Sensor: return "Sensor";
        case TokenKind::Clean: return "Clean";
        case TokenKind::Authoritative: return "Authoritative";
        case TokenKind::Corrected: return "Corrected";
        case TokenKind::Idle: return "Idle";
        case TokenKind::Looping: return "Looping";
        case TokenKind::Closed: return "Closed";
        case TokenKind::Sequenced: return "Sequenced";
        case TokenKind::Acked: return "Acked";
        case TokenKind::Culled: return "Culled";
        case TokenKind::Lost: return "Lost";
        case TokenKind::OneShot: return "OneShot";
        case TokenKind::Dynamic: return "Dynamic";
        case TokenKind::Streaming: return "Streaming";
        case TokenKind::Resolved: return "Resolved";
        case TokenKind::Queued: return "Queued";
        case TokenKind::Active: return "Active";
        case TokenKind::Predicted: return "Predicted";
        case TokenKind::Ordered: return "Ordered";
    }
    return "?";
}

// SocketIndexSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class SocketIndexSparse {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeTablePacked: reflected CRC table for polynomial 0x2FBDDEA5.
static const uint32_t kNodeTablePacked[256] = {
    0x00000000u, 0x3C08E811u, 0x276A6D69u, 0x1B628578u, 0x11AF6799u, 0x2DA78F88u,
    0x36C50AF0u, 0x0ACDE2E1u, 0x235ECF32u, 0x1F562723u, 0x0434A25Bu, 0x383C4A4Au,
    0x32F1A8ABu, 0x0EF940BAu, 0x159BC5C2u, 0x29932DD3u, 0x19C6232Fu, 0x25CECB3Eu,
    0x3EAC4E46u, 0x02A4A657u, 0x086944B6u, 0x3461ACA7u, 0x2F0329DFu, 0x130BC1CEu,
    0x3A98EC1Du, 0x0690040Cu, 0x1DF28174u, 0x21FA6965u, 0x2B378B84u, 0x173F6395u,
    0x0C5DE6EDu, 0x30550EFCu, 0x338C465Eu, 0x0F84AE4Fu, 0x14E62B37u, 0x28EEC326u,
    0x222321C7u, 0x1E2BC9D6u, 0x05494CAEu, 0x3941A4BFu, 0x10D2896Cu, 0x2CDA617Du,
    0x37B8E405u, 0x0BB00C14u, 0x017DEEF5u, 0x3D7506E4u, 0x2617839Cu, 0x1A1F6B8Du,
    0x2A4A6571u, 0x16428D60u, 0x0D200818u, 0x3128E009u, 0x3BE502E8u, 0x07EDEAF9u,
    0x1C8F6F81u, 0x20878790u, 0x0914AA43u, 0x351C4252u, 0x2E7EC72Au, 0x12762F3Bu,
    0x18BBCDDAu, 0x24B325CBu, 0x3FD1A0B3u, 0x03D948A2u, 0x386331F7u, 0x046BD9E6u,
    0x1F095C9Eu, 0x2301B48Fu, 0x29CC566Eu, 0x15C4BE7Fu, 0x0EA63B07u, 0x32AED316u,
    0x1B3DFEC5u, 0x273516D4u, 0x3C5793ACu, 0x005F7BBDu, 0x0A92995Cu, 0x369A714Du,
    0x2DF8F435u, 0x11F01C24u, 0x21A512D8u, 0x1DADFAC9u, 0x06CF7FB1u, 0x3AC797A0u,
    0x300A7541u, 0x0C029D50u, 0x17601828u, 0x2B68F039u, 0x02FBDDEAu, 0x3EF335FBu,
    0x2591B083u, 0x19995892u, 0x1354BA73u, 0x2F5C5262u, 0x343ED71Au, 0x08363F0Bu,
    0x0BEF77A9u, 0x37E79FB8u, 0x2C851AC0u, 0x108DF2D1u, 0x1A401030u, 0x2648F821u,
    0x3D2A7D59u, 0x01229548u, 0x28B1B89Bu, 0x14B9508Au, 0x0FDBD5F2u, 0x33D33DE3u,
    0x391EDF02u, 0x05163713u, 0x1E74B26Bu, 0x227C5A7Au, 0x12295486u, 0x2E21BC97u,
    0x354339EFu, 0x094BD1FEu, 0x0386331Fu, 0x3F8EDB0Eu, 0x24EC5E76u, 0x18E4B667u,
    0x31779BB4u, 0x0D7F73A5u, 0x161DF6DDu, 0x2A151ECCu, 0x20D8FC2Du, 0x1CD0143Cu,
    0x07B29144u, 0x3BBA7955u, 0x2FBDDEA5u, 0x13B536B4u, 0x08D7B3CCu, 0x34DF5BDDu,
    0x3E12B93Cu, 0x021A512Du, 0x1978D455u, 0x25703C44u, 0x0CE31197u, 0x30EBF986u,
    0x2B897CFEu, 0x178194EFu, 0x1D4C760Eu, 0x21449E1Fu, 0x3A261B67u, 0x062EF376u,
    0x367BFD8Au, 0x0A73159Bu, 0x111190E3u, 0x2D1978F2u, 0x27D49A13u, 0x1BDC7202u,
    0x00BEF77Au, 0x3CB61F6Bu, 0x152532B8u, 0x292DDAA9u, 0x324F5FD1u, 0x0E47B7C0u,
    0x048A5521u, 0x3882BD30u, 0x23E03848u, 0x1FE8D059u, 0x1C3198FBu, 0x203970EAu,
    0x3B5BF592u, 0x07531D83u, 0x0D9EFF62u, 0x31961773u, 0x2AF4920Bu, 0x16FC7A1Au,
    0x3F6F57C9u, 0x0367BFD8u, 0x18053AA0u, 0x240DD2B1u, 0x2EC03050u, 0x12C8D841u,
    0x09AA5D39u, 0x35A2B528u, 0x05F7BBD4u, 0x39FF53C5u, 0x229DD6BDu, 0x1E953EACu,
    0x1458DC4Du, 0x2850345Cu, 0x3332B124u, 0x0F3A5935u, 0x26A974E6u, 0x1AA19CF7u,
    0x01C3198Fu, 0x3DCBF19Eu, 0x3706137Fu, 0x0B0EFB6Eu, 0x106C7E16u, 0x2C649607u,
    0x17DEEF52u, 0x2BD60743u, 0x30B4823Bu, 0x0CBC6A2Au, 0x067188CBu, 0x3A7960DAu,
    0x211BE5A2u, 0x1D130DB3u, 0x34802060u, 0x0888C871u, 0x13EA4D09u, 0x2FE2A518u,
    0x252F47F9u, 0x1927AFE8u, 0x02452A90u, 0x3E4DC281u, 0x0E18CC7Du, 0x3210246Cu,
    0x2972A114u, 0x157A4905u, 0x1FB7ABE4u, 0x23BF43F5u, 0x38DDC68Du, 0x04D52E9Cu,
    0x2D46034Fu, 0x114EEB5Eu, 0x0A2C6E26u, 0x36248637u, 0x3CE964D6u, 0x00E18CC7u,
    0x1B8309BFu, 0x278BE1AEu, 0x2452A90Cu, 0x185A411Du, 0x0338C465u, 0x3F302C74u,
    0x35FDCE95u, 0x09F52684u, 0x1297A3FCu, 0x2E9F4BEDu, 0x070C663Eu, 0x3B048E2Fu,
    0x20660B57u, 0x1C6EE346u, 0x16A301A7u, 0x2AABE9B6u, 0x31C96CCEu, 0x0DC184DFu,
    0x3D948A23u, 0x019C6232u, 0x1AFEE74Au, 0x26F60F5Bu, 0x2C3BEDBAu, 0x103305ABu,
    0x0B5180D3u, 0x375968C2u, 0x1ECA4511u, 0x22C2AD00u, 0x39A02878u, 0x05A8C069u,
    0x0F652288u, 0x336DCA99u, 0x280F4FE1u, 0x1407A7F0u,
};
inline uint32_t crcNodeTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceShardMixer> voices_;
};

// LaneMixerOrdered: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLaneMixerOrdered { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixerOrdered {
public:
    void add(const VoiceLaneMixerOrdered& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixerOrdered& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixerOrdered> voices_;
};

// BatchTableStable: reflected CRC table for polynomial 0xE8A99D7D.
static const uint32_t kBatchTableStable[256] = {
    0x00000000u, 0xD7B54386u, 0x7E39BDF7u, 0xA98CFE71u, 0xFC737BEEu, 0x2BC63868u,
    0x824AC619u, 0x55FF859Fu, 0x29B5CD27u, 0xFE008EA1u, 0x578C70D0u, 0x80393356u,
    0xD5C6B6C9u, 0x0273F54Fu, 0xABFF0B3Eu, 0x7C4A48B8u, 0x536B9A4Eu, 0x84DED9C8u,
    0x2D5227B9u, 0xFAE7643Fu, 0xAF18E1A0u, 0x78ADA226u, 0xD1215C57u, 0x06941FD1u,
    0x7ADE5769u, 0xAD6B14EFu, 0x04E7EA9Eu, 0xD352A918u, 0x86AD2C87u, 0x51186F01u,
    0xF8949170u, 0x2F21D2F6u, 0xA6D7349Cu, 0x7162771Au, 0xD8EE896Bu, 0x0F5BCAEDu,
    0x5AA44F72u, 0x8D110CF4u, 0x249DF285u, 0xF328B103u, 0x8F62F9BBu, 0x58D7BA3Du,
    0xF15B444Cu, 0x26EE07CAu, 0x73118255u, 0xA4A4C1D3u, 0x0D283FA2u, 0xDA9D7C24u,
    0xF5BCAED2u, 0x2209ED54u, 0x8B851325u, 0x5C3050A3u, 0x09CFD53Cu, 0xDE7A96BAu,
    0x77F668CBu, 0xA0432B4Du, 0xDC0963F5u, 0x0BBC2073u, 0xA230DE02u, 0x75859D84u,
    0x207A181Bu, 0xF7CF5B9Du, 0x5E43A5ECu, 0x89F6E66Au, 0x9CFD53C3u, 0x4B481045u,
    0xE2C4EE34u, 0x3571ADB2u, 0x608E282Du, 0xB73B6BABu, 0x1EB795DAu, 0xC902D65Cu,
    0xB5489EE4u, 0x62FDDD62u, 0xCB712313u, 0x1CC46095u, 0x493BE50Au, 0x9E8EA68Cu,
    0x370258FDu, 0xE0B71B7Bu, 0xCF96C98Du, 0x18238A0Bu, 0xB1AF747Au, 0x661A37FCu,
    0x33E5B263u, 0xE450F1E5u, 0x4DDC0F94u, 0x9A694C12u, 0xE62304AAu, 0x3196472Cu,
    0x981AB95Du, 0x4FAFFADBu, 0x1A507F44u, 0xCDE53CC2u, 0x6469C2B3u, 0xB3DC8135u,
    0x3A2A675Fu, 0xED9F24D9u, 0x4413DAA8u, 0x93A6992Eu, 0xC6591CB1u, 0x11EC5F37u,
    0xB860A146u, 0x6FD5E2C0u, 0x139FAA78u, 0xC42AE9FEu, 0x6DA6178Fu, 0xBA135409u,
    0xEFECD196u, 0x38599210u, 0x91D56C61u, 0x46602FE7u, 0x6941FD11u, 0xBEF4BE97u,
    0x177840E6u, 0xC0CD0360u, 0x953286FFu, 0x4287C579u, 0xEB0B3B08u, 0x3CBE788Eu,
    0x40F43036u, 0x974173B0u, 0x3ECD8DC1u, 0xE978CE47u, 0xBC874BD8u, 0x6B32085Eu,
    0xC2BEF62Fu, 0x150BB5A9u, 0xE8A99D7Du, 0x3F1CDEFBu, 0x9690208Au, 0x4125630Cu,
    0x14DAE693u, 0xC36FA515u, 0x6AE35B64u, 0xBD5618E2u, 0xC11C505Au, 0x16A913DCu,
    0xBF25EDADu, 0x6890AE2Bu, 0x3D6F2BB4u, 0xEADA6832u, 0x43569643u, 0x94E3D5C5u,
    0xBBC20733u, 0x6C7744B5u, 0xC5FBBAC4u, 0x124EF942u, 0x47B17CDDu, 0x90043F5Bu,
    0x3988C12Au, 0xEE3D82ACu, 0x9277CA14u, 0x45C28992u, 0xEC4E77E3u, 0x3BFB3465u,
    0x6E04B1FAu, 0xB9B1F27Cu, 0x103D0C0Du, 0xC7884F8Bu, 0x4E7EA9E1u, 0x99CBEA67u,
    0x30471416u, 0xE7F25790u, 0xB20DD20Fu, 0x65B89189u, 0xCC346FF8u, 0x1B812C7Eu,
    0x67CB64C6u, 0xB07E2740u, 0x19F2D931u, 0xCE479AB7u, 0x9BB81F28u, 0x4C0D5CAEu,
    0xE581A2DFu, 0x3234E159u, 0x1D1533AFu, 0xCAA07029u, 0x632C8E58u, 0xB499CDDEu,
    0xE1664841u, 0x36D30BC7u, 0x9F5FF5B6u, 0x48EAB630u, 0x34A0FE88u, 0xE315BD0Eu,
    0x4A99437Fu, 0x9D2C00F9u, 0xC8D38566u, 0x1F66C6E0u, 0xB6EA3891u, 0x615F7B17u,
    0x7454CEBEu, 0xA3E18D38u, 0x0A6D7349u, 0xDDD830CFu, 0x8827B550u, 0x5F92F6D6u,
    0xF61E08A7u, 0x21AB4B21u, 0x5DE10399u, 0x8A54401Fu, 0x23D8BE6Eu, 0xF46DFDE8u,
    0xA1927877u, 0x76273BF1u, 0xDFABC580u, 0x081E8606u, 0x273F54F0u, 0xF08A1776u,
    0x5906E907u, 0x8EB3AA81u, 0xDB4C2F1Eu, 0x0CF96C98u, 0xA57592E9u, 0x72C0D16Fu,
    0x0E8A99D7u, 0xD93FDA51u, 0x70B32420u, 0xA70667A6u, 0xF2F9E239u, 0x254CA1BFu,
    0x8CC05FCEu, 0x5B751C48u, 0xD283FA22u, 0x0536B9A4u, 0xACBA47D5u, 0x7B0F0453u,
    0x2EF081CCu, 0xF945C24Au, 0x50C93C3Bu, 0x877C7FBDu, 0xFB363705u, 0x2C837483u,
    0x850F8AF2u, 0x52BAC974u, 0x07454CEBu, 0xD0F00F6Du, 0x797CF11Cu, 0xAEC9B29Au,
    0x81E8606Cu, 0x565D23EAu, 0xFFD1DD9Bu, 0x28649E1Du, 0x7D9B1B82u, 0xAA2E5804u,
    0x03A2A675u, 0xD417E5F3u, 0xA85DAD4Bu, 0x7FE8EECDu, 0xD66410BCu, 0x01D1533Au,
    0x542ED6A5u, 0x839B9523u, 0x2A176B52u, 0xFDA228D4u,
};
inline uint32_t crcBatchTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class IslandKind : uint16_t {
    Resident = 0,
    Active = 1,
    Retired = 2,
    Dynamic = 6,
    Duplicate = 16,
    Awake = 10,
    Predicted = 12,
    Unreliable = 7,
    Sleeping = 32,
    Authoritative = 9,
    Looping = 11,
    Stalled = 44,
    Culled = 48,
    Sequenced = 13,
    Interpolated = 14,
    Faded = 60
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Resident: return "Resident";
        case IslandKind::Active: return "Active";
        case IslandKind::Retired: return "Retired";
        case IslandKind::Dynamic: return "Dynamic";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Awake: return "Awake";
        case IslandKind::Predicted: return "Predicted";
        case IslandKind::Unreliable: return "Unreliable";
        case IslandKind::Sleeping: return "Sleeping";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Looping: return "Looping";
        case IslandKind::Stalled: return "Stalled";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Sequenced: return "Sequenced";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Faded: return "Faded";
    }
    return "?";
}

// LayerRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class LayerRing {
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

// GlyphMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixer {
public:
    void add(const VoiceGlyphMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixer> voices_;
};

// PacketStoreStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class PacketStoreStable {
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

// EntryPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class EntryPlanner {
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

// PacketTable: reflected CRC table for polynomial 0x9BD749CD.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x4A6DED1Cu, 0x94DBDA38u, 0xDEB63724u, 0x1E1927EBu, 0x5474CAF7u,
    0x8AC2FDD3u, 0xC0AF10CFu, 0x3C324FD6u, 0x765FA2CAu, 0xA8E995EEu, 0xE28478F2u,
    0x222B683Du, 0x68468521u, 0xB6F0B205u, 0xFC9D5F19u, 0x78649FACu, 0x320972B0u,
    0xECBF4594u, 0xA6D2A888u, 0x667DB847u, 0x2C10555Bu, 0xF2A6627Fu, 0xB8CB8F63u,
    0x4456D07Au, 0x0E3B3D66u, 0xD08D0A42u, 0x9AE0E75Eu, 0x5A4FF791u, 0x10221A8Du,
    0xCE942DA9u, 0x84F9C0B5u, 0xF0C93F58u, 0xBAA4D244u, 0x6412E560u, 0x2E7F087Cu,
    0xEED018B3u, 0xA4BDF5AFu, 0x7A0BC28Bu, 0x30662F97u, 0xCCFB708Eu, 0x86969D92u,
    0x5820AAB6u, 0x124D47AAu, 0xD2E25765u, 0x988FBA79u, 0x46398D5Du, 0x0C546041u,
    0x88ADA0F4u, 0xC2C04DE8u, 0x1C767ACCu, 0x561B97D0u, 0x96B4871Fu, 0xDCD96A03u,
    0x026F5D27u, 0x4802B03Bu, 0xB49FEF22u, 0xFEF2023Eu, 0x2044351Au, 0x6A29D806u,
    0xAA86C8C9u, 0xE0EB25D5u, 0x3E5D12F1u, 0x7430FFEDu, 0xD63CED2Bu, 0x9C510037u,
    0x42E73713u, 0x088ADA0Fu, 0xC825CAC0u, 0x824827DCu, 0x5CFE10F8u, 0x1693FDE4u,
    0xEA0EA2FDu, 0xA0634FE1u, 0x7ED578C5u, 0x34B895D9u, 0xF4178516u, 0xBE7A680Au,
    0x60CC5F2Eu, 0x2AA1B232u, 0xAE587287u, 0xE4359F9Bu, 0x3A83A8BFu, 0x70EE45A3u,
    0xB041556Cu, 0xFA2CB870u, 0x249A8F54u, 0x6EF76248u, 0x926A3D51u, 0xD807D04Du,
    0x06B1E769u, 0x4CDC0A75u, 0x8C731ABAu, 0xC61EF7A6u, 0x18A8C082u, 0x52C52D9Eu,
    0x26F5D273u, 0x6C983F6Fu, 0xB22E084Bu, 0xF843E557u, 0x38ECF598u, 0x72811884u,
    0xAC372FA0u, 0xE65AC2BCu, 0x1AC79DA5u, 0x50AA70B9u, 0x8E1C479Du, 0xC471AA81u,
    0x04DEBA4Eu, 0x4EB35752u, 0x90056076u, 0xDA688D6Au, 0x5E914DDFu, 0x14FCA0C3u,
    0xCA4A97E7u, 0x80277AFBu, 0x40886A34u, 0x0AE58728u, 0xD453B00Cu, 0x9E3E5D10u,
    0x62A30209u, 0x28CEEF15u, 0xF678D831u, 0xBC15352Du, 0x7CBA25E2u, 0x36D7C8FEu,
    0xE861FFDAu, 0xA20C12C6u, 0x9BD749CDu, 0xD1BAA4D1u, 0x0F0C93F5u, 0x45617EE9u,
    0x85CE6E26u, 0xCFA3833Au, 0x1115B41Eu, 0x5B785902u, 0xA7E5061Bu, 0xED88EB07u,
    0x333EDC23u, 0x7953313Fu, 0xB9FC21F0u, 0xF391CCECu, 0x2D27FBC8u, 0x674A16D4u,
    0xE3B3D661u, 0xA9DE3B7Du, 0x77680C59u, 0x3D05E145u, 0xFDAAF18Au, 0xB7C71C96u,
    0x69712BB2u, 0x231CC6AEu, 0xDF8199B7u, 0x95EC74ABu, 0x4B5A438Fu, 0x0137AE93u,
    0xC198BE5Cu, 0x8BF55340u, 0x55436464u, 0x1F2E8978u, 0x6B1E7695u, 0x21739B89u,
    0xFFC5ACADu, 0xB5A841B1u, 0x7507517Eu, 0x3F6ABC62u, 0xE1DC8B46u, 0xABB1665Au,
    0x572C3943u, 0x1D41D45Fu, 0xC3F7E37Bu, 0x899A0E67u, 0x49351EA8u, 0x0358F3B4u,
    0xDDEEC490u, 0x9783298Cu, 0x137AE939u, 0x59170425u, 0x87A13301u, 0xCDCCDE1Du,
    0x0D63CED2u, 0x470E23CEu, 0x99B814EAu, 0xD3D5F9F6u, 0x2F48A6EFu, 0x65254BF3u,
    0xBB937CD7u, 0xF1FE91CBu, 0x31518104u, 0x7B3C6C18u, 0xA58A5B3Cu, 0xEFE7B620u,
    0x4DEBA4E6u, 0x078649FAu, 0xD9307EDEu, 0x935D93C2u, 0x53F2830Du, 0x199F6E11u,
    0xC7295935u, 0x8D44B429u, 0x71D9EB30u, 0x3BB4062Cu, 0xE5023108u, 0xAF6FDC14u,
    0x6FC0CCDBu, 0x25AD21C7u, 0xFB1B16E3u, 0xB176FBFFu, 0x358F3B4Au, 0x7FE2D656u,
    0xA154E172u, 0xEB390C6Eu, 0x2B961CA1u, 0x61FBF1BDu, 0xBF4DC699u, 0xF5202B85u,
    0x09BD749Cu, 0x43D09980u, 0x9D66AEA4u, 0xD70B43B8u, 0x17A45377u, 0x5DC9BE6Bu,
    0x837F894Fu, 0xC9126453u, 0xBD229BBEu, 0xF74F76A2u, 0x29F94186u, 0x6394AC9Au,
    0xA33BBC55u, 0xE9565149u, 0x37E0666Du, 0x7D8D8B71u, 0x8110D468u, 0xCB7D3974u,
    0x15CB0E50u, 0x5FA6E34Cu, 0x9F09F383u, 0xD5641E9Fu, 0x0BD229BBu, 0x41BFC4A7u,
    0xC5460412u, 0x8F2BE90Eu, 0x519DDE2Au, 0x1BF03336u, 0xDB5F23F9u, 0x9132CEE5u,
    0x4F84F9C1u, 0x05E914DDu, 0xF9744BC4u, 0xB319A6D8u, 0x6DAF91FCu, 0x27C27CE0u,
    0xE76D6C2Fu, 0xAD008133u, 0x73B6B617u, 0x39DB5B0Bu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
