// src/audio/mixer/frame_queue_00d3.cpp
// ath engine 41.30-beta -- audio/mixer
#include <thread>
#include <array>
#include <vector>
#include <memory>
#include <new>
#include <cstdint>
#include <mutex>
#include <cstring>
#include <cstddef>
#include <condition_variable>

namespace ath::audio {

static constexpr const char* kBuild_00d3 = "41.30-beta";

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketTable: reflected CRC table for polynomial 0x6145DAE1.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x10202243u, 0x20404486u, 0x306066C5u, 0x4080890Cu, 0x50A0AB4Fu,
    0x60C0CD8Au, 0x70E0EFC9u, 0x438AA7DBu, 0x53AA8598u, 0x63CAE35Du, 0x73EAC11Eu,
    0x030A2ED7u, 0x132A0C94u, 0x234A6A51u, 0x336A4812u, 0x459EFA75u, 0x55BED836u,
    0x65DEBEF3u, 0x75FE9CB0u, 0x051E7379u, 0x153E513Au, 0x255E37FFu, 0x357E15BCu,
    0x06145DAEu, 0x16347FEDu, 0x26541928u, 0x36743B6Bu, 0x4694D4A2u, 0x56B4F6E1u,
    0x66D49024u, 0x76F4B267u, 0x49B64129u, 0x5996636Au, 0x69F605AFu, 0x79D627ECu,
    0x0936C825u, 0x1916EA66u, 0x29768CA3u, 0x3956AEE0u, 0x0A3CE6F2u, 0x1A1CC4B1u,
    0x2A7CA274u, 0x3A5C8037u, 0x4ABC6FFEu, 0x5A9C4DBDu, 0x6AFC2B78u, 0x7ADC093Bu,
    0x0C28BB5Cu, 0x1C08991Fu, 0x2C68FFDAu, 0x3C48DD99u, 0x4CA83250u, 0x5C881013u,
    0x6CE876D6u, 0x7CC85495u, 0x4FA21C87u, 0x5F823EC4u, 0x6FE25801u, 0x7FC27A42u,
    0x0F22958Bu, 0x1F02B7C8u, 0x2F62D10Du, 0x3F42F34Eu, 0x51E73791u, 0x41C715D2u,
    0x71A77317u, 0x61875154u, 0x1167BE9Du, 0x01479CDEu, 0x3127FA1Bu, 0x2107D858u,
    0x126D904Au, 0x024DB209u, 0x322DD4CCu, 0x220DF68Fu, 0x52ED1946u, 0x42CD3B05u,
    0x72AD5DC0u, 0x628D7F83u, 0x1479CDE4u, 0x0459EFA7u, 0x34398962u, 0x2419AB21u,
    0x54F944E8u, 0x44D966ABu, 0x74B9006Eu, 0x6499222Du, 0x57F36A3Fu, 0x47D3487Cu,
    0x77B32EB9u, 0x67930CFAu, 0x1773E333u, 0x0753C170u, 0x3733A7B5u, 0x271385F6u,
    0x185176B8u, 0x087154FBu, 0x3811323Eu, 0x2831107Du, 0x58D1FFB4u, 0x48F1DDF7u,
    0x7891BB32u, 0x68B19971u, 0x5BDBD163u, 0x4BFBF320u, 0x7B9B95E5u, 0x6BBBB7A6u,
    0x1B5B586Fu, 0x0B7B7A2Cu, 0x3B1B1CE9u, 0x2B3B3EAAu, 0x5DCF8CCDu, 0x4DEFAE8Eu,
    0x7D8FC84Bu, 0x6DAFEA08u, 0x1D4F05C1u, 0x0D6F2782u, 0x3D0F4147u, 0x2D2F6304u,
    0x1E452B16u, 0x0E650955u, 0x3E056F90u, 0x2E254DD3u, 0x5EC5A21Au, 0x4EE58059u,
    0x7E85E69Cu, 0x6EA5C4DFu, 0x6145DAE1u, 0x7165F8A2u, 0x41059E67u, 0x5125BC24u,
    0x21C553EDu, 0x31E571AEu, 0x0185176Bu, 0x11A53528u, 0x22CF7D3Au, 0x32EF5F79u,
    0x028F39BCu, 0x12AF1BFFu, 0x624FF436u, 0x726FD675u, 0x420FB0B0u, 0x522F92F3u,
    0x24DB2094u, 0x34FB02D7u, 0x049B6412u, 0x14BB4651u, 0x645BA998u, 0x747B8BDBu,
    0x441BED1Eu, 0x543BCF5Du, 0x6751874Fu, 0x7771A50Cu, 0x4711C3C9u, 0x5731E18Au,
    0x27D10E43u, 0x37F12C00u, 0x07914AC5u, 0x17B16886u, 0x28F39BC8u, 0x38D3B98Bu,
    0x08B3DF4Eu, 0x1893FD0Du, 0x687312C4u, 0x78533087u, 0x48335642u, 0x58137401u,
    0x6B793C13u, 0x7B591E50u, 0x4B397895u, 0x5B195AD6u, 0x2BF9B51Fu, 0x3BD9975Cu,
    0x0BB9F199u, 0x1B99D3DAu, 0x6D6D61BDu, 0x7D4D43FEu, 0x4D2D253Bu, 0x5D0D0778u,
    0x2DEDE8B1u, 0x3DCDCAF2u, 0x0DADAC37u, 0x1D8D8E74u, 0x2EE7C666u, 0x3EC7E425u,
    0x0EA782E0u, 0x1E87A0A3u, 0x6E674F6Au, 0x7E476D29u, 0x4E270BECu, 0x5E0729AFu,
    0x30A2ED70u, 0x2082CF33u, 0x10E2A9F6u, 0x00C28BB5u, 0x7022647Cu, 0x6002463Fu,
    0x506220FAu, 0x404202B9u, 0x73284AABu, 0x630868E8u, 0x53680E2Du, 0x43482C6Eu,
    0x33A8C3A7u, 0x2388E1E4u, 0x13E88721u, 0x03C8A562u, 0x753C1705u, 0x651C3546u,
    0x557C5383u, 0x455C71C0u, 0x35BC9E09u, 0x259CBC4Au, 0x15FCDA8Fu, 0x05DCF8CCu,
    0x36B6B0DEu, 0x2696929Du, 0x16F6F458u, 0x06D6D61Bu, 0x763639D2u, 0x66161B91u,
    0x56767D54u, 0x46565F17u, 0x7914AC59u, 0x69348E1Au, 0x5954E8DFu, 0x4974CA9Cu,
    0x39942555u, 0x29B40716u, 0x19D461D3u, 0x09F44390u, 0x3A9E0B82u, 0x2ABE29C1u,
    0x1ADE4F04u, 0x0AFE6D47u, 0x7A1E828Eu, 0x6A3EA0CDu, 0x5A5EC608u, 0x4A7EE44Bu,
    0x3C8A562Cu, 0x2CAA746Fu, 0x1CCA12AAu, 0x0CEA30E9u, 0x7C0ADF20u, 0x6C2AFD63u,
    0x5C4A9BA6u, 0x4C6AB9E5u, 0x7F00F1F7u, 0x6F20D3B4u, 0x5F40B571u, 0x4F609732u,
    0x3F8078FBu, 0x2FA05AB8u, 0x1FC03C7Du, 0x0FE01E3Eu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanTableOrdered: reflected CRC table for polynomial 0x2CC69027.
static const uint32_t kSpanTableOrdered[256] = {
    0x00000000u, 0x1820A97Eu, 0x304152FCu, 0x2861FB82u, 0x390F85B7u, 0x212F2CC9u,
    0x094ED74Bu, 0x116E7E35u, 0x2B922B21u, 0x33B2825Fu, 0x1BD379DDu, 0x03F3D0A3u,
    0x129DAE96u, 0x0ABD07E8u, 0x22DCFC6Au, 0x3AFC5514u, 0x0EA9760Du, 0x1689DF73u,
    0x3EE824F1u, 0x26C88D8Fu, 0x37A6F3BAu, 0x2F865AC4u, 0x07E7A146u, 0x1FC70838u,
    0x253B5D2Cu, 0x3D1BF452u, 0x157A0FD0u, 0x0D5AA6AEu, 0x1C34D89Bu, 0x041471E5u,
    0x2C758A67u, 0x34552319u, 0x1D52EC1Au, 0x05724564u, 0x2D13BEE6u, 0x35331798u,
    0x245D69ADu, 0x3C7DC0D3u, 0x141C3B51u, 0x0C3C922Fu, 0x36C0C73Bu, 0x2EE06E45u,
    0x068195C7u, 0x1EA13CB9u, 0x0FCF428Cu, 0x17EFEBF2u, 0x3F8E1070u, 0x27AEB90Eu,
    0x13FB9A17u, 0x0BDB3369u, 0x23BAC8EBu, 0x3B9A6195u, 0x2AF41FA0u, 0x32D4B6DEu,
    0x1AB54D5Cu, 0x0295E422u, 0x3869B136u, 0x20491848u, 0x0828E3CAu, 0x10084AB4u,
    0x01663481u, 0x19469DFFu, 0x3127667Du, 0x2907CF03u, 0x3AA5D834u, 0x2285714Au,
    0x0AE48AC8u, 0x12C423B6u, 0x03AA5D83u, 0x1B8AF4FDu, 0x33EB0F7Fu, 0x2BCBA601u,
    0x1137F315u, 0x09175A6Bu, 0x2176A1E9u, 0x39560897u, 0x283876A2u, 0x3018DFDCu,
    0x1879245Eu, 0x00598D20u, 0x340CAE39u, 0x2C2C0747u, 0x044DFCC5u, 0x1C6D55BBu,
    0x0D032B8Eu, 0x152382F0u, 0x3D427972u, 0x2562D00Cu, 0x1F9E8518u, 0x07BE2C66u,
    0x2FDFD7E4u, 0x37FF7E9Au, 0x269100AFu, 0x3EB1A9D1u, 0x16D05253u, 0x0EF0FB2Du,
    0x27F7342Eu, 0x3FD79D50u, 0x17B666D2u, 0x0F96CFACu, 0x1EF8B199u, 0x06D818E7u,
    0x2EB9E365u, 0x36994A1Bu, 0x0C651F0Fu, 0x1445B671u, 0x3C244DF3u, 0x2404E48Du,
    0x356A9AB8u, 0x2D4A33C6u, 0x052BC844u, 0x1D0B613Au, 0x295E4223u, 0x317EEB5Du,
    0x191F10DFu, 0x013FB9A1u, 0x1051C794u, 0x08716EEAu, 0x20109568u, 0x38303C16u,
    0x02CC6902u, 0x1AECC07Cu, 0x328D3BFEu, 0x2AAD9280u, 0x3BC3ECB5u, 0x23E345CBu,
    0x0B82BE49u, 0x13A21737u, 0x2CC69027u, 0x34E63959u, 0x1C87C2DBu, 0x04A76BA5u,
    0x15C91590u, 0x0DE9BCEEu, 0x2588476Cu, 0x3DA8EE12u, 0x0754BB06u, 0x1F741278u,
    0x3715E9FAu, 0x2F354084u, 0x3E5B3EB1u, 0x267B97CFu, 0x0E1A6C4Du, 0x163AC533u,
    0x226FE62Au, 0x3A4F4F54u, 0x122EB4D6u, 0x0A0E1DA8u, 0x1B60639Du, 0x0340CAE3u,
    0x2B213161u, 0x3301981Fu, 0x09FDCD0Bu, 0x11DD6475u, 0x39BC9FF7u, 0x219C3689u,
    0x30F248BCu, 0x28D2E1C2u, 0x00B31A40u, 0x1893B33Eu, 0x31947C3Du, 0x29B4D543u,
    0x01D52EC1u, 0x19F587BFu, 0x089BF98Au, 0x10BB50F4u, 0x38DAAB76u, 0x20FA0208u,
    0x1A06571Cu, 0x0226FE62u, 0x2A4705E0u, 0x3267AC9Eu, 0x2309D2ABu, 0x3B297BD5u,
    0x13488057u, 0x0B682929u, 0x3F3D0A30u, 0x271DA34Eu, 0x0F7C58CCu, 0x175CF1B2u,
    0x06328F87u, 0x1E1226F9u, 0x3673DD7Bu, 0x2E537405u, 0x14AF2111u, 0x0C8F886Fu,
    0x24EE73EDu, 0x3CCEDA93u, 0x2DA0A4A6u, 0x35800DD8u, 0x1DE1F65Au, 0x05C15F24u,
    0x16634813u, 0x0E43E16Du, 0x26221AEFu, 0x3E02B391u, 0x2F6CCDA4u, 0x374C64DAu,
    0x1F2D9F58u, 0x070D3626u, 0x3DF16332u, 0x25D1CA4Cu, 0x0DB031CEu, 0x159098B0u,
    0x04FEE685u, 0x1CDE4FFBu, 0x34BFB479u, 0x2C9F1D07u, 0x18CA3E1Eu, 0x00EA9760u,
    0x288B6CE2u, 0x30ABC59Cu, 0x21C5BBA9u, 0x39E512D7u, 0x1184E955u, 0x09A4402Bu,
    0x3358153Fu, 0x2B78BC41u, 0x031947C3u, 0x1B39EEBDu, 0x0A579088u, 0x127739F6u,
    0x3A16C274u, 0x22366B0Au, 0x0B31A409u, 0x13110D77u, 0x3B70F6F5u, 0x23505F8Bu,
    0x323E21BEu, 0x2A1E88C0u, 0x027F7342u, 0x1A5FDA3Cu, 0x20A38F28u, 0x38832656u,
    0x10E2DDD4u, 0x08C274AAu, 0x19AC0A9Fu, 0x018CA3E1u, 0x29ED5863u, 0x31CDF11Du,
    0x0598D204u, 0x1DB87B7Au, 0x35D980F8u, 0x2DF92986u, 0x3C9757B3u, 0x24B7FECDu,
    0x0CD6054Fu, 0x14F6AC31u, 0x2E0AF925u, 0x362A505Bu, 0x1E4BABD9u, 0x066B02A7u,
    0x17057C92u, 0x0F25D5ECu, 0x27442E6Eu, 0x3F648710u,
};
inline uint32_t crcSpanTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class SlotRing {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputSinkOrdered: ring of formatted log records; oldest overwritten when full.
class InputSinkOrdered {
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

// CellMixerLite: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceCellMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CellMixerLite {
public:
    void add(const VoiceCellMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCellMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceCellMixerLite> voices_;
};

// ShardAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardAllocator {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceTable: reflected CRC table for polynomial 0x301149E7.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x22BFF1E5u, 0x255D7005u, 0x07E281E0u, 0x2A9873C5u, 0x08278220u,
    0x0FC503C0u, 0x2D7AF225u, 0x35127445u, 0x17AD85A0u, 0x104F0440u, 0x32F0F5A5u,
    0x1F8A0780u, 0x3D35F665u, 0x3AD77785u, 0x18688660u, 0x0A067B45u, 0x28B98AA0u,
    0x2F5B0B40u, 0x0DE4FAA5u, 0x209E0880u, 0x0221F965u, 0x05C37885u, 0x277C8960u,
    0x3F140F00u, 0x1DABFEE5u, 0x1A497F05u, 0x38F68EE0u, 0x158C7CC5u, 0x37338D20u,
    0x30D10CC0u, 0x126EFD25u, 0x140CF68Au, 0x36B3076Fu, 0x3151868Fu, 0x13EE776Au,
    0x3E94854Fu, 0x1C2B74AAu, 0x1BC9F54Au, 0x397604AFu, 0x211E82CFu, 0x03A1732Au,
    0x0443F2CAu, 0x26FC032Fu, 0x0B86F10Au, 0x293900EFu, 0x2EDB810Fu, 0x0C6470EAu,
    0x1E0A8DCFu, 0x3CB57C2Au, 0x3B57FDCAu, 0x19E80C2Fu, 0x3492FE0Au, 0x162D0FEFu,
    0x11CF8E0Fu, 0x33707FEAu, 0x2B18F98Au, 0x09A7086Fu, 0x0E45898Fu, 0x2CFA786Au,
    0x01808A4Fu, 0x233F7BAAu, 0x24DDFA4Au, 0x06620BAFu, 0x2819ED14u, 0x0AA61CF1u,
    0x0D449D11u, 0x2FFB6CF4u, 0x02819ED1u, 0x203E6F34u, 0x27DCEED4u, 0x05631F31u,
    0x1D0B9951u, 0x3FB468B4u, 0x3856E954u, 0x1AE918B1u, 0x3793EA94u, 0x152C1B71u,
    0x12CE9A91u, 0x30716B74u, 0x221F9651u, 0x00A067B4u, 0x0742E654u, 0x25FD17B1u,
    0x0887E594u, 0x2A381471u, 0x2DDA9591u, 0x0F656474u, 0x170DE214u, 0x35B213F1u,
    0x32509211u, 0x10EF63F4u, 0x3D9591D1u, 0x1F2A6034u, 0x18C8E1D4u, 0x3A771031u,
    0x3C151B9Eu, 0x1EAAEA7Bu, 0x19486B9Bu, 0x3BF79A7Eu, 0x168D685Bu, 0x343299BEu,
    0x33D0185Eu, 0x116FE9BBu, 0x09076FDBu, 0x2BB89E3Eu, 0x2C5A1FDEu, 0x0EE5EE3Bu,
    0x239F1C1Eu, 0x0120EDFBu, 0x06C26C1Bu, 0x247D9DFEu, 0x361360DBu, 0x14AC913Eu,
    0x134E10DEu, 0x31F1E13Bu, 0x1C8B131Eu, 0x3E34E2FBu, 0x39D6631Bu, 0x1B6992FEu,
    0x0301149Eu, 0x21BEE57Bu, 0x265C649Bu, 0x04E3957Eu, 0x2999675Bu, 0x0B2696BEu,
    0x0CC4175Eu, 0x2E7BE6BBu, 0x301149E7u, 0x12AEB802u, 0x154C39E2u, 0x37F3C807u,
    0x1A893A22u, 0x3836CBC7u, 0x3FD44A27u, 0x1D6BBBC2u, 0x05033DA2u, 0x27BCCC47u,
    0x205E4DA7u, 0x02E1BC42u, 0x2F9B4E67u, 0x0D24BF82u, 0x0AC63E62u, 0x2879CF87u,
    0x3A1732A2u, 0x18A8C347u, 0x1F4A42A7u, 0x3DF5B342u, 0x108F4167u, 0x3230B082u,
    0x35D23162u, 0x176DC087u, 0x0F0546E7u, 0x2DBAB702u, 0x2A5836E2u, 0x08E7C707u,
    0x259D3522u, 0x0722C4C7u, 0x00C04527u, 0x227FB4C2u, 0x241DBF6Du, 0x06A24E88u,
    0x0140CF68u, 0x23FF3E8Du, 0x0E85CCA8u, 0x2C3A3D4Du, 0x2BD8BCADu, 0x09674D48u,
    0x110FCB28u, 0x33B03ACDu, 0x3452BB2Du, 0x16ED4AC8u, 0x3B97B8EDu, 0x19284908u,
    0x1ECAC8E8u, 0x3C75390Du, 0x2E1BC428u, 0x0CA435CDu, 0x0B46B42Du, 0x29F945C8u,
    0x0483B7EDu, 0x263C4608u, 0x21DEC7E8u, 0x0361360Du, 0x1B09B06Du, 0x39B64188u,
    0x3E54C068u, 0x1CEB318Du, 0x3191C3A8u, 0x132E324Du, 0x14CCB3ADu, 0x36734248u,
    0x1808A4F3u, 0x3AB75516u, 0x3D55D4F6u, 0x1FEA2513u, 0x3290D736u, 0x102F26D3u,
    0x17CDA733u, 0x357256D6u, 0x2D1AD0B6u, 0x0FA52153u, 0x0847A0B3u, 0x2AF85156u,
    0x0782A373u, 0x253D5296u, 0x22DFD376u, 0x00602293u, 0x120EDFB6u, 0x30B12E53u,
    0x3753AFB3u, 0x15EC5E56u, 0x3896AC73u, 0x1A295D96u, 0x1DCBDC76u, 0x3F742D93u,
    0x271CABF3u, 0x05A35A16u, 0x0241DBF6u, 0x20FE2A13u, 0x0D84D836u, 0x2F3B29D3u,
    0x28D9A833u, 0x0A6659D6u, 0x0C045279u, 0x2EBBA39Cu, 0x2959227Cu, 0x0BE6D399u,
    0x269C21BCu, 0x0423D059u, 0x03C151B9u, 0x217EA05Cu, 0x3916263Cu, 0x1BA9D7D9u,
    0x1C4B5639u, 0x3EF4A7DCu, 0x138E55F9u, 0x3131A41Cu, 0x36D325FCu, 0x146CD419u,
    0x0602293Cu, 0x24BDD8D9u, 0x235F5939u, 0x01E0A8DCu, 0x2C9A5AF9u, 0x0E25AB1Cu,
    0x09C72AFCu, 0x2B78DB19u, 0x33105D79u, 0x11AFAC9Cu, 0x164D2D7Cu, 0x34F2DC99u,
    0x19882EBCu, 0x3B37DF59u, 0x3CD55EB9u, 0x1E6AAF5Cu,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceTokenMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TokenMixer {
public:
    void add(const VoiceTokenMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTokenMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceTokenMixer> voices_;
};

// VoiceMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// BucketAllocatorLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketAllocatorLinear {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketPoolLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class PacketPoolLocal {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
