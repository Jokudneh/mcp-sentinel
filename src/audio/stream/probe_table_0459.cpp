// src/audio/stream/probe_table_0459.cpp
// ath engine 41.30-beta -- audio/stream
#include <mutex>
#include <atomic>
#include <string>
#include <new>
#include <utility>
#include <functional>
#include "ath/render/bucket_filter_0e28.h"
#include "ath/audio/tile_map_01dc.h"
#include "ath/audio/cursor_resolver_03af.h"

namespace ath::audio {

static constexpr const char* kBuild_0459 = "41.30-beta";

// BatchTableFast: reflected CRC table for polynomial 0x1616508B.
static const uint32_t kBatchTableFast[256] = {
    0x00000000u, 0x17034060u, 0x022A21D7u, 0x152961B7u, 0x045443AEu, 0x135703CEu,
    0x067E6279u, 0x117D2219u, 0x08A8875Cu, 0x1FABC73Cu, 0x0A82A68Bu, 0x1D81E6EBu,
    0x0CFCC4F2u, 0x1BFF8492u, 0x0ED6E525u, 0x19D5A545u, 0x11510EB8u, 0x06524ED8u,
    0x137B2F6Fu, 0x04786F0Fu, 0x15054D16u, 0x02060D76u, 0x172F6CC1u, 0x002C2CA1u,
    0x19F989E4u, 0x0EFAC984u, 0x1BD3A833u, 0x0CD0E853u, 0x1DADCA4Au, 0x0AAE8A2Au,
    0x1F87EB9Du, 0x0884ABFDu, 0x0E8EBC67u, 0x198DFC07u, 0x0CA49DB0u, 0x1BA7DDD0u,
    0x0ADAFFC9u, 0x1DD9BFA9u, 0x08F0DE1Eu, 0x1FF39E7Eu, 0x06263B3Bu, 0x11257B5Bu,
    0x040C1AECu, 0x130F5A8Cu, 0x02727895u, 0x157138F5u, 0x00585942u, 0x175B1922u,
    0x1FDFB2DFu, 0x08DCF2BFu, 0x1DF59308u, 0x0AF6D368u, 0x1B8BF171u, 0x0C88B111u,
    0x19A1D0A6u, 0x0EA290C6u, 0x17773583u, 0x007475E3u, 0x155D1454u, 0x025E5434u,
    0x1323762Du, 0x0420364Du, 0x110957FAu, 0x060A179Au, 0x1D1D78CEu, 0x0A1E38AEu,
    0x1F375919u, 0x08341979u, 0x19493B60u, 0x0E4A7B00u, 0x1B631AB7u, 0x0C605AD7u,
    0x15B5FF92u, 0x02B6BFF2u, 0x179FDE45u, 0x009C9E25u, 0x11E1BC3Cu, 0x06E2FC5Cu,
    0x13CB9DEBu, 0x04C8DD8Bu, 0x0C4C7676u, 0x1B4F3616u, 0x0E6657A1u, 0x196517C1u,
    0x081835D8u, 0x1F1B75B8u, 0x0A32140Fu, 0x1D31546Fu, 0x04E4F12Au, 0x13E7B14Au,
    0x06CED0FDu, 0x11CD909Du, 0x00B0B284u, 0x17B3F2E4u, 0x029A9353u, 0x1599D333u,
    0x1393C4A9u, 0x049084C9u, 0x11B9E57Eu, 0x06BAA51Eu, 0x17C78707u, 0x00C4C767u,
    0x15EDA6D0u, 0x02EEE6B0u, 0x1B3B43F5u, 0x0C380395u, 0x19116222u, 0x0E122242u,
    0x1F6F005Bu, 0x086C403Bu, 0x1D45218Cu, 0x0A4661ECu, 0x02C2CA11u, 0x15C18A71u,
    0x00E8EBC6u, 0x17EBABA6u, 0x069689BFu, 0x1195C9DFu, 0x04BCA868u, 0x13BFE808u,
    0x0A6A4D4Du, 0x1D690D2Du, 0x08406C9Au, 0x1F432CFAu, 0x0E3E0EE3u, 0x193D4E83u,
    0x0C142F34u, 0x1B176F54u, 0x1616508Bu, 0x011510EBu, 0x143C715Cu, 0x033F313Cu,
    0x12421325u, 0x05415345u, 0x106832F2u, 0x076B7292u, 0x1EBED7D7u, 0x09BD97B7u,
    0x1C94F600u, 0x0B97B660u, 0x1AEA9479u, 0x0DE9D419u, 0x18C0B5AEu, 0x0FC3F5CEu,
    0x07475E33u, 0x10441E53u, 0x056D7FE4u, 0x126E3F84u, 0x03131D9Du, 0x14105DFDu,
    0x01393C4Au, 0x163A7C2Au, 0x0FEFD96Fu, 0x18EC990Fu, 0x0DC5F8B8u, 0x1AC6B8D8u,
    0x0BBB9AC1u, 0x1CB8DAA1u, 0x0991BB16u, 0x1E92FB76u, 0x1898ECECu, 0x0F9BAC8Cu,
    0x1AB2CD3Bu, 0x0DB18D5Bu, 0x1CCCAF42u, 0x0BCFEF22u, 0x1EE68E95u, 0x09E5CEF5u,
    0x10306BB0u, 0x07332BD0u, 0x121A4A67u, 0x05190A07u, 0x1464281Eu, 0x0367687Eu,
    0x164E09C9u, 0x014D49A9u, 0x09C9E254u, 0x1ECAA234u, 0x0BE3C383u, 0x1CE083E3u,
    0x0D9DA1FAu, 0x1A9EE19Au, 0x0FB7802Du, 0x18B4C04Du, 0x01616508u, 0x16622568u,
    0x034B44DFu, 0x144804BFu, 0x053526A6u, 0x123666C6u, 0x071F0771u, 0x101C4711u,
    0x0B0B2845u, 0x1C086825u, 0x09210992u, 0x1E2249F2u, 0x0F5F6BEBu, 0x185C2B8Bu,
    0x0D754A3Cu, 0x1A760A5Cu, 0x03A3AF19u, 0x14A0EF79u, 0x01898ECEu, 0x168ACEAEu,
    0x07F7ECB7u, 0x10F4ACD7u, 0x05DDCD60u, 0x12DE8D00u, 0x1A5A26FDu, 0x0D59669Du,
    0x1870072Au, 0x0F73474Au, 0x1E0E6553u, 0x090D2533u, 0x1C244484u, 0x0B2704E4u,
    0x12F2A1A1u, 0x05F1E1C1u, 0x10D88076u, 0x07DBC016u, 0x16A6E20Fu, 0x01A5A26Fu,
    0x148CC3D8u, 0x038F83B8u, 0x05859422u, 0x1286D442u, 0x07AFB5F5u, 0x10ACF595u,
    0x01D1D78Cu, 0x16D297ECu, 0x03FBF65Bu, 0x14F8B63Bu, 0x0D2D137Eu, 0x1A2E531Eu,
    0x0F0732A9u, 0x180472C9u, 0x097950D0u, 0x1E7A10B0u, 0x0B537107u, 0x1C503167u,
    0x14D49A9Au, 0x03D7DAFAu, 0x16FEBB4Du, 0x01FDFB2Du, 0x1080D934u, 0x07839954u,
    0x12AAF8E3u, 0x05A9B883u, 0x1C7C1DC6u, 0x0B7F5DA6u, 0x1E563C11u, 0x09557C71u,
    0x18285E68u, 0x0F2B1E08u, 0x1A027FBFu, 0x0D013FDFu,
};
inline uint32_t crcBatchTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochTable: reflected CRC table for polynomial 0xCC054B21.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0xEE8CD1DCu, 0x451335FBu, 0xAB9FE427u, 0x8A266BF6u, 0x64AABA2Au,
    0xCF355E0Du, 0x21B98FD1u, 0x8C4641AFu, 0x62CA9073u, 0xC9557454u, 0x27D9A588u,
    0x06602A59u, 0xE8ECFB85u, 0x43731FA2u, 0xADFFCE7Eu, 0x8086151Du, 0x6E0AC4C1u,
    0xC59520E6u, 0x2B19F13Au, 0x0AA07EEBu, 0xE42CAF37u, 0x4FB34B10u, 0xA13F9ACCu,
    0x0CC054B2u, 0xE24C856Eu, 0x49D36149u, 0xA75FB095u, 0x86E63F44u, 0x686AEE98u,
    0xC3F50ABFu, 0x2D79DB63u, 0x9906BC79u, 0x778A6DA5u, 0xDC158982u, 0x3299585Eu,
    0x1320D78Fu, 0xFDAC0653u, 0x5633E274u, 0xB8BF33A8u, 0x1540FDD6u, 0xFBCC2C0Au,
    0x5053C82Du, 0xBEDF19F1u, 0x9F669620u, 0x71EA47FCu, 0xDA75A3DBu, 0x34F97207u,
    0x1980A964u, 0xF70C78B8u, 0x5C939C9Fu, 0xB21F4D43u, 0x93A6C292u, 0x7D2A134Eu,
    0xD6B5F769u, 0x383926B5u, 0x95C6E8CBu, 0x7B4A3917u, 0xD0D5DD30u, 0x3E590CECu,
    0x1FE0833Du, 0xF16C52E1u, 0x5AF3B6C6u, 0xB47F671Au, 0xAA07EEB1u, 0x448B3F6Du,
    0xEF14DB4Au, 0x01980A96u, 0x20218547u, 0xCEAD549Bu, 0x6532B0BCu, 0x8BBE6160u,
    0x2641AF1Eu, 0xC8CD7EC2u, 0x63529AE5u, 0x8DDE4B39u, 0xAC67C4E8u, 0x42EB1534u,
    0xE974F113u, 0x07F820CFu, 0x2A81FBACu, 0xC40D2A70u, 0x6F92CE57u, 0x811E1F8Bu,
    0xA0A7905Au, 0x4E2B4186u, 0xE5B4A5A1u, 0x0B38747Du, 0xA6C7BA03u, 0x484B6BDFu,
    0xE3D48FF8u, 0x0D585E24u, 0x2CE1D1F5u, 0xC26D0029u, 0x69F2E40Eu, 0x877E35D2u,
    0x330152C8u, 0xDD8D8314u, 0x76126733u, 0x989EB6EFu, 0xB927393Eu, 0x57ABE8E2u,
    0xFC340CC5u, 0x12B8DD19u, 0xBF471367u, 0x51CBC2BBu, 0xFA54269Cu, 0x14D8F740u,
    0x35617891u, 0xDBEDA94Du, 0x70724D6Au, 0x9EFE9CB6u, 0xB38747D5u, 0x5D0B9609u,
    0xF694722Eu, 0x1818A3F2u, 0x39A12C23u, 0xD72DFDFFu, 0x7CB219D8u, 0x923EC804u,
    0x3FC1067Au, 0xD14DD7A6u, 0x7AD23381u, 0x945EE25Du, 0xB5E76D8Cu, 0x5B6BBC50u,
    0xF0F45877u, 0x1E7889ABu, 0xCC054B21u, 0x22899AFDu, 0x89167EDAu, 0x679AAF06u,
    0x462320D7u, 0xA8AFF10Bu, 0x0330152Cu, 0xEDBCC4F0u, 0x40430A8Eu, 0xAECFDB52u,
    0x05503F75u, 0xEBDCEEA9u, 0xCA656178u, 0x24E9B0A4u, 0x8F765483u, 0x61FA855Fu,
    0x4C835E3Cu, 0xA20F8FE0u, 0x09906BC7u, 0xE71CBA1Bu, 0xC6A535CAu, 0x2829E416u,
    0x83B60031u, 0x6D3AD1EDu, 0xC0C51F93u, 0x2E49CE4Fu, 0x85D62A68u, 0x6B5AFBB4u,
    0x4AE37465u, 0xA46FA5B9u, 0x0FF0419Eu, 0xE17C9042u, 0x5503F758u, 0xBB8F2684u,
    0x1010C2A3u, 0xFE9C137Fu, 0xDF259CAEu, 0x31A94D72u, 0x9A36A955u, 0x74BA7889u,
    0xD945B6F7u, 0x37C9672Bu, 0x9C56830Cu, 0x72DA52D0u, 0x5363DD01u, 0xBDEF0CDDu,
    0x1670E8FAu, 0xF8FC3926u, 0xD585E245u, 0x3B093399u, 0x9096D7BEu, 0x7E1A0662u,
    0x5FA389B3u, 0xB12F586Fu, 0x1AB0BC48u, 0xF43C6D94u, 0x59C3A3EAu, 0xB74F7236u,
    0x1CD09611u, 0xF25C47CDu, 0xD3E5C81Cu, 0x3D6919C0u, 0x96F6FDE7u, 0x787A2C3Bu,
    0x6602A590u, 0x888E744Cu, 0x2311906Bu, 0xCD9D41B7u, 0xEC24CE66u, 0x02A81FBAu,
    0xA937FB9Du, 0x47BB2A41u, 0xEA44E43Fu, 0x04C835E3u, 0xAF57D1C4u, 0x41DB0018u,
    0x60628FC9u, 0x8EEE5E15u, 0x2571BA32u, 0xCBFD6BEEu, 0xE684B08Du, 0x08086151u,
    0xA3978576u, 0x4D1B54AAu, 0x6CA2DB7Bu, 0x822E0AA7u, 0x29B1EE80u, 0xC73D3F5Cu,
    0x6AC2F122u, 0x844E20FEu, 0x2FD1C4D9u, 0xC15D1505u, 0xE0E49AD4u, 0x0E684B08u,
    0xA5F7AF2Fu, 0x4B7B7EF3u, 0xFF0419E9u, 0x1188C835u, 0xBA172C12u, 0x549BFDCEu,
    0x7522721Fu, 0x9BAEA3C3u, 0x303147E4u, 0xDEBD9638u, 0x73425846u, 0x9DCE899Au,
    0x36516DBDu, 0xD8DDBC61u, 0xF96433B0u, 0x17E8E26Cu, 0xBC77064Bu, 0x52FBD797u,
    0x7F820CF4u, 0x910EDD28u, 0x3A91390Fu, 0xD41DE8D3u, 0xF5A46702u, 0x1B28B6DEu,
    0xB0B752F9u, 0x5E3B8325u, 0xF3C44D5Bu, 0x1D489C87u, 0xB6D778A0u, 0x585BA97Cu,
    0x79E226ADu, 0x976EF771u, 0x3CF11356u, 0xD27DC28Au,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixer {
public:
    void add(const VoiceNodeMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixer> voices_;
};

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// TicketBufferLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TicketBufferLite {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// NodeTablePacked: reflected CRC table for polynomial 0xF0BF47E5.
static const uint32_t kNodeTablePacked[256] = {
    0x00000000u, 0x63EE32A1u, 0xC7DC6542u, 0xA43257E3u, 0x6EC6454Fu, 0x0D2877EEu,
    0xA91A200Du, 0xCAF412ACu, 0xDD8C8A9Eu, 0xBE62B83Fu, 0x1A50EFDCu, 0x79BEDD7Du,
    0xB34ACFD1u, 0xD0A4FD70u, 0x7496AA93u, 0x17789832u, 0x5A679AF7u, 0x3989A856u,
    0x9DBBFFB5u, 0xFE55CD14u, 0x34A1DFB8u, 0x574FED19u, 0xF37DBAFAu, 0x9093885Bu,
    0x87EB1069u, 0xE40522C8u, 0x4037752Bu, 0x23D9478Au, 0xE92D5526u, 0x8AC36787u,
    0x2EF13064u, 0x4D1F02C5u, 0xB4CF35EEu, 0xD721074Fu, 0x731350ACu, 0x10FD620Du,
    0xDA0970A1u, 0xB9E74200u, 0x1DD515E3u, 0x7E3B2742u, 0x6943BF70u, 0x0AAD8DD1u,
    0xAE9FDA32u, 0xCD71E893u, 0x0785FA3Fu, 0x646BC89Eu, 0xC0599F7Du, 0xA3B7ADDCu,
    0xEEA8AF19u, 0x8D469DB8u, 0x2974CA5Bu, 0x4A9AF8FAu, 0x806EEA56u, 0xE380D8F7u,
    0x47B28F14u, 0x245CBDB5u, 0x33242587u, 0x50CA1726u, 0xF4F840C5u, 0x97167264u,
    0x5DE260C8u, 0x3E0C5269u, 0x9A3E058Au, 0xF9D0372Bu, 0x88E0E417u, 0xEB0ED6B6u,
    0x4F3C8155u, 0x2CD2B3F4u, 0xE626A158u, 0x85C893F9u, 0x21FAC41Au, 0x4214F6BBu,
    0x556C6E89u, 0x36825C28u, 0x92B00BCBu, 0xF15E396Au, 0x3BAA2BC6u, 0x58441967u,
    0xFC764E84u, 0x9F987C25u, 0xD2877EE0u, 0xB1694C41u, 0x155B1BA2u, 0x76B52903u,
    0xBC413BAFu, 0xDFAF090Eu, 0x7B9D5EEDu, 0x18736C4Cu, 0x0F0BF47Eu, 0x6CE5C6DFu,
    0xC8D7913Cu, 0xAB39A39Du, 0x61CDB131u, 0x02238390u, 0xA611D473u, 0xC5FFE6D2u,
    0x3C2FD1F9u, 0x5FC1E358u, 0xFBF3B4BBu, 0x981D861Au, 0x52E994B6u, 0x3107A617u,
    0x9535F1F4u, 0xF6DBC355u, 0xE1A35B67u, 0x824D69C6u, 0x267F3E25u, 0x45910C84u,
    0x8F651E28u, 0xEC8B2C89u, 0x48B97B6Au, 0x2B5749CBu, 0x66484B0Eu, 0x05A679AFu,
    0xA1942E4Cu, 0xC27A1CEDu, 0x088E0E41u, 0x6B603CE0u, 0xCF526B03u, 0xACBC59A2u,
    0xBBC4C190u, 0xD82AF331u, 0x7C18A4D2u, 0x1FF69673u, 0xD50284DFu, 0xB6ECB67Eu,
    0x12DEE19Du, 0x7130D33Cu, 0xF0BF47E5u, 0x93517544u, 0x376322A7u, 0x548D1006u,
    0x9E7902AAu, 0xFD97300Bu, 0x59A567E8u, 0x3A4B5549u, 0x2D33CD7Bu, 0x4EDDFFDAu,
    0xEAEFA839u, 0x89019A98u, 0x43F58834u, 0x201BBA95u, 0x8429ED76u, 0xE7C7DFD7u,
    0xAAD8DD12u, 0xC936EFB3u, 0x6D04B850u, 0x0EEA8AF1u, 0xC41E985Du, 0xA7F0AAFCu,
    0x03C2FD1Fu, 0x602CCFBEu, 0x7754578Cu, 0x14BA652Du, 0xB08832CEu, 0xD366006Fu,
    0x199212C3u, 0x7A7C2062u, 0xDE4E7781u, 0xBDA04520u, 0x4470720Bu, 0x279E40AAu,
    0x83AC1749u, 0xE04225E8u, 0x2AB63744u, 0x495805E5u, 0xED6A5206u, 0x8E8460A7u,
    0x99FCF895u, 0xFA12CA34u, 0x5E209DD7u, 0x3DCEAF76u, 0xF73ABDDAu, 0x94D48F7Bu,
    0x30E6D898u, 0x5308EA39u, 0x1E17E8FCu, 0x7DF9DA5Du, 0xD9CB8DBEu, 0xBA25BF1Fu,
    0x70D1ADB3u, 0x133F9F12u, 0xB70DC8F1u, 0xD4E3FA50u, 0xC39B6262u, 0xA07550C3u,
    0x04470720u, 0x67A93581u, 0xAD5D272Du, 0xCEB3158Cu, 0x6A81426Fu, 0x096F70CEu,
    0x785FA3F2u, 0x1BB19153u, 0xBF83C6B0u, 0xDC6DF411u, 0x1699E6BDu, 0x7577D41Cu,
    0xD14583FFu, 0xB2ABB15Eu, 0xA5D3296Cu, 0xC63D1BCDu, 0x620F4C2Eu, 0x01E17E8Fu,
    0xCB156C23u, 0xA8FB5E82u, 0x0CC90961u, 0x6F273BC0u, 0x22383905u, 0x41D60BA4u,
    0xE5E45C47u, 0x860A6EE6u, 0x4CFE7C4Au, 0x2F104EEBu, 0x8B221908u, 0xE8CC2BA9u,
    0xFFB4B39Bu, 0x9C5A813Au, 0x3868D6D9u, 0x5B86E478u, 0x9172F6D4u, 0xF29CC475u,
    0x56AE9396u, 0x3540A137u, 0xCC90961Cu, 0xAF7EA4BDu, 0x0B4CF35Eu, 0x68A2C1FFu,
    0xA256D353u, 0xC1B8E1F2u, 0x658AB611u, 0x066484B0u, 0x111C1C82u, 0x72F22E23u,
    0xD6C079C0u, 0xB52E4B61u, 0x7FDA59CDu, 0x1C346B6Cu, 0xB8063C8Fu, 0xDBE80E2Eu,
    0x96F70CEBu, 0xF5193E4Au, 0x512B69A9u, 0x32C55B08u, 0xF83149A4u, 0x9BDF7B05u,
    0x3FED2CE6u, 0x5C031E47u, 0x4B7B8675u, 0x2895B4D4u, 0x8CA7E337u, 0xEF49D196u,
    0x25BDC33Au, 0x4653F19Bu, 0xE261A678u, 0x818F94D9u,
};
inline uint32_t crcNodeTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
