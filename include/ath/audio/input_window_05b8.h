// include/ath/audio/input_window_05b8.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdlib>
#include <cstring>
#include <array>
#include <algorithm>
#include <cmath>
#include <utility>
#include <memory>

namespace ath::audio {

static constexpr const char* kBuild_05b8 = "41.30-beta";

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x69ED61EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x155404C9u; k = (k << 14) | (k >> 18); k *= 0xD1A3D6E9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x198C2B4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x155404C9u; t = (t << 14) | (t >> 18); t *= 0xD1A3D6E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixer {
public:
    void add(const VoiceFenceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixer> voices_;
};

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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

// TileBufferShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileBufferShared {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerTableLinear: reflected CRC table for polynomial 0xA9B975A3.
static const uint32_t kLayerTableLinear[256] = {
    0x00000000u, 0xB5E05B70u, 0x38B25DA7u, 0x8D5206D7u, 0x7164BB4Eu, 0xC484E03Eu,
    0x49D6E6E9u, 0xFC36BD99u, 0xE2C9769Cu, 0x57292DECu, 0xDA7B2B3Bu, 0x6F9B704Bu,
    0x93ADCDD2u, 0x264D96A2u, 0xAB1F9075u, 0x1EFFCB05u, 0x96E0067Fu, 0x23005D0Fu,
    0xAE525BD8u, 0x1BB200A8u, 0xE784BD31u, 0x5264E641u, 0xDF36E096u, 0x6AD6BBE6u,
    0x742970E3u, 0xC1C92B93u, 0x4C9B2D44u, 0xF97B7634u, 0x054DCBADu, 0xB0AD90DDu,
    0x3DFF960Au, 0x881FCD7Au, 0x7EB2E7B9u, 0xCB52BCC9u, 0x4600BA1Eu, 0xF3E0E16Eu,
    0x0FD65CF7u, 0xBA360787u, 0x37640150u, 0x82845A20u, 0x9C7B9125u, 0x299BCA55u,
    0xA4C9CC82u, 0x112997F2u, 0xED1F2A6Bu, 0x58FF711Bu, 0xD5AD77CCu, 0x604D2CBCu,
    0xE852E1C6u, 0x5DB2BAB6u, 0xD0E0BC61u, 0x6500E711u, 0x99365A88u, 0x2CD601F8u,
    0xA184072Fu, 0x14645C5Fu, 0x0A9B975Au, 0xBF7BCC2Au, 0x3229CAFDu, 0x87C9918Du,
    0x7BFF2C14u, 0xCE1F7764u, 0x434D71B3u, 0xF6AD2AC3u, 0xFD65CF72u, 0x48859402u,
    0xC5D792D5u, 0x7037C9A5u, 0x8C01743Cu, 0x39E12F4Cu, 0xB4B3299Bu, 0x015372EBu,
    0x1FACB9EEu, 0xAA4CE29Eu, 0x271EE449u, 0x92FEBF39u, 0x6EC802A0u, 0xDB2859D0u,
    0x567A5F07u, 0xE39A0477u, 0x6B85C90Du, 0xDE65927Du, 0x533794AAu, 0xE6D7CFDAu,
    0x1AE17243u, 0xAF012933u, 0x22532FE4u, 0x97B37494u, 0x894CBF91u, 0x3CACE4E1u,
    0xB1FEE236u, 0x041EB946u, 0xF82804DFu, 0x4DC85FAFu, 0xC09A5978u, 0x757A0208u,
    0x83D728CBu, 0x363773BBu, 0xBB65756Cu, 0x0E852E1Cu, 0xF2B39385u, 0x4753C8F5u,
    0xCA01CE22u, 0x7FE19552u, 0x611E5E57u, 0xD4FE0527u, 0x59AC03F0u, 0xEC4C5880u,
    0x107AE519u, 0xA59ABE69u, 0x28C8B8BEu, 0x9D28E3CEu, 0x15372EB4u, 0xA0D775C4u,
    0x2D857313u, 0x98652863u, 0x645395FAu, 0xD1B3CE8Au, 0x5CE1C85Du, 0xE901932Du,
    0xF7FE5828u, 0x421E0358u, 0xCF4C058Fu, 0x7AAC5EFFu, 0x869AE366u, 0x337AB816u,
    0xBE28BEC1u, 0x0BC8E5B1u, 0xA9B975A3u, 0x1C592ED3u, 0x910B2804u, 0x24EB7374u,
    0xD8DDCEEDu, 0x6D3D959Du, 0xE06F934Au, 0x558FC83Au, 0x4B70033Fu, 0xFE90584Fu,
    0x73C25E98u, 0xC62205E8u, 0x3A14B871u, 0x8FF4E301u, 0x02A6E5D6u, 0xB746BEA6u,
    0x3F5973DCu, 0x8AB928ACu, 0x07EB2E7Bu, 0xB20B750Bu, 0x4E3DC892u, 0xFBDD93E2u,
    0x768F9535u, 0xC36FCE45u, 0xDD900540u, 0x68705E30u, 0xE52258E7u, 0x50C20397u,
    0xACF4BE0Eu, 0x1914E57Eu, 0x9446E3A9u, 0x21A6B8D9u, 0xD70B921Au, 0x62EBC96Au,
    0xEFB9CFBDu, 0x5A5994CDu, 0xA66F2954u, 0x138F7224u, 0x9EDD74F3u, 0x2B3D2F83u,
    0x35C2E486u, 0x8022BFF6u, 0x0D70B921u, 0xB890E251u, 0x44A65FC8u, 0xF14604B8u,
    0x7C14026Fu, 0xC9F4591Fu, 0x41EB9465u, 0xF40BCF15u, 0x7959C9C2u, 0xCCB992B2u,
    0x308F2F2Bu, 0x856F745Bu, 0x083D728Cu, 0xBDDD29FCu, 0xA322E2F9u, 0x16C2B989u,
    0x9B90BF5Eu, 0x2E70E42Eu, 0xD24659B7u, 0x67A602C7u, 0xEAF40410u, 0x5F145F60u,
    0x54DCBAD1u, 0xE13CE1A1u, 0x6C6EE776u, 0xD98EBC06u, 0x25B8019Fu, 0x90585AEFu,
    0x1D0A5C38u, 0xA8EA0748u, 0xB615CC4Du, 0x03F5973Du, 0x8EA791EAu, 0x3B47CA9Au,
    0xC7717703u, 0x72912C73u, 0xFFC32AA4u, 0x4A2371D4u, 0xC23CBCAEu, 0x77DCE7DEu,
    0xFA8EE109u, 0x4F6EBA79u, 0xB35807E0u, 0x06B85C90u, 0x8BEA5A47u, 0x3E0A0137u,
    0x20F5CA32u, 0x95159142u, 0x18479795u, 0xADA7CCE5u, 0x5191717Cu, 0xE4712A0Cu,
    0x69232CDBu, 0xDCC377ABu, 0x2A6E5D68u, 0x9F8E0618u, 0x12DC00CFu, 0xA73C5BBFu,
    0x5B0AE626u, 0xEEEABD56u, 0x63B8BB81u, 0xD658E0F1u, 0xC8A72BF4u, 0x7D477084u,
    0xF0157653u, 0x45F52D23u, 0xB9C390BAu, 0x0C23CBCAu, 0x8171CD1Du, 0x3491966Du,
    0xBC8E5B17u, 0x096E0067u, 0x843C06B0u, 0x31DC5DC0u, 0xCDEAE059u, 0x780ABB29u,
    0xF558BDFEu, 0x40B8E68Eu, 0x5E472D8Bu, 0xEBA776FBu, 0x66F5702Cu, 0xD3152B5Cu,
    0x2F2396C5u, 0x9AC3CDB5u, 0x1791CB62u, 0xA2719012u,
};
inline uint32_t crcLayerTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SpanCodec {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTable: reflected CRC table for polynomial 0x83F8B991.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x5EAB163Au, 0xBD562C74u, 0xE3FD3A4Eu, 0x7D5D2BCBu, 0x23F63DF1u,
    0xC00B07BFu, 0x9EA01185u, 0xFABA5796u, 0xA41141ACu, 0x47EC7BE2u, 0x19476DD8u,
    0x87E77C5Du, 0xD94C6A67u, 0x3AB15029u, 0x641A4613u, 0xF285DC0Fu, 0xAC2ECA35u,
    0x4FD3F07Bu, 0x1178E641u, 0x8FD8F7C4u, 0xD173E1FEu, 0x328EDBB0u, 0x6C25CD8Au,
    0x083F8B99u, 0x56949DA3u, 0xB569A7EDu, 0xEBC2B1D7u, 0x7562A052u, 0x2BC9B668u,
    0xC8348C26u, 0x969F9A1Cu, 0xE2FACB3Du, 0xBC51DD07u, 0x5FACE749u, 0x0107F173u,
    0x9FA7E0F6u, 0xC10CF6CCu, 0x22F1CC82u, 0x7C5ADAB8u, 0x18409CABu, 0x46EB8A91u,
    0xA516B0DFu, 0xFBBDA6E5u, 0x651DB760u, 0x3BB6A15Au, 0xD84B9B14u, 0x86E08D2Eu,
    0x107F1732u, 0x4ED40108u, 0xAD293B46u, 0xF3822D7Cu, 0x6D223CF9u, 0x33892AC3u,
    0xD074108Du, 0x8EDF06B7u, 0xEAC540A4u, 0xB46E569Eu, 0x57936CD0u, 0x09387AEAu,
    0x97986B6Fu, 0xC9337D55u, 0x2ACE471Bu, 0x74655121u, 0xC204E559u, 0x9CAFF363u,
    0x7F52C92Du, 0x21F9DF17u, 0xBF59CE92u, 0xE1F2D8A8u, 0x020FE2E6u, 0x5CA4F4DCu,
    0x38BEB2CFu, 0x6615A4F5u, 0x85E89EBBu, 0xDB438881u, 0x45E39904u, 0x1B488F3Eu,
    0xF8B5B570u, 0xA61EA34Au, 0x30813956u, 0x6E2A2F6Cu, 0x8DD71522u, 0xD37C0318u,
    0x4DDC129Du, 0x137704A7u, 0xF08A3EE9u, 0xAE2128D3u, 0xCA3B6EC0u, 0x949078FAu,
    0x776D42B4u, 0x29C6548Eu, 0xB766450Bu, 0xE9CD5331u, 0x0A30697Fu, 0x549B7F45u,
    0x20FE2E64u, 0x7E55385Eu, 0x9DA80210u, 0xC303142Au, 0x5DA305AFu, 0x03081395u,
    0xE0F529DBu, 0xBE5E3FE1u, 0xDA4479F2u, 0x84EF6FC8u, 0x67125586u, 0x39B943BCu,
    0xA7195239u, 0xF9B24403u, 0x1A4F7E4Du, 0x44E46877u, 0xD27BF26Bu, 0x8CD0E451u,
    0x6F2DDE1Fu, 0x3186C825u, 0xAF26D9A0u, 0xF18DCF9Au, 0x1270F5D4u, 0x4CDBE3EEu,
    0x28C1A5FDu, 0x766AB3C7u, 0x95978989u, 0xCB3C9FB3u, 0x559C8E36u, 0x0B37980Cu,
    0xE8CAA242u, 0xB661B478u, 0x83F8B991u, 0xDD53AFABu, 0x3EAE95E5u, 0x600583DFu,
    0xFEA5925Au, 0xA00E8460u, 0x43F3BE2Eu, 0x1D58A814u, 0x7942EE07u, 0x27E9F83Du,
    0xC414C273u, 0x9ABFD449u, 0x041FC5CCu, 0x5AB4D3F6u, 0xB949E9B8u, 0xE7E2FF82u,
    0x717D659Eu, 0x2FD673A4u, 0xCC2B49EAu, 0x92805FD0u, 0x0C204E55u, 0x528B586Fu,
    0xB1766221u, 0xEFDD741Bu, 0x8BC73208u, 0xD56C2432u, 0x36911E7Cu, 0x683A0846u,
    0xF69A19C3u, 0xA8310FF9u, 0x4BCC35B7u, 0x1567238Du, 0x610272ACu, 0x3FA96496u,
    0xDC545ED8u, 0x82FF48E2u, 0x1C5F5967u, 0x42F44F5Du, 0xA1097513u, 0xFFA26329u,
    0x9BB8253Au, 0xC5133300u, 0x26EE094Eu, 0x78451F74u, 0xE6E50EF1u, 0xB84E18CBu,
    0x5BB32285u, 0x051834BFu, 0x9387AEA3u, 0xCD2CB899u, 0x2ED182D7u, 0x707A94EDu,
    0xEEDA8568u, 0xB0719352u, 0x538CA91Cu, 0x0D27BF26u, 0x693DF935u, 0x3796EF0Fu,
    0xD46BD541u, 0x8AC0C37Bu, 0x1460D2FEu, 0x4ACBC4C4u, 0xA936FE8Au, 0xF79DE8B0u,
    0x41FC5CC8u, 0x1F574AF2u, 0xFCAA70BCu, 0xA2016686u, 0x3CA17703u, 0x620A6139u,
    0x81F75B77u, 0xDF5C4D4Du, 0xBB460B5Eu, 0xE5ED1D64u, 0x0610272Au, 0x58BB3110u,
    0xC61B2095u, 0x98B036AFu, 0x7B4D0CE1u, 0x25E61ADBu, 0xB37980C7u, 0xEDD296FDu,
    0x0E2FACB3u, 0x5084BA89u, 0xCE24AB0Cu, 0x908FBD36u, 0x73728778u, 0x2DD99142u,
    0x49C3D751u, 0x1768C16Bu, 0xF495FB25u, 0xAA3EED1Fu, 0x349EFC9Au, 0x6A35EAA0u,
    0x89C8D0EEu, 0xD763C6D4u, 0xA30697F5u, 0xFDAD81CFu, 0x1E50BB81u, 0x40FBADBBu,
    0xDE5BBC3Eu, 0x80F0AA04u, 0x630D904Au, 0x3DA68670u, 0x59BCC063u, 0x0717D659u,
    0xE4EAEC17u, 0xBA41FA2Du, 0x24E1EBA8u, 0x7A4AFD92u, 0x99B7C7DCu, 0xC71CD1E6u,
    0x51834BFAu, 0x0F285DC0u, 0xECD5678Eu, 0xB27E71B4u, 0x2CDE6031u, 0x7275760Bu,
    0x91884C45u, 0xCF235A7Fu, 0xAB391C6Cu, 0xF5920A56u, 0x166F3018u, 0x48C42622u,
    0xD66437A7u, 0x88CF219Du, 0x6B321BD3u, 0x35990DE9u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
