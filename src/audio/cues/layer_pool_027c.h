// src/audio/cues/layer_pool_027c.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <algorithm>
#include <cstdlib>
#include <new>
#include <mutex>
#include <atomic>
#include <string>
#include <cstdint>
#include <condition_variable>
#include "ath/net/layer_resolver_031c.h"

namespace ath::audio {

static constexpr const char* kBuild_027c = "41.30-beta";

// RegionTableFast: reflected CRC table for polynomial 0xCB1BB221.
static const uint32_t kRegionTableFast[256] = {
    0x00000000u, 0xE8ED17F2u, 0x47ED4BA7u, 0xAF005C55u, 0x8FDA974Eu, 0x673780BCu,
    0xC837DCE9u, 0x20DACB1Bu, 0x89824ADFu, 0x616F5D2Du, 0xCE6F0178u, 0x2682168Au,
    0x0658DD91u, 0xEEB5CA63u, 0x41B59636u, 0xA95881C4u, 0x8533F1FDu, 0x6DDEE60Fu,
    0xC2DEBA5Au, 0x2A33ADA8u, 0x0AE966B3u, 0xE2047141u, 0x4D042D14u, 0xA5E93AE6u,
    0x0CB1BB22u, 0xE45CACD0u, 0x4B5CF085u, 0xA3B1E777u, 0x836B2C6Cu, 0x6B863B9Eu,
    0xC48667CBu, 0x2C6B7039u, 0x9C5087B9u, 0x74BD904Bu, 0xDBBDCC1Eu, 0x3350DBECu,
    0x138A10F7u, 0xFB670705u, 0x54675B50u, 0xBC8A4CA2u, 0x15D2CD66u, 0xFD3FDA94u,
    0x523F86C1u, 0xBAD29133u, 0x9A085A28u, 0x72E54DDAu, 0xDDE5118Fu, 0x3508067Du,
    0x19637644u, 0xF18E61B6u, 0x5E8E3DE3u, 0xB6632A11u, 0x96B9E10Au, 0x7E54F6F8u,
    0xD154AAADu, 0x39B9BD5Fu, 0x90E13C9Bu, 0x780C2B69u, 0xD70C773Cu, 0x3FE160CEu,
    0x1F3BABD5u, 0xF7D6BC27u, 0x58D6E072u, 0xB03BF780u, 0xAE966B31u, 0x467B7CC3u,
    0xE97B2096u, 0x01963764u, 0x214CFC7Fu, 0xC9A1EB8Du, 0x66A1B7D8u, 0x8E4CA02Au,
    0x271421EEu, 0xCFF9361Cu, 0x60F96A49u, 0x88147DBBu, 0xA8CEB6A0u, 0x4023A152u,
    0xEF23FD07u, 0x07CEEAF5u, 0x2BA59ACCu, 0xC3488D3Eu, 0x6C48D16Bu, 0x84A5C699u,
    0xA47F0D82u, 0x4C921A70u, 0xE3924625u, 0x0B7F51D7u, 0xA227D013u, 0x4ACAC7E1u,
    0xE5CA9BB4u, 0x0D278C46u, 0x2DFD475Du, 0xC51050AFu, 0x6A100CFAu, 0x82FD1B08u,
    0x32C6EC88u, 0xDA2BFB7Au, 0x752BA72Fu, 0x9DC6B0DDu, 0xBD1C7BC6u, 0x55F16C34u,
    0xFAF13061u, 0x121C2793u, 0xBB44A657u, 0x53A9B1A5u, 0xFCA9EDF0u, 0x1444FA02u,
    0x349E3119u, 0xDC7326EBu, 0x73737ABEu, 0x9B9E6D4Cu, 0xB7F51D75u, 0x5F180A87u,
    0xF01856D2u, 0x18F54120u, 0x382F8A3Bu, 0xD0C29DC9u, 0x7FC2C19Cu, 0x972FD66Eu,
    0x3E7757AAu, 0xD69A4058u, 0x799A1C0Du, 0x91770BFFu, 0xB1ADC0E4u, 0x5940D716u,
    0xF6408B43u, 0x1EAD9CB1u, 0xCB1BB221u, 0x23F6A5D3u, 0x8CF6F986u, 0x641BEE74u,
    0x44C1256Fu, 0xAC2C329Du, 0x032C6EC8u, 0xEBC1793Au, 0x4299F8FEu, 0xAA74EF0Cu,
    0x0574B359u, 0xED99A4ABu, 0xCD436FB0u, 0x25AE7842u, 0x8AAE2417u, 0x624333E5u,
    0x4E2843DCu, 0xA6C5542Eu, 0x09C5087Bu, 0xE1281F89u, 0xC1F2D492u, 0x291FC360u,
    0x861F9F35u, 0x6EF288C7u, 0xC7AA0903u, 0x2F471EF1u, 0x804742A4u, 0x68AA5556u,
    0x48709E4Du, 0xA09D89BFu, 0x0F9DD5EAu, 0xE770C218u, 0x574B3598u, 0xBFA6226Au,
    0x10A67E3Fu, 0xF84B69CDu, 0xD891A2D6u, 0x307CB524u, 0x9F7CE971u, 0x7791FE83u,
    0xDEC97F47u, 0x362468B5u, 0x992434E0u, 0x71C92312u, 0x5113E809u, 0xB9FEFFFBu,
    0x16FEA3AEu, 0xFE13B45Cu, 0xD278C465u, 0x3A95D397u, 0x95958FC2u, 0x7D789830u,
    0x5DA2532Bu, 0xB54F44D9u, 0x1A4F188Cu, 0xF2A20F7Eu, 0x5BFA8EBAu, 0xB3179948u,
    0x1C17C51Du, 0xF4FAD2EFu, 0xD42019F4u, 0x3CCD0E06u, 0x93CD5253u, 0x7B2045A1u,
    0x658DD910u, 0x8D60CEE2u, 0x226092B7u, 0xCA8D8545u, 0xEA574E5Eu, 0x02BA59ACu,
    0xADBA05F9u, 0x4557120Bu, 0xEC0F93CFu, 0x04E2843Du, 0xABE2D868u, 0x430FCF9Au,
    0x63D50481u, 0x8B381373u, 0x24384F26u, 0xCCD558D4u, 0xE0BE28EDu, 0x08533F1Fu,
    0xA753634Au, 0x4FBE74B8u, 0x6F64BFA3u, 0x8789A851u, 0x2889F404u, 0xC064E3F6u,
    0x693C6232u, 0x81D175C0u, 0x2ED12995u, 0xC63C3E67u, 0xE6E6F57Cu, 0x0E0BE28Eu,
    0xA10BBEDBu, 0x49E6A929u, 0xF9DD5EA9u, 0x1130495Bu, 0xBE30150Eu, 0x56DD02FCu,
    0x7607C9E7u, 0x9EEADE15u, 0x31EA8240u, 0xD90795B2u, 0x705F1476u, 0x98B20384u,
    0x37B25FD1u, 0xDF5F4823u, 0xFF858338u, 0x176894CAu, 0xB868C89Fu, 0x5085DF6Du,
    0x7CEEAF54u, 0x9403B8A6u, 0x3B03E4F3u, 0xD3EEF301u, 0xF334381Au, 0x1BD92FE8u,
    0xB4D973BDu, 0x5C34644Fu, 0xF56CE58Bu, 0x1D81F279u, 0xB281AE2Cu, 0x5A6CB9DEu,
    0x7AB672C5u, 0x925B6537u, 0x3D5B3962u, 0xD5B62E90u,
};
inline uint32_t crcRegionTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotCacheOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class SlotCacheOrdered {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketTable: reflected CRC table for polynomial 0x2CC62103.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x3D1B0374u, 0x23BA44EFu, 0x1EA1479Bu, 0x1EF8CBD9u, 0x23E3C8ADu,
    0x3D428F36u, 0x00598C42u, 0x3DF197B2u, 0x00EA94C6u, 0x1E4BD35Du, 0x2350D029u,
    0x23095C6Bu, 0x1E125F1Fu, 0x00B31884u, 0x3DA81BF0u, 0x226F6D63u, 0x1F746E17u,
    0x01D5298Cu, 0x3CCE2AF8u, 0x3C97A6BAu, 0x018CA5CEu, 0x1F2DE255u, 0x2236E121u,
    0x1F9EFAD1u, 0x2285F9A5u, 0x3C24BE3Eu, 0x013FBD4Au, 0x01663108u, 0x3C7D327Cu,
    0x22DC75E7u, 0x1FC77693u, 0x1D5298C1u, 0x20499BB5u, 0x3EE8DC2Eu, 0x03F3DF5Au,
    0x03AA5318u, 0x3EB1506Cu, 0x201017F7u, 0x1D0B1483u, 0x20A30F73u, 0x1DB80C07u,
    0x03194B9Cu, 0x3E0248E8u, 0x3E5BC4AAu, 0x0340C7DEu, 0x1DE18045u, 0x20FA8331u,
    0x3F3DF5A2u, 0x0226F6D6u, 0x1C87B14Du, 0x219CB239u, 0x21C53E7Bu, 0x1CDE3D0Fu,
    0x027F7A94u, 0x3F6479E0u, 0x02CC6210u, 0x3FD76164u, 0x217626FFu, 0x1C6D258Bu,
    0x1C34A9C9u, 0x212FAABDu, 0x3F8EED26u, 0x0295EE52u, 0x3AA53182u, 0x07BE32F6u,
    0x191F756Du, 0x24047619u, 0x245DFA5Bu, 0x1946F92Fu, 0x07E7BEB4u, 0x3AFCBDC0u,
    0x0754A630u, 0x3A4FA544u, 0x24EEE2DFu, 0x19F5E1ABu, 0x19AC6DE9u, 0x24B76E9Du,
    0x3A162906u, 0x070D2A72u, 0x18CA5CE1u, 0x25D15F95u, 0x3B70180Eu, 0x066B1B7Au,
    0x06329738u, 0x3B29944Cu, 0x2588D3D7u, 0x1893D0A3u, 0x253BCB53u, 0x1820C827u,
    0x06818FBCu, 0x3B9A8CC8u, 0x3BC3008Au, 0x06D803FEu, 0x18794465u, 0x25624711u,
    0x27F7A943u, 0x1AECAA37u, 0x044DEDACu, 0x3956EED8u, 0x390F629Au, 0x041461EEu,
    0x1AB52675u, 0x27AE2501u, 0x1A063EF1u, 0x271D3D85u, 0x39BC7A1Eu, 0x04A7796Au,
    0x04FEF528u, 0x39E5F65Cu, 0x2744B1C7u, 0x1A5FB2B3u, 0x0598C420u, 0x3883C754u,
    0x262280CFu, 0x1B3983BBu, 0x1B600FF9u, 0x267B0C8Du, 0x38DA4B16u, 0x05C14862u,
    0x38695392u, 0x057250E6u, 0x1BD3177Du, 0x26C81409u, 0x2691984Bu, 0x1B8A9B3Fu,
    0x052BDCA4u, 0x3830DFD0u, 0x2CC62103u, 0x11DD2277u, 0x0F7C65ECu, 0x32676698u,
    0x323EEADAu, 0x0F25E9AEu, 0x1184AE35u, 0x2C9FAD41u, 0x1137B6B1u, 0x2C2CB5C5u,
    0x328DF25Eu, 0x0F96F12Au, 0x0FCF7D68u, 0x32D47E1Cu, 0x2C753987u, 0x116E3AF3u,
    0x0EA94C60u, 0x33B24F14u, 0x2D13088Fu, 0x10080BFBu, 0x105187B9u, 0x2D4A84CDu,
    0x33EBC356u, 0x0EF0C022u, 0x3358DBD2u, 0x0E43D8A6u, 0x10E29F3Du, 0x2DF99C49u,
    0x2DA0100Bu, 0x10BB137Fu, 0x0E1A54E4u, 0x33015790u, 0x3194B9C2u, 0x0C8FBAB6u,
    0x122EFD2Du, 0x2F35FE59u, 0x2F6C721Bu, 0x1277716Fu, 0x0CD636F4u, 0x31CD3580u,
    0x0C652E70u, 0x317E2D04u, 0x2FDF6A9Fu, 0x12C469EBu, 0x129DE5A9u, 0x2F86E6DDu,
    0x3127A146u, 0x0C3CA232u, 0x13FBD4A1u, 0x2EE0D7D5u, 0x3041904Eu, 0x0D5A933Au,
    0x0D031F78u, 0x30181C0Cu, 0x2EB95B97u, 0x13A258E3u, 0x2E0A4313u, 0x13114067u,
    0x0DB007FCu, 0x30AB0488u, 0x30F288CAu, 0x0DE98BBEu, 0x1348CC25u, 0x2E53CF51u,
    0x16631081u, 0x2B7813F5u, 0x35D9546Eu, 0x08C2571Au, 0x089BDB58u, 0x3580D82Cu,
    0x2B219FB7u, 0x163A9CC3u, 0x2B928733u, 0x16898447u, 0x0828C3DCu, 0x3533C0A8u,
    0x356A4CEAu, 0x08714F9Eu, 0x16D00805u, 0x2BCB0B71u, 0x340C7DE2u, 0x09177E96u,
    0x17B6390Du, 0x2AAD3A79u, 0x2AF4B63Bu, 0x17EFB54Fu, 0x094EF2D4u, 0x3455F1A0u,
    0x09FDEA50u, 0x34E6E924u, 0x2A47AEBFu, 0x175CADCBu, 0x17052189u, 0x2A1E22FDu,
    0x34BF6566u, 0x09A46612u, 0x0B318840u, 0x362A8B34u, 0x288BCCAFu, 0x1590CFDBu,
    0x15C94399u, 0x28D240EDu, 0x36730776u, 0x0B680402u, 0x36C01FF2u, 0x0BDB1C86u,
    0x157A5B1Du, 0x28615869u, 0x2838D42Bu, 0x1523D75Fu, 0x0B8290C4u, 0x369993B0u,
    0x295EE523u, 0x1445E657u, 0x0AE4A1CCu, 0x37FFA2B8u, 0x37A62EFAu, 0x0ABD2D8Eu,
    0x141C6A15u, 0x29076961u, 0x14AF7291u, 0x29B471E5u, 0x3715367Eu, 0x0A0E350Au,
    0x0A57B948u, 0x374CBA3Cu, 0x29EDFDA7u, 0x14F6FED3u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceMixerEx: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerEx {
public:
    void add(const VoiceFenceMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerEx> voices_;
};

// SpanTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class SpanTracker {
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
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

// FenceTableMt: reflected CRC table for polynomial 0xC33DB985.
static const uint32_t kFenceTableMt[256] = {
    0x00000000u, 0xDFC96EECu, 0x39E9AED3u, 0xE620C03Fu, 0x73D35DA6u, 0xAC1A334Au,
    0x4A3AF375u, 0x95F39D99u, 0xE7A6BB4Cu, 0x386FD5A0u, 0xDE4F159Fu, 0x01867B73u,
    0x9475E6EAu, 0x4BBC8806u, 0xAD9C4839u, 0x725526D5u, 0x49360593u, 0x96FF6B7Fu,
    0x70DFAB40u, 0xAF16C5ACu, 0x3AE55835u, 0xE52C36D9u, 0x030CF6E6u, 0xDCC5980Au,
    0xAE90BEDFu, 0x7159D033u, 0x9779100Cu, 0x48B07EE0u, 0xDD43E379u, 0x028A8D95u,
    0xE4AA4DAAu, 0x3B632346u, 0x926C0B26u, 0x4DA565CAu, 0xAB85A5F5u, 0x744CCB19u,
    0xE1BF5680u, 0x3E76386Cu, 0xD856F853u, 0x079F96BFu, 0x75CAB06Au, 0xAA03DE86u,
    0x4C231EB9u, 0x93EA7055u, 0x0619EDCCu, 0xD9D08320u, 0x3FF0431Fu, 0xE0392DF3u,
    0xDB5A0EB5u, 0x04936059u, 0xE2B3A066u, 0x3D7ACE8Au, 0xA8895313u, 0x77403DFFu,
    0x9160FDC0u, 0x4EA9932Cu, 0x3CFCB5F9u, 0xE335DB15u, 0x05151B2Au, 0xDADC75C6u,
    0x4F2FE85Fu, 0x90E686B3u, 0x76C6468Cu, 0xA90F2860u, 0xA2A36547u, 0x7D6A0BABu,
    0x9B4ACB94u, 0x4483A578u, 0xD17038E1u, 0x0EB9560Du, 0xE8999632u, 0x3750F8DEu,
    0x4505DE0Bu, 0x9ACCB0E7u, 0x7CEC70D8u, 0xA3251E34u, 0x36D683ADu, 0xE91FED41u,
    0x0F3F2D7Eu, 0xD0F64392u, 0xEB9560D4u, 0x345C0E38u, 0xD27CCE07u, 0x0DB5A0EBu,
    0x98463D72u, 0x478F539Eu, 0xA1AF93A1u, 0x7E66FD4Du, 0x0C33DB98u, 0xD3FAB574u,
    0x35DA754Bu, 0xEA131BA7u, 0x7FE0863Eu, 0xA029E8D2u, 0x460928EDu, 0x99C04601u,
    0x30CF6E61u, 0xEF06008Du, 0x0926C0B2u, 0xD6EFAE5Eu, 0x431C33C7u, 0x9CD55D2Bu,
    0x7AF59D14u, 0xA53CF3F8u, 0xD769D52Du, 0x08A0BBC1u, 0xEE807BFEu, 0x31491512u,
    0xA4BA888Bu, 0x7B73E667u, 0x9D532658u, 0x429A48B4u, 0x79F96BF2u, 0xA630051Eu,
    0x4010C521u, 0x9FD9ABCDu, 0x0A2A3654u, 0xD5E358B8u, 0x33C39887u, 0xEC0AF66Bu,
    0x9E5FD0BEu, 0x4196BE52u, 0xA7B67E6Du, 0x787F1081u, 0xED8C8D18u, 0x3245E3F4u,
    0xD46523CBu, 0x0BAC4D27u, 0xC33DB985u, 0x1CF4D769u, 0xFAD41756u, 0x251D79BAu,
    0xB0EEE423u, 0x6F278ACFu, 0x89074AF0u, 0x56CE241Cu, 0x249B02C9u, 0xFB526C25u,
    0x1D72AC1Au, 0xC2BBC2F6u, 0x57485F6Fu, 0x88813183u, 0x6EA1F1BCu, 0xB1689F50u,
    0x8A0BBC16u, 0x55C2D2FAu, 0xB3E212C5u, 0x6C2B7C29u, 0xF9D8E1B0u, 0x26118F5Cu,
    0xC0314F63u, 0x1FF8218Fu, 0x6DAD075Au, 0xB26469B6u, 0x5444A989u, 0x8B8DC765u,
    0x1E7E5AFCu, 0xC1B73410u, 0x2797F42Fu, 0xF85E9AC3u, 0x5151B2A3u, 0x8E98DC4Fu,
    0x68B81C70u, 0xB771729Cu, 0x2282EF05u, 0xFD4B81E9u, 0x1B6B41D6u, 0xC4A22F3Au,
    0xB6F709EFu, 0x693E6703u, 0x8F1EA73Cu, 0x50D7C9D0u, 0xC5245449u, 0x1AED3AA5u,
    0xFCCDFA9Au, 0x23049476u, 0x1867B730u, 0xC7AED9DCu, 0x218E19E3u, 0xFE47770Fu,
    0x6BB4EA96u, 0xB47D847Au, 0x525D4445u, 0x8D942AA9u, 0xFFC10C7Cu, 0x20086290u,
    0xC628A2AFu, 0x19E1CC43u, 0x8C1251DAu, 0x53DB3F36u, 0xB5FBFF09u, 0x6A3291E5u,
    0x619EDCC2u, 0xBE57B22Eu, 0x58777211u, 0x87BE1CFDu, 0x124D8164u, 0xCD84EF88u,
    0x2BA42FB7u, 0xF46D415Bu, 0x8638678Eu, 0x59F10962u, 0xBFD1C95Du, 0x6018A7B1u,
    0xF5EB3A28u, 0x2A2254C4u, 0xCC0294FBu, 0x13CBFA17u, 0x28A8D951u, 0xF761B7BDu,
    0x11417782u, 0xCE88196Eu, 0x5B7B84F7u, 0x84B2EA1Bu, 0x62922A24u, 0xBD5B44C8u,
    0xCF0E621Du, 0x10C70CF1u, 0xF6E7CCCEu, 0x292EA222u, 0xBCDD3FBBu, 0x63145157u,
    0x85349168u, 0x5AFDFF84u, 0xF3F2D7E4u, 0x2C3BB908u, 0xCA1B7937u, 0x15D217DBu,
    0x80218A42u, 0x5FE8E4AEu, 0xB9C82491u, 0x66014A7Du, 0x14546CA8u, 0xCB9D0244u,
    0x2DBDC27Bu, 0xF274AC97u, 0x6787310Eu, 0xB84E5FE2u, 0x5E6E9FDDu, 0x81A7F131u,
    0xBAC4D277u, 0x650DBC9Bu, 0x832D7CA4u, 0x5CE41248u, 0xC9178FD1u, 0x16DEE13Du,
    0xF0FE2102u, 0x2F374FEEu, 0x5D62693Bu, 0x82AB07D7u, 0x648BC7E8u, 0xBB42A904u,
    0x2EB1349Du, 0xF1785A71u, 0x17589A4Eu, 0xC891F4A2u,
};
inline uint32_t crcFenceTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeTableLinear: reflected CRC table for polynomial 0x954BA4A3.
static const uint32_t kProbeTableLinear[256] = {
    0x00000000u, 0x8DC9D3A6u, 0x3104EE0Bu, 0xBCCD3DADu, 0x6209DC16u, 0xEFC00FB0u,
    0x530D321Du, 0xDEC4E1BBu, 0xC413B82Cu, 0x49DA6B8Au, 0xF5175627u, 0x78DE8581u,
    0xA61A643Au, 0x2BD3B79Cu, 0x971E8A31u, 0x1AD75997u, 0xA2B0391Fu, 0x2F79EAB9u,
    0x93B4D714u, 0x1E7D04B2u, 0xC0B9E509u, 0x4D7036AFu, 0xF1BD0B02u, 0x7C74D8A4u,
    0x66A38133u, 0xEB6A5295u, 0x57A76F38u, 0xDA6EBC9Eu, 0x04AA5D25u, 0x89638E83u,
    0x35AEB32Eu, 0xB8676088u, 0x6FF73B79u, 0xE23EE8DFu, 0x5EF3D572u, 0xD33A06D4u,
    0x0DFEE76Fu, 0x803734C9u, 0x3CFA0964u, 0xB133DAC2u, 0xABE48355u, 0x262D50F3u,
    0x9AE06D5Eu, 0x1729BEF8u, 0xC9ED5F43u, 0x44248CE5u, 0xF8E9B148u, 0x752062EEu,
    0xCD470266u, 0x408ED1C0u, 0xFC43EC6Du, 0x718A3FCBu, 0xAF4EDE70u, 0x22870DD6u,
    0x9E4A307Bu, 0x1383E3DDu, 0x0954BA4Au, 0x849D69ECu, 0x38505441u, 0xB59987E7u,
    0x6B5D665Cu, 0xE694B5FAu, 0x5A598857u, 0xD7905BF1u, 0xDFEE76F2u, 0x5227A554u,
    0xEEEA98F9u, 0x63234B5Fu, 0xBDE7AAE4u, 0x302E7942u, 0x8CE344EFu, 0x012A9749u,
    0x1BFDCEDEu, 0x96341D78u, 0x2AF920D5u, 0xA730F373u, 0x79F412C8u, 0xF43DC16Eu,
    0x48F0FCC3u, 0xC5392F65u, 0x7D5E4FEDu, 0xF0979C4Bu, 0x4C5AA1E6u, 0xC1937240u,
    0x1F5793FBu, 0x929E405Du, 0x2E537DF0u, 0xA39AAE56u, 0xB94DF7C1u, 0x34842467u,
    0x884919CAu, 0x0580CA6Cu, 0xDB442BD7u, 0x568DF871u, 0xEA40C5DCu, 0x6789167Au,
    0xB0194D8Bu, 0x3DD09E2Du, 0x811DA380u, 0x0CD47026u, 0xD210919Du, 0x5FD9423Bu,
    0xE3147F96u, 0x6EDDAC30u, 0x740AF5A7u, 0xF9C32601u, 0x450E1BACu, 0xC8C7C80Au,
    0x160329B1u, 0x9BCAFA17u, 0x2707C7BAu, 0xAACE141Cu, 0x12A97494u, 0x9F60A732u,
    0x23AD9A9Fu, 0xAE644939u, 0x70A0A882u, 0xFD697B24u, 0x41A44689u, 0xCC6D952Fu,
    0xD6BACCB8u, 0x5B731F1Eu, 0xE7BE22B3u, 0x6A77F115u, 0xB4B310AEu, 0x397AC308u,
    0x85B7FEA5u, 0x087E2D03u, 0x954BA4A3u, 0x18827705u, 0xA44F4AA8u, 0x2986990Eu,
    0xF74278B5u, 0x7A8BAB13u, 0xC64696BEu, 0x4B8F4518u, 0x51581C8Fu, 0xDC91CF29u,
    0x605CF284u, 0xED952122u, 0x3351C099u, 0xBE98133Fu, 0x02552E92u, 0x8F9CFD34u,
    0x37FB9DBCu, 0xBA324E1Au, 0x06FF73B7u, 0x8B36A011u, 0x55F241AAu, 0xD83B920Cu,
    0x64F6AFA1u, 0xE93F7C07u, 0xF3E82590u, 0x7E21F636u, 0xC2ECCB9Bu, 0x4F25183Du,
    0x91E1F986u, 0x1C282A20u, 0xA0E5178Du, 0x2D2CC42Bu, 0xFABC9FDAu, 0x77754C7Cu,
    0xCBB871D1u, 0x4671A277u, 0x98B543CCu, 0x157C906Au, 0xA9B1ADC7u, 0x24787E61u,
    0x3EAF27F6u, 0xB366F450u, 0x0FABC9FDu, 0x82621A5Bu, 0x5CA6FBE0u, 0xD16F2846u,
    0x6DA215EBu, 0xE06BC64Du, 0x580CA6C5u, 0xD5C57563u, 0x690848CEu, 0xE4C19B68u,
    0x3A057AD3u, 0xB7CCA975u, 0x0B0194D8u, 0x86C8477Eu, 0x9C1F1EE9u, 0x11D6CD4Fu,
    0xAD1BF0E2u, 0x20D22344u, 0xFE16C2FFu, 0x73DF1159u, 0xCF122CF4u, 0x42DBFF52u,
    0x4AA5D251u, 0xC76C01F7u, 0x7BA13C5Au, 0xF668EFFCu, 0x28AC0E47u, 0xA565DDE1u,
    0x19A8E04Cu, 0x946133EAu, 0x8EB66A7Du, 0x037FB9DBu, 0xBFB28476u, 0x327B57D0u,
    0xECBFB66Bu, 0x617665CDu, 0xDDBB5860u, 0x50728BC6u, 0xE815EB4Eu, 0x65DC38E8u,
    0xD9110545u, 0x54D8D6E3u, 0x8A1C3758u, 0x07D5E4FEu, 0xBB18D953u, 0x36D10AF5u,
    0x2C065362u, 0xA1CF80C4u, 0x1D02BD69u, 0x90CB6ECFu, 0x4E0F8F74u, 0xC3C65CD2u,
    0x7F0B617Fu, 0xF2C2B2D9u, 0x2552E928u, 0xA89B3A8Eu, 0x14560723u, 0x999FD485u,
    0x475B353Eu, 0xCA92E698u, 0x765FDB35u, 0xFB960893u, 0xE1415104u, 0x6C8882A2u,
    0xD045BF0Fu, 0x5D8C6CA9u, 0x83488D12u, 0x0E815EB4u, 0xB24C6319u, 0x3F85B0BFu,
    0x87E2D037u, 0x0A2B0391u, 0xB6E63E3Cu, 0x3B2FED9Au, 0xE5EB0C21u, 0x6822DF87u,
    0xD4EFE22Au, 0x5926318Cu, 0x43F1681Bu, 0xCE38BBBDu, 0x72F58610u, 0xFF3C55B6u,
    0x21F8B40Du, 0xAC3167ABu, 0x10FC5A06u, 0x9D3589A0u,
};
inline uint32_t crcProbeTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenMap {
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

// LayerHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class LayerHeap {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketTable: reflected CRC table for polynomial 0x5CE0D0A3.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x5378855Eu, 0x1F30ABFBu, 0x4C482EA5u, 0x3E6157F6u, 0x6D19D2A8u,
    0x2151FC0Du, 0x72297953u, 0x7CC2AFECu, 0x2FBA2AB2u, 0x63F20417u, 0x308A8149u,
    0x42A3F81Au, 0x11DB7D44u, 0x5D9353E1u, 0x0EEBD6BFu, 0x4044FE9Fu, 0x133C7BC1u,
    0x5F745564u, 0x0C0CD03Au, 0x7E25A969u, 0x2D5D2C37u, 0x61150292u, 0x326D87CCu,
    0x3C865173u, 0x6FFED42Du, 0x23B6FA88u, 0x70CE7FD6u, 0x02E70685u, 0x519F83DBu,
    0x1DD7AD7Eu, 0x4EAF2820u, 0x39485C79u, 0x6A30D927u, 0x2678F782u, 0x750072DCu,
    0x07290B8Fu, 0x54518ED1u, 0x1819A074u, 0x4B61252Au, 0x458AF395u, 0x16F276CBu,
    0x5ABA586Eu, 0x09C2DD30u, 0x7BEBA463u, 0x2893213Du, 0x64DB0F98u, 0x37A38AC6u,
    0x790CA2E6u, 0x2A7427B8u, 0x663C091Du, 0x35448C43u, 0x476DF510u, 0x1415704Eu,
    0x585D5EEBu, 0x0B25DBB5u, 0x05CE0D0Au, 0x56B68854u, 0x1AFEA6F1u, 0x498623AFu,
    0x3BAF5AFCu, 0x68D7DFA2u, 0x249FF107u, 0x77E77459u, 0x7290B8F2u, 0x21E83DACu,
    0x6DA01309u, 0x3ED89657u, 0x4CF1EF04u, 0x1F896A5Au, 0x53C144FFu, 0x00B9C1A1u,
    0x0E52171Eu, 0x5D2A9240u, 0x1162BCE5u, 0x421A39BBu, 0x303340E8u, 0x634BC5B6u,
    0x2F03EB13u, 0x7C7B6E4Du, 0x32D4466Du, 0x61ACC333u, 0x2DE4ED96u, 0x7E9C68C8u,
    0x0CB5119Bu, 0x5FCD94C5u, 0x1385BA60u, 0x40FD3F3Eu, 0x4E16E981u, 0x1D6E6CDFu,
    0x5126427Au, 0x025EC724u, 0x7077BE77u, 0x230F3B29u, 0x6F47158Cu, 0x3C3F90D2u,
    0x4BD8E48Bu, 0x18A061D5u, 0x54E84F70u, 0x0790CA2Eu, 0x75B9B37Du, 0x26C13623u,
    0x6A891886u, 0x39F19DD8u, 0x371A4B67u, 0x6462CE39u, 0x282AE09Cu, 0x7B5265C2u,
    0x097B1C91u, 0x5A0399CFu, 0x164BB76Au, 0x45333234u, 0x0B9C1A14u, 0x58E49F4Au,
    0x14ACB1EFu, 0x47D434B1u, 0x35FD4DE2u, 0x6685C8BCu, 0x2ACDE619u, 0x79B56347u,
    0x775EB5F8u, 0x242630A6u, 0x686E1E03u, 0x3B169B5Du, 0x493FE20Eu, 0x1A476750u,
    0x560F49F5u, 0x0577CCABu, 0x5CE0D0A3u, 0x0F9855FDu, 0x43D07B58u, 0x10A8FE06u,
    0x62818755u, 0x31F9020Bu, 0x7DB12CAEu, 0x2EC9A9F0u, 0x20227F4Fu, 0x735AFA11u,
    0x3F12D4B4u, 0x6C6A51EAu, 0x1E4328B9u, 0x4D3BADE7u, 0x01738342u, 0x520B061Cu,
    0x1CA42E3Cu, 0x4FDCAB62u, 0x039485C7u, 0x50EC0099u, 0x22C579CAu, 0x71BDFC94u,
    0x3DF5D231u, 0x6E8D576Fu, 0x606681D0u, 0x331E048Eu, 0x7F562A2Bu, 0x2C2EAF75u,
    0x5E07D626u, 0x0D7F5378u, 0x41377DDDu, 0x124FF883u, 0x65A88CDAu, 0x36D00984u,
    0x7A982721u, 0x29E0A27Fu, 0x5BC9DB2Cu, 0x08B15E72u, 0x44F970D7u, 0x1781F589u,
    0x196A2336u, 0x4A12A668u, 0x065A88CDu, 0x55220D93u, 0x270B74C0u, 0x7473F19Eu,
    0x383BDF3Bu, 0x6B435A65u, 0x25EC7245u, 0x7694F71Bu, 0x3ADCD9BEu, 0x69A45CE0u,
    0x1B8D25B3u, 0x48F5A0EDu, 0x04BD8E48u, 0x57C50B16u, 0x592EDDA9u, 0x0A5658F7u,
    0x461E7652u, 0x1566F30Cu, 0x674F8A5Fu, 0x34370F01u, 0x787F21A4u, 0x2B07A4FAu,
    0x2E706851u, 0x7D08ED0Fu, 0x3140C3AAu, 0x623846F4u, 0x10113FA7u, 0x4369BAF9u,
    0x0F21945Cu, 0x5C591102u, 0x52B2C7BDu, 0x01CA42E3u, 0x4D826C46u, 0x1EFAE918u,
    0x6CD3904Bu, 0x3FAB1515u, 0x73E33BB0u, 0x209BBEEEu, 0x6E3496CEu, 0x3D4C1390u,
    0x71043D35u, 0x227CB86Bu, 0x5055C138u, 0x032D4466u, 0x4F656AC3u, 0x1C1DEF9Du,
    0x12F63922u, 0x418EBC7Cu, 0x0DC692D9u, 0x5EBE1787u, 0x2C976ED4u, 0x7FEFEB8Au,
    0x33A7C52Fu, 0x60DF4071u, 0x17383428u, 0x4440B176u, 0x08089FD3u, 0x5B701A8Du,
    0x295963DEu, 0x7A21E680u, 0x3669C825u, 0x65114D7Bu, 0x6BFA9BC4u, 0x38821E9Au,
    0x74CA303Fu, 0x27B2B561u, 0x559BCC32u, 0x06E3496Cu, 0x4AAB67C9u, 0x19D3E297u,
    0x577CCAB7u, 0x04044FE9u, 0x484C614Cu, 0x1B34E412u, 0x691D9D41u, 0x3A65181Fu,
    0x762D36BAu, 0x2555B3E4u, 0x2BBE655Bu, 0x78C6E005u, 0x348ECEA0u, 0x67F64BFEu,
    0x15DF32ADu, 0x46A7B7F3u, 0x0AEF9956u, 0x59971C08u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
