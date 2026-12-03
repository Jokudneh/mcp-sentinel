// include/ath/audio/batch_cache_0238.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <mutex>
#include <string>
#include <cstdlib>
#include <new>
#include <thread>
#include <cmath>
#include <memory>
#include <algorithm>
#include "ath/core/frame_window_0210.h"

namespace ath::audio {

static constexpr const char* kBuild_0238 = "41.30-beta";

// NodeTableStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class NodeTableStable {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FrameMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerSparse {
public:
    void add(const VoiceFrameMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerSparse> voices_;
};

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

// SpanTableFast: reflected CRC table for polynomial 0xE49AED61.
static const uint32_t kSpanTableFast[256] = {
    0x00000000u, 0x2E83C126u, 0x5D07824Cu, 0x7384436Au, 0xBA0F0498u, 0x948CC5BEu,
    0xE70886D4u, 0xC98B47F2u, 0xBD2BD3F3u, 0x93A812D5u, 0xE02C51BFu, 0xCEAF9099u,
    0x0724D76Bu, 0x29A7164Du, 0x5A235527u, 0x74A09401u, 0xB3627D25u, 0x9DE1BC03u,
    0xEE65FF69u, 0xC0E63E4Fu, 0x096D79BDu, 0x27EEB89Bu, 0x546AFBF1u, 0x7AE93AD7u,
    0x0E49AED6u, 0x20CA6FF0u, 0x534E2C9Au, 0x7DCDEDBCu, 0xB446AA4Eu, 0x9AC56B68u,
    0xE9412802u, 0xC7C2E924u, 0xAFF12089u, 0x8172E1AFu, 0xF2F6A2C5u, 0xDC7563E3u,
    0x15FE2411u, 0x3B7DE537u, 0x48F9A65Du, 0x667A677Bu, 0x12DAF37Au, 0x3C59325Cu,
    0x4FDD7136u, 0x615EB010u, 0xA8D5F7E2u, 0x865636C4u, 0xF5D275AEu, 0xDB51B488u,
    0x1C935DACu, 0x32109C8Au, 0x4194DFE0u, 0x6F171EC6u, 0xA69C5934u, 0x881F9812u,
    0xFB9BDB78u, 0xD5181A5Eu, 0xA1B88E5Fu, 0x8F3B4F79u, 0xFCBF0C13u, 0xD23CCD35u,
    0x1BB78AC7u, 0x35344BE1u, 0x46B0088Bu, 0x6833C9ADu, 0x96D79BD1u, 0xB8545AF7u,
    0xCBD0199Du, 0xE553D8BBu, 0x2CD89F49u, 0x025B5E6Fu, 0x71DF1D05u, 0x5F5CDC23u,
    0x2BFC4822u, 0x057F8904u, 0x76FBCA6Eu, 0x58780B48u, 0x91F34CBAu, 0xBF708D9Cu,
    0xCCF4CEF6u, 0xE2770FD0u, 0x25B5E6F4u, 0x0B3627D2u, 0x78B264B8u, 0x5631A59Eu,
    0x9FBAE26Cu, 0xB139234Au, 0xC2BD6020u, 0xEC3EA106u, 0x989E3507u, 0xB61DF421u,
    0xC599B74Bu, 0xEB1A766Du, 0x2291319Fu, 0x0C12F0B9u, 0x7F96B3D3u, 0x511572F5u,
    0x3926BB58u, 0x17A57A7Eu, 0x64213914u, 0x4AA2F832u, 0x8329BFC0u, 0xADAA7EE6u,
    0xDE2E3D8Cu, 0xF0ADFCAAu, 0x840D68ABu, 0xAA8EA98Du, 0xD90AEAE7u, 0xF7892BC1u,
    0x3E026C33u, 0x1081AD15u, 0x6305EE7Fu, 0x4D862F59u, 0x8A44C67Du, 0xA4C7075Bu,
    0xD7434431u, 0xF9C08517u, 0x304BC2E5u, 0x1EC803C3u, 0x6D4C40A9u, 0x43CF818Fu,
    0x376F158Eu, 0x19ECD4A8u, 0x6A6897C2u, 0x44EB56E4u, 0x8D601116u, 0xA3E3D030u,
    0xD067935Au, 0xFEE4527Cu, 0xE49AED61u, 0xCA192C47u, 0xB99D6F2Du, 0x971EAE0Bu,
    0x5E95E9F9u, 0x701628DFu, 0x03926BB5u, 0x2D11AA93u, 0x59B13E92u, 0x7732FFB4u,
    0x04B6BCDEu, 0x2A357DF8u, 0xE3BE3A0Au, 0xCD3DFB2Cu, 0xBEB9B846u, 0x903A7960u,
    0x57F89044u, 0x797B5162u, 0x0AFF1208u, 0x247CD32Eu, 0xEDF794DCu, 0xC37455FAu,
    0xB0F01690u, 0x9E73D7B6u, 0xEAD343B7u, 0xC4508291u, 0xB7D4C1FBu, 0x995700DDu,
    0x50DC472Fu, 0x7E5F8609u, 0x0DDBC563u, 0x23580445u, 0x4B6BCDE8u, 0x65E80CCEu,
    0x166C4FA4u, 0x38EF8E82u, 0xF164C970u, 0xDFE70856u, 0xAC634B3Cu, 0x82E08A1Au,
    0xF6401E1Bu, 0xD8C3DF3Du, 0xAB479C57u, 0x85C45D71u, 0x4C4F1A83u, 0x62CCDBA5u,
    0x114898CFu, 0x3FCB59E9u, 0xF809B0CDu, 0xD68A71EBu, 0xA50E3281u, 0x8B8DF3A7u,
    0x4206B455u, 0x6C857573u, 0x1F013619u, 0x3182F73Fu, 0x4522633Eu, 0x6BA1A218u,
    0x1825E172u, 0x36A62054u, 0xFF2D67A6u, 0xD1AEA680u, 0xA22AE5EAu, 0x8CA924CCu,
    0x724D76B0u, 0x5CCEB796u, 0x2F4AF4FCu, 0x01C935DAu, 0xC8427228u, 0xE6C1B30Eu,
    0x9545F064u, 0xBBC63142u, 0xCF66A543u, 0xE1E56465u, 0x9261270Fu, 0xBCE2E629u,
    0x7569A1DBu, 0x5BEA60FDu, 0x286E2397u, 0x06EDE2B1u, 0xC12F0B95u, 0xEFACCAB3u,
    0x9C2889D9u, 0xB2AB48FFu, 0x7B200F0Du, 0x55A3CE2Bu, 0x26278D41u, 0x08A44C67u,
    0x7C04D866u, 0x52871940u, 0x21035A2Au, 0x0F809B0Cu, 0xC60BDCFEu, 0xE8881DD8u,
    0x9B0C5EB2u, 0xB58F9F94u, 0xDDBC5639u, 0xF33F971Fu, 0x80BBD475u, 0xAE381553u,
    0x67B352A1u, 0x49309387u, 0x3AB4D0EDu, 0x143711CBu, 0x609785CAu, 0x4E1444ECu,
    0x3D900786u, 0x1313C6A0u, 0xDA988152u, 0xF41B4074u, 0x879F031Eu, 0xA91CC238u,
    0x6EDE2B1Cu, 0x405DEA3Au, 0x33D9A950u, 0x1D5A6876u, 0xD4D12F84u, 0xFA52EEA2u,
    0x89D6ADC8u, 0xA7556CEEu, 0xD3F5F8EFu, 0xFD7639C9u, 0x8EF27AA3u, 0xA071BB85u,
    0x69FAFC77u, 0x47793D51u, 0x34FD7E3Bu, 0x1A7EBF1Du,
};
inline uint32_t crcSpanTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchTablePacked: reflected CRC table for polynomial 0x59FEB49F.
static const uint32_t kBatchTablePacked[256] = {
    0x00000000u, 0x74D5E96Bu, 0x5A56BBE9u, 0x2E835282u, 0x07501EEDu, 0x7385F786u,
    0x5D06A504u, 0x29D34C6Fu, 0x0EA03DDAu, 0x7A75D4B1u, 0x54F68633u, 0x20236F58u,
    0x09F02337u, 0x7D25CA5Cu, 0x53A698DEu, 0x277371B5u, 0x1D407BB4u, 0x699592DFu,
    0x4716C05Du, 0x33C32936u, 0x1A106559u, 0x6EC58C32u, 0x4046DEB0u, 0x349337DBu,
    0x13E0466Eu, 0x6735AF05u, 0x49B6FD87u, 0x3D6314ECu, 0x14B05883u, 0x6065B1E8u,
    0x4EE6E36Au, 0x3A330A01u, 0x3A80F768u, 0x4E551E03u, 0x60D64C81u, 0x1403A5EAu,
    0x3DD0E985u, 0x490500EEu, 0x6786526Cu, 0x1353BB07u, 0x3420CAB2u, 0x40F523D9u,
    0x6E76715Bu, 0x1AA39830u, 0x3370D45Fu, 0x47A53D34u, 0x69266FB6u, 0x1DF386DDu,
    0x27C08CDCu, 0x531565B7u, 0x7D963735u, 0x0943DE5Eu, 0x20909231u, 0x54457B5Au,
    0x7AC629D8u, 0x0E13C0B3u, 0x2960B106u, 0x5DB5586Du, 0x73360AEFu, 0x07E3E384u,
    0x2E30AFEBu, 0x5AE54680u, 0x74661402u, 0x00B3FD69u, 0x7501EED0u, 0x01D407BBu,
    0x2F575539u, 0x5B82BC52u, 0x7251F03Du, 0x06841956u, 0x28074BD4u, 0x5CD2A2BFu,
    0x7BA1D30Au, 0x0F743A61u, 0x21F768E3u, 0x55228188u, 0x7CF1CDE7u, 0x0824248Cu,
    0x26A7760Eu, 0x52729F65u, 0x68419564u, 0x1C947C0Fu, 0x32172E8Du, 0x46C2C7E6u,
    0x6F118B89u, 0x1BC462E2u, 0x35473060u, 0x4192D90Bu, 0x66E1A8BEu, 0x123441D5u,
    0x3CB71357u, 0x4862FA3Cu, 0x61B1B653u, 0x15645F38u, 0x3BE70DBAu, 0x4F32E4D1u,
    0x4F8119B8u, 0x3B54F0D3u, 0x15D7A251u, 0x61024B3Au, 0x48D10755u, 0x3C04EE3Eu,
    0x1287BCBCu, 0x665255D7u, 0x41212462u, 0x35F4CD09u, 0x1B779F8Bu, 0x6FA276E0u,
    0x46713A8Fu, 0x32A4D3E4u, 0x1C278166u, 0x68F2680Du, 0x52C1620Cu, 0x26148B67u,
    0x0897D9E5u, 0x7C42308Eu, 0x55917CE1u, 0x2144958Au, 0x0FC7C708u, 0x7B122E63u,
    0x5C615FD6u, 0x28B4B6BDu, 0x0637E43Fu, 0x72E20D54u, 0x5B31413Bu, 0x2FE4A850u,
    0x0167FAD2u, 0x75B213B9u, 0x59FEB49Fu, 0x2D2B5DF4u, 0x03A80F76u, 0x777DE61Du,
    0x5EAEAA72u, 0x2A7B4319u, 0x04F8119Bu, 0x702DF8F0u, 0x575E8945u, 0x238B602Eu,
    0x0D0832ACu, 0x79DDDBC7u, 0x500E97A8u, 0x24DB7EC3u, 0x0A582C41u, 0x7E8DC52Au,
    0x44BECF2Bu, 0x306B2640u, 0x1EE874C2u, 0x6A3D9DA9u, 0x43EED1C6u, 0x373B38ADu,
    0x19B86A2Fu, 0x6D6D8344u, 0x4A1EF2F1u, 0x3ECB1B9Au, 0x10484918u, 0x649DA073u,
    0x4D4EEC1Cu, 0x399B0577u, 0x171857F5u, 0x63CDBE9Eu, 0x637E43F7u, 0x17ABAA9Cu,
    0x3928F81Eu, 0x4DFD1175u, 0x642E5D1Au, 0x10FBB471u, 0x3E78E6F3u, 0x4AAD0F98u,
    0x6DDE7E2Du, 0x190B9746u, 0x3788C5C4u, 0x435D2CAFu, 0x6A8E60C0u, 0x1E5B89ABu,
    0x30D8DB29u, 0x440D3242u, 0x7E3E3843u, 0x0AEBD128u, 0x246883AAu, 0x50BD6AC1u,
    0x796E26AEu, 0x0DBBCFC5u, 0x23389D47u, 0x57ED742Cu, 0x709E0599u, 0x044BECF2u,
    0x2AC8BE70u, 0x5E1D571Bu, 0x77CE1B74u, 0x031BF21Fu, 0x2D98A09Du, 0x594D49F6u,
    0x2CFF5A4Fu, 0x582AB324u, 0x76A9E1A6u, 0x027C08CDu, 0x2BAF44A2u, 0x5F7AADC9u,
    0x71F9FF4Bu, 0x052C1620u, 0x225F6795u, 0x568A8EFEu, 0x7809DC7Cu, 0x0CDC3517u,
    0x250F7978u, 0x51DA9013u, 0x7F59C291u, 0x0B8C2BFAu, 0x31BF21FBu, 0x456AC890u,
    0x6BE99A12u, 0x1F3C7379u, 0x36EF3F16u, 0x423AD67Du, 0x6CB984FFu, 0x186C6D94u,
    0x3F1F1C21u, 0x4BCAF54Au, 0x6549A7C8u, 0x119C4EA3u, 0x384F02CCu, 0x4C9AEBA7u,
    0x6219B925u, 0x16CC504Eu, 0x167FAD27u, 0x62AA444Cu, 0x4C2916CEu, 0x38FCFFA5u,
    0x112FB3CAu, 0x65FA5AA1u, 0x4B790823u, 0x3FACE148u, 0x18DF90FDu, 0x6C0A7996u,
    0x42892B14u, 0x365CC27Fu, 0x1F8F8E10u, 0x6B5A677Bu, 0x45D935F9u, 0x310CDC92u,
    0x0B3FD693u, 0x7FEA3FF8u, 0x51696D7Au, 0x25BC8411u, 0x0C6FC87Eu, 0x78BA2115u,
    0x56397397u, 0x22EC9AFCu, 0x059FEB49u, 0x714A0222u, 0x5FC950A0u, 0x2B1CB9CBu,
    0x02CFF5A4u, 0x761A1CCFu, 0x58994E4Du, 0x2C4CA726u,
};
inline uint32_t crcBatchTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
