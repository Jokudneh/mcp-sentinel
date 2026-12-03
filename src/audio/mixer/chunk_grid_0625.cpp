// src/audio/mixer/chunk_grid_0625.cpp
// ath engine 41.30-beta -- audio/mixer
#include <condition_variable>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <array>
#include <algorithm>
#include <cstdint>

namespace ath::audio {

static constexpr const char* kBuild_0625 = "41.30-beta";

// EntryMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceEntryMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EntryMixer {
public:
    void add(const VoiceEntryMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEntryMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceEntryMixer> voices_;
};

enum class CursorModeMt : uint16_t {
    Unreliable = 0,
    Reliable = 1,
    Streaming = 4,
    Predicted = 3,
    Resident = 5,
    Dirty = 6,
    Faded = 7,
    Draining = 8,
    Resolved = 9,
    Queued = 36,
    None = 10,
    Kinematic = 11,
    Trigger = 12,
    Clean = 13
};
inline const char* toString(CursorModeMt v) {
    switch (v) {
        case CursorModeMt::Unreliable: return "Unreliable";
        case CursorModeMt::Reliable: return "Reliable";
        case CursorModeMt::Streaming: return "Streaming";
        case CursorModeMt::Predicted: return "Predicted";
        case CursorModeMt::Resident: return "Resident";
        case CursorModeMt::Dirty: return "Dirty";
        case CursorModeMt::Faded: return "Faded";
        case CursorModeMt::Draining: return "Draining";
        case CursorModeMt::Resolved: return "Resolved";
        case CursorModeMt::Queued: return "Queued";
        case CursorModeMt::None: return "None";
        case CursorModeMt::Kinematic: return "Kinematic";
        case CursorModeMt::Trigger: return "Trigger";
        case CursorModeMt::Clean: return "Clean";
    }
    return "?";
}

// CellTablePacked: reflected CRC table for polynomial 0x3CA0C13D.
static const uint32_t kCellTablePacked[256] = {
    0x00000000u, 0x0E46F4C0u, 0x1C8DE980u, 0x12CB1D40u, 0x391BD300u, 0x375D27C0u,
    0x25963A80u, 0x2BD0CE40u, 0x0B76247Bu, 0x0530D0BBu, 0x17FBCDFBu, 0x19BD393Bu,
    0x326DF77Bu, 0x3C2B03BBu, 0x2EE01EFBu, 0x20A6EA3Bu, 0x16EC48F6u, 0x18AABC36u,
    0x0A61A176u, 0x042755B6u, 0x2FF79BF6u, 0x21B16F36u, 0x337A7276u, 0x3D3C86B6u,
    0x1D9A6C8Du, 0x13DC984Du, 0x0117850Du, 0x0F5171CDu, 0x2481BF8Du, 0x2AC74B4Du,
    0x380C560Du, 0x364AA2CDu, 0x2DD891ECu, 0x239E652Cu, 0x3155786Cu, 0x3F138CACu,
    0x14C342ECu, 0x1A85B62Cu, 0x084EAB6Cu, 0x06085FACu, 0x26AEB597u, 0x28E84157u,
    0x3A235C17u, 0x3465A8D7u, 0x1FB56697u, 0x11F39257u, 0x03388F17u, 0x0D7E7BD7u,
    0x3B34D91Au, 0x35722DDAu, 0x27B9309Au, 0x29FFC45Au, 0x022F0A1Au, 0x0C69FEDAu,
    0x1EA2E39Au, 0x10E4175Au, 0x3042FD61u, 0x3E0409A1u, 0x2CCF14E1u, 0x2289E021u,
    0x09592E61u, 0x071FDAA1u, 0x15D4C7E1u, 0x1B923321u, 0x22F0A1A3u, 0x2CB65563u,
    0x3E7D4823u, 0x303BBCE3u, 0x1BEB72A3u, 0x15AD8663u, 0x07669B23u, 0x09206FE3u,
    0x298685D8u, 0x27C07118u, 0x350B6C58u, 0x3B4D9898u, 0x109D56D8u, 0x1EDBA218u,
    0x0C10BF58u, 0x02564B98u, 0x341CE955u, 0x3A5A1D95u, 0x289100D5u, 0x26D7F415u,
    0x0D073A55u, 0x0341CE95u, 0x118AD3D5u, 0x1FCC2715u, 0x3F6ACD2Eu, 0x312C39EEu,
    0x23E724AEu, 0x2DA1D06Eu, 0x06711E2Eu, 0x0837EAEEu, 0x1AFCF7AEu, 0x14BA036Eu,
    0x0F28304Fu, 0x016EC48Fu, 0x13A5D9CFu, 0x1DE32D0Fu, 0x3633E34Fu, 0x3875178Fu,
    0x2ABE0ACFu, 0x24F8FE0Fu, 0x045E1434u, 0x0A18E0F4u, 0x18D3FDB4u, 0x16950974u,
    0x3D45C734u, 0x330333F4u, 0x21C82EB4u, 0x2F8EDA74u, 0x19C478B9u, 0x17828C79u,
    0x05499139u, 0x0B0F65F9u, 0x20DFABB9u, 0x2E995F79u, 0x3C524239u, 0x3214B6F9u,
    0x12B25CC2u, 0x1CF4A802u, 0x0E3FB542u, 0x00794182u, 0x2BA98FC2u, 0x25EF7B02u,
    0x37246642u, 0x39629282u, 0x3CA0C13Du, 0x32E635FDu, 0x202D28BDu, 0x2E6BDC7Du,
    0x05BB123Du, 0x0BFDE6FDu, 0x1936FBBDu, 0x17700F7Du, 0x37D6E546u, 0x39901186u,
    0x2B5B0CC6u, 0x251DF806u, 0x0ECD3646u, 0x008BC286u, 0x1240DFC6u, 0x1C062B06u,
    0x2A4C89CBu, 0x240A7D0Bu, 0x36C1604Bu, 0x3887948Bu, 0x13575ACBu, 0x1D11AE0Bu,
    0x0FDAB34Bu, 0x019C478Bu, 0x213AADB0u, 0x2F7C5970u, 0x3DB74430u, 0x33F1B0F0u,
    0x18217EB0u, 0x16678A70u, 0x04AC9730u, 0x0AEA63F0u, 0x117850D1u, 0x1F3EA411u,
    0x0DF5B951u, 0x03B34D91u, 0x286383D1u, 0x26257711u, 0x34EE6A51u, 0x3AA89E91u,
    0x1A0E74AAu, 0x1448806Au, 0x06839D2Au, 0x08C569EAu, 0x2315A7AAu, 0x2D53536Au,
    0x3F984E2Au, 0x31DEBAEAu, 0x07941827u, 0x09D2ECE7u, 0x1B19F1A7u, 0x155F0567u,
    0x3E8FCB27u, 0x30C93FE7u, 0x220222A7u, 0x2C44D667u, 0x0CE23C5Cu, 0x02A4C89Cu,
    0x106FD5DCu, 0x1E29211Cu, 0x35F9EF5Cu, 0x3BBF1B9Cu, 0x297406DCu, 0x2732F21Cu,
    0x1E50609Eu, 0x1016945Eu, 0x02DD891Eu, 0x0C9B7DDEu, 0x274BB39Eu, 0x290D475Eu,
    0x3BC65A1Eu, 0x3580AEDEu, 0x152644E5u, 0x1B60B025u, 0x09ABAD65u, 0x07ED59A5u,
    0x2C3D97E5u, 0x227B6325u, 0x30B07E65u, 0x3EF68AA5u, 0x08BC2868u, 0x06FADCA8u,
    0x1431C1E8u, 0x1A773528u, 0x31A7FB68u, 0x3FE10FA8u, 0x2D2A12E8u, 0x236CE628u,
    0x03CA0C13u, 0x0D8CF8D3u, 0x1F47E593u, 0x11011153u, 0x3AD1DF13u, 0x34972BD3u,
    0x265C3693u, 0x281AC253u, 0x3388F172u, 0x3DCE05B2u, 0x2F0518F2u, 0x2143EC32u,
    0x0A932272u, 0x04D5D6B2u, 0x161ECBF2u, 0x18583F32u, 0x38FED509u, 0x36B821C9u,
    0x24733C89u, 0x2A35C849u, 0x01E50609u, 0x0FA3F2C9u, 0x1D68EF89u, 0x132E1B49u,
    0x2564B984u, 0x2B224D44u, 0x39E95004u, 0x37AFA4C4u, 0x1C7F6A84u, 0x12399E44u,
    0x00F28304u, 0x0EB477C4u, 0x2E129DFFu, 0x2054693Fu, 0x329F747Fu, 0x3CD980BFu,
    0x17094EFFu, 0x194FBA3Fu, 0x0B84A77Fu, 0x05C253BFu,
};
inline uint32_t crcCellTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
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
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixer> voices_;
};

