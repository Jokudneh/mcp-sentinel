// src/audio/cues/layer_store_0038.cpp
// ath engine 41.30-beta -- audio/cues
#include <string>
#include <utility>
#include <vector>
#include <condition_variable>
#include <memory>
#include <functional>
#include <atomic>
#include <new>
#include <cstdlib>
#include "ath/ui/socket_reader_0dd7.h"

namespace ath::audio {

static constexpr const char* kBuild_0038 = "41.30-beta";

// PacketSinkShared: ring of formatted log records; oldest overwritten when full.
class PacketSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CursorList {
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

// LayerSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class LayerSet {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x38086396u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA5842C4Fu; k = (k << 11) | (k >> 21); k *= 0x0033A7B9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7992B569u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA5842C4Fu; t = (t << 11) | (t >> 21); t *= 0x0033A7B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryTable: reflected CRC table for polynomial 0xCD35CFBD.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x378A6133u, 0x6F14C266u, 0x589EA355u, 0xDE2984CCu, 0xE9A3E5FFu,
    0xB13D46AAu, 0x86B72799u, 0x263896E3u, 0x11B2F7D0u, 0x492C5485u, 0x7EA635B6u,
    0xF811122Fu, 0xCF9B731Cu, 0x9705D049u, 0xA08FB17Au, 0x4C712DC6u, 0x7BFB4CF5u,
    0x2365EFA0u, 0x14EF8E93u, 0x9258A90Au, 0xA5D2C839u, 0xFD4C6B6Cu, 0xCAC60A5Fu,
    0x6A49BB25u, 0x5DC3DA16u, 0x055D7943u, 0x32D71870u, 0xB4603FE9u, 0x83EA5EDAu,
    0xDB74FD8Fu, 0xECFE9CBCu, 0x98E25B8Cu, 0xAF683ABFu, 0xF7F699EAu, 0xC07CF8D9u,
    0x46CBDF40u, 0x7141BE73u, 0x29DF1D26u, 0x1E557C15u, 0xBEDACD6Fu, 0x8950AC5Cu,
    0xD1CE0F09u, 0xE6446E3Au, 0x60F349A3u, 0x57792890u, 0x0FE78BC5u, 0x386DEAF6u,
    0xD493764Au, 0xE3191779u, 0xBB87B42Cu, 0x8C0DD51Fu, 0x0ABAF286u, 0x3D3093B5u,
    0x65AE30E0u, 0x522451D3u, 0xF2ABE0A9u, 0xC521819Au, 0x9DBF22CFu, 0xAA3543FCu,
    0x2C826465u, 0x1B080556u, 0x4396A603u, 0x741CC730u, 0xABAF2863u, 0x9C254950u,
    0xC4BBEA05u, 0xF3318B36u, 0x7586ACAFu, 0x420CCD9Cu, 0x1A926EC9u, 0x2D180FFAu,
    0x8D97BE80u, 0xBA1DDFB3u, 0xE2837CE6u, 0xD5091DD5u, 0x53BE3A4Cu, 0x64345B7Fu,
    0x3CAAF82Au, 0x0B209919u, 0xE7DE05A5u, 0xD0546496u, 0x88CAC7C3u, 0xBF40A6F0u,
    0x39F78169u, 0x0E7DE05Au, 0x56E3430Fu, 0x6169223Cu, 0xC1E69346u, 0xF66CF275u,
    0xAEF25120u, 0x99783013u, 0x1FCF178Au, 0x284576B9u, 0x70DBD5ECu, 0x4751B4DFu,
    0x334D73EFu, 0x04C712DCu, 0x5C59B189u, 0x6BD3D0BAu, 0xED64F723u, 0xDAEE9610u,
    0x82703545u, 0xB5FA5476u, 0x1575E50Cu, 0x22FF843Fu, 0x7A61276Au, 0x4DEB4659u,
    0xCB5C61C0u, 0xFCD600F3u, 0xA448A3A6u, 0x93C2C295u, 0x7F3C5E29u, 0x48B63F1Au,
    0x10289C4Fu, 0x27A2FD7Cu, 0xA115DAE5u, 0x969FBBD6u, 0xCE011883u, 0xF98B79B0u,
    0x5904C8CAu, 0x6E8EA9F9u, 0x36100AACu, 0x019A6B9Fu, 0x872D4C06u, 0xB0A72D35u,
    0xE8398E60u, 0xDFB3EF53u, 0xCD35CFBDu, 0xFABFAE8Eu, 0xA2210DDBu, 0x95AB6CE8u,
    0x131C4B71u, 0x24962A42u, 0x7C088917u, 0x4B82E824u, 0xEB0D595Eu, 0xDC87386Du,
    0x84199B38u, 0xB393FA0Bu, 0x3524DD92u, 0x02AEBCA1u, 0x5A301FF4u, 0x6DBA7EC7u,
    0x8144E27Bu, 0xB6CE8348u, 0xEE50201Du, 0xD9DA412Eu, 0x5F6D66B7u, 0x68E70784u,
    0x3079A4D1u, 0x07F3C5E2u, 0xA77C7498u, 0x90F615ABu, 0xC868B6FEu, 0xFFE2D7CDu,
    0x7955F054u, 0x4EDF9167u, 0x16413232u, 0x21CB5301u, 0x55D79431u, 0x625DF502u,
    0x3AC35657u, 0x0D493764u, 0x8BFE10FDu, 0xBC7471CEu, 0xE4EAD29Bu, 0xD360B3A8u,
    0x73EF02D2u, 0x446563E1u, 0x1CFBC0B4u, 0x2B71A187u, 0xADC6861Eu, 0x9A4CE72Du,
    0xC2D24478u, 0xF558254Bu, 0x19A6B9F7u, 0x2E2CD8C4u, 0x76B27B91u, 0x41381AA2u,
    0xC78F3D3Bu, 0xF0055C08u, 0xA89BFF5Du, 0x9F119E6Eu, 0x3F9E2F14u, 0x08144E27u,
    0x508AED72u, 0x67008C41u, 0xE1B7ABD8u, 0xD63DCAEBu, 0x8EA369BEu, 0xB929088Du,
    0x669AE7DEu, 0x511086EDu, 0x098E25B8u, 0x3E04448Bu, 0xB8B36312u, 0x8F390221u,
    0xD7A7A174u, 0xE02DC047u, 0x40A2713Du, 0x7728100Eu, 0x2FB6B35Bu, 0x183CD268u,
    0x9E8BF5F1u, 0xA90194C2u, 0xF19F3797u, 0xC61556A4u, 0x2AEBCA18u, 0x1D61AB2Bu,
    0x45FF087Eu, 0x7275694Du, 0xF4C24ED4u, 0xC3482FE7u, 0x9BD68CB2u, 0xAC5CED81u,
    0x0CD35CFBu, 0x3B593DC8u, 0x63C79E9Du, 0x544DFFAEu, 0xD2FAD837u, 0xE570B904u,
    0xBDEE1A51u, 0x8A647B62u, 0xFE78BC52u, 0xC9F2DD61u, 0x916C7E34u, 0xA6E61F07u,
    0x2051389Eu, 0x17DB59ADu, 0x4F45FAF8u, 0x78CF9BCBu, 0xD8402AB1u, 0xEFCA4B82u,
    0xB754E8D7u, 0x80DE89E4u, 0x0669AE7Du, 0x31E3CF4Eu, 0x697D6C1Bu, 0x5EF70D28u,
    0xB2099194u, 0x8583F0A7u, 0xDD1D53F2u, 0xEA9732C1u, 0x6C201558u, 0x5BAA746Bu,
    0x0334D73Eu, 0x34BEB60Du, 0x94310777u, 0xA3BB6644u, 0xFB25C511u, 0xCCAFA422u,
    0x4A1883BBu, 0x7D92E288u, 0x250C41DDu, 0x128620EEu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x850EF65Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x132885EBu; k = (k << 17) | (k >> 15); k *= 0x4506F101u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB4C5A002u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x132885EBu; t = (t << 17) | (t >> 15); t *= 0x4506F101u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceTableFast: reflected CRC table for polynomial 0xE1A3A741.
static const uint32_t kVoiceTableFast[256] = {
    0x00000000u, 0x5FDFA005u, 0xBFBF400Au, 0xE060E00Fu, 0xBC39CE97u, 0xE3E66E92u,
    0x03868E9Du, 0x5C592E98u, 0xBB34D3ADu, 0xE4EB73A8u, 0x048B93A7u, 0x5B5433A2u,
    0x070D1D3Au, 0x58D2BD3Fu, 0xB8B25D30u, 0xE76DFD35u, 0xB52EE9D9u, 0xEAF149DCu,
    0x0A91A9D3u, 0x554E09D6u, 0x0917274Eu, 0x56C8874Bu, 0xB6A86744u, 0xE977C741u,
    0x0E1A3A74u, 0x51C59A71u, 0xB1A57A7Eu, 0xEE7ADA7Bu, 0xB223F4E3u, 0xEDFC54E6u,
    0x0D9CB4E9u, 0x524314ECu, 0xA91A9D31u, 0xF6C53D34u, 0x16A5DD3Bu, 0x497A7D3Eu,
    0x152353A6u, 0x4AFCF3A3u, 0xAA9C13ACu, 0xF543B3A9u, 0x122E4E9Cu, 0x4DF1EE99u,
    0xAD910E96u, 0xF24EAE93u, 0xAE17800Bu, 0xF1C8200Eu, 0x11A8C001u, 0x4E776004u,
    0x1C3474E8u, 0x43EBD4EDu, 0xA38B34E2u, 0xFC5494E7u, 0xA00DBA7Fu, 0xFFD21A7Au,
    0x1FB2FA75u, 0x406D5A70u, 0xA700A745u, 0xF8DF0740u, 0x18BFE74Fu, 0x4760474Au,
    0x1B3969D2u, 0x44E6C9D7u, 0xA48629D8u, 0xFB5989DDu, 0x917274E1u, 0xCEADD4E4u,
    0x2ECD34EBu, 0x711294EEu, 0x2D4BBA76u, 0x72941A73u, 0x92F4FA7Cu, 0xCD2B5A79u,
    0x2A46A74Cu, 0x75990749u, 0x95F9E746u, 0xCA264743u, 0x967F69DBu, 0xC9A0C9DEu,
    0x29C029D1u, 0x761F89D4u, 0x245C9D38u, 0x7B833D3Du, 0x9BE3DD32u, 0xC43C7D37u,
    0x986553AFu, 0xC7BAF3AAu, 0x27DA13A5u, 0x7805B3A0u, 0x9F684E95u, 0xC0B7EE90u,
    0x20D70E9Fu, 0x7F08AE9Au, 0x23518002u, 0x7C8E2007u, 0x9CEEC008u, 0xC331600Du,
    0x3868E9D0u, 0x67B749D5u, 0x87D7A9DAu, 0xD80809DFu, 0x84512747u, 0xDB8E8742u,
    0x3BEE674Du, 0x6431C748u, 0x835C3A7Du, 0xDC839A78u, 0x3CE37A77u, 0x633CDA72u,
    0x3F65F4EAu, 0x60BA54EFu, 0x80DAB4E0u, 0xDF0514E5u, 0x8D460009u, 0xD299A00Cu,
    0x32F94003u, 0x6D26E006u, 0x317FCE9Eu, 0x6EA06E9Bu, 0x8EC08E94u, 0xD11F2E91u,
    0x3672D3A4u, 0x69AD73A1u, 0x89CD93AEu, 0xD61233ABu, 0x8A4B1D33u, 0xD594BD36u,
    0x35F45D39u, 0x6A2BFD3Cu, 0xE1A3A741u, 0xBE7C0744u, 0x5E1CE74Bu, 0x01C3474Eu,
    0x5D9A69D6u, 0x0245C9D3u, 0xE22529DCu, 0xBDFA89D9u, 0x5A9774ECu, 0x0548D4E9u,
    0xE52834E6u, 0xBAF794E3u, 0xE6AEBA7Bu, 0xB9711A7Eu, 0x5911FA71u, 0x06CE5A74u,
    0x548D4E98u, 0x0B52EE9Du, 0xEB320E92u, 0xB4EDAE97u, 0xE8B4800Fu, 0xB76B200Au,
    0x570BC005u, 0x08D46000u, 0xEFB99D35u, 0xB0663D30u, 0x5006DD3Fu, 0x0FD97D3Au,
    0x538053A2u, 0x0C5FF3A7u, 0xEC3F13A8u, 0xB3E0B3ADu, 0x48B93A70u, 0x17669A75u,
    0xF7067A7Au, 0xA8D9DA7Fu, 0xF480F4E7u, 0xAB5F54E2u, 0x4B3FB4EDu, 0x14E014E8u,
    0xF38DE9DDu, 0xAC5249D8u, 0x4C32A9D7u, 0x13ED09D2u, 0x4FB4274Au, 0x106B874Fu,
    0xF00B6740u, 0xAFD4C745u, 0xFD97D3A9u, 0xA24873ACu, 0x422893A3u, 0x1DF733A6u,
    0x41AE1D3Eu, 0x1E71BD3Bu, 0xFE115D34u, 0xA1CEFD31u, 0x46A30004u, 0x197CA001u,
    0xF91C400Eu, 0xA6C3E00Bu, 0xFA9ACE93u, 0xA5456E96u, 0x45258E99u, 0x1AFA2E9Cu,
    0x70D1D3A0u, 0x2F0E73A5u, 0xCF6E93AAu, 0x90B133AFu, 0xCCE81D37u, 0x9337BD32u,
    0x73575D3Du, 0x2C88FD38u, 0xCBE5000Du, 0x943AA008u, 0x745A4007u, 0x2B85E002u,
    0x77DCCE9Au, 0x28036E9Fu, 0xC8638E90u, 0x97BC2E95u, 0xC5FF3A79u, 0x9A209A7Cu,
    0x7A407A73u, 0x259FDA76u, 0x79C6F4EEu, 0x261954EBu, 0xC679B4E4u, 0x99A614E1u,
    0x7ECBE9D4u, 0x211449D1u, 0xC174A9DEu, 0x9EAB09DBu, 0xC2F22743u, 0x9D2D8746u,
    0x7D4D6749u, 0x2292C74Cu, 0xD9CB4E91u, 0x8614EE94u, 0x66740E9Bu, 0x39ABAE9Eu,
    0x65F28006u, 0x3A2D2003u, 0xDA4DC00Cu, 0x85926009u, 0x62FF9D3Cu, 0x3D203D39u,
    0xDD40DD36u, 0x829F7D33u, 0xDEC653ABu, 0x8119F3AEu, 0x617913A1u, 0x3EA6B3A4u,
    0x6CE5A748u, 0x333A074Du, 0xD35AE742u, 0x8C854747u, 0xD0DC69DFu, 0x8F03C9DAu,
    0x6F6329D5u, 0x30BC89D0u, 0xD7D174E5u, 0x880ED4E0u, 0x686E34EFu, 0x37B194EAu,
    0x6BE8BA72u, 0x34371A77u, 0xD457FA78u, 0x8B885A7Du,
};
inline uint32_t crcVoiceTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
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
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixer> voices_;
};

// TokenSinkLite: ring of formatted log records; oldest overwritten when full.
class TokenSinkLite {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardMap {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashBucketMixEx(const void* data, size_t n, uint32_t seed = 0x5899C87Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x640A11B7u; k = (k << 14) | (k >> 18); k *= 0x1861CAADu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x30F2CFA3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x640A11B7u; t = (t << 14) | (t >> 18); t *= 0x1861CAADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0x01FC3EC8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x29A7F7BFu; k = (k << 16) | (k >> 16); k *= 0x4C02BBDFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x155F933Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x29A7F7BFu; t = (t << 16) | (t >> 16); t *= 0x4C02BBDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphTableOrdered: reflected CRC table for polynomial 0xFD0A3FE5.
static const uint32_t kGlyphTableOrdered[256] = {
    0x00000000u, 0x64C23571u, 0xC9846AE2u, 0xAD465F93u, 0x691CAA0Fu, 0x0DDE9F7Eu,
    0xA098C0EDu, 0xC45AF59Cu, 0xD239541Eu, 0xB6FB616Fu, 0x1BBD3EFCu, 0x7F7F0B8Du,
    0xBB25FE11u, 0xDFE7CB60u, 0x72A194F3u, 0x1663A182u, 0x5E66D7F7u, 0x3AA4E286u,
    0x97E2BD15u, 0xF3208864u, 0x377A7DF8u, 0x53B84889u, 0xFEFE171Au, 0x9A3C226Bu,
    0x8C5F83E9u, 0xE89DB698u, 0x45DBE90Bu, 0x2119DC7Au, 0xE54329E6u, 0x81811C97u,
    0x2CC74304u, 0x48057675u, 0xBCCDAFEEu, 0xD80F9A9Fu, 0x7549C50Cu, 0x118BF07Du,
    0xD5D105E1u, 0xB1133090u, 0x1C556F03u, 0x78975A72u, 0x6EF4FBF0u, 0x0A36CE81u,
    0xA7709112u, 0xC3B2A463u, 0x07E851FFu, 0x632A648Eu, 0xCE6C3B1Du, 0xAAAE0E6Cu,
    0xE2AB7819u, 0x86694D68u, 0x2B2F12FBu, 0x4FED278Au, 0x8BB7D216u, 0xEF75E767u,
    0x4233B8F4u, 0x26F18D85u, 0x30922C07u, 0x54501976u, 0xF91646E5u, 0x9DD47394u,
    0x598E8608u, 0x3D4CB379u, 0x900AECEAu, 0xF4C8D99Bu, 0x838F2017u, 0xE74D1566u,
    0x4A0B4AF5u, 0x2EC97F84u, 0xEA938A18u, 0x8E51BF69u, 0x2317E0FAu, 0x47D5D58Bu,
    0x51B67409u, 0x35744178u, 0x98321EEBu, 0xFCF02B9Au, 0x38AADE06u, 0x5C68EB77u,
    0xF12EB4E4u, 0x95EC8195u, 0xDDE9F7E0u, 0xB92BC291u, 0x146D9D02u, 0x70AFA873u,
    0xB4F55DEFu, 0xD037689Eu, 0x7D71370Du, 0x19B3027Cu, 0x0FD0A3FEu, 0x6B12968Fu,
    0xC654C91Cu, 0xA296FC6Du, 0x66CC09F1u, 0x020E3C80u, 0xAF486313u, 0xCB8A5662u,
    0x3F428FF9u, 0x5B80BA88u, 0xF6C6E51Bu, 0x9204D06Au, 0x565E25F6u, 0x329C1087u,
    0x9FDA4F14u, 0xFB187A65u, 0xED7BDBE7u, 0x89B9EE96u, 0x24FFB105u, 0x403D8474u,
    0x846771E8u, 0xE0A54499u, 0x4DE31B0Au, 0x29212E7Bu, 0x6124580Eu, 0x05E66D7Fu,
    0xA8A032ECu, 0xCC62079Du, 0x0838F201u, 0x6CFAC770u, 0xC1BC98E3u, 0xA57EAD92u,
    0xB31D0C10u, 0xD7DF3961u, 0x7A9966F2u, 0x1E5B5383u, 0xDA01A61Fu, 0xBEC3936Eu,
    0x1385CCFDu, 0x7747F98Cu, 0xFD0A3FE5u, 0x99C80A94u, 0x348E5507u, 0x504C6076u,
    0x941695EAu, 0xF0D4A09Bu, 0x5D92FF08u, 0x3950CA79u, 0x2F336BFBu, 0x4BF15E8Au,
    0xE6B70119u, 0x82753468u, 0x462FC1F4u, 0x22EDF485u, 0x8FABAB16u, 0xEB699E67u,
    0xA36CE812u, 0xC7AEDD63u, 0x6AE882F0u, 0x0E2AB781u, 0xCA70421Du, 0xAEB2776Cu,
    0x03F428FFu, 0x67361D8Eu, 0x7155BC0Cu, 0x1597897Du, 0xB8D1D6EEu, 0xDC13E39Fu,
    0x18491603u, 0x7C8B2372u, 0xD1CD7CE1u, 0xB50F4990u, 0x41C7900Bu, 0x2505A57Au,
    0x8843FAE9u, 0xEC81CF98u, 0x28DB3A04u, 0x4C190F75u, 0xE15F50E6u, 0x859D6597u,
    0x93FEC415u, 0xF73CF164u, 0x5A7AAEF7u, 0x3EB89B86u, 0xFAE26E1Au, 0x9E205B6Bu,
    0x336604F8u, 0x57A43189u, 0x1FA147FCu, 0x7B63728Du, 0xD6252D1Eu, 0xB2E7186Fu,
    0x76BDEDF3u, 0x127FD882u, 0xBF398711u, 0xDBFBB260u, 0xCD9813E2u, 0xA95A2693u,
    0x041C7900u, 0x60DE4C71u, 0xA484B9EDu, 0xC0468C9Cu, 0x6D00D30Fu, 0x09C2E67Eu,
    0x7E851FF2u, 0x1A472A83u, 0xB7017510u, 0xD3C34061u, 0x1799B5FDu, 0x735B808Cu,
    0xDE1DDF1Fu, 0xBADFEA6Eu, 0xACBC4BECu, 0xC87E7E9Du, 0x6538210Eu, 0x01FA147Fu,
    0xC5A0E1E3u, 0xA162D492u, 0x0C248B01u, 0x68E6BE70u, 0x20E3C805u, 0x4421FD74u,
    0xE967A2E7u, 0x8DA59796u, 0x49FF620Au, 0x2D3D577Bu, 0x807B08E8u, 0xE4B93D99u,
    0xF2DA9C1Bu, 0x9618A96Au, 0x3B5EF6F9u, 0x5F9CC388u, 0x9BC63614u, 0xFF040365u,
    0x52425CF6u, 0x36806987u, 0xC248B01Cu, 0xA68A856Du, 0x0BCCDAFEu, 0x6F0EEF8Fu,
    0xAB541A13u, 0xCF962F62u, 0x62D070F1u, 0x06124580u, 0x1071E402u, 0x74B3D173u,
    0xD9F58EE0u, 0xBD37BB91u, 0x796D4E0Du, 0x1DAF7B7Cu, 0xB0E924EFu, 0xD42B119Eu,
    0x9C2E67EBu, 0xF8EC529Au, 0x55AA0D09u, 0x31683878u, 0xF532CDE4u, 0x91F0F895u,
    0x3CB6A706u, 0x58749277u, 0x4E1733F5u, 0x2AD50684u, 0x87935917u, 0xE3516C66u,
    0x270B99FAu, 0x43C9AC8Bu, 0xEE8FF318u, 0x8A4DC669u,
};
inline uint32_t crcGlyphTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
