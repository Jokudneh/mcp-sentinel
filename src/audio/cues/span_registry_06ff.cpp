// src/audio/cues/span_registry_06ff.cpp
// ath engine 41.30-beta -- audio/cues
#include <cstring>
#include <thread>
#include <new>
#include <functional>
#include <string>
#include <condition_variable>
#include <cmath>
#include <memory>

namespace ath::audio {

static constexpr const char* kBuild_06ff = "41.30-beta";

// AnchorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixer {
public:
    void add(const VoiceAnchorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixer> voices_;
};

// PixelTableLite: reflected CRC table for polynomial 0x211F4D55.
static const uint32_t kPixelTableLite[256] = {
    0x00000000u, 0x2CB5CE6Fu, 0x1B550675u, 0x37E0C81Au, 0x36AA0CEAu, 0x1A1FC285u,
    0x2DFF0A9Fu, 0x014AC4F0u, 0x2F6A837Fu, 0x03DF4D10u, 0x343F850Au, 0x188A4B65u,
    0x19C08F95u, 0x357541FAu, 0x029589E0u, 0x2E20478Fu, 0x1CEB9C55u, 0x305E523Au,
    0x07BE9A20u, 0x2B0B544Fu, 0x2A4190BFu, 0x06F45ED0u, 0x311496CAu, 0x1DA158A5u,
    0x33811F2Au, 0x1F34D145u, 0x28D4195Fu, 0x0461D730u, 0x052B13C0u, 0x299EDDAFu,
    0x1E7E15B5u, 0x32CBDBDAu, 0x39D738AAu, 0x1562F6C5u, 0x22823EDFu, 0x0E37F0B0u,
    0x0F7D3440u, 0x23C8FA2Fu, 0x14283235u, 0x389DFC5Au, 0x16BDBBD5u, 0x3A0875BAu,
    0x0DE8BDA0u, 0x215D73CFu, 0x2017B73Fu, 0x0CA27950u, 0x3B42B14Au, 0x17F77F25u,
    0x253CA4FFu, 0x09896A90u, 0x3E69A28Au, 0x12DC6CE5u, 0x1396A815u, 0x3F23667Au,
    0x08C3AE60u, 0x2476600Fu, 0x0A562780u, 0x26E3E9EFu, 0x110321F5u, 0x3DB6EF9Au,
    0x3CFC2B6Au, 0x1049E505u, 0x27A92D1Fu, 0x0B1CE370u, 0x3190EBFFu, 0x1D252590u,
    0x2AC5ED8Au, 0x067023E5u, 0x073AE715u, 0x2B8F297Au, 0x1C6FE160u, 0x30DA2F0Fu,
    0x1EFA6880u, 0x324FA6EFu, 0x05AF6EF5u, 0x291AA09Au, 0x2850646Au, 0x04E5AA05u,
    0x3305621Fu, 0x1FB0AC70u, 0x2D7B77AAu, 0x01CEB9C5u, 0x362E71DFu, 0x1A9BBFB0u,
    0x1BD17B40u, 0x3764B52Fu, 0x00847D35u, 0x2C31B35Au, 0x0211F4D5u, 0x2EA43ABAu,
    0x1944F2A0u, 0x35F13CCFu, 0x34BBF83Fu, 0x180E3650u, 0x2FEEFE4Au, 0x035B3025u,
    0x0847D355u, 0x24F21D3Au, 0x1312D520u, 0x3FA71B4Fu, 0x3EEDDFBFu, 0x125811D0u,
    0x25B8D9CAu, 0x090D17A5u, 0x272D502Au, 0x0B989E45u, 0x3C78565Fu, 0x10CD9830u,
    0x11875CC0u, 0x3D3292AFu, 0x0AD25AB5u, 0x266794DAu, 0x14AC4F00u, 0x3819816Fu,
    0x0FF94975u, 0x234C871Au, 0x220643EAu, 0x0EB38D85u, 0x3953459Fu, 0x15E68BF0u,
    0x3BC6CC7Fu, 0x17730210u, 0x2093CA0Au, 0x0C260465u, 0x0D6CC095u, 0x21D90EFAu,
    0x1639C6E0u, 0x3A8C088Fu, 0x211F4D55u, 0x0DAA833Au, 0x3A4A4B20u, 0x16FF854Fu,
    0x17B541BFu, 0x3B008FD0u, 0x0CE047CAu, 0x205589A5u, 0x0E75CE2Au, 0x22C00045u,
    0x1520C85Fu, 0x39950630u, 0x38DFC2C0u, 0x146A0CAFu, 0x238AC4B5u, 0x0F3F0ADAu,
    0x3DF4D100u, 0x11411F6Fu, 0x26A1D775u, 0x0A14191Au, 0x0B5EDDEAu, 0x27EB1385u,
    0x100BDB9Fu, 0x3CBE15F0u, 0x129E527Fu, 0x3E2B9C10u, 0x09CB540Au, 0x257E9A65u,
    0x24345E95u, 0x088190FAu, 0x3F6158E0u, 0x13D4968Fu, 0x18C875FFu, 0x347DBB90u,
    0x039D738Au, 0x2F28BDE5u, 0x2E627915u, 0x02D7B77Au, 0x35377F60u, 0x1982B10Fu,
    0x37A2F680u, 0x1B1738EFu, 0x2CF7F0F5u, 0x00423E9Au, 0x0108FA6Au, 0x2DBD3405u,
    0x1A5DFC1Fu, 0x36E83270u, 0x0423E9AAu, 0x289627C5u, 0x1F76EFDFu, 0x33C321B0u,
    0x3289E540u, 0x1E3C2B2Fu, 0x29DCE335u, 0x05692D5Au, 0x2B496AD5u, 0x07FCA4BAu,
    0x301C6CA0u, 0x1CA9A2CFu, 0x1DE3663Fu, 0x3156A850u, 0x06B6604Au, 0x2A03AE25u,
    0x108FA6AAu, 0x3C3A68C5u, 0x0BDAA0DFu, 0x276F6EB0u, 0x2625AA40u, 0x0A90642Fu,
    0x3D70AC35u, 0x11C5625Au, 0x3FE525D5u, 0x1350EBBAu, 0x24B023A0u, 0x0805EDCFu,
    0x094F293Fu, 0x25FAE750u, 0x121A2F4Au, 0x3EAFE125u, 0x0C643AFFu, 0x20D1F490u,
    0x17313C8Au, 0x3B84F2E5u, 0x3ACE3615u, 0x167BF87Au, 0x219B3060u, 0x0D2EFE0Fu,
    0x230EB980u, 0x0FBB77EFu, 0x385BBFF5u, 0x14EE719Au, 0x15A4B56Au, 0x39117B05u,
    0x0EF1B31Fu, 0x22447D70u, 0x29589E00u, 0x05ED506Fu, 0x320D9875u, 0x1EB8561Au,
    0x1FF292EAu, 0x33475C85u, 0x04A7949Fu, 0x28125AF0u, 0x06321D7Fu, 0x2A87D310u,
    0x1D671B0Au, 0x31D2D565u, 0x30981195u, 0x1C2DDFFAu, 0x2BCD17E0u, 0x0778D98Fu,
    0x35B30255u, 0x1906CC3Au, 0x2EE60420u, 0x0253CA4Fu, 0x03190EBFu, 0x2FACC0D0u,
    0x184C08CAu, 0x34F9C6A5u, 0x1AD9812Au, 0x366C4F45u, 0x018C875Fu, 0x2D394930u,
    0x2C738DC0u, 0x00C643AFu, 0x37268BB5u, 0x1B9345DAu,
};
inline uint32_t crcPixelTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputAllocatorPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputAllocatorPacked {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FrameTableOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FrameTableOrdered {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FrameRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FrameRing {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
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

// ContactTable: reflected CRC table for polynomial 0x3F5847C7.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x37E68F5Eu, 0x117D9133u, 0x269B1E6Du, 0x22FB2266u, 0x151DAD38u,
    0x3386B355u, 0x04603C0Bu, 0x3B46CB43u, 0x0CA0441Du, 0x2A3B5A70u, 0x1DDDD52Eu,
    0x19BDE925u, 0x2E5B667Bu, 0x08C07816u, 0x3F26F748u, 0x083D1909u, 0x3FDB9657u,
    0x1940883Au, 0x2EA60764u, 0x2AC63B6Fu, 0x1D20B431u, 0x3BBBAA5Cu, 0x0C5D2502u,
    0x337BD24Au, 0x049D5D14u, 0x22064379u, 0x15E0CC27u, 0x1180F02Cu, 0x26667F72u,
    0x00FD611Fu, 0x371BEE41u, 0x107A3212u, 0x279CBD4Cu, 0x0107A321u, 0x36E12C7Fu,
    0x32811074u, 0x05679F2Au, 0x23FC8147u, 0x141A0E19u, 0x2B3CF951u, 0x1CDA760Fu,
    0x3A416862u, 0x0DA7E73Cu, 0x09C7DB37u, 0x3E215469u, 0x18BA4A04u, 0x2F5CC55Au,
    0x18472B1Bu, 0x2FA1A445u, 0x093ABA28u, 0x3EDC3576u, 0x3ABC097Du, 0x0D5A8623u,
    0x2BC1984Eu, 0x1C271710u, 0x2301E058u, 0x14E76F06u, 0x327C716Bu, 0x059AFE35u,
    0x01FAC23Eu, 0x361C4D60u, 0x1087530Du, 0x2761DC53u, 0x20F46424u, 0x1712EB7Au,
    0x3189F517u, 0x066F7A49u, 0x020F4642u, 0x35E9C91Cu, 0x1372D771u, 0x2494582Fu,
    0x1BB2AF67u, 0x2C542039u, 0x0ACF3E54u, 0x3D29B10Au, 0x39498D01u, 0x0EAF025Fu,
    0x28341C32u, 0x1FD2936Cu, 0x28C97D2Du, 0x1F2FF273u, 0x39B4EC1Eu, 0x0E526340u,
    0x0A325F4Bu, 0x3DD4D015u, 0x1B4FCE78u, 0x2CA94126u, 0x138FB66Eu, 0x24693930u,
    0x02F2275Du, 0x3514A803u, 0x31749408u, 0x06921B56u, 0x2009053Bu, 0x17EF8A65u,
    0x308E5636u, 0x0768D968u, 0x21F3C705u, 0x1615485Bu, 0x12757450u, 0x2593FB0Eu,
    0x0308E563u, 0x34EE6A3Du, 0x0BC89D75u, 0x3C2E122Bu, 0x1AB50C46u, 0x2D538318u,
    0x2933BF13u, 0x1ED5304Du, 0x384E2E20u, 0x0FA8A17Eu, 0x38B34F3Fu, 0x0F55C061u,
    0x29CEDE0Cu, 0x1E285152u, 0x1A486D59u, 0x2DAEE207u, 0x0B35FC6Au, 0x3CD37334u,
    0x03F5847Cu, 0x34130B22u, 0x1288154Fu, 0x256E9A11u, 0x210EA61Au, 0x16E82944u,
    0x30733729u, 0x0795B877u, 0x3F5847C7u, 0x08BEC899u, 0x2E25D6F4u, 0x19C359AAu,
    0x1DA365A1u, 0x2A45EAFFu, 0x0CDEF492u, 0x3B387BCCu, 0x041E8C84u, 0x33F803DAu,
    0x15631DB7u, 0x228592E9u, 0x26E5AEE2u, 0x110321BCu, 0x37983FD1u, 0x007EB08Fu,
    0x37655ECEu, 0x0083D190u, 0x2618CFFDu, 0x11FE40A3u, 0x159E7CA8u, 0x2278F3F6u,
    0x04E3ED9Bu, 0x330562C5u, 0x0C23958Du, 0x3BC51AD3u, 0x1D5E04BEu, 0x2AB88BE0u,
    0x2ED8B7EBu, 0x193E38B5u, 0x3FA526D8u, 0x0843A986u, 0x2F2275D5u, 0x18C4FA8Bu,
    0x3E5FE4E6u, 0x09B96BB8u, 0x0DD957B3u, 0x3A3FD8EDu, 0x1CA4C680u, 0x2B4249DEu,
    0x1464BE96u, 0x238231C8u, 0x05192FA5u, 0x32FFA0FBu, 0x369F9CF0u, 0x017913AEu,
    0x27E20DC3u, 0x1004829Du, 0x271F6CDCu, 0x10F9E382u, 0x3662FDEFu, 0x018472B1u,
    0x05E44EBAu, 0x3202C1E4u, 0x1499DF89u, 0x237F50D7u, 0x1C59A79Fu, 0x2BBF28C1u,
    0x0D2436ACu, 0x3AC2B9F2u, 0x3EA285F9u, 0x09440AA7u, 0x2FDF14CAu, 0x18399B94u,
    0x1FAC23E3u, 0x284AACBDu, 0x0ED1B2D0u, 0x39373D8Eu, 0x3D570185u, 0x0AB18EDBu,
    0x2C2A90B6u, 0x1BCC1FE8u, 0x24EAE8A0u, 0x130C67FEu, 0x35977993u, 0x0271F6CDu,
    0x0611CAC6u, 0x31F74598u, 0x176C5BF5u, 0x208AD4ABu, 0x17913AEAu, 0x2077B5B4u,
    0x06ECABD9u, 0x310A2487u, 0x356A188Cu, 0x028C97D2u, 0x241789BFu, 0x13F106E1u,
    0x2CD7F1A9u, 0x1B317EF7u, 0x3DAA609Au, 0x0A4CEFC4u, 0x0E2CD3CFu, 0x39CA5C91u,
    0x1F5142FCu, 0x28B7CDA2u, 0x0FD611F1u, 0x38309EAFu, 0x1EAB80C2u, 0x294D0F9Cu,
    0x2D2D3397u, 0x1ACBBCC9u, 0x3C50A2A4u, 0x0BB62DFAu, 0x3490DAB2u, 0x037655ECu,
    0x25ED4B81u, 0x120BC4DFu, 0x166BF8D4u, 0x218D778Au, 0x071669E7u, 0x30F0E6B9u,
    0x07EB08F8u, 0x300D87A6u, 0x169699CBu, 0x21701695u, 0x25102A9Eu, 0x12F6A5C0u,
    0x346DBBADu, 0x038B34F3u, 0x3CADC3BBu, 0x0B4B4CE5u, 0x2DD05288u, 0x1A36DDD6u,
    0x1E56E1DDu, 0x29B06E83u, 0x0F2B70EEu, 0x38CDFFB0u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceSocketMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SocketMixerShared {
public:
    void add(const VoiceSocketMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSocketMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceSocketMixerShared> voices_;
};

enum class CursorStatePacked : uint16_t {
    Streaming = 0,
    Locked = 1,
    Active = 2,
    Lost = 3,
    Sequenced = 4,
    Faded = 20,
    Acked = 12,
    Authoritative = 7,
    Staged = 32,
    Closed = 9,
    Resident = 10,
    Static = 11,
    Ducked = 48,
    OneShot = 13,
    Interpolated = 14,
    Culled = 60,
    Awake = 64,
    None = 17,
    Duplicate = 36,
    Late = 19,
    Pending = 21,
    Ordered = 22,
    Predicted = 44,
    Dirty = 23,
    Occluded = 96,
    Stalled = 25,
    Evicted = 26,
    Trigger = 27
};
inline const char* toString(CursorStatePacked v) {
    switch (v) {
        case CursorStatePacked::Streaming: return "Streaming";
        case CursorStatePacked::Locked: return "Locked";
        case CursorStatePacked::Active: return "Active";
        case CursorStatePacked::Lost: return "Lost";
        case CursorStatePacked::Sequenced: return "Sequenced";
        case CursorStatePacked::Faded: return "Faded";
        case CursorStatePacked::Acked: return "Acked";
        case CursorStatePacked::Authoritative: return "Authoritative";
        case CursorStatePacked::Staged: return "Staged";
        case CursorStatePacked::Closed: return "Closed";
        case CursorStatePacked::Resident: return "Resident";
        case CursorStatePacked::Static: return "Static";
        case CursorStatePacked::Ducked: return "Ducked";
        case CursorStatePacked::OneShot: return "OneShot";
        case CursorStatePacked::Interpolated: return "Interpolated";
        case CursorStatePacked::Culled: return "Culled";
        case CursorStatePacked::Awake: return "Awake";
        case CursorStatePacked::None: return "None";
        case CursorStatePacked::Duplicate: return "Duplicate";
        case CursorStatePacked::Late: return "Late";
        case CursorStatePacked::Pending: return "Pending";
        case CursorStatePacked::Ordered: return "Ordered";
        case CursorStatePacked::Predicted: return "Predicted";
        case CursorStatePacked::Dirty: return "Dirty";
        case CursorStatePacked::Occluded: return "Occluded";
        case CursorStatePacked::Stalled: return "Stalled";
        case CursorStatePacked::Evicted: return "Evicted";
        case CursorStatePacked::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::audio