// PixelTable: reflected CRC table for polynomial 0xB59DE3E3.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x1E572E0Au, 0x3CAE5C14u, 0x22F9721Eu, 0x795CB828u, 0x670B9622u,
    0x45F2E43Cu, 0x5BA5CA36u, 0xF2B97050u, 0xECEE5E5Au, 0xCE172C44u, 0xD040024Eu,
    0x8BE5C878u, 0x95B2E672u, 0xB74B946Cu, 0xA91CBA66u, 0x8E492767u, 0x901E096Du,
    0xB2E77B73u, 0xACB05579u, 0xF7159F4Fu, 0xE942B145u, 0xCBBBC35Bu, 0xD5ECED51u,
    0x7CF05737u, 0x62A7793Du, 0x405E0B23u, 0x5E092529u, 0x05ACEF1Fu, 0x1BFBC115u,
    0x3902B30Bu, 0x27559D01u, 0x77A98909u, 0x69FEA703u, 0x4B07D51Du, 0x5550FB17u,
    0x0EF53121u, 0x10A21F2Bu, 0x325B6D35u, 0x2C0C433Fu, 0x8510F959u, 0x9B47D753u,
    0xB9BEA54Du, 0xA7E98B47u, 0xFC4C4171u, 0xE21B6F7Bu, 0xC0E21D65u, 0xDEB5336Fu,
    0xF9E0AE6Eu, 0xE7B78064u, 0xC54EF27Au, 0xDB19DC70u, 0x80BC1646u, 0x9EEB384Cu,
    0xBC124A52u, 0xA2456458u, 0x0B59DE3Eu, 0x150EF034u, 0x37F7822Au, 0x29A0AC20u,
    0x72056616u, 0x6C52481Cu, 0x4EAB3A02u, 0x50FC1408u, 0xEF531212u, 0xF1043C18u,
    0xD3FD4E06u, 0xCDAA600Cu, 0x960FAA3Au, 0x88588430u, 0xAAA1F62Eu, 0xB4F6D824u,
    0x1DEA6242u, 0x03BD4C48u, 0x21443E56u, 0x3F13105Cu, 0x64B6DA6Au, 0x7AE1F460u,
    0x5818867Eu, 0x464FA874u, 0x611A3575u, 0x7F4D1B7Fu, 0x5DB46961u, 0x43E3476Bu,
    0x18468D5Du, 0x0611A357u, 0x24E8D149u, 0x3ABFFF43u, 0x93A34525u, 0x8DF46B2Fu,
    0xAF0D1931u, 0xB15A373Bu, 0xEAFFFD0Du, 0xF4A8D307u, 0xD651A119u, 0xC8068F13u,
    0x98FA9B1Bu, 0x86ADB511u, 0xA454C70Fu, 0xBA03E905u, 0xE1A62333u, 0xFFF10D39u,
    0xDD087F27u, 0xC35F512Du, 0x6A43EB4Bu, 0x7414C541u, 0x56EDB75Fu, 0x48BA9955u,
    0x131F5363u, 0x0D487D69u, 0x2FB10F77u, 0x31E6217Du, 0x16B3BC7Cu, 0x08E49276u,
    0x2A1DE068u, 0x344ACE62u, 0x6FEF0454u, 0x71B82A5Eu, 0x53415840u, 0x4D16764Au,
    0xE40ACC2Cu, 0xFA5DE226u, 0xD8A49038u, 0xC6F3BE32u, 0x9D567404u, 0x83015A0Eu,
    0xA1F82810u, 0xBFAF061Au, 0xB59DE3E3u, 0xABCACDE9u, 0x8933BFF7u, 0x976491FDu,
    0xCCC15BCBu, 0xD29675C1u, 0xF06F07DFu, 0xEE3829D5u, 0x472493B3u, 0x5973BDB9u,
    0x7B8ACFA7u, 0x65DDE1ADu, 0x3E782B9Bu, 0x202F0591u, 0x02D6778Fu, 0x1C815985u,
    0x3BD4C484u, 0x2583EA8Eu, 0x077A9890u, 0x192DB69Au, 0x42887CACu, 0x5CDF52A6u,
    0x7E2620B8u, 0x60710EB2u, 0xC96DB4D4u, 0xD73A9ADEu, 0xF5C3E8C0u, 0xEB94C6CAu,
    0xB0310CFCu, 0xAE6622F6u, 0x8C9F50E8u, 0x92C87EE2u, 0xC2346AEAu, 0xDC6344E0u,
    0xFE9A36FEu, 0xE0CD18F4u, 0xBB68D2C2u, 0xA53FFCC8u, 0x87C68ED6u, 0x9991A0DCu,
    0x308D1ABAu, 0x2EDA34B0u, 0x0C2346AEu, 0x127468A4u, 0x49D1A292u, 0x57868C98u,
    0x757FFE86u, 0x6B28D08Cu, 0x4C7D4D8Du, 0x522A6387u, 0x70D31199u, 0x6E843F93u,
    0x3521F5A5u, 0x2B76DBAFu, 0x098FA9B1u, 0x17D887BBu, 0xBEC43DDDu, 0xA09313D7u,
    0x826A61C9u, 0x9C3D4FC3u, 0xC79885F5u, 0xD9CFABFFu, 0xFB36D9E1u, 0xE561F7EBu,
    0x5ACEF1F1u, 0x4499DFFBu, 0x6660ADE5u, 0x783783EFu, 0x239249D9u, 0x3DC567D3u,
    0x1F3C15CDu, 0x016B3BC7u, 0xA87781A1u, 0xB620AFABu, 0x94D9DDB5u, 0x8A8EF3BFu,
    0xD12B3989u, 0xCF7C1783u, 0xED85659Du, 0xF3D24B97u, 0xD487D696u, 0xCAD0F89Cu,
    0xE8298A82u, 0xF67EA488u, 0xADDB6EBEu, 0xB38C40B4u, 0x917532AAu, 0x8F221CA0u,
    0x263EA6C6u, 0x386988CCu, 0x1A90FAD2u, 0x04C7D4D8u, 0x5F621EEEu, 0x413530E4u,
    0x63CC42FAu, 0x7D9B6CF0u, 0x2D6778F8u, 0x333056F2u, 0x11C924ECu, 0x0F9E0AE6u,
    0x543BC0D0u, 0x4A6CEEDAu, 0x68959CC4u, 0x76C2B2CEu, 0xDFDE08A8u, 0xC18926A2u,
    0xE37054BCu, 0xFD277AB6u, 0xA682B080u, 0xB8D59E8Au, 0x9A2CEC94u, 0x847BC29Eu,
    0xA32E5F9Fu, 0xBD797195u, 0x9F80038Bu, 0x81D72D81u, 0xDA72E7B7u, 0xC425C9BDu,
    0xE6DCBBA3u, 0xF88B95A9u, 0x51972FCFu, 0x4FC001C5u, 0x6D3973DBu, 0x736E5DD1u,
    0x28CB97E7u, 0x369CB9EDu, 0x1465CBF3u, 0x0A32E5F9u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochCodecShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochCodecShared {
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

// PacketTableLocal: reflected CRC table for polynomial 0x59F95829.
static const uint32_t kPacketTableLocal[256] = {
    0x00000000u, 0x65FFEAA4u, 0x780D651Bu, 0x1DF28FBFu, 0x43E87A65u, 0x261790C1u,
    0x3BE51F7Eu, 0x5E1AF5DAu, 0x34224499u, 0x51DDAE3Du, 0x4C2F2182u, 0x29D0CB26u,
    0x77CA3EFCu, 0x1235D458u, 0x0FC75BE7u, 0x6A38B143u, 0x68448932u, 0x0DBB6396u,
    0x1049EC29u, 0x75B6068Du, 0x2BACF357u, 0x4E5319F3u, 0x53A1964Cu, 0x365E7CE8u,
    0x5C66CDABu, 0x3999270Fu, 0x246BA8B0u, 0x41944214u, 0x1F8EB7CEu, 0x7A715D6Au,
    0x6783D2D5u, 0x027C3871u, 0x637BA237u, 0x06844893u, 0x1B76C72Cu, 0x7E892D88u,
    0x2093D852u, 0x456C32F6u, 0x589EBD49u, 0x3D6157EDu, 0x5759E6AEu, 0x32A60C0Au,
    0x2F5483B5u, 0x4AAB6911u, 0x14B19CCBu, 0x714E766Fu, 0x6CBCF9D0u, 0x09431374u,
    0x0B3F2B05u, 0x6EC0C1A1u, 0x73324E1Eu, 0x16CDA4BAu, 0x48D75160u, 0x2D28BBC4u,
    0x30DA347Bu, 0x5525DEDFu, 0x3F1D6F9Cu, 0x5AE28538u, 0x47100A87u, 0x22EFE023u,
    0x7CF515F9u, 0x190AFF5Du, 0x04F870E2u, 0x61079A46u, 0x7505F43Du, 0x10FA1E99u,
    0x0D089126u, 0x68F77B82u, 0x36ED8E58u, 0x531264FCu, 0x4EE0EB43u, 0x2B1F01E7u,
    0x4127B0A4u, 0x24D85A00u, 0x392AD5BFu, 0x5CD53F1Bu, 0x02CFCAC1u, 0x67302065u,
    0x7AC2AFDAu, 0x1F3D457Eu, 0x1D417D0Fu, 0x78BE97ABu, 0x654C1814u, 0x00B3F2B0u,
    0x5EA9076Au, 0x3B56EDCEu, 0x26A46271u, 0x435B88D5u, 0x29633996u, 0x4C9CD332u,
    0x516E5C8Du, 0x3491B629u, 0x6A8B43F3u, 0x0F74A957u, 0x128626E8u, 0x7779CC4Cu,
    0x167E560Au, 0x7381BCAEu, 0x6E733311u, 0x0B8CD9B5u, 0x55962C6Fu, 0x3069C6CBu,
    0x2D9B4974u, 0x4864A3D0u, 0x225C1293u, 0x47A3F837u, 0x5A517788u, 0x3FAE9D2Cu,
    0x61B468F6u, 0x044B8252u, 0x19B90DEDu, 0x7C46E749u, 0x7E3ADF38u, 0x1BC5359Cu,
    0x0637BA23u, 0x63C85087u, 0x3DD2A55Du, 0x582D4FF9u, 0x45DFC046u, 0x20202AE2u,
    0x4A189BA1u, 0x2FE77105u, 0x3215FEBAu, 0x57EA141Eu, 0x09F0E1C4u, 0x6C0F0B60u,
    0x71FD84DFu, 0x14026E7Bu, 0x59F95829u, 0x3C06B28Du, 0x21F43D32u, 0x440BD796u,
    0x1A11224Cu, 0x7FEEC8E8u, 0x621C4757u, 0x07E3ADF3u, 0x6DDB1CB0u, 0x0824F614u,
    0x15D679ABu, 0x7029930Fu, 0x2E3366D5u, 0x4BCC8C71u, 0x563E03CEu, 0x33C1E96Au,
    0x31BDD11Bu, 0x54423BBFu, 0x49B0B400u, 0x2C4F5EA4u, 0x7255AB7Eu, 0x17AA41DAu,
    0x0A58CE65u, 0x6FA724C1u, 0x059F9582u, 0x60607F26u, 0x7D92F099u, 0x186D1A3Du,
    0x4677EFE7u, 0x23880543u, 0x3E7A8AFCu, 0x5B856058u, 0x3A82FA1Eu, 0x5F7D10BAu,
    0x428F9F05u, 0x277075A1u, 0x796A807Bu, 0x1C956ADFu, 0x0167E560u, 0x64980FC4u,
    0x0EA0BE87u, 0x6B5F5423u, 0x76ADDB9Cu, 0x13523138u, 0x4D48C4E2u, 0x28B72E46u,
    0x3545A1F9u, 0x50BA4B5Du, 0x52C6732Cu, 0x37399988u, 0x2ACB1637u, 0x4F34FC93u,
    0x112E0949u, 0x74D1E3EDu, 0x69236C52u, 0x0CDC86F6u, 0x66E437B5u, 0x031BDD11u,
    0x1EE952AEu, 0x7B16B80Au, 0x250C4DD0u, 0x40F3A774u, 0x5D0128CBu, 0x38FEC26Fu,
    0x2CFCAC14u, 0x490346B0u, 0x54F1C90Fu, 0x310E23ABu, 0x6F14D671u, 0x0AEB3CD5u,
    0x1719B36Au, 0x72E659CEu, 0x18DEE88Du, 0x7D210229u, 0x60D38D96u, 0x052C6732u,
    0x5B3692E8u, 0x3EC9784Cu, 0x233BF7F3u, 0x46C41D57u, 0x44B82526u, 0x2147CF82u,
    0x3CB5403Du, 0x594AAA99u, 0x07505F43u, 0x62AFB5E7u, 0x7F5D3A58u, 0x1AA2D0FCu,
    0x709A61BFu, 0x15658B1Bu, 0x089704A4u, 0x6D68EE00u, 0x33721BDAu, 0x568DF17Eu,
    0x4B7F7EC1u, 0x2E809465u, 0x4F870E23u, 0x2A78E487u, 0x378A6B38u, 0x5275819Cu,
    0x0C6F7446u, 0x69909EE2u, 0x7462115Du, 0x119DFBF9u, 0x7BA54ABAu, 0x1E5AA01Eu,
    0x03A82FA1u, 0x6657C505u, 0x384D30DFu, 0x5DB2DA7Bu, 0x404055C4u, 0x25BFBF60u,
    0x27C38711u, 0x423C6DB5u, 0x5FCEE20Au, 0x3A3108AEu, 0x642BFD74u, 0x01D417D0u,
    0x1C26986Fu, 0x79D972CBu, 0x13E1C388u, 0x761E292Cu, 0x6BECA693u, 0x0E134C37u,
    0x5009B9EDu, 0x35F65349u, 0x2804DCF6u, 0x4DFB3652u,
};
inline uint32_t crcPacketTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTableLinear: reflected CRC table for polynomial 0xF2E8D8FB.
static const uint32_t kInputTableLinear[256] = {
    0x00000000u, 0xBA267DE5u, 0x919D4A3Du, 0x2BBB37D8u, 0xC6EB258Du, 0x7CCD5868u,
    0x57766FB0u, 0xED501255u, 0x6807FAEDu, 0xD2218708u, 0xF99AB0D0u, 0x43BCCD35u,
    0xAEECDF60u, 0x14CAA285u, 0x3F71955Du, 0x8557E8B8u, 0xD00FF5DAu, 0x6A29883Fu,
    0x4192BFE7u, 0xFBB4C202u, 0x16E4D057u, 0xACC2ADB2u, 0x87799A6Au, 0x3D5FE78Fu,
    0xB8080F37u, 0x022E72D2u, 0x2995450Au, 0x93B338EFu, 0x7EE32ABAu, 0xC4C5575Fu,
    0xEF7E6087u, 0x55581D62u, 0x45CE5A43u, 0xFFE827A6u, 0xD453107Eu, 0x6E756D9Bu,
    0x83257FCEu, 0x3903022Bu, 0x12B835F3u, 0xA89E4816u, 0x2DC9A0AEu, 0x97EFDD4Bu,
    0xBC54EA93u, 0x06729776u, 0xEB228523u, 0x5104F8C6u, 0x7ABFCF1Eu, 0xC099B2FBu,
    0x95C1AF99u, 0x2FE7D27Cu, 0x045CE5A4u, 0xBE7A9841u, 0x532A8A14u, 0xE90CF7F1u,
    0xC2B7C029u, 0x7891BDCCu, 0xFDC65574u, 0x47E02891u, 0x6C5B1F49u, 0xD67D62ACu,
    0x3B2D70F9u, 0x810B0D1Cu, 0xAAB03AC4u, 0x10964721u, 0x8B9CB486u, 0x31BAC963u,
    0x1A01FEBBu, 0xA027835Eu, 0x4D77910Bu, 0xF751ECEEu, 0xDCEADB36u, 0x66CCA6D3u,
    0xE39B4E6Bu, 0x59BD338Eu, 0x72060456u, 0xC82079B3u, 0x25706BE6u, 0x9F561603u,
    0xB4ED21DBu, 0x0ECB5C3Eu, 0x5B93415Cu, 0xE1B53CB9u, 0xCA0E0B61u, 0x70287684u,
    0x9D7864D1u, 0x275E1934u, 0x0CE52EECu, 0xB6C35309u, 0x3394BBB1u, 0x89B2C654u,
    0xA209F18Cu, 0x182F8C69u, 0xF57F9E3Cu, 0x4F59E3D9u, 0x64E2D401u, 0xDEC4A9E4u,
    0xCE52EEC5u, 0x74749320u, 0x5FCFA4F8u, 0xE5E9D91Du, 0x08B9CB48u, 0xB29FB6ADu,
    0x99248175u, 0x2302FC90u, 0xA6551428u, 0x1C7369CDu, 0x37C85E15u, 0x8DEE23F0u,
    0x60BE31A5u, 0xDA984C40u, 0xF1237B98u, 0x4B05067Du, 0x1E5D1B1Fu, 0xA47B66FAu,
    0x8FC05122u, 0x35E62CC7u, 0xD8B63E92u, 0x62904377u, 0x492B74AFu, 0xF30D094Au,
    0x765AE1F2u, 0xCC7C9C17u, 0xE7C7ABCFu, 0x5DE1D62Au, 0xB0B1C47Fu, 0x0A97B99Au,
    0x212C8E42u, 0x9B0AF3A7u, 0xF2E8D8FBu, 0x48CEA51Eu, 0x637592C6u, 0xD953EF23u,
    0x3403FD76u, 0x8E258093u, 0xA59EB74Bu, 0x1FB8CAAEu, 0x9AEF2216u, 0x20C95FF3u,
    0x0B72682Bu, 0xB15415CEu, 0x5C04079Bu, 0xE6227A7Eu, 0xCD994DA6u, 0x77BF3043u,
    0x22E72D21u, 0x98C150C4u, 0xB37A671Cu, 0x095C1AF9u, 0xE40C08ACu, 0x5E2A7549u,
    0x75914291u, 0xCFB73F74u, 0x4AE0D7CCu, 0xF0C6AA29u, 0xDB7D9DF1u, 0x615BE014u,
    0x8C0BF241u, 0x362D8FA4u, 0x1D96B87Cu, 0xA7B0C599u, 0xB72682B8u, 0x0D00FF5Du,
    0x26BBC885u, 0x9C9DB560u, 0x71CDA735u, 0xCBEBDAD0u, 0xE050ED08u, 0x5A7690EDu,
    0xDF217855u, 0x650705B0u, 0x4EBC3268u, 0xF49A4F8Du, 0x19CA5DD8u, 0xA3EC203Du,
    0x885717E5u, 0x32716A00u, 0x67297762u, 0xDD0F0A87u, 0xF6B43D5Fu, 0x4C9240BAu,
    0xA1C252EFu, 0x1BE42F0Au, 0x305F18D2u, 0x8A796537u, 0x0F2E8D8Fu, 0xB508F06Au,
    0x9EB3C7B2u, 0x2495BA57u, 0xC9C5A802u, 0x73E3D5E7u, 0x5858E23Fu, 0xE27E9FDAu,
    0x79746C7Du, 0xC3521198u, 0xE8E92640u, 0x52CF5BA5u, 0xBF9F49F0u, 0x05B93415u,
    0x2E0203CDu, 0x94247E28u, 0x11739690u, 0xAB55EB75u, 0x80EEDCADu, 0x3AC8A148u,
    0xD798B31Du, 0x6DBECEF8u, 0x4605F920u, 0xFC2384C5u, 0xA97B99A7u, 0x135DE442u,
    0x38E6D39Au, 0x82C0AE7Fu, 0x6F90BC2Au, 0xD5B6C1CFu, 0xFE0DF617u, 0x442B8BF2u,
    0xC17C634Au, 0x7B5A1EAFu, 0x50E12977u, 0xEAC75492u, 0x079746C7u, 0xBDB13B22u,
    0x960A0CFAu, 0x2C2C711Fu, 0x3CBA363Eu, 0x869C4BDBu, 0xAD277C03u, 0x170101E6u,
    0xFA5113B3u, 0x40776E56u, 0x6BCC598Eu, 0xD1EA246Bu, 0x54BDCCD3u, 0xEE9BB136u,
    0xC52086EEu, 0x7F06FB0Bu, 0x9256E95Eu, 0x287094BBu, 0x03CBA363u, 0xB9EDDE86u,
    0xECB5C3E4u, 0x5693BE01u, 0x7D2889D9u, 0xC70EF43Cu, 0x2A5EE669u, 0x90789B8Cu,
    0xBBC3AC54u, 0x01E5D1B1u, 0x84B23909u, 0x3E9444ECu, 0x152F7334u, 0xAF090ED1u,
    0x42591C84u, 0xF87F6161u, 0xD3C456B9u, 0x69E22B5Cu,
};
inline uint32_t crcInputTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleTableShared: reflected CRC table for polynomial 0x8C628389.
static const uint32_t kHandleTableShared[256] = {
    0x00000000u, 0xA0F65046u, 0x5929A79Fu, 0xF9DFF7D9u, 0xB2534F3Eu, 0x12A51F78u,
    0xEB7AE8A1u, 0x4B8CB8E7u, 0x7C63996Fu, 0xDC95C929u, 0x254A3EF0u, 0x85BC6EB6u,
    0xCE30D651u, 0x6EC68617u, 0x971971CEu, 0x37EF2188u, 0xF8C732DEu, 0x58316298u,
    0xA1EE9541u, 0x0118C507u, 0x4A947DE0u, 0xEA622DA6u, 0x13BDDA7Fu, 0xB34B8A39u,
    0x84A4ABB1u, 0x2452FBF7u, 0xDD8D0C2Eu, 0x7D7B5C68u, 0x36F7E48Fu, 0x9601B4C9u,
    0x6FDE4310u, 0xCF281356u, 0xE94B62AFu, 0x49BD32E9u, 0xB062C530u, 0x10949576u,
    0x5B182D91u, 0xFBEE7DD7u, 0x02318A0Eu, 0xA2C7DA48u, 0x9528FBC0u, 0x35DEAB86u,
    0xCC015C5Fu, 0x6CF70C19u, 0x277BB4FEu, 0x878DE4B8u, 0x7E521361u, 0xDEA44327u,
    0x118C5071u, 0xB17A0037u, 0x48A5F7EEu, 0xE853A7A8u, 0xA3DF1F4Fu, 0x03294F09u,
    0xFAF6B8D0u, 0x5A00E896u, 0x6DEFC91Eu, 0xCD199958u, 0x34C66E81u, 0x94303EC7u,
    0xDFBC8620u, 0x7F4AD666u, 0x869521BFu, 0x266371F9u, 0xCA53C24Du, 0x6AA5920Bu,
    0x937A65D2u, 0x338C3594u, 0x78008D73u, 0xD8F6DD35u, 0x21292AECu, 0x81DF7AAAu,
    0xB6305B22u, 0x16C60B64u, 0xEF19FCBDu, 0x4FEFACFBu, 0x0463141Cu, 0xA495445Au,
    0x5D4AB383u, 0xFDBCE3C5u, 0x3294F093u, 0x9262A0D5u, 0x6BBD570Cu, 0xCB4B074Au,
    0x80C7BFADu, 0x2031EFEBu, 0xD9EE1832u, 0x79184874u, 0x4EF769FCu, 0xEE0139BAu,
    0x17DECE63u, 0xB7289E25u, 0xFCA426C2u, 0x5C527684u, 0xA58D815Du, 0x057BD11Bu,
    0x2318A0E2u, 0x83EEF0A4u, 0x7A31077Du, 0xDAC7573Bu, 0x914BEFDCu, 0x31BDBF9Au,
    0xC8624843u, 0x68941805u, 0x5F7B398Du, 0xFF8D69CBu, 0x06529E12u, 0xA6A4CE54u,
    0xED2876B3u, 0x4DDE26F5u, 0xB401D12Cu, 0x14F7816Au, 0xDBDF923Cu, 0x7B29C27Au,
    0x82F635A3u, 0x220065E5u, 0x698CDD02u, 0xC97A8D44u, 0x30A57A9Du, 0x90532ADBu,
    0xA7BC0B53u, 0x074A5B15u, 0xFE95ACCCu, 0x5E63FC8Au, 0x15EF446Du, 0xB519142Bu,
    0x4CC6E3F2u, 0xEC30B3B4u, 0x8C628389u, 0x2C94D3CFu, 0xD54B2416u, 0x75BD7450u,
    0x3E31CCB7u, 0x9EC79CF1u, 0x67186B28u, 0xC7EE3B6Eu, 0xF0011AE6u, 0x50F74AA0u,
    0xA928BD79u, 0x09DEED3Fu, 0x425255D8u, 0xE2A4059Eu, 0x1B7BF247u, 0xBB8DA201u,
    0x74A5B157u, 0xD453E111u, 0x2D8C16C8u, 0x8D7A468Eu, 0xC6F6FE69u, 0x6600AE2Fu,
    0x9FDF59F6u, 0x3F2909B0u, 0x08C62838u, 0xA830787Eu, 0x51EF8FA7u, 0xF119DFE1u,
    0xBA956706u, 0x1A633740u, 0xE3BCC099u, 0x434A90DFu, 0x6529E126u, 0xC5DFB160u,
    0x3C0046B9u, 0x9CF616FFu, 0xD77AAE18u, 0x778CFE5Eu, 0x8E530987u, 0x2EA559C1u,
    0x194A7849u, 0xB9BC280Fu, 0x4063DFD6u, 0xE0958F90u, 0xAB193777u, 0x0BEF6731u,
    0xF23090E8u, 0x52C6C0AEu, 0x9DEED3F8u, 0x3D1883BEu, 0xC4C77467u, 0x64312421u,
    0x2FBD9CC6u, 0x8F4BCC80u, 0x76943B59u, 0xD6626B1Fu, 0xE18D4A97u, 0x417B1AD1u,
    0xB8A4ED08u, 0x1852BD4Eu, 0x53DE05A9u, 0xF32855EFu, 0x0AF7A236u, 0xAA01F270u,
    0x463141C4u, 0xE6C71182u, 0x1F18E65Bu, 0xBFEEB61Du, 0xF4620EFAu, 0x54945EBCu,
    0xAD4BA965u, 0x0DBDF923u, 0x3A52D8ABu, 0x9AA488EDu, 0x637B7F34u, 0xC38D2F72u,
    0x88019795u, 0x28F7C7D3u, 0xD128300Au, 0x71DE604Cu, 0xBEF6731Au, 0x1E00235Cu,
    0xE7DFD485u, 0x472984C3u, 0x0CA53C24u, 0xAC536C62u, 0x558C9BBBu, 0xF57ACBFDu,
    0xC295EA75u, 0x6263BA33u, 0x9BBC4DEAu, 0x3B4A1DACu, 0x70C6A54Bu, 0xD030F50Du,
    0x29EF02D4u, 0x89195292u, 0xAF7A236Bu, 0x0F8C732Du, 0xF65384F4u, 0x56A5D4B2u,
    0x1D296C55u, 0xBDDF3C13u, 0x4400CBCAu, 0xE4F69B8Cu, 0xD319BA04u, 0x73EFEA42u,
    0x8A301D9Bu, 0x2AC64DDDu, 0x614AF53Au, 0xC1BCA57Cu, 0x386352A5u, 0x989502E3u,
    0x57BD11B5u, 0xF74B41F3u, 0x0E94B62Au, 0xAE62E66Cu, 0xE5EE5E8Bu, 0x45180ECDu,
    0xBCC7F914u, 0x1C31A952u, 0x2BDE88DAu, 0x8B28D89Cu, 0x72F72F45u, 0xD2017F03u,
    0x998DC7E4u, 0x397B97A2u, 0xC0A4607Bu, 0x6052303Du,
};
inline uint32_t crcHandleTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellTable: reflected CRC table for polynomial 0x67D284BD.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x1B9ADA11u, 0x3735B422u, 0x2CAF6E33u, 0x6E6B6844u, 0x75F1B255u,
    0x595EDC66u, 0x42C40677u, 0x1373D9F3u, 0x08E903E2u, 0x24466DD1u, 0x3FDCB7C0u,
    0x7D18B1B7u, 0x66826BA6u, 0x4A2D0595u, 0x51B7DF84u, 0x26E7B3E6u, 0x3D7D69F7u,
    0x11D207C4u, 0x0A48DDD5u, 0x488CDBA2u, 0x531601B3u, 0x7FB96F80u, 0x6423B591u,
    0x35946A15u, 0x2E0EB004u, 0x02A1DE37u, 0x193B0426u, 0x5BFF0251u, 0x4065D840u,
    0x6CCAB673u, 0x77506C62u, 0x4DCF67CCu, 0x5655BDDDu, 0x7AFAD3EEu, 0x616009FFu,
    0x23A40F88u, 0x383ED599u, 0x1491BBAAu, 0x0F0B61BBu, 0x5EBCBE3Fu, 0x4526642Eu,
    0x69890A1Du, 0x7213D00Cu, 0x30D7D67Bu, 0x2B4D0C6Au, 0x07E26259u, 0x1C78B848u,
    0x6B28D42Au, 0x70B20E3Bu, 0x5C1D6008u, 0x4787BA19u, 0x0543BC6Eu, 0x1ED9667Fu,
    0x3276084Cu, 0x29ECD25Du, 0x785B0DD9u, 0x63C1D7C8u, 0x4F6EB9FBu, 0x54F463EAu,
    0x1630659Du, 0x0DAABF8Cu, 0x2105D1BFu, 0x3A9F0BAEu, 0x543BC6E3u, 0x4FA11CF2u,
    0x630E72C1u, 0x7894A8D0u, 0x3A50AEA7u, 0x21CA74B6u, 0x0D651A85u, 0x16FFC094u,
    0x47481F10u, 0x5CD2C501u, 0x707DAB32u, 0x6BE77123u, 0x29237754u, 0x32B9AD45u,
    0x1E16C376u, 0x058C1967u, 0x72DC7505u, 0x6946AF14u, 0x45E9C127u, 0x5E731B36u,
    0x1CB71D41u, 0x072DC750u, 0x2B82A963u, 0x30187372u, 0x61AFACF6u, 0x7A3576E7u,
    0x569A18D4u, 0x4D00C2C5u, 0x0FC4C4B2u, 0x145E1EA3u, 0x38F17090u, 0x236BAA81u,
    0x19F4A12Fu, 0x026E7B3Eu, 0x2EC1150Du, 0x355BCF1Cu, 0x779FC96Bu, 0x6C05137Au,
    0x40AA7D49u, 0x5B30A758u, 0x0A8778DCu, 0x111DA2CDu, 0x3DB2CCFEu, 0x262816EFu,
    0x64EC1098u, 0x7F76CA89u, 0x53D9A4BAu, 0x48437EABu, 0x3F1312C9u, 0x2489C8D8u,
    0x0826A6EBu, 0x13BC7CFAu, 0x51787A8Du, 0x4AE2A09Cu, 0x664DCEAFu, 0x7DD714BEu,
    0x2C60CB3Au, 0x37FA112Bu, 0x1B557F18u, 0x00CFA509u, 0x420BA37Eu, 0x5991796Fu,
    0x753E175Cu, 0x6EA4CD4Du, 0x67D284BDu, 0x7C485EACu, 0x50E7309Fu, 0x4B7DEA8Eu,
    0x09B9ECF9u, 0x122336E8u, 0x3E8C58DBu, 0x251682CAu, 0x74A15D4Eu, 0x6F3B875Fu,
    0x4394E96Cu, 0x580E337Du, 0x1ACA350Au, 0x0150EF1Bu, 0x2DFF8128u, 0x36655B39u,
    0x4135375Bu, 0x5AAFED4Au, 0x76008379u, 0x6D9A5968u, 0x2F5E5F1Fu, 0x34C4850Eu,
    0x186BEB3Du, 0x03F1312Cu, 0x5246EEA8u, 0x49DC34B9u, 0x65735A8Au, 0x7EE9809Bu,
    0x3C2D86ECu, 0x27B75CFDu, 0x0B1832CEu, 0x1082E8DFu, 0x2A1DE371u, 0x31873960u,
    0x1D285753u, 0x06B28D42u, 0x44768B35u, 0x5FEC5124u, 0x73433F17u, 0x68D9E506u,
    0x396E3A82u, 0x22F4E093u, 0x0E5B8EA0u, 0x15C154B1u, 0x570552C6u, 0x4C9F88D7u,
    0x6030E6E4u, 0x7BAA3CF5u, 0x0CFA5097u, 0x17608A86u, 0x3BCFE4B5u, 0x20553EA4u,
    0x629138D3u, 0x790BE2C2u, 0x55A48CF1u, 0x4E3E56E0u, 0x1F898964u, 0x04135375u,
    0x28BC3D46u, 0x3326E757u, 0x71E2E120u, 0x6A783B31u, 0x46D75502u, 0x5D4D8F13u,
    0x33E9425Eu, 0x2873984Fu, 0x04DCF67Cu, 0x1F462C6Du, 0x5D822A1Au, 0x4618F00Bu,
    0x6AB79E38u, 0x712D4429u, 0x209A9BADu, 0x3B0041BCu, 0x17AF2F8Fu, 0x0C35F59Eu,
    0x4EF1F3E9u, 0x556B29F8u, 0x79C447CBu, 0x625E9DDAu, 0x150EF1B8u, 0x0E942BA9u,
    0x223B459Au, 0x39A19F8Bu, 0x7B6599FCu, 0x60FF43EDu, 0x4C502DDEu, 0x57CAF7CFu,
    0x067D284Bu, 0x1DE7F25Au, 0x31489C69u, 0x2AD24678u, 0x6816400Fu, 0x738C9A1Eu,
    0x5F23F42Du, 0x44B92E3Cu, 0x7E262592u, 0x65BCFF83u, 0x491391B0u, 0x52894BA1u,
    0x104D4DD6u, 0x0BD797C7u, 0x2778F9F4u, 0x3CE223E5u, 0x6D55FC61u, 0x76CF2670u,
    0x5A604843u, 0x41FA9252u, 0x033E9425u, 0x18A44E34u, 0x340B2007u, 0x2F91FA16u,
    0x58C19674u, 0x435B4C65u, 0x6FF42256u, 0x746EF847u, 0x36AAFE30u, 0x2D302421u,
    0x019F4A12u, 0x1A059003u, 0x4BB24F87u, 0x50289596u, 0x7C87FBA5u, 0x671D21B4u,
    0x25D927C3u, 0x3E43FDD2u, 0x12EC93E1u, 0x097649F0u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class FrameModeSparse : uint16_t {
    Shared = 0,
    Occluded = 1,
    Resident = 2,
    Muted = 6,
    Corrected = 4,
    Culled = 10,
    Looping = 7,
    Stalled = 28,
    Queued = 16,
    Retired = 9,
    Sequenced = 40,
    Lost = 11,
    Unreliable = 48,
    Interpolated = 26,
    Dynamic = 14,
    Ordered = 30,
    Duplicate = 64,
    Awake = 17,
    Resolved = 18,
    Late = 19,
    Predicted = 20,
    Sensor = 42,
    Evicted = 22,
    Clean = 23,
    Ducked = 24,
    Static = 25,
    Faded = 104,
    Visible = 27,
    Trigger = 29,
    Pending = 31,
    Dirty = 32,
    Idle = 33,
    Kinematic = 128,
    Open = 34,
    OneShot = 35,
    Locked = 70,
    Ready = 36,
    Acked = 37,
    Streaming = 38,
    Staged = 78
};
inline const char* toString(FrameModeSparse v) {
    switch (v) {
        case FrameModeSparse::Shared: return "Shared";
        case FrameModeSparse::Occluded: return "Occluded";
        case FrameModeSparse::Resident: return "Resident";
        case FrameModeSparse::Muted: return "Muted";
        case FrameModeSparse::Corrected: return "Corrected";
        case FrameModeSparse::Culled: return "Culled";
        case FrameModeSparse::Looping: return "Looping";
        case FrameModeSparse::Stalled: return "Stalled";
        case FrameModeSparse::Queued: return "Queued";
        case FrameModeSparse::Retired: return "Retired";
        case FrameModeSparse::Sequenced: return "Sequenced";
        case FrameModeSparse::Lost: return "Lost";
        case FrameModeSparse::Unreliable: return "Unreliable";
        case FrameModeSparse::Interpolated: return "Interpolated";
        case FrameModeSparse::Dynamic: return "Dynamic";
        case FrameModeSparse::Ordered: return "Ordered";
        case FrameModeSparse::Duplicate: return "Duplicate";
        case FrameModeSparse::Awake: return "Awake";
        case FrameModeSparse::Resolved: return "Resolved";
        case FrameModeSparse::Late: return "Late";
        case FrameModeSparse::Predicted: return "Predicted";
        case FrameModeSparse::Sensor: return "Sensor";
        case FrameModeSparse::Evicted: return "Evicted";
        case FrameModeSparse::Clean: return "Clean";
        case FrameModeSparse::Ducked: return "Ducked";
        case FrameModeSparse::Static: return "Static";
        case FrameModeSparse::Faded: return "Faded";
        case FrameModeSparse::Visible: return "Visible";
        case FrameModeSparse::Trigger: return "Trigger";
        case FrameModeSparse::Pending: return "Pending";
        case FrameModeSparse::Dirty: return "Dirty";
        case FrameModeSparse::Idle: return "Idle";
        case FrameModeSparse::Kinematic: return "Kinematic";
        case FrameModeSparse::Open: return "Open";
        case FrameModeSparse::OneShot: return "OneShot";
        case FrameModeSparse::Locked: return "Locked";
        case FrameModeSparse::Ready: return "Ready";
        case FrameModeSparse::Acked: return "Acked";
        case FrameModeSparse::Streaming: return "Streaming";
        case FrameModeSparse::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::audio
