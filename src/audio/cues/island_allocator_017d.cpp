// src/audio/cues/island_allocator_017d.cpp
// ath engine 41.30-beta -- audio/cues
#include <atomic>
#include <utility>
#include <new>
#include <cstring>
#include <cstdlib>

namespace ath::audio {

static constexpr const char* kBuild_017d = "41.30-beta";

// ChunkTable: reflected CRC table for polynomial 0x4910C5DF.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x253E0073u, 0x4A7C00E6u, 0x6F420095u, 0x06D98A73u, 0x23E78A00u,
    0x4CA58A95u, 0x699B8AE6u, 0x0DB314E6u, 0x288D1495u, 0x47CF1400u, 0x62F11473u,
    0x0B6A9E95u, 0x2E549EE6u, 0x41169E73u, 0x64289E00u, 0x1B6629CCu, 0x3E5829BFu,
    0x511A292Au, 0x74242959u, 0x1DBFA3BFu, 0x3881A3CCu, 0x57C3A359u, 0x72FDA32Au,
    0x16D53D2Au, 0x33EB3D59u, 0x5CA93DCCu, 0x79973DBFu, 0x100CB759u, 0x3532B72Au,
    0x5A70B7BFu, 0x7F4EB7CCu, 0x36CC5398u, 0x13F253EBu, 0x7CB0537Eu, 0x598E530Du,
    0x3015D9EBu, 0x152BD998u, 0x7A69D90Du, 0x5F57D97Eu, 0x3B7F477Eu, 0x1E41470Du,
    0x71034798u, 0x543D47EBu, 0x3DA6CD0Du, 0x1898CD7Eu, 0x77DACDEBu, 0x52E4CD98u,
    0x2DAA7A54u, 0x08947A27u, 0x67D67AB2u, 0x42E87AC1u, 0x2B73F027u, 0x0E4DF054u,
    0x610FF0C1u, 0x4431F0B2u, 0x20196EB2u, 0x05276EC1u, 0x6A656E54u, 0x4F5B6E27u,
    0x26C0E4C1u, 0x03FEE4B2u, 0x6CBCE427u, 0x4982E454u, 0x6D98A730u, 0x48A6A743u,
    0x27E4A7D6u, 0x02DAA7A5u, 0x6B412D43u, 0x4E7F2D30u, 0x213D2DA5u, 0x04032DD6u,
    0x602BB3D6u, 0x4515B3A5u, 0x2A57B330u, 0x0F69B343u, 0x66F239A5u, 0x43CC39D6u,
    0x2C8E3943u, 0x09B03930u, 0x76FE8EFCu, 0x53C08E8Fu, 0x3C828E1Au, 0x19BC8E69u,
    0x7027048Fu, 0x551904FCu, 0x3A5B0469u, 0x1F65041Au, 0x7B4D9A1Au, 0x5E739A69u,
    0x31319AFCu, 0x140F9A8Fu, 0x7D941069u, 0x58AA101Au, 0x37E8108Fu, 0x12D610FCu,
    0x5B54F4A8u, 0x7E6AF4DBu, 0x1128F44Eu, 0x3416F43Du, 0x5D8D7EDBu, 0x78B37EA8u,
    0x17F17E3Du, 0x32CF7E4Eu, 0x56E7E04Eu, 0x73D9E03Du, 0x1C9BE0A8u, 0x39A5E0DBu,
    0x503E6A3Du, 0x75006A4Eu, 0x1A426ADBu, 0x3F7C6AA8u, 0x4032DD64u, 0x650CDD17u,
    0x0A4EDD82u, 0x2F70DDF1u, 0x46EB5717u, 0x63D55764u, 0x0C9757F1u, 0x29A95782u,
    0x4D81C982u, 0x68BFC9F1u, 0x07FDC964u, 0x22C3C917u, 0x4B5843F1u, 0x6E664382u,
    0x01244317u, 0x241A4364u, 0x4910C5DFu, 0x6C2EC5ACu, 0x036CC539u, 0x2652C54Au,
    0x4FC94FACu, 0x6AF74FDFu, 0x05B54F4Au, 0x208B4F39u, 0x44A3D139u, 0x619DD14Au,
    0x0EDFD1DFu, 0x2BE1D1ACu, 0x427A5B4Au, 0x67445B39u, 0x08065BACu, 0x2D385BDFu,
    0x5276EC13u, 0x7748EC60u, 0x180AECF5u, 0x3D34EC86u, 0x54AF6660u, 0x71916613u,
    0x1ED36686u, 0x3BED66F5u, 0x5FC5F8F5u, 0x7AFBF886u, 0x15B9F813u, 0x3087F860u,
    0x591C7286u, 0x7C2272F5u, 0x13607260u, 0x365E7213u, 0x7FDC9647u, 0x5AE29634u,
    0x35A096A1u, 0x109E96D2u, 0x79051C34u, 0x5C3B1C47u, 0x33791CD2u, 0x16471CA1u,
    0x726F82A1u, 0x575182D2u, 0x38138247u, 0x1D2D8234u, 0x74B608D2u, 0x518808A1u,
    0x3ECA0834u, 0x1BF40847u, 0x64BABF8Bu, 0x4184BFF8u, 0x2EC6BF6Du, 0x0BF8BF1Eu,
    0x626335F8u, 0x475D358Bu, 0x281F351Eu, 0x0D21356Du, 0x6909AB6Du, 0x4C37AB1Eu,
    0x2375AB8Bu, 0x064BABF8u, 0x6FD0211Eu, 0x4AEE216Du, 0x25AC21F8u, 0x0092218Bu,
    0x248862EFu, 0x01B6629Cu, 0x6EF46209u, 0x4BCA627Au, 0x2251E89Cu, 0x076FE8EFu,
    0x682DE87Au, 0x4D13E809u, 0x293B7609u, 0x0C05767Au, 0x634776EFu, 0x4679769Cu,
    0x2FE2FC7Au, 0x0ADCFC09u, 0x659EFC9Cu, 0x40A0FCEFu, 0x3FEE4B23u, 0x1AD04B50u,
    0x75924BC5u, 0x50AC4BB6u, 0x3937C150u, 0x1C09C123u, 0x734BC1B6u, 0x5675C1C5u,
    0x325D5FC5u, 0x17635FB6u, 0x78215F23u, 0x5D1F5F50u, 0x3484D5B6u, 0x11BAD5C5u,
    0x7EF8D550u, 0x5BC6D523u, 0x12443177u, 0x377A3104u, 0x58383191u, 0x7D0631E2u,
    0x149DBB04u, 0x31A3BB77u, 0x5EE1BBE2u, 0x7BDFBB91u, 0x1FF72591u, 0x3AC925E2u,
    0x558B2577u, 0x70B52504u, 0x192EAFE2u, 0x3C10AF91u, 0x5352AF04u, 0x766CAF77u,
    0x092218BBu, 0x2C1C18C8u, 0x435E185Du, 0x6660182Eu, 0x0FFB92C8u, 0x2AC592BBu,
    0x4587922Eu, 0x60B9925Du, 0x04910C5Du, 0x21AF0C2Eu, 0x4EED0CBBu, 0x6BD30CC8u,
    0x0248862Eu, 0x2776865Du, 0x483486C8u, 0x6D0A86BBu,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// ShardStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ShardStore {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTable: reflected CRC table for polynomial 0xB96EA3F1.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0xA3898F67u, 0x35CE592Du, 0x9647D64Au, 0x6B9CB25Au, 0xC8153D3Du,
    0x5E52EB77u, 0xFDDB6410u, 0xD73964B4u, 0x74B0EBD3u, 0xE2F73D99u, 0x417EB2FEu,
    0xBCA5D6EEu, 0x1F2C5989u, 0x896B8FC3u, 0x2AE200A4u, 0xDCAF8E8Bu, 0x7F2601ECu,
    0xE961D7A6u, 0x4AE858C1u, 0xB7333CD1u, 0x14BAB3B6u, 0x82FD65FCu, 0x2174EA9Bu,
    0x0B96EA3Fu, 0xA81F6558u, 0x3E58B312u, 0x9DD13C75u, 0x600A5865u, 0xC383D702u,
    0x55C40148u, 0xF64D8E2Fu, 0xCB825AF5u, 0x680BD592u, 0xFE4C03D8u, 0x5DC58CBFu,
    0xA01EE8AFu, 0x039767C8u, 0x95D0B182u, 0x36593EE5u, 0x1CBB3E41u, 0xBF32B126u,
    0x2975676Cu, 0x8AFCE80Bu, 0x77278C1Bu, 0xD4AE037Cu, 0x42E9D536u, 0xE1605A51u,
    0x172DD47Eu, 0xB4A45B19u, 0x22E38D53u, 0x816A0234u, 0x7CB16624u, 0xDF38E943u,
    0x497F3F09u, 0xEAF6B06Eu, 0xC014B0CAu, 0x639D3FADu, 0xF5DAE9E7u, 0x56536680u,
    0xAB880290u, 0x08018DF7u, 0x9E465BBDu, 0x3DCFD4DAu, 0xE5D9F209u, 0x46507D6Eu,
    0xD017AB24u, 0x739E2443u, 0x8E454053u, 0x2DCCCF34u, 0xBB8B197Eu, 0x18029619u,
    0x32E096BDu, 0x916919DAu, 0x072ECF90u, 0xA4A740F7u, 0x597C24E7u, 0xFAF5AB80u,
    0x6CB27DCAu, 0xCF3BF2ADu, 0x39767C82u, 0x9AFFF3E5u, 0x0CB825AFu, 0xAF31AAC8u,
    0x52EACED8u, 0xF16341BFu, 0x672497F5u, 0xC4AD1892u, 0xEE4F1836u, 0x4DC69751u,
    0xDB81411Bu, 0x7808CE7Cu, 0x85D3AA6Cu, 0x265A250Bu, 0xB01DF341u, 0x13947C26u,
    0x2E5BA8FCu, 0x8DD2279Bu, 0x1B95F1D1u, 0xB81C7EB6u, 0x45C71AA6u, 0xE64E95C1u,
    0x7009438Bu, 0xD380CCECu, 0xF962CC48u, 0x5AEB432Fu, 0xCCAC9565u, 0x6F251A02u,
    0x92FE7E12u, 0x3177F175u, 0xA730273Fu, 0x04B9A858u, 0xF2F42677u, 0x517DA910u,
    0xC73A7F5Au, 0x64B3F03Du, 0x9968942Du, 0x3AE11B4Au, 0xACA6CD00u, 0x0F2F4267u,
    0x25CD42C3u, 0x8644CDA4u, 0x10031BEEu, 0xB38A9489u, 0x4E51F099u, 0xEDD87FFEu,
    0x7B9FA9B4u, 0xD81626D3u, 0xB96EA3F1u, 0x1AE72C96u, 0x8CA0FADCu, 0x2F2975BBu,
    0xD2F211ABu, 0x717B9ECCu, 0xE73C4886u, 0x44B5C7E1u, 0x6E57C745u, 0xCDDE4822u,
    0x5B999E68u, 0xF810110Fu, 0x05CB751Fu, 0xA642FA78u, 0x30052C32u, 0x938CA355u,
    0x65C12D7Au, 0xC648A21Du, 0x500F7457u, 0xF386FB30u, 0x0E5D9F20u, 0xADD41047u,
    0x3B93C60Du, 0x981A496Au, 0xB2F849CEu, 0x1171C6A9u, 0x873610E3u, 0x24BF9F84u,
    0xD964FB94u, 0x7AED74F3u, 0xECAAA2B9u, 0x4F232DDEu, 0x72ECF904u, 0xD1657663u,
    0x4722A029u, 0xE4AB2F4Eu, 0x19704B5Eu, 0xBAF9C439u, 0x2CBE1273u, 0x8F379D14u,
    0xA5D59DB0u, 0x065C12D7u, 0x901BC49Du, 0x33924BFAu, 0xCE492FEAu, 0x6DC0A08Du,
    0xFB8776C7u, 0x580EF9A0u, 0xAE43778Fu, 0x0DCAF8E8u, 0x9B8D2EA2u, 0x3804A1C5u,
    0xC5DFC5D5u, 0x66564AB2u, 0xF0119CF8u, 0x5398139Fu, 0x797A133Bu, 0xDAF39C5Cu,
    0x4CB44A16u, 0xEF3DC571u, 0x12E6A161u, 0xB16F2E06u, 0x2728F84Cu, 0x84A1772Bu,
    0x5CB751F8u, 0xFF3EDE9Fu, 0x697908D5u, 0xCAF087B2u, 0x372BE3A2u, 0x94A26CC5u,
    0x02E5BA8Fu, 0xA16C35E8u, 0x8B8E354Cu, 0x2807BA2Bu, 0xBE406C61u, 0x1DC9E306u,
    0xE0128716u, 0x439B0871u, 0xD5DCDE3Bu, 0x7655515Cu, 0x8018DF73u, 0x23915014u,
    0xB5D6865Eu, 0x165F0939u, 0xEB846D29u, 0x480DE24Eu, 0xDE4A3404u, 0x7DC3BB63u,
    0x5721BBC7u, 0xF4A834A0u, 0x62EFE2EAu, 0xC1666D8Du, 0x3CBD099Du, 0x9F3486FAu,
    0x097350B0u, 0xAAFADFD7u, 0x97350B0Du, 0x34BC846Au, 0xA2FB5220u, 0x0172DD47u,
    0xFCA9B957u, 0x5F203630u, 0xC967E07Au, 0x6AEE6F1Du, 0x400C6FB9u, 0xE385E0DEu,
    0x75C23694u, 0xD64BB9F3u, 0x2B90DDE3u, 0x88195284u, 0x1E5E84CEu, 0xBDD70BA9u,
    0x4B9A8586u, 0xE8130AE1u, 0x7E54DCABu, 0xDDDD53CCu, 0x200637DCu, 0x838FB8BBu,
    0x15C86EF1u, 0xB641E196u, 0x9CA3E132u, 0x3F2A6E55u, 0xA96DB81Fu, 0x0AE43778u,
    0xF73F5368u, 0x54B6DC0Fu, 0xC2F10A45u, 0x61788522u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphMixerLinear: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixerLinear {
public:
    void add(const VoiceGlyphMixerLinear& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixerLinear> voices_;
};

// PacketMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

// GlyphWindowEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class GlyphWindowEx {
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

// LaneTableLinear: reflected CRC table for polynomial 0x3485047D.
static const uint32_t kLaneTableLinear[256] = {
    0x00000000u, 0x38BB7358u, 0x187CEE4Bu, 0x20C79D13u, 0x30F9DC96u, 0x0842AFCEu,
    0x288532DDu, 0x103E4185u, 0x08F9B1D7u, 0x3042C28Fu, 0x10855F9Cu, 0x283E2CC4u,
    0x38006D41u, 0x00BB1E19u, 0x207C830Au, 0x18C7F052u, 0x11F363AEu, 0x294810F6u,
    0x098F8DE5u, 0x3134FEBDu, 0x210ABF38u, 0x19B1CC60u, 0x39765173u, 0x01CD222Bu,
    0x190AD279u, 0x21B1A121u, 0x01763C32u, 0x39CD4F6Au, 0x29F30EEFu, 0x11487DB7u,
    0x318FE0A4u, 0x093493FCu, 0x23E6C75Cu, 0x1B5DB404u, 0x3B9A2917u, 0x03215A4Fu,
    0x131F1BCAu, 0x2BA46892u, 0x0B63F581u, 0x33D886D9u, 0x2B1F768Bu, 0x13A405D3u,
    0x336398C0u, 0x0BD8EB98u, 0x1BE6AA1Du, 0x235DD945u, 0x039A4456u, 0x3B21370Eu,
    0x3215A4F2u, 0x0AAED7AAu, 0x2A694AB9u, 0x12D239E1u, 0x02EC7864u, 0x3A570B3Cu,
    0x1A90962Fu, 0x222BE577u, 0x3AEC1525u, 0x0257667Du, 0x2290FB6Eu, 0x1A2B8836u,
    0x0A15C9B3u, 0x32AEBAEBu, 0x126927F8u, 0x2AD254A0u, 0x2EC78643u, 0x167CF51Bu,
    0x36BB6808u, 0x0E001B50u, 0x1E3E5AD5u, 0x2685298Du, 0x0642B49Eu, 0x3EF9C7C6u,
    0x263E3794u, 0x1E8544CCu, 0x3E42D9DFu, 0x06F9AA87u, 0x16C7EB02u, 0x2E7C985Au,
    0x0EBB0549u, 0x36007611u, 0x3F34E5EDu, 0x078F96B5u, 0x27480BA6u, 0x1FF378FEu,
    0x0FCD397Bu, 0x37764A23u, 0x17B1D730u, 0x2F0AA468u, 0x37CD543Au, 0x0F762762u,
    0x2FB1BA71u, 0x170AC929u, 0x073488ACu, 0x3F8FFBF4u, 0x1F4866E7u, 0x27F315BFu,
    0x0D21411Fu, 0x359A3247u, 0x155DAF54u, 0x2DE6DC0Cu, 0x3DD89D89u, 0x0563EED1u,
    0x25A473C2u, 0x1D1F009Au, 0x05D8F0C8u, 0x3D638390u, 0x1DA41E83u, 0x251F6DDBu,
    0x35212C5Eu, 0x0D9A5F06u, 0x2D5DC215u, 0x15E6B14Du, 0x1CD222B1u, 0x246951E9u,
    0x04AECCFAu, 0x3C15BFA2u, 0x2C2BFE27u, 0x14908D7Fu, 0x3457106Cu, 0x0CEC6334u,
    0x142B9366u, 0x2C90E03Eu, 0x0C577D2Du, 0x34EC0E75u, 0x24D24FF0u, 0x1C693CA8u,
    0x3CAEA1BBu, 0x0415D2E3u, 0x3485047Du, 0x0C3E7725u, 0x2CF9EA36u, 0x1442996Eu,
    0x047CD8EBu, 0x3CC7ABB3u, 0x1C0036A0u, 0x24BB45F8u, 0x3C7CB5AAu, 0x04C7C6F2u,
    0x24005BE1u, 0x1CBB28B9u, 0x0C85693Cu, 0x343E1A64u, 0x14F98777u, 0x2C42F42Fu,
    0x257667D3u, 0x1DCD148Bu, 0x3D0A8998u, 0x05B1FAC0u, 0x158FBB45u, 0x2D34C81Du,
    0x0DF3550Eu, 0x35482656u, 0x2D8FD604u, 0x1534A55Cu, 0x35F3384Fu, 0x0D484B17u,
    0x1D760A92u, 0x25CD79CAu, 0x050AE4D9u, 0x3DB19781u, 0x1763C321u, 0x2FD8B079u,
    0x0F1F2D6Au, 0x37A45E32u, 0x279A1FB7u, 0x1F216CEFu, 0x3FE6F1FCu, 0x075D82A4u,
    0x1F9A72F6u, 0x272101AEu, 0x07E69CBDu, 0x3F5DEFE5u, 0x2F63AE60u, 0x17D8DD38u,
    0x371F402Bu, 0x0FA43373u, 0x0690A08Fu, 0x3E2BD3D7u, 0x1EEC4EC4u, 0x26573D9Cu,
    0x36697C19u, 0x0ED20F41u, 0x2E159252u, 0x16AEE10Au, 0x0E691158u, 0x36D26200u,
    0x1615FF13u, 0x2EAE8C4Bu, 0x3E90CDCEu, 0x062BBE96u, 0x26EC2385u, 0x1E5750DDu,
    0x1A42823Eu, 0x22F9F166u, 0x023E6C75u, 0x3A851F2Du, 0x2ABB5EA8u, 0x12002DF0u,
    0x32C7B0E3u, 0x0A7CC3BBu, 0x12BB33E9u, 0x2A0040B1u, 0x0AC7DDA2u, 0x327CAEFAu,
    0x2242EF7Fu, 0x1AF99C27u, 0x3A3E0134u, 0x0285726Cu, 0x0BB1E190u, 0x330A92C8u,
    0x13CD0FDBu, 0x2B767C83u, 0x3B483D06u, 0x03F34E5Eu, 0x2334D34Du, 0x1B8FA015u,
    0x03485047u, 0x3BF3231Fu, 0x1B34BE0Cu, 0x238FCD54u, 0x33B18CD1u, 0x0B0AFF89u,
    0x2BCD629Au, 0x137611C2u, 0x39A44562u, 0x011F363Au, 0x21D8AB29u, 0x1963D871u,
    0x095D99F4u, 0x31E6EAACu, 0x112177BFu, 0x299A04E7u, 0x315DF4B5u, 0x09E687EDu,
    0x29211AFEu, 0x119A69A6u, 0x01A42823u, 0x391F5B7Bu, 0x19D8C668u, 0x2163B530u,
    0x285726CCu, 0x10EC5594u, 0x302BC887u, 0x0890BBDFu, 0x18AEFA5Au, 0x20158902u,
    0x00D21411u, 0x38696749u, 0x20AE971Bu, 0x1815E443u, 0x38D27950u, 0x00690A08u,
    0x10574B8Du, 0x28EC38D5u, 0x082BA5C6u, 0x3090D69Eu,
};
inline uint32_t crcLaneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelAllocatorSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class PixelAllocatorSparse {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandPool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandPool {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandMixerEx: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceIslandMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixerEx {
public:
    void add(const VoiceIslandMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixerEx> voices_;
};

// BoneTable: reflected CRC table for polynomial 0xA26068FF.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x03CD4172u, 0x079A82E4u, 0x0457C396u, 0x0F3505C8u, 0x0CF844BAu,
    0x08AF872Cu, 0x0B62C65Eu, 0x1E6A0B90u, 0x1DA74AE2u, 0x19F08974u, 0x1A3DC806u,
    0x115F0E58u, 0x12924F2Au, 0x16C58CBCu, 0x1508CDCEu, 0x3CD41720u, 0x3F195652u,
    0x3B4E95C4u, 0x3883D4B6u, 0x33E112E8u, 0x302C539Au, 0x347B900Cu, 0x37B6D17Eu,
    0x22BE1CB0u, 0x21735DC2u, 0x25249E54u, 0x26E9DF26u, 0x2D8B1978u, 0x2E46580Au,
    0x2A119B9Cu, 0x29DCDAEEu, 0x79A82E40u, 0x7A656F32u, 0x7E32ACA4u, 0x7DFFEDD6u,
    0x769D2B88u, 0x75506AFAu, 0x7107A96Cu, 0x72CAE81Eu, 0x67C225D0u, 0x640F64A2u,
    0x6058A734u, 0x6395E646u, 0x68F72018u, 0x6B3A616Au, 0x6F6DA2FCu, 0x6CA0E38Eu,
    0x457C3960u, 0x46B17812u, 0x42E6BB84u, 0x412BFAF6u, 0x4A493CA8u, 0x49847DDAu,
    0x4DD3BE4Cu, 0x4E1EFF3Eu, 0x5B1632F0u, 0x58DB7382u, 0x5C8CB014u, 0x5F41F166u,
    0x54233738u, 0x57EE764Au, 0x53B9B5DCu, 0x5074F4AEu, 0xF3505C80u, 0xF09D1DF2u,
    0xF4CADE64u, 0xF7079F16u, 0xFC655948u, 0xFFA8183Au, 0xFBFFDBACu, 0xF8329ADEu,
    0xED3A5710u, 0xEEF71662u, 0xEAA0D5F4u, 0xE96D9486u, 0xE20F52D8u, 0xE1C213AAu,
    0xE595D03Cu, 0xE658914Eu, 0xCF844BA0u, 0xCC490AD2u, 0xC81EC944u, 0xCBD38836u,
    0xC0B14E68u, 0xC37C0F1Au, 0xC72BCC8Cu, 0xC4E68DFEu, 0xD1EE4030u, 0xD2230142u,
    0xD674C2D4u, 0xD5B983A6u, 0xDEDB45F8u, 0xDD16048Au, 0xD941C71Cu, 0xDA8C866Eu,
    0x8AF872C0u, 0x893533B2u, 0x8D62F024u, 0x8EAFB156u, 0x85CD7708u, 0x8600367Au,
    0x8257F5ECu, 0x819AB49Eu, 0x94927950u, 0x975F3822u, 0x9308FBB4u, 0x90C5BAC6u,
    0x9BA77C98u, 0x986A3DEAu, 0x9C3DFE7Cu, 0x9FF0BF0Eu, 0xB62C65E0u, 0xB5E12492u,
    0xB1B6E704u, 0xB27BA676u, 0xB9196028u, 0xBAD4215Au, 0xBE83E2CCu, 0xBD4EA3BEu,
    0xA8466E70u, 0xAB8B2F02u, 0xAFDCEC94u, 0xAC11ADE6u, 0xA7736BB8u, 0xA4BE2ACAu,
    0xA0E9E95Cu, 0xA324A82Eu, 0xA26068FFu, 0xA1AD298Du, 0xA5FAEA1Bu, 0xA637AB69u,
    0xAD556D37u, 0xAE982C45u, 0xAACFEFD3u, 0xA902AEA1u, 0xBC0A636Fu, 0xBFC7221Du,
    0xBB90E18Bu, 0xB85DA0F9u, 0xB33F66A7u, 0xB0F227D5u, 0xB4A5E443u, 0xB768A531u,
    0x9EB47FDFu, 0x9D793EADu, 0x992EFD3Bu, 0x9AE3BC49u, 0x91817A17u, 0x924C3B65u,
    0x961BF8F3u, 0x95D6B981u, 0x80DE744Fu, 0x8313353Du, 0x8744F6ABu, 0x8489B7D9u,
    0x8FEB7187u, 0x8C2630F5u, 0x8871F363u, 0x8BBCB211u, 0xDBC846BFu, 0xD80507CDu,
    0xDC52C45Bu, 0xDF9F8529u, 0xD4FD4377u, 0xD7300205u, 0xD367C193u, 0xD0AA80E1u,
    0xC5A24D2Fu, 0xC66F0C5Du, 0xC238CFCBu, 0xC1F58EB9u, 0xCA9748E7u, 0xC95A0995u,
    0xCD0DCA03u, 0xCEC08B71u, 0xE71C519Fu, 0xE4D110EDu, 0xE086D37Bu, 0xE34B9209u,
    0xE8295457u, 0xEBE41525u, 0xEFB3D6B3u, 0xEC7E97C1u, 0xF9765A0Fu, 0xFABB1B7Du,
    0xFEECD8EBu, 0xFD219999u, 0xF6435FC7u, 0xF58E1EB5u, 0xF1D9DD23u, 0xF2149C51u,
    0x5130347Fu, 0x52FD750Du, 0x56AAB69Bu, 0x5567F7E9u, 0x5E0531B7u, 0x5DC870C5u,
    0x599FB353u, 0x5A52F221u, 0x4F5A3FEFu, 0x4C977E9Du, 0x48C0BD0Bu, 0x4B0DFC79u,
    0x406F3A27u, 0x43A27B55u, 0x47F5B8C3u, 0x4438F9B1u, 0x6DE4235Fu, 0x6E29622Du,
    0x6A7EA1BBu, 0x69B3E0C9u, 0x62D12697u, 0x611C67E5u, 0x654BA473u, 0x6686E501u,
    0x738E28CFu, 0x704369BDu, 0x7414AA2Bu, 0x77D9EB59u, 0x7CBB2D07u, 0x7F766C75u,
    0x7B21AFE3u, 0x78ECEE91u, 0x28981A3Fu, 0x2B555B4Du, 0x2F0298DBu, 0x2CCFD9A9u,
    0x27AD1FF7u, 0x24605E85u, 0x20379D13u, 0x23FADC61u, 0x36F211AFu, 0x353F50DDu,
    0x3168934Bu, 0x32A5D239u, 0x39C71467u, 0x3A0A5515u, 0x3E5D9683u, 0x3D90D7F1u,
    0x144C0D1Fu, 0x17814C6Du, 0x13D68FFBu, 0x101BCE89u, 0x1B7908D7u, 0x18B449A5u,
    0x1CE38A33u, 0x1F2ECB41u, 0x0A26068Fu, 0x09EB47FDu, 0x0DBC846Bu, 0x0E71C519u,
    0x05130347u, 0x06DE4235u, 0x028981A3u, 0x0144C0D1u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTableMt: reflected CRC table for polynomial 0x84F6490B.
static const uint32_t kNodeTableMt[256] = {
    0x00000000u, 0x8FA3182Du, 0x16AAA24Du, 0x9909BA60u, 0x2D55449Au, 0xA2F65CB7u,
    0x3BFFE6D7u, 0xB45CFEFAu, 0x5AAA8934u, 0xD5099119u, 0x4C002B79u, 0xC3A33354u,
    0x77FFCDAEu, 0xF85CD583u, 0x61556FE3u, 0xEEF677CEu, 0xB5551268u, 0x3AF60A45u,
    0xA3FFB025u, 0x2C5CA808u, 0x980056F2u, 0x17A34EDFu, 0x8EAAF4BFu, 0x0109EC92u,
    0xEFFF9B5Cu, 0x605C8371u, 0xF9553911u, 0x76F6213Cu, 0xC2AADFC6u, 0x4D09C7EBu,
    0xD4007D8Bu, 0x5BA365A6u, 0x6346B6C7u, 0xECE5AEEAu, 0x75EC148Au, 0xFA4F0CA7u,
    0x4E13F25Du, 0xC1B0EA70u, 0x58B95010u, 0xD71A483Du, 0x39EC3FF3u, 0xB64F27DEu,
    0x2F469DBEu, 0xA0E58593u, 0x14B97B69u, 0x9B1A6344u, 0x0213D924u, 0x8DB0C109u,
    0xD613A4AFu, 0x59B0BC82u, 0xC0B906E2u, 0x4F1A1ECFu, 0xFB46E035u, 0x74E5F818u,
    0xEDEC4278u, 0x624F5A55u, 0x8CB92D9Bu, 0x031A35B6u, 0x9A138FD6u, 0x15B097FBu,
    0xA1EC6901u, 0x2E4F712Cu, 0xB746CB4Cu, 0x38E5D361u, 0xC68D6D8Eu, 0x492E75A3u,
    0xD027CFC3u, 0x5F84D7EEu, 0xEBD82914u, 0x647B3139u, 0xFD728B59u, 0x72D19374u,
    0x9C27E4BAu, 0x1384FC97u, 0x8A8D46F7u, 0x052E5EDAu, 0xB172A020u, 0x3ED1B80Du,
    0xA7D8026Du, 0x287B1A40u, 0x73D87FE6u, 0xFC7B67CBu, 0x6572DDABu, 0xEAD1C586u,
    0x5E8D3B7Cu, 0xD12E2351u, 0x48279931u, 0xC784811Cu, 0x2972F6D2u, 0xA6D1EEFFu,
    0x3FD8549Fu, 0xB07B4CB2u, 0x0427B248u, 0x8B84AA65u, 0x128D1005u, 0x9D2E0828u,
    0xA5CBDB49u, 0x2A68C364u, 0xB3617904u, 0x3CC26129u, 0x889E9FD3u, 0x073D87FEu,
    0x9E343D9Eu, 0x119725B3u, 0xFF61527Du, 0x70C24A50u, 0xE9CBF030u, 0x6668E81Du,
    0xD23416E7u, 0x5D970ECAu, 0xC49EB4AAu, 0x4B3DAC87u, 0x109EC921u, 0x9F3DD10Cu,
    0x06346B6Cu, 0x89977341u, 0x3DCB8DBBu, 0xB2689596u, 0x2B612FF6u, 0xA4C237DBu,
    0x4A344015u, 0xC5975838u, 0x5C9EE258u, 0xD33DFA75u, 0x6761048Fu, 0xE8C21CA2u,
    0x71CBA6C2u, 0xFE68BEEFu, 0x84F6490Bu, 0x0B555126u, 0x925CEB46u, 0x1DFFF36Bu,
    0xA9A30D91u, 0x260015BCu, 0xBF09AFDCu, 0x30AAB7F1u, 0xDE5CC03Fu, 0x51FFD812u,
    0xC8F66272u, 0x47557A5Fu, 0xF30984A5u, 0x7CAA9C88u, 0xE5A326E8u, 0x6A003EC5u,
    0x31A35B63u, 0xBE00434Eu, 0x2709F92Eu, 0xA8AAE103u, 0x1CF61FF9u, 0x935507D4u,
    0x0A5CBDB4u, 0x85FFA599u, 0x6B09D257u, 0xE4AACA7Au, 0x7DA3701Au, 0xF2006837u,
    0x465C96CDu, 0xC9FF8EE0u, 0x50F63480u, 0xDF552CADu, 0xE7B0FFCCu, 0x6813E7E1u,
    0xF11A5D81u, 0x7EB945ACu, 0xCAE5BB56u, 0x4546A37Bu, 0xDC4F191Bu, 0x53EC0136u,
    0xBD1A76F8u, 0x32B96ED5u, 0xABB0D4B5u, 0x2413CC98u, 0x904F3262u, 0x1FEC2A4Fu,
    0x86E5902Fu, 0x09468802u, 0x52E5EDA4u, 0xDD46F589u, 0x444F4FE9u, 0xCBEC57C4u,
    0x7FB0A93Eu, 0xF013B113u, 0x691A0B73u, 0xE6B9135Eu, 0x084F6490u, 0x87EC7CBDu,
    0x1EE5C6DDu, 0x9146DEF0u, 0x251A200Au, 0xAAB93827u, 0x33B08247u, 0xBC139A6Au,
    0x427B2485u, 0xCDD83CA8u, 0x54D186C8u, 0xDB729EE5u, 0x6F2E601Fu, 0xE08D7832u,
    0x7984C252u, 0xF627DA7Fu, 0x18D1ADB1u, 0x9772B59Cu, 0x0E7B0FFCu, 0x81D817D1u,
    0x3584E92Bu, 0xBA27F106u, 0x232E4B66u, 0xAC8D534Bu, 0xF72E36EDu, 0x788D2EC0u,
    0xE18494A0u, 0x6E278C8Du, 0xDA7B7277u, 0x55D86A5Au, 0xCCD1D03Au, 0x4372C817u,
    0xAD84BFD9u, 0x2227A7F4u, 0xBB2E1D94u, 0x348D05B9u, 0x80D1FB43u, 0x0F72E36Eu,
    0x967B590Eu, 0x19D84123u, 0x213D9242u, 0xAE9E8A6Fu, 0x3797300Fu, 0xB8342822u,
    0x0C68D6D8u, 0x83CBCEF5u, 0x1AC27495u, 0x95616CB8u, 0x7B971B76u, 0xF434035Bu,
    0x6D3DB93Bu, 0xE29EA116u, 0x56C25FECu, 0xD96147C1u, 0x4068FDA1u, 0xCFCBE58Cu,
    0x9468802Au, 0x1BCB9807u, 0x82C22267u, 0x0D613A4Au, 0xB93DC4B0u, 0x369EDC9Du,
    0xAF9766FDu, 0x20347ED0u, 0xCEC2091Eu, 0x41611133u, 0xD868AB53u, 0x57CBB37Eu,
    0xE3974D84u, 0x6C3455A9u, 0xF53DEFC9u, 0x7A9EF7E4u,
};
inline uint32_t crcNodeTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochMixerPacked: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceEpochMixerPacked { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class EpochMixerPacked {
public:
    void add(const VoiceEpochMixerPacked& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceEpochMixerPacked& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceEpochMixerPacked> voices_;
};

// InputTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputTable {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelMixerDense: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixerDense {
public:
    void add(const VoicePixelMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixerDense> voices_;
};

} // namespace ath::audio
