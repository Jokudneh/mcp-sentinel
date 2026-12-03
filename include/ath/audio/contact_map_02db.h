// include/ath/audio/contact_map_02db.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstring>
#include <condition_variable>
#include <string>
#include <memory>
#include <functional>
#include <algorithm>
#include <thread>
#include "ath/render/lane_queue_0273.h"
#include "ath/render/span_planner_0f14.h"
#include "ath/render/frame_cursor_067e.h"

namespace ath::audio {

static constexpr const char* kBuild_02db = "41.30-beta";

enum class GlyphModeEx : uint16_t {
    Queued = 0,
    Trigger = 4,
    OneShot = 2,
    Ducked = 3,
    Dynamic = 16,
    Resident = 5,
    Lost = 6,
    Shared = 14,
    Faded = 8,
    Unique = 9,
    Streaming = 10,
    Active = 11,
    Predicted = 12,
    Retired = 13
};
inline const char* toString(GlyphModeEx v) {
    switch (v) {
        case GlyphModeEx::Queued: return "Queued";
        case GlyphModeEx::Trigger: return "Trigger";
        case GlyphModeEx::OneShot: return "OneShot";
        case GlyphModeEx::Ducked: return "Ducked";
        case GlyphModeEx::Dynamic: return "Dynamic";
        case GlyphModeEx::Resident: return "Resident";
        case GlyphModeEx::Lost: return "Lost";
        case GlyphModeEx::Shared: return "Shared";
        case GlyphModeEx::Faded: return "Faded";
        case GlyphModeEx::Unique: return "Unique";
        case GlyphModeEx::Streaming: return "Streaming";
        case GlyphModeEx::Active: return "Active";
        case GlyphModeEx::Predicted: return "Predicted";
        case GlyphModeEx::Retired: return "Retired";
    }
    return "?";
}

// FenceTable: reflected CRC table for polynomial 0xC45568F9.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0xAE81DE3Fu, 0xD5A96D8Du, 0x7B28B3B2u, 0x23F80AE9u, 0x8D79D4D6u,
    0xF6516764u, 0x58D0B95Bu, 0x47F015D2u, 0xE971CBEDu, 0x9259785Fu, 0x3CD8A660u,
    0x64081F3Bu, 0xCA89C104u, 0xB1A172B6u, 0x1F20AC89u, 0x8FE02BA4u, 0x2161F59Bu,
    0x5A494629u, 0xF4C89816u, 0xAC18214Du, 0x0299FF72u, 0x79B14CC0u, 0xD73092FFu,
    0xC8103E76u, 0x6691E049u, 0x1DB953FBu, 0xB3388DC4u, 0xEBE8349Fu, 0x4569EAA0u,
    0x3E415912u, 0x90C0872Du, 0x976A86BBu, 0x39EB5884u, 0x42C3EB36u, 0xEC423509u,
    0xB4928C52u, 0x1A13526Du, 0x613BE1DFu, 0xCFBA3FE0u, 0xD09A9369u, 0x7E1B4D56u,
    0x0533FEE4u, 0xABB220DBu, 0xF3629980u, 0x5DE347BFu, 0x26CBF40Du, 0x884A2A32u,
    0x188AAD1Fu, 0xB60B7320u, 0xCD23C092u, 0x63A21EADu, 0x3B72A7F6u, 0x95F379C9u,
    0xEEDBCA7Bu, 0x405A1444u, 0x5F7AB8CDu, 0xF1FB66F2u, 0x8AD3D540u, 0x24520B7Fu,
    0x7C82B224u, 0xD2036C1Bu, 0xA92BDFA9u, 0x07AA0196u, 0xA67FDC85u, 0x08FE02BAu,
    0x73D6B108u, 0xDD576F37u, 0x8587D66Cu, 0x2B060853u, 0x502EBBE1u, 0xFEAF65DEu,
    0xE18FC957u, 0x4F0E1768u, 0x3426A4DAu, 0x9AA77AE5u, 0xC277C3BEu, 0x6CF61D81u,
    0x17DEAE33u, 0xB95F700Cu, 0x299FF721u, 0x871E291Eu, 0xFC369AACu, 0x52B74493u,
    0x0A67FDC8u, 0xA4E623F7u, 0xDFCE9045u, 0x714F4E7Au, 0x6E6FE2F3u, 0xC0EE3CCCu,
    0xBBC68F7Eu, 0x15475141u, 0x4D97E81Au, 0xE3163625u, 0x983E8597u, 0x36BF5BA8u,
    0x31155A3Eu, 0x9F948401u, 0xE4BC37B3u, 0x4A3DE98Cu, 0x12ED50D7u, 0xBC6C8EE8u,
    0xC7443D5Au, 0x69C5E365u, 0x76E54FECu, 0xD86491D3u, 0xA34C2261u, 0x0DCDFC5Eu,
    0x551D4505u, 0xFB9C9B3Au, 0x80B42888u, 0x2E35F6B7u, 0xBEF5719Au, 0x1074AFA5u,
    0x6B5C1C17u, 0xC5DDC228u, 0x9D0D7B73u, 0x338CA54Cu, 0x48A416FEu, 0xE625C8C1u,
    0xF9056448u, 0x5784BA77u, 0x2CAC09C5u, 0x822DD7FAu, 0xDAFD6EA1u, 0x747CB09Eu,
    0x0F54032Cu, 0xA1D5DD13u, 0xC45568F9u, 0x6AD4B6C6u, 0x11FC0574u, 0xBF7DDB4Bu,
    0xE7AD6210u, 0x492CBC2Fu, 0x32040F9Du, 0x9C85D1A2u, 0x83A57D2Bu, 0x2D24A314u,
    0x560C10A6u, 0xF88DCE99u, 0xA05D77C2u, 0x0EDCA9FDu, 0x75F41A4Fu, 0xDB75C470u,
    0x4BB5435Du, 0xE5349D62u, 0x9E1C2ED0u, 0x309DF0EFu, 0x684D49B4u, 0xC6CC978Bu,
    0xBDE42439u, 0x1365FA06u, 0x0C45568Fu, 0xA2C488B0u, 0xD9EC3B02u, 0x776DE53Du,
    0x2FBD5C66u, 0x813C8259u, 0xFA1431EBu, 0x5495EFD4u, 0x533FEE42u, 0xFDBE307Du,
    0x869683CFu, 0x28175DF0u, 0x70C7E4ABu, 0xDE463A94u, 0xA56E8926u, 0x0BEF5719u,
    0x14CFFB90u, 0xBA4E25AFu, 0xC166961Du, 0x6FE74822u, 0x3737F179u, 0x99B62F46u,
    0xE29E9CF4u, 0x4C1F42CBu, 0xDCDFC5E6u, 0x725E1BD9u, 0x0976A86Bu, 0xA7F77654u,
    0xFF27CF0Fu, 0x51A61130u, 0x2A8EA282u, 0x840F7CBDu, 0x9B2FD034u, 0x35AE0E0Bu,
    0x4E86BDB9u, 0xE0076386u, 0xB8D7DADDu, 0x165604E2u, 0x6D7EB750u, 0xC3FF696Fu,
    0x622AB47Cu, 0xCCAB6A43u, 0xB783D9F1u, 0x190207CEu, 0x41D2BE95u, 0xEF5360AAu,
    0x947BD318u, 0x3AFA0D27u, 0x25DAA1AEu, 0x8B5B7F91u, 0xF073CC23u, 0x5EF2121Cu,
    0x0622AB47u, 0xA8A37578u, 0xD38BC6CAu, 0x7D0A18F5u, 0xEDCA9FD8u, 0x434B41E7u,
    0x3863F255u, 0x96E22C6Au, 0xCE329531u, 0x60B34B0Eu, 0x1B9BF8BCu, 0xB51A2683u,
    0xAA3A8A0Au, 0x04BB5435u, 0x7F93E787u, 0xD11239B8u, 0x89C280E3u, 0x27435EDCu,
    0x5C6BED6Eu, 0xF2EA3351u, 0xF54032C7u, 0x5BC1ECF8u, 0x20E95F4Au, 0x8E688175u,
    0xD6B8382Eu, 0x7839E611u, 0x031155A3u, 0xAD908B9Cu, 0xB2B02715u, 0x1C31F92Au,
    0x67194A98u, 0xC99894A7u, 0x91482DFCu, 0x3FC9F3C3u, 0x44E14071u, 0xEA609E4Eu,
    0x7AA01963u, 0xD421C75Cu, 0xAF0974EEu, 0x0188AAD1u, 0x5958138Au, 0xF7D9CDB5u,
    0x8CF17E07u, 0x2270A038u, 0x3D500CB1u, 0x93D1D28Eu, 0xE8F9613Cu, 0x4678BF03u,
    0x1EA80658u, 0xB029D867u, 0xCB016BD5u, 0x6580B5EAu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandSamplerLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class IslandSamplerLite {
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

inline uint32_t hashShardMixSparse(const void* data, size_t n, uint32_t seed = 0x7C118DADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD1187887u; k = (k << 13) | (k >> 19); k *= 0xFCA42FB3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x589D2180u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD1187887u; t = (t << 13) | (t >> 19); t *= 0xFCA42FB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMixerMt: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCellMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CellMixerMt {
public:
    void add(const VoiceCellMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCellMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceCellMixerMt> voices_;
};

// VoiceRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class VoiceRing {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphTable: reflected CRC table for polynomial 0xF8D42F03.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x963B0770u, 0xDDDE50E7u, 0x4BE55797u, 0x4A14FFC9u, 0xDC2FF8B9u,
    0x97CAAF2Eu, 0x01F1A85Eu, 0x9429FF92u, 0x0212F8E2u, 0x49F7AF75u, 0xDFCCA805u,
    0xDE3D005Bu, 0x4806072Bu, 0x03E350BCu, 0x95D857CCu, 0xD9FBA123u, 0x4FC0A653u,
    0x0425F1C4u, 0x921EF6B4u, 0x93EF5EEAu, 0x05D4599Au, 0x4E310E0Du, 0xD80A097Du,
    0x4DD25EB1u, 0xDBE959C1u, 0x900C0E56u, 0x06370926u, 0x07C6A178u, 0x91FDA608u,
    0xDA18F19Fu, 0x4C23F6EFu, 0x425F1C41u, 0xD4641B31u, 0x9F814CA6u, 0x09BA4BD6u,
    0x084BE388u, 0x9E70E4F8u, 0xD595B36Fu, 0x43AEB41Fu, 0xD676E3D3u, 0x404DE4A3u,
    0x0BA8B334u, 0x9D93B444u, 0x9C621C1Au, 0x0A591B6Au, 0x41BC4CFDu, 0xD7874B8Du,
    0x9BA4BD62u, 0x0D9FBA12u, 0x467AED85u, 0xD041EAF5u, 0xD1B042ABu, 0x478B45DBu,
    0x0C6E124Cu, 0x9A55153Cu, 0x0F8D42F0u, 0x99B64580u, 0xD2531217u, 0x44681567u,
    0x4599BD39u, 0xD3A2BA49u, 0x9847EDDEu, 0x0E7CEAAEu, 0x84BE3882u, 0x12853FF2u,
    0x59606865u, 0xCF5B6F15u, 0xCEAAC74Bu, 0x5891C03Bu, 0x137497ACu, 0x854F90DCu,
    0x1097C710u, 0x86ACC060u, 0xCD4997F7u, 0x5B729087u, 0x5A8338D9u, 0xCCB83FA9u,
    0x875D683Eu, 0x11666F4Eu, 0x5D4599A1u, 0xCB7E9ED1u, 0x809BC946u, 0x16A0CE36u,
    0x17516668u, 0x816A6118u, 0xCA8F368Fu, 0x5CB431FFu, 0xC96C6633u, 0x5F576143u,
    0x14B236D4u, 0x828931A4u, 0x837899FAu, 0x15439E8Au, 0x5EA6C91Du, 0xC89DCE6Du,
    0xC6E124C3u, 0x50DA23B3u, 0x1B3F7424u, 0x8D047354u, 0x8CF5DB0Au, 0x1ACEDC7Au,
    0x512B8BEDu, 0xC7108C9Du, 0x52C8DB51u, 0xC4F3DC21u, 0x8F168BB6u, 0x192D8CC6u,
    0x18DC2498u, 0x8EE723E8u, 0xC502747Fu, 0x5339730Fu, 0x1F1A85E0u, 0x89218290u,
    0xC2C4D507u, 0x54FFD277u, 0x550E7A29u, 0xC3357D59u, 0x88D02ACEu, 0x1EEB2DBEu,
    0x8B337A72u, 0x1D087D02u, 0x56ED2A95u, 0xC0D62DE5u, 0xC12785BBu, 0x571C82CBu,
    0x1CF9D55Cu, 0x8AC2D22Cu, 0xF8D42F03u, 0x6EEF2873u, 0x250A7FE4u, 0xB3317894u,
    0xB2C0D0CAu, 0x24FBD7BAu, 0x6F1E802Du, 0xF925875Du, 0x6CFDD091u, 0xFAC6D7E1u,
    0xB1238076u, 0x27188706u, 0x26E92F58u, 0xB0D22828u, 0xFB377FBFu, 0x6D0C78CFu,
    0x212F8E20u, 0xB7148950u, 0xFCF1DEC7u, 0x6ACAD9B7u, 0x6B3B71E9u, 0xFD007699u,
    0xB6E5210Eu, 0x20DE267Eu, 0xB50671B2u, 0x233D76C2u, 0x68D82155u, 0xFEE32625u,
    0xFF128E7Bu, 0x6929890Bu, 0x22CCDE9Cu, 0xB4F7D9ECu, 0xBA8B3342u, 0x2CB03432u,
    0x675563A5u, 0xF16E64D5u, 0xF09FCC8Bu, 0x66A4CBFBu, 0x2D419C6Cu, 0xBB7A9B1Cu,
    0x2EA2CCD0u, 0xB899CBA0u, 0xF37C9C37u, 0x65479B47u, 0x64B63319u, 0xF28D3469u,
    0xB96863FEu, 0x2F53648Eu, 0x63709261u, 0xF54B9511u, 0xBEAEC286u, 0x2895C5F6u,
    0x29646DA8u, 0xBF5F6AD8u, 0xF4BA3D4Fu, 0x62813A3Fu, 0xF7596DF3u, 0x61626A83u,
    0x2A873D14u, 0xBCBC3A64u, 0xBD4D923Au, 0x2B76954Au, 0x6093C2DDu, 0xF6A8C5ADu,
    0x7C6A1781u, 0xEA5110F1u, 0xA1B44766u, 0x378F4016u, 0x367EE848u, 0xA045EF38u,
    0xEBA0B8AFu, 0x7D9BBFDFu, 0xE843E813u, 0x7E78EF63u, 0x359DB8F4u, 0xA3A6BF84u,
    0xA25717DAu, 0x346C10AAu, 0x7F89473Du, 0xE9B2404Du, 0xA591B6A2u, 0x33AAB1D2u,
    0x784FE645u, 0xEE74E135u, 0xEF85496Bu, 0x79BE4E1Bu, 0x325B198Cu, 0xA4601EFCu,
    0x31B84930u, 0xA7834E40u, 0xEC6619D7u, 0x7A5D1EA7u, 0x7BACB6F9u, 0xED97B189u,
    0xA672E61Eu, 0x3049E16Eu, 0x3E350BC0u, 0xA80E0CB0u, 0xE3EB5B27u, 0x75D05C57u,
    0x7421F409u, 0xE21AF379u, 0xA9FFA4EEu, 0x3FC4A39Eu, 0xAA1CF452u, 0x3C27F322u,
    0x77C2A4B5u, 0xE1F9A3C5u, 0xE0080B9Bu, 0x76330CEBu, 0x3DD65B7Cu, 0xABED5C0Cu,
    0xE7CEAAE3u, 0x71F5AD93u, 0x3A10FA04u, 0xAC2BFD74u, 0xADDA552Au, 0x3BE1525Au,
    0x700405CDu, 0xE63F02BDu, 0x73E75571u, 0xE5DC5201u, 0xAE390596u, 0x380202E6u,
    0x39F3AAB8u, 0xAFC8ADC8u, 0xE42DFA5Fu, 0x7216FD2Fu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
