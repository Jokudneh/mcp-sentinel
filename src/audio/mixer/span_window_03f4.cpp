// src/audio/mixer/span_window_03f4.cpp
// ath engine 41.30-beta -- audio/mixer
#include <utility>
#include <thread>
#include <functional>
#include <new>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <condition_variable>
#include <memory>
#include <cstddef>
#include "ath/render/voice_planner_0fab.h"
#include "ath/audio/layer_grid_0fd1.h"

namespace ath::audio {

static constexpr const char* kBuild_03f4 = "41.30-beta";

// PixelTableLinear: reflected CRC table for polynomial 0x995755FF.
static const uint32_t kPixelTableLinear[256] = {
    0x00000000u, 0x0357F3FCu, 0x06AFE7F8u, 0x05F81404u, 0x0D5FCFF0u, 0x0E083C0Cu,
    0x0BF02808u, 0x08A7DBF4u, 0x1ABF9FE0u, 0x19E86C1Cu, 0x1C107818u, 0x1F478BE4u,
    0x17E05010u, 0x14B7A3ECu, 0x114FB7E8u, 0x12184414u, 0x357F3FC0u, 0x3628CC3Cu,
    0x33D0D838u, 0x30872BC4u, 0x3820F030u, 0x3B7703CCu, 0x3E8F17C8u, 0x3DD8E434u,
    0x2FC0A020u, 0x2C9753DCu, 0x296F47D8u, 0x2A38B424u, 0x229F6FD0u, 0x21C89C2Cu,
    0x24308828u, 0x27677BD4u, 0x6AFE7F80u, 0x69A98C7Cu, 0x6C519878u, 0x6F066B84u,
    0x67A1B070u, 0x64F6438Cu, 0x610E5788u, 0x6259A474u, 0x7041E060u, 0x7316139Cu,
    0x76EE0798u, 0x75B9F464u, 0x7D1E2F90u, 0x7E49DC6Cu, 0x7BB1C868u, 0x78E63B94u,
    0x5F814040u, 0x5CD6B3BCu, 0x592EA7B8u, 0x5A795444u, 0x52DE8FB0u, 0x51897C4Cu,
    0x54716848u, 0x57269BB4u, 0x453EDFA0u, 0x46692C5Cu, 0x43913858u, 0x40C6CBA4u,
    0x48611050u, 0x4B36E3ACu, 0x4ECEF7A8u, 0x4D990454u, 0xD5FCFF00u, 0xD6AB0CFCu,
    0xD35318F8u, 0xD004EB04u, 0xD8A330F0u, 0xDBF4C30Cu, 0xDE0CD708u, 0xDD5B24F4u,
    0xCF4360E0u, 0xCC14931Cu, 0xC9EC8718u, 0xCABB74E4u, 0xC21CAF10u, 0xC14B5CECu,
    0xC4B348E8u, 0xC7E4BB14u, 0xE083C0C0u, 0xE3D4333Cu, 0xE62C2738u, 0xE57BD4C4u,
    0xEDDC0F30u, 0xEE8BFCCCu, 0xEB73E8C8u, 0xE8241B34u, 0xFA3C5F20u, 0xF96BACDCu,
    0xFC93B8D8u, 0xFFC44B24u, 0xF76390D0u, 0xF434632Cu, 0xF1CC7728u, 0xF29B84D4u,
    0xBF028080u, 0xBC55737Cu, 0xB9AD6778u, 0xBAFA9484u, 0xB25D4F70u, 0xB10ABC8Cu,
    0xB4F2A888u, 0xB7A55B74u, 0xA5BD1F60u, 0xA6EAEC9Cu, 0xA312F898u, 0xA0450B64u,
    0xA8E2D090u, 0xABB5236Cu, 0xAE4D3768u, 0xAD1AC494u, 0x8A7DBF40u, 0x892A4CBCu,
    0x8CD258B8u, 0x8F85AB44u, 0x872270B0u, 0x8475834Cu, 0x818D9748u, 0x82DA64B4u,
    0x90C220A0u, 0x9395D35Cu, 0x966DC758u, 0x953A34A4u, 0x9D9DEF50u, 0x9ECA1CACu,
    0x9B3208A8u, 0x9865FB54u, 0x995755FFu, 0x9A00A603u, 0x9FF8B207u, 0x9CAF41FBu,
    0x94089A0Fu, 0x975F69F3u, 0x92A77DF7u, 0x91F08E0Bu, 0x83E8CA1Fu, 0x80BF39E3u,
    0x85472DE7u, 0x8610DE1Bu, 0x8EB705EFu, 0x8DE0F613u, 0x8818E217u, 0x8B4F11EBu,
    0xAC286A3Fu, 0xAF7F99C3u, 0xAA878DC7u, 0xA9D07E3Bu, 0xA177A5CFu, 0xA2205633u,
    0xA7D84237u, 0xA48FB1CBu, 0xB697F5DFu, 0xB5C00623u, 0xB0381227u, 0xB36FE1DBu,
    0xBBC83A2Fu, 0xB89FC9D3u, 0xBD67DDD7u, 0xBE302E2Bu, 0xF3A92A7Fu, 0xF0FED983u,
    0xF506CD87u, 0xF6513E7Bu, 0xFEF6E58Fu, 0xFDA11673u, 0xF8590277u, 0xFB0EF18Bu,
    0xE916B59Fu, 0xEA414663u, 0xEFB95267u, 0xECEEA19Bu, 0xE4497A6Fu, 0xE71E8993u,
    0xE2E69D97u, 0xE1B16E6Bu, 0xC6D615BFu, 0xC581E643u, 0xC079F247u, 0xC32E01BBu,
    0xCB89DA4Fu, 0xC8DE29B3u, 0xCD263DB7u, 0xCE71CE4Bu, 0xDC698A5Fu, 0xDF3E79A3u,
    0xDAC66DA7u, 0xD9919E5Bu, 0xD13645AFu, 0xD261B653u, 0xD799A257u, 0xD4CE51ABu,
    0x4CABAAFFu, 0x4FFC5903u, 0x4A044D07u, 0x4953BEFBu, 0x41F4650Fu, 0x42A396F3u,
    0x475B82F7u, 0x440C710Bu, 0x5614351Fu, 0x5543C6E3u, 0x50BBD2E7u, 0x53EC211Bu,
    0x5B4BFAEFu, 0x581C0913u, 0x5DE41D17u, 0x5EB3EEEBu, 0x79D4953Fu, 0x7A8366C3u,
    0x7F7B72C7u, 0x7C2C813Bu, 0x748B5ACFu, 0x77DCA933u, 0x7224BD37u, 0x71734ECBu,
    0x636B0ADFu, 0x603CF923u, 0x65C4ED27u, 0x66931EDBu, 0x6E34C52Fu, 0x6D6336D3u,
    0x689B22D7u, 0x6BCCD12Bu, 0x2655D57Fu, 0x25022683u, 0x20FA3287u, 0x23ADC17Bu,
    0x2B0A1A8Fu, 0x285DE973u, 0x2DA5FD77u, 0x2EF20E8Bu, 0x3CEA4A9Fu, 0x3FBDB963u,
    0x3A45AD67u, 0x39125E9Bu, 0x31B5856Fu, 0x32E27693u, 0x371A6297u, 0x344D916Bu,
    0x132AEABFu, 0x107D1943u, 0x15850D47u, 0x16D2FEBBu, 0x1E75254Fu, 0x1D22D6B3u,
    0x18DAC2B7u, 0x1B8D314Bu, 0x0995755Fu, 0x0AC286A3u, 0x0F3A92A7u, 0x0C6D615Bu,
    0x04CABAAFu, 0x079D4953u, 0x02655D57u, 0x0132AEABu,
};
inline uint32_t crcPixelTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelReaderLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChannelReaderLocal {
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

// ContactMixerLinear: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceContactMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class ContactMixerLinear {
public:
    void add(const VoiceContactMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceContactMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceContactMixerLinear> voices_;
};

// InputVecLite: 3-component vector helpers.
struct InputVecLite { float x, y, z; };
inline InputVecLite operator+(InputVecLite a, InputVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLite operator-(InputVecLite a, InputVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLite operator*(InputVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLite a, InputVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLite cross(InputVecLite a, InputVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLite a) { return std::sqrt(dot(a, a)); }
inline InputVecLite normalize(InputVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecLite{0, 0, 0}; }
inline InputVecLite lerp(InputVecLite a, InputVecLite b, float t) { return a + (b - a) * t; }

// SpanTable: reflected CRC table for polynomial 0xEF8E7AD9.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0xE46BCBBCu, 0x17CB62CBu, 0xF3A0A977u, 0x2F96C596u, 0xCBFD0E2Au,
    0x385DA75Du, 0xDC366CE1u, 0x5F2D8B2Cu, 0xBB464090u, 0x48E6E9E7u, 0xAC8D225Bu,
    0x70BB4EBAu, 0x94D08506u, 0x67702C71u, 0x831BE7CDu, 0xBE5B1658u, 0x5A30DDE4u,
    0xA9907493u, 0x4DFBBF2Fu, 0x91CDD3CEu, 0x75A61872u, 0x8606B105u, 0x626D7AB9u,
    0xE1769D74u, 0x051D56C8u, 0xF6BDFFBFu, 0x12D63403u, 0xCEE058E2u, 0x2A8B935Eu,
    0xD92B3A29u, 0x3D40F195u, 0xA3AAD903u, 0x47C112BFu, 0xB461BBC8u, 0x500A7074u,
    0x8C3C1C95u, 0x6857D729u, 0x9BF77E5Eu, 0x7F9CB5E2u, 0xFC87522Fu, 0x18EC9993u,
    0xEB4C30E4u, 0x0F27FB58u, 0xD31197B9u, 0x377A5C05u, 0xC4DAF572u, 0x20B13ECEu,
    0x1DF1CF5Bu, 0xF99A04E7u, 0x0A3AAD90u, 0xEE51662Cu, 0x32670ACDu, 0xD60CC171u,
    0x25AC6806u, 0xC1C7A3BAu, 0x42DC4477u, 0xA6B78FCBu, 0x551726BCu, 0xB17CED00u,
    0x6D4A81E1u, 0x89214A5Du, 0x7A81E32Au, 0x9EEA2896u, 0x984947B5u, 0x7C228C09u,
    0x8F82257Eu, 0x6BE9EEC2u, 0xB7DF8223u, 0x53B4499Fu, 0xA014E0E8u, 0x447F2B54u,
    0xC764CC99u, 0x230F0725u, 0xD0AFAE52u, 0x34C465EEu, 0xE8F2090Fu, 0x0C99C2B3u,
    0xFF396BC4u, 0x1B52A078u, 0x261251EDu, 0xC2799A51u, 0x31D93326u, 0xD5B2F89Au,
    0x0984947Bu, 0xEDEF5FC7u, 0x1E4FF6B0u, 0xFA243D0Cu, 0x793FDAC1u, 0x9D54117Du,
    0x6EF4B80Au, 0x8A9F73B6u, 0x56A91F57u, 0xB2C2D4EBu, 0x41627D9Cu, 0xA509B620u,
    0x3BE39EB6u, 0xDF88550Au, 0x2C28FC7Du, 0xC84337C1u, 0x14755B20u, 0xF01E909Cu,
    0x03BE39EBu, 0xE7D5F257u, 0x64CE159Au, 0x80A5DE26u, 0x73057751u, 0x976EBCEDu,
    0x4B58D00Cu, 0xAF331BB0u, 0x5C93B2C7u, 0xB8F8797Bu, 0x85B888EEu, 0x61D34352u,
    0x9273EA25u, 0x76182199u, 0xAA2E4D78u, 0x4E4586C4u, 0xBDE52FB3u, 0x598EE40Fu,
    0xDA9503C2u, 0x3EFEC87Eu, 0xCD5E6109u, 0x2935AAB5u, 0xF503C654u, 0x11680DE8u,
    0xE2C8A49Fu, 0x06A36F23u, 0xEF8E7AD9u, 0x0BE5B165u, 0xF8451812u, 0x1C2ED3AEu,
    0xC018BF4Fu, 0x247374F3u, 0xD7D3DD84u, 0x33B81638u, 0xB0A3F1F5u, 0x54C83A49u,
    0xA768933Eu, 0x43035882u, 0x9F353463u, 0x7B5EFFDFu, 0x88FE56A8u, 0x6C959D14u,
    0x51D56C81u, 0xB5BEA73Du, 0x461E0E4Au, 0xA275C5F6u, 0x7E43A917u, 0x9A2862ABu,
    0x6988CBDCu, 0x8DE30060u, 0x0EF8E7ADu, 0xEA932C11u, 0x19338566u, 0xFD584EDAu,
    0x216E223Bu, 0xC505E987u, 0x36A540F0u, 0xD2CE8B4Cu, 0x4C24A3DAu, 0xA84F6866u,
    0x5BEFC111u, 0xBF840AADu, 0x63B2664Cu, 0x87D9ADF0u, 0x74790487u, 0x9012CF3Bu,
    0x130928F6u, 0xF762E34Au, 0x04C24A3Du, 0xE0A98181u, 0x3C9FED60u, 0xD8F426DCu,
    0x2B548FABu, 0xCF3F4417u, 0xF27FB582u, 0x16147E3Eu, 0xE5B4D749u, 0x01DF1CF5u,
    0xDDE97014u, 0x3982BBA8u, 0xCA2212DFu, 0x2E49D963u, 0xAD523EAEu, 0x4939F512u,
    0xBA995C65u, 0x5EF297D9u, 0x82C4FB38u, 0x66AF3084u, 0x950F99F3u, 0x7164524Fu,
    0x77C73D6Cu, 0x93ACF6D0u, 0x600C5FA7u, 0x8467941Bu, 0x5851F8FAu, 0xBC3A3346u,
    0x4F9A9A31u, 0xABF1518Du, 0x28EAB640u, 0xCC817DFCu, 0x3F21D48Bu, 0xDB4A1F37u,
    0x077C73D6u, 0xE317B86Au, 0x10B7111Du, 0xF4DCDAA1u, 0xC99C2B34u, 0x2DF7E088u,
    0xDE5749FFu, 0x3A3C8243u, 0xE60AEEA2u, 0x0261251Eu, 0xF1C18C69u, 0x15AA47D5u,
    0x96B1A018u, 0x72DA6BA4u, 0x817AC2D3u, 0x6511096Fu, 0xB927658Eu, 0x5D4CAE32u,
    0xAEEC0745u, 0x4A87CCF9u, 0xD46DE46Fu, 0x30062FD3u, 0xC3A686A4u, 0x27CD4D18u,
    0xFBFB21F9u, 0x1F90EA45u, 0xEC304332u, 0x085B888Eu, 0x8B406F43u, 0x6F2BA4FFu,
    0x9C8B0D88u, 0x78E0C634u, 0xA4D6AAD5u, 0x40BD6169u, 0xB31DC81Eu, 0x577603A2u,
    0x6A36F237u, 0x8E5D398Bu, 0x7DFD90FCu, 0x99965B40u, 0x45A037A1u, 0xA1CBFC1Du,
    0x526B556Au, 0xB6009ED6u, 0x351B791Bu, 0xD170B2A7u, 0x22D01BD0u, 0xC6BBD06Cu,
    0x1A8DBC8Du, 0xFEE67731u, 0x0D46DE46u, 0xE92D15FAu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
