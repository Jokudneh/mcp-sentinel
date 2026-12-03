// include/ath/audio/channel_tracker_06d3.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdint>
#include <atomic>
#include <cstring>
#include <cstddef>
#include <string>
#include <cstdlib>
#include <memory>
#include <array>
#include <mutex>
#include "ath/net/cell_resolver_0645.h"

namespace ath::audio {

static constexpr const char* kBuild_06d3 = "41.30-beta";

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

// LaneMixerLocal: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceLaneMixerLocal { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixerLocal {
public:
    void add(const VoiceLaneMixerLocal& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixerLocal& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixerLocal> voices_;
};

// GlyphAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class GlyphAllocator {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTableFast: reflected CRC table for polynomial 0xF8F7BEC5.
static const uint32_t kTokenTableFast[256] = {
    0x00000000u, 0x1ACB7BA8u, 0x3596F750u, 0x2F5D8CF8u, 0x6B2DEEA0u, 0x71E69508u,
    0x5EBB19F0u, 0x44706258u, 0xD65BDD40u, 0xCC90A6E8u, 0xE3CD2A10u, 0xF90651B8u,
    0xBD7633E0u, 0xA7BD4848u, 0x88E0C4B0u, 0x922BBF18u, 0x5D58C70Bu, 0x4793BCA3u,
    0x68CE305Bu, 0x72054BF3u, 0x367529ABu, 0x2CBE5203u, 0x03E3DEFBu, 0x1928A553u,
    0x8B031A4Bu, 0x91C861E3u, 0xBE95ED1Bu, 0xA45E96B3u, 0xE02EF4EBu, 0xFAE58F43u,
    0xD5B803BBu, 0xCF737813u, 0xBAB18E16u, 0xA07AF5BEu, 0x8F277946u, 0x95EC02EEu,
    0xD19C60B6u, 0xCB571B1Eu, 0xE40A97E6u, 0xFEC1EC4Eu, 0x6CEA5356u, 0x762128FEu,
    0x597CA406u, 0x43B7DFAEu, 0x07C7BDF6u, 0x1D0CC65Eu, 0x32514AA6u, 0x289A310Eu,
    0xE7E9491Du, 0xFD2232B5u, 0xD27FBE4Du, 0xC8B4C5E5u, 0x8CC4A7BDu, 0x960FDC15u,
    0xB95250EDu, 0xA3992B45u, 0x31B2945Du, 0x2B79EFF5u, 0x0424630Du, 0x1EEF18A5u,
    0x5A9F7AFDu, 0x40540155u, 0x6F098DADu, 0x75C2F605u, 0x848C61A7u, 0x9E471A0Fu,
    0xB11A96F7u, 0xABD1ED5Fu, 0xEFA18F07u, 0xF56AF4AFu, 0xDA377857u, 0xC0FC03FFu,
    0x52D7BCE7u, 0x481CC74Fu, 0x67414BB7u, 0x7D8A301Fu, 0x39FA5247u, 0x233129EFu,
    0x0C6CA517u, 0x16A7DEBFu, 0xD9D4A6ACu, 0xC31FDD04u, 0xEC4251FCu, 0xF6892A54u,
    0xB2F9480Cu, 0xA83233A4u, 0x876FBF5Cu, 0x9DA4C4F4u, 0x0F8F7BECu, 0x15440044u,
    0x3A198CBCu, 0x20D2F714u, 0x64A2954Cu, 0x7E69EEE4u, 0x5134621Cu, 0x4BFF19B4u,
    0x3E3DEFB1u, 0x24F69419u, 0x0BAB18E1u, 0x11606349u, 0x55100111u, 0x4FDB7AB9u,
    0x6086F641u, 0x7A4D8DE9u, 0xE86632F1u, 0xF2AD4959u, 0xDDF0C5A1u, 0xC73BBE09u,
    0x834BDC51u, 0x9980A7F9u, 0xB6DD2B01u, 0xAC1650A9u, 0x636528BAu, 0x79AE5312u,
    0x56F3DFEAu, 0x4C38A442u, 0x0848C61Au, 0x1283BDB2u, 0x3DDE314Au, 0x27154AE2u,
    0xB53EF5FAu, 0xAFF58E52u, 0x80A802AAu, 0x9A637902u, 0xDE131B5Au, 0xC4D860F2u,
    0xEB85EC0Au, 0xF14E97A2u, 0xF8F7BEC5u, 0xE23CC56Du, 0xCD614995u, 0xD7AA323Du,
    0x93DA5065u, 0x89112BCDu, 0xA64CA735u, 0xBC87DC9Du, 0x2EAC6385u, 0x3467182Du,
    0x1B3A94D5u, 0x01F1EF7Du, 0x45818D25u, 0x5F4AF68Du, 0x70177A75u, 0x6ADC01DDu,
    0xA5AF79CEu, 0xBF640266u, 0x90398E9Eu, 0x8AF2F536u, 0xCE82976Eu, 0xD449ECC6u,
    0xFB14603Eu, 0xE1DF1B96u, 0x73F4A48Eu, 0x693FDF26u, 0x466253DEu, 0x5CA92876u,
    0x18D94A2Eu, 0x02123186u, 0x2D4FBD7Eu, 0x3784C6D6u, 0x424630D3u, 0x588D4B7Bu,
    0x77D0C783u, 0x6D1BBC2Bu, 0x296BDE73u, 0x33A0A5DBu, 0x1CFD2923u, 0x0636528Bu,
    0x941DED93u, 0x8ED6963Bu, 0xA18B1AC3u, 0xBB40616Bu, 0xFF300333u, 0xE5FB789Bu,
    0xCAA6F463u, 0xD06D8FCBu, 0x1F1EF7D8u, 0x05D58C70u, 0x2A880088u, 0x30437B20u,
    0x74331978u, 0x6EF862D0u, 0x41A5EE28u, 0x5B6E9580u, 0xC9452A98u, 0xD38E5130u,
    0xFCD3DDC8u, 0xE618A660u, 0xA268C438u, 0xB8A3BF90u, 0x97FE3368u, 0x8D3548C0u,
    0x7C7BDF62u, 0x66B0A4CAu, 0x49ED2832u, 0x5326539Au, 0x175631C2u, 0x0D9D4A6Au,
    0x22C0C692u, 0x380BBD3Au, 0xAA200222u, 0xB0EB798Au, 0x9FB6F572u, 0x857D8EDAu,
    0xC10DEC82u, 0xDBC6972Au, 0xF49B1BD2u, 0xEE50607Au, 0x21231869u, 0x3BE863C1u,
    0x14B5EF39u, 0x0E7E9491u, 0x4A0EF6C9u, 0x50C58D61u, 0x7F980199u, 0x65537A31u,
    0xF778C529u, 0xEDB3BE81u, 0xC2EE3279u, 0xD82549D1u, 0x9C552B89u, 0x869E5021u,
    0xA9C3DCD9u, 0xB308A771u, 0xC6CA5174u, 0xDC012ADCu, 0xF35CA624u, 0xE997DD8Cu,
    0xADE7BFD4u, 0xB72CC47Cu, 0x98714884u, 0x82BA332Cu, 0x10918C34u, 0x0A5AF79Cu,
    0x25077B64u, 0x3FCC00CCu, 0x7BBC6294u, 0x6177193Cu, 0x4E2A95C4u, 0x54E1EE6Cu,
    0x9B92967Fu, 0x8159EDD7u, 0xAE04612Fu, 0xB4CF1A87u, 0xF0BF78DFu, 0xEA740377u,
    0xC5298F8Fu, 0xDFE2F427u, 0x4DC94B3Fu, 0x57023097u, 0x785FBC6Fu, 0x6294C7C7u,
    0x26E4A59Fu, 0x3C2FDE37u, 0x137252CFu, 0x09B92967u,
};
inline uint32_t crcTokenTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class AnchorWindow {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0xA44FA5B7.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xE1382207u, 0x8AEF0F61u, 0x6BD72D66u, 0x5D4155ADu, 0xBC7977AAu,
    0xD7AE5ACCu, 0x369678CBu, 0xBA82AB5Au, 0x5BBA895Du, 0x306DA43Bu, 0xD155863Cu,
    0xE7C3FEF7u, 0x06FBDCF0u, 0x6D2CF196u, 0x8C14D391u, 0x3D9A1DDBu, 0xDCA23FDCu,
    0xB77512BAu, 0x564D30BDu, 0x60DB4876u, 0x81E36A71u, 0xEA344717u, 0x0B0C6510u,
    0x8718B681u, 0x66209486u, 0x0DF7B9E0u, 0xECCF9BE7u, 0xDA59E32Cu, 0x3B61C12Bu,
    0x50B6EC4Du, 0xB18ECE4Au, 0x7B343BB6u, 0x9A0C19B1u, 0xF1DB34D7u, 0x10E316D0u,
    0x26756E1Bu, 0xC74D4C1Cu, 0xAC9A617Au, 0x4DA2437Du, 0xC1B690ECu, 0x208EB2EBu,
    0x4B599F8Du, 0xAA61BD8Au, 0x9CF7C541u, 0x7DCFE746u, 0x1618CA20u, 0xF720E827u,
    0x46AE266Du, 0xA796046Au, 0xCC41290Cu, 0x2D790B0Bu, 0x1BEF73C0u, 0xFAD751C7u,
    0x91007CA1u, 0x70385EA6u, 0xFC2C8D37u, 0x1D14AF30u, 0x76C38256u, 0x97FBA051u,
    0xA16DD89Au, 0x4055FA9Du, 0x2B82D7FBu, 0xCABAF5FCu, 0xF668776Cu, 0x1750556Bu,
    0x7C87780Du, 0x9DBF5A0Au, 0xAB2922C1u, 0x4A1100C6u, 0x21C62DA0u, 0xC0FE0FA7u,
    0x4CEADC36u, 0xADD2FE31u, 0xC605D357u, 0x273DF150u, 0x11AB899Bu, 0xF093AB9Cu,
    0x9B4486FAu, 0x7A7CA4FDu, 0xCBF26AB7u, 0x2ACA48B0u, 0x411D65D6u, 0xA02547D1u,
    0x96B33F1Au, 0x778B1D1Du, 0x1C5C307Bu, 0xFD64127Cu, 0x7170C1EDu, 0x9048E3EAu,
    0xFB9FCE8Cu, 0x1AA7EC8Bu, 0x2C319440u, 0xCD09B647u, 0xA6DE9B21u, 0x47E6B926u,
    0x8D5C4CDAu, 0x6C646EDDu, 0x07B343BBu, 0xE68B61BCu, 0xD01D1977u, 0x31253B70u,
    0x5AF21616u, 0xBBCA3411u, 0x37DEE780u, 0xD6E6C587u, 0xBD31E8E1u, 0x5C09CAE6u,
    0x6A9FB22Du, 0x8BA7902Au, 0xE070BD4Cu, 0x01489F4Bu, 0xB0C65101u, 0x51FE7306u,
    0x3A295E60u, 0xDB117C67u, 0xED8704ACu, 0x0CBF26ABu, 0x67680BCDu, 0x865029CAu,
    0x0A44FA5Bu, 0xEB7CD85Cu, 0x80ABF53Au, 0x6193D73Du, 0x5705AFF6u, 0xB63D8DF1u,
    0xDDEAA097u, 0x3CD28290u, 0xA44FA5B7u, 0x457787B0u, 0x2EA0AAD6u, 0xCF9888D1u,
    0xF90EF01Au, 0x1836D21Du, 0x73E1FF7Bu, 0x92D9DD7Cu, 0x1ECD0EEDu, 0xFFF52CEAu,
    0x9422018Cu, 0x751A238Bu, 0x438C5B40u, 0xA2B47947u, 0xC9635421u, 0x285B7626u,
    0x99D5B86Cu, 0x78ED9A6Bu, 0x133AB70Du, 0xF202950Au, 0xC494EDC1u, 0x25ACCFC6u,
    0x4E7BE2A0u, 0xAF43C0A7u, 0x23571336u, 0xC26F3131u, 0xA9B81C57u, 0x48803E50u,
    0x7E16469Bu, 0x9F2E649Cu, 0xF4F949FAu, 0x15C16BFDu, 0xDF7B9E01u, 0x3E43BC06u,
    0x55949160u, 0xB4ACB367u, 0x823ACBACu, 0x6302E9ABu, 0x08D5C4CDu, 0xE9EDE6CAu,
    0x65F9355Bu, 0x84C1175Cu, 0xEF163A3Au, 0x0E2E183Du, 0x38B860F6u, 0xD98042F1u,
    0xB2576F97u, 0x536F4D90u, 0xE2E183DAu, 0x03D9A1DDu, 0x680E8CBBu, 0x8936AEBCu,
    0xBFA0D677u, 0x5E98F470u, 0x354FD916u, 0xD477FB11u, 0x58632880u, 0xB95B0A87u,
    0xD28C27E1u, 0x33B405E6u, 0x05227D2Du, 0xE41A5F2Au, 0x8FCD724Cu, 0x6EF5504Bu,
    0x5227D2DBu, 0xB31FF0DCu, 0xD8C8DDBAu, 0x39F0FFBDu, 0x0F668776u, 0xEE5EA571u,
    0x85898817u, 0x64B1AA10u, 0xE8A57981u, 0x099D5B86u, 0x624A76E0u, 0x837254E7u,
    0xB5E42C2Cu, 0x54DC0E2Bu, 0x3F0B234Du, 0xDE33014Au, 0x6FBDCF00u, 0x8E85ED07u,
    0xE552C061u, 0x046AE266u, 0x32FC9AADu, 0xD3C4B8AAu, 0xB81395CCu, 0x592BB7CBu,
    0xD53F645Au, 0x3407465Du, 0x5FD06B3Bu, 0xBEE8493Cu, 0x887E31F7u, 0x694613F0u,
    0x02913E96u, 0xE3A91C91u, 0x2913E96Du, 0xC82BCB6Au, 0xA3FCE60Cu, 0x42C4C40Bu,
    0x7452BCC0u, 0x956A9EC7u, 0xFEBDB3A1u, 0x1F8591A6u, 0x93914237u, 0x72A96030u,
    0x197E4D56u, 0xF8466F51u, 0xCED0179Au, 0x2FE8359Du, 0x443F18FBu, 0xA5073AFCu,
    0x1489F4B6u, 0xF5B1D6B1u, 0x9E66FBD7u, 0x7F5ED9D0u, 0x49C8A11Bu, 0xA8F0831Cu,
    0xC327AE7Au, 0x221F8C7Du, 0xAE0B5FECu, 0x4F337DEBu, 0x24E4508Du, 0xC5DC728Au,
    0xF34A0A41u, 0x12722846u, 0x79A50520u, 0x989D2727u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceCellMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CellMixer {
public:
    void add(const VoiceCellMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCellMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceCellMixer> voices_;
};

enum class SpanState : uint16_t {
    Trigger = 0,
    Unique = 2,
    Faded = 8,
    Resident = 3,
    Evicted = 16,
    Ready = 5,
    Active = 6,
    Sleeping = 14,
    Visible = 9,
    Dirty = 36,
    Acked = 10,
    Draining = 11,
    Unreliable = 12,
    Predicted = 13,
    Awake = 15,
    Staged = 60,
    Occluded = 32,
    None = 17,
    Queued = 18,
    Closed = 38,
    Static = 20,
    Muted = 42,
    Clean = 44,
    Shared = 23,
    Interpolated = 24,
    Duplicate = 25,
    Open = 26,
    Locked = 27,
    Resolved = 28,
    OneShot = 29,
    Sensor = 120,
    Idle = 31,
    Dynamic = 128,
    Lost = 33,
    Stalled = 34,
    Reliable = 35,
    Streaming = 37
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Trigger: return "Trigger";
        case SpanState::Unique: return "Unique";
        case SpanState::Faded: return "Faded";
        case SpanState::Resident: return "Resident";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Ready: return "Ready";
        case SpanState::Active: return "Active";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Visible: return "Visible";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Acked: return "Acked";
        case SpanState::Draining: return "Draining";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Awake: return "Awake";
        case SpanState::Staged: return "Staged";
        case SpanState::Occluded: return "Occluded";
        case SpanState::None: return "None";
        case SpanState::Queued: return "Queued";
        case SpanState::Closed: return "Closed";
        case SpanState::Static: return "Static";
        case SpanState::Muted: return "Muted";
        case SpanState::Clean: return "Clean";
        case SpanState::Shared: return "Shared";
        case SpanState::Interpolated: return "Interpolated";
        case SpanState::Duplicate: return "Duplicate";
        case SpanState::Open: return "Open";
        case SpanState::Locked: return "Locked";
        case SpanState::Resolved: return "Resolved";
        case SpanState::OneShot: return "OneShot";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Idle: return "Idle";
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Lost: return "Lost";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Reliable: return "Reliable";
        case SpanState::Streaming: return "Streaming";
    }
    return "?";
}

// ContactMixerPacked: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceContactMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixerPacked {
public:
    void add(const VoiceContactMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixerPacked> voices_;
};

// CursorTable: reflected CRC table for polynomial 0xEABA1185.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0xF2C71F5Cu, 0x30FA1DB3u, 0xC23D02EFu, 0x61F43B66u, 0x9333243Au,
    0x510E26D5u, 0xA3C93989u, 0xC3E876CCu, 0x312F6990u, 0xF3126B7Fu, 0x01D57423u,
    0xA21C4DAAu, 0x50DB52F6u, 0x92E65019u, 0x60214F45u, 0x52A4CE93u, 0xA063D1CFu,
    0x625ED320u, 0x9099CC7Cu, 0x3350F5F5u, 0xC197EAA9u, 0x03AAE846u, 0xF16DF71Au,
    0x914CB85Fu, 0x638BA703u, 0xA1B6A5ECu, 0x5371BAB0u, 0xF0B88339u, 0x027F9C65u,
    0xC0429E8Au, 0x328581D6u, 0xA5499D26u, 0x578E827Au, 0x95B38095u, 0x67749FC9u,
    0xC4BDA640u, 0x367AB91Cu, 0xF447BBF3u, 0x0680A4AFu, 0x66A1EBEAu, 0x9466F4B6u,
    0x565BF659u, 0xA49CE905u, 0x0755D08Cu, 0xF592CFD0u, 0x37AFCD3Fu, 0xC568D263u,
    0xF7ED53B5u, 0x052A4CE9u, 0xC7174E06u, 0x35D0515Au, 0x961968D3u, 0x64DE778Fu,
    0xA6E37560u, 0x54246A3Cu, 0x34052579u, 0xC6C23A25u, 0x04FF38CAu, 0xF6382796u,
    0x55F11E1Fu, 0xA7360143u, 0x650B03ACu, 0x97CC1CF0u, 0x9FE71947u, 0x6D20061Bu,
    0xAF1D04F4u, 0x5DDA1BA8u, 0xFE132221u, 0x0CD43D7Du, 0xCEE93F92u, 0x3C2E20CEu,
    0x5C0F6F8Bu, 0xAEC870D7u, 0x6CF57238u, 0x9E326D64u, 0x3DFB54EDu, 0xCF3C4BB1u,
    0x0D01495Eu, 0xFFC65602u, 0xCD43D7D4u, 0x3F84C888u, 0xFDB9CA67u, 0x0F7ED53Bu,
    0xACB7ECB2u, 0x5E70F3EEu, 0x9C4DF101u, 0x6E8AEE5Du, 0x0EABA118u, 0xFC6CBE44u,
    0x3E51BCABu, 0xCC96A3F7u, 0x6F5F9A7Eu, 0x9D988522u, 0x5FA587CDu, 0xAD629891u,
    0x3AAE8461u, 0xC8699B3Du, 0x0A5499D2u, 0xF893868Eu, 0x5B5ABF07u, 0xA99DA05Bu,
    0x6BA0A2B4u, 0x9967BDE8u, 0xF946F2ADu, 0x0B81EDF1u, 0xC9BCEF1Eu, 0x3B7BF042u,
    0x98B2C9CBu, 0x6A75D697u, 0xA848D478u, 0x5A8FCB24u, 0x680A4AF2u, 0x9ACD55AEu,
    0x58F05741u, 0xAA37481Du, 0x09FE7194u, 0xFB396EC8u, 0x39046C27u, 0xCBC3737Bu,
    0xABE23C3Eu, 0x59252362u, 0x9B18218Du, 0x69DF3ED1u, 0xCA160758u, 0x38D11804u,
    0xFAEC1AEBu, 0x082B05B7u, 0xEABA1185u, 0x187D0ED9u, 0xDA400C36u, 0x2887136Au,
    0x8B4E2AE3u, 0x798935BFu, 0xBBB43750u, 0x4973280Cu, 0x29526749u, 0xDB957815u,
    0x19A87AFAu, 0xEB6F65A6u, 0x48A65C2Fu, 0xBA614373u, 0x785C419Cu, 0x8A9B5EC0u,
    0xB81EDF16u, 0x4AD9C04Au, 0x88E4C2A5u, 0x7A23DDF9u, 0xD9EAE470u, 0x2B2DFB2Cu,
    0xE910F9C3u, 0x1BD7E69Fu, 0x7BF6A9DAu, 0x8931B686u, 0x4B0CB469u, 0xB9CBAB35u,
    0x1A0292BCu, 0xE8C58DE0u, 0x2AF88F0Fu, 0xD83F9053u, 0x4FF38CA3u, 0xBD3493FFu,
    0x7F099110u, 0x8DCE8E4Cu, 0x2E07B7C5u, 0xDCC0A899u, 0x1EFDAA76u, 0xEC3AB52Au,
    0x8C1BFA6Fu, 0x7EDCE533u, 0xBCE1E7DCu, 0x4E26F880u, 0xEDEFC109u, 0x1F28DE55u,
    0xDD15DCBAu, 0x2FD2C3E6u, 0x1D574230u, 0xEF905D6Cu, 0x2DAD5F83u, 0xDF6A40DFu,
    0x7CA37956u, 0x8E64660Au, 0x4C5964E5u, 0xBE9E7BB9u, 0xDEBF34FCu, 0x2C782BA0u,
    0xEE45294Fu, 0x1C823613u, 0xBF4B0F9Au, 0x4D8C10C6u, 0x8FB11229u, 0x7D760D75u,
    0x755D08C2u, 0x879A179Eu, 0x45A71571u, 0xB7600A2Du, 0x14A933A4u, 0xE66E2CF8u,
    0x24532E17u, 0xD694314Bu, 0xB6B57E0Eu, 0x44726152u, 0x864F63BDu, 0x74887CE1u,
    0xD7414568u, 0x25865A34u, 0xE7BB58DBu, 0x157C4787u, 0x27F9C651u, 0xD53ED90Du,
    0x1703DBE2u, 0xE5C4C4BEu, 0x460DFD37u, 0xB4CAE26Bu, 0x76F7E084u, 0x8430FFD8u,
    0xE411B09Du, 0x16D6AFC1u, 0xD4EBAD2Eu, 0x262CB272u, 0x85E58BFBu, 0x772294A7u,
    0xB51F9648u, 0x47D88914u, 0xD01495E4u, 0x22D38AB8u, 0xE0EE8857u, 0x1229970Bu,
    0xB1E0AE82u, 0x4327B1DEu, 0x811AB331u, 0x73DDAC6Du, 0x13FCE328u, 0xE13BFC74u,
    0x2306FE9Bu, 0xD1C1E1C7u, 0x7208D84Eu, 0x80CFC712u, 0x42F2C5FDu, 0xB035DAA1u,
    0x82B05B77u, 0x7077442Bu, 0xB24A46C4u, 0x408D5998u, 0xE3446011u, 0x11837F4Du,
    0xD3BE7DA2u, 0x217962FEu, 0x41582DBBu, 0xB39F32E7u, 0x71A23008u, 0x83652F54u,
    0x20AC16DDu, 0xD26B0981u, 0x10560B6Eu, 0xE2911432u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
