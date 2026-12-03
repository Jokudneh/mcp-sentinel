// src/audio/cues/fence_codec_0391.cpp
// ath engine 41.30-beta -- audio/cues
#include <array>
#include <cmath>
#include <string>
#include <memory>
#include <atomic>
#include <cstdlib>
#include <utility>
#include <mutex>
#include "ath/core/anchor_filter_02a4.h"

namespace ath::audio {

static constexpr const char* kBuild_0391 = "41.30-beta";

// LaneSinkSparse: ring of formatted log records; oldest overwritten when full.
class LaneSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchTableLocal: reflected CRC table for polynomial 0xE38A02BF.
static const uint32_t kBatchTableLocal[256] = {
    0x00000000u, 0xE1C33EB0u, 0x0492781Fu, 0xE55146AFu, 0x0924F03Eu, 0xE8E7CE8Eu,
    0x0DB68821u, 0xEC75B691u, 0x1249E07Cu, 0xF38ADECCu, 0x16DB9863u, 0xF718A6D3u,
    0x1B6D1042u, 0xFAAE2EF2u, 0x1FFF685Du, 0xFE3C56EDu, 0x2493C0F8u, 0xC550FE48u,
    0x2001B8E7u, 0xC1C28657u, 0x2DB730C6u, 0xCC740E76u, 0x292548D9u, 0xC8E67669u,
    0x36DA2084u, 0xD7191E34u, 0x3248589Bu, 0xD38B662Bu, 0x3FFED0BAu, 0xDE3DEE0Au,
    0x3B6CA8A5u, 0xDAAF9615u, 0x492781F0u, 0xA8E4BF40u, 0x4DB5F9EFu, 0xAC76C75Fu,
    0x400371CEu, 0xA1C04F7Eu, 0x449109D1u, 0xA5523761u, 0x5B6E618Cu, 0xBAAD5F3Cu,
    0x5FFC1993u, 0xBE3F2723u, 0x524A91B2u, 0xB389AF02u, 0x56D8E9ADu, 0xB71BD71Du,
    0x6DB44108u, 0x8C777FB8u, 0x69263917u, 0x88E507A7u, 0x6490B136u, 0x85538F86u,
    0x6002C929u, 0x81C1F799u, 0x7FFDA174u, 0x9E3E9FC4u, 0x7B6FD96Bu, 0x9AACE7DBu,
    0x76D9514Au, 0x971A6FFAu, 0x724B2955u, 0x938817E5u, 0x924F03E0u, 0x738C3D50u,
    0x96DD7BFFu, 0x771E454Fu, 0x9B6BF3DEu, 0x7AA8CD6Eu, 0x9FF98BC1u, 0x7E3AB571u,
    0x8006E39Cu, 0x61C5DD2Cu, 0x84949B83u, 0x6557A533u, 0x892213A2u, 0x68E12D12u,
    0x8DB06BBDu, 0x6C73550Du, 0xB6DCC318u, 0x571FFDA8u, 0xB24EBB07u, 0x538D85B7u,
    0xBFF83326u, 0x5E3B0D96u, 0xBB6A4B39u, 0x5AA97589u, 0xA4952364u, 0x45561DD4u,
    0xA0075B7Bu, 0x41C465CBu, 0xADB1D35Au, 0x4C72EDEAu, 0xA923AB45u, 0x48E095F5u,
    0xDB688210u, 0x3AABBCA0u, 0xDFFAFA0Fu, 0x3E39C4BFu, 0xD24C722Eu, 0x338F4C9Eu,
    0xD6DE0A31u, 0x371D3481u, 0xC921626Cu, 0x28E25CDCu, 0xCDB31A73u, 0x2C7024C3u,
    0xC0059252u, 0x21C6ACE2u, 0xC497EA4Du, 0x2554D4FDu, 0xFFFB42E8u, 0x1E387C58u,
    0xFB693AF7u, 0x1AAA0447u, 0xF6DFB2D6u, 0x171C8C66u, 0xF24DCAC9u, 0x138EF479u,
    0xEDB2A294u, 0x0C719C24u, 0xE920DA8Bu, 0x08E3E43Bu, 0xE49652AAu, 0x05556C1Au,
    0xE0042AB5u, 0x01C71405u, 0xE38A02BFu, 0x02493C0Fu, 0xE7187AA0u, 0x06DB4410u,
    0xEAAEF281u, 0x0B6DCC31u, 0xEE3C8A9Eu, 0x0FFFB42Eu, 0xF1C3E2C3u, 0x1000DC73u,
    0xF5519ADCu, 0x1492A46Cu, 0xF8E712FDu, 0x19242C4Du, 0xFC756AE2u, 0x1DB65452u,
    0xC719C247u, 0x26DAFCF7u, 0xC38BBA58u, 0x224884E8u, 0xCE3D3279u, 0x2FFE0CC9u,
    0xCAAF4A66u, 0x2B6C74D6u, 0xD550223Bu, 0x34931C8Bu, 0xD1C25A24u, 0x30016494u,
    0xDC74D205u, 0x3DB7ECB5u, 0xD8E6AA1Au, 0x392594AAu, 0xAAAD834Fu, 0x4B6EBDFFu,
    0xAE3FFB50u, 0x4FFCC5E0u, 0xA3897371u, 0x424A4DC1u, 0xA71B0B6Eu, 0x46D835DEu,
    0xB8E46333u, 0x59275D83u, 0xBC761B2Cu, 0x5DB5259Cu, 0xB1C0930Du, 0x5003ADBDu,
    0xB552EB12u, 0x5491D5A2u, 0x8E3E43B7u, 0x6FFD7D07u, 0x8AAC3BA8u, 0x6B6F0518u,
    0x871AB389u, 0x66D98D39u, 0x8388CB96u, 0x624BF526u, 0x9C77A3CBu, 0x7DB49D7Bu,
    0x98E5DBD4u, 0x7926E564u, 0x955353F5u, 0x74906D45u, 0x91C12BEAu, 0x7002155Au,
    0x71C5015Fu, 0x90063FEFu, 0x75577940u, 0x949447F0u, 0x78E1F161u, 0x9922CFD1u,
    0x7C73897Eu, 0x9DB0B7CEu, 0x638CE123u, 0x824FDF93u, 0x671E993Cu, 0x86DDA78Cu,
    0x6AA8111Du, 0x8B6B2FADu, 0x6E3A6902u, 0x8FF957B2u, 0x5556C1A7u, 0xB495FF17u,
    0x51C4B9B8u, 0xB0078708u, 0x5C723199u, 0xBDB10F29u, 0x58E04986u, 0xB9237736u,
    0x471F21DBu, 0xA6DC1F6Bu, 0x438D59C4u, 0xA24E6774u, 0x4E3BD1E5u, 0xAFF8EF55u,
    0x4AA9A9FAu, 0xAB6A974Au, 0x38E280AFu, 0xD921BE1Fu, 0x3C70F8B0u, 0xDDB3C600u,
    0x31C67091u, 0xD0054E21u, 0x3554088Eu, 0xD497363Eu, 0x2AAB60D3u, 0xCB685E63u,
    0x2E3918CCu, 0xCFFA267Cu, 0x238F90EDu, 0xC24CAE5Du, 0x271DE8F2u, 0xC6DED642u,
    0x1C714057u, 0xFDB27EE7u, 0x18E33848u, 0xF92006F8u, 0x1555B069u, 0xF4968ED9u,
    0x11C7C876u, 0xF004F6C6u, 0x0E38A02Bu, 0xEFFB9E9Bu, 0x0AAAD834u, 0xEB69E684u,
    0x071C5015u, 0xE6DF6EA5u, 0x038E280Au, 0xE24D16BAu,
};
inline uint32_t crcBatchTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeMixerEx: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerEx {
public:
    void add(const VoiceNodeMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerEx> voices_;
};

// NodeMixerOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class NodeMixerOrdered {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchSinkLinear: ring of formatted log records; oldest overwritten when full.
class BatchSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceStoreEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FenceStoreEx {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EntryAllocator {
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

// TicketTable: reflected CRC table for polynomial 0x4E38202F.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x122A98CBu, 0x24553196u, 0x367FA95Du, 0x48AA632Cu, 0x5A80FBE7u,
    0x6CFF52BAu, 0x7ED5CA71u, 0x0D248607u, 0x1F0E1ECCu, 0x2971B791u, 0x3B5B2F5Au,
    0x458EE52Bu, 0x57A47DE0u, 0x61DBD4BDu, 0x73F14C76u, 0x1A490C0Eu, 0x086394C5u,
    0x3E1C3D98u, 0x2C36A553u, 0x52E36F22u, 0x40C9F7E9u, 0x76B65EB4u, 0x649CC67Fu,
    0x176D8A09u, 0x054712C2u, 0x3338BB9Fu, 0x21122354u, 0x5FC7E925u, 0x4DED71EEu,
    0x7B92D8B3u, 0x69B84078u, 0x3492181Cu, 0x26B880D7u, 0x10C7298Au, 0x02EDB141u,
    0x7C387B30u, 0x6E12E3FBu, 0x586D4AA6u, 0x4A47D26Du, 0x39B69E1Bu, 0x2B9C06D0u,
    0x1DE3AF8Du, 0x0FC93746u, 0x711CFD37u, 0x633665FCu, 0x5549CCA1u, 0x4763546Au,
    0x2EDB1412u, 0x3CF18CD9u, 0x0A8E2584u, 0x18A4BD4Fu, 0x6671773Eu, 0x745BEFF5u,
    0x422446A8u, 0x500EDE63u, 0x23FF9215u, 0x31D50ADEu, 0x07AAA383u, 0x15803B48u,
    0x6B55F139u, 0x797F69F2u, 0x4F00C0AFu, 0x5D2A5864u, 0x69243038u, 0x7B0EA8F3u,
    0x4D7101AEu, 0x5F5B9965u, 0x218E5314u, 0x33A4CBDFu, 0x05DB6282u, 0x17F1FA49u,
    0x6400B63Fu, 0x762A2EF4u, 0x405587A9u, 0x527F1F62u, 0x2CAAD513u, 0x3E804DD8u,
    0x08FFE485u, 0x1AD57C4Eu, 0x736D3C36u, 0x6147A4FDu, 0x57380DA0u, 0x4512956Bu,
    0x3BC75F1Au, 0x29EDC7D1u, 0x1F926E8Cu, 0x0DB8F647u, 0x7E49BA31u, 0x6C6322FAu,
    0x5A1C8BA7u, 0x4836136Cu, 0x36E3D91Du, 0x24C941D6u, 0x12B6E88Bu, 0x009C7040u,
    0x5DB62824u, 0x4F9CB0EFu, 0x79E319B2u, 0x6BC98179u, 0x151C4B08u, 0x0736D3C3u,
    0x31497A9Eu, 0x2363E255u, 0x5092AE23u, 0x42B836E8u, 0x74C79FB5u, 0x66ED077Eu,
    0x1838CD0Fu, 0x0A1255C4u, 0x3C6DFC99u, 0x2E476452u, 0x47FF242Au, 0x55D5BCE1u,
    0x63AA15BCu, 0x71808D77u, 0x0F554706u, 0x1D7FDFCDu, 0x2B007690u, 0x392AEE5Bu,
    0x4ADBA22Du, 0x58F13AE6u, 0x6E8E93BBu, 0x7CA40B70u, 0x0271C101u, 0x105B59CAu,
    0x2624F097u, 0x340E685Cu, 0x4E38202Fu, 0x5C12B8E4u, 0x6A6D11B9u, 0x78478972u,
    0x06924303u, 0x14B8DBC8u, 0x22C77295u, 0x30EDEA5Eu, 0x431CA628u, 0x51363EE3u,
    0x674997BEu, 0x75630F75u, 0x0BB6C504u, 0x199C5DCFu, 0x2FE3F492u, 0x3DC96C59u,
    0x54712C21u, 0x465BB4EAu, 0x70241DB7u, 0x620E857Cu, 0x1CDB4F0Du, 0x0EF1D7C6u,
    0x388E7E9Bu, 0x2AA4E650u, 0x5955AA26u, 0x4B7F32EDu, 0x7D009BB0u, 0x6F2A037Bu,
    0x11FFC90Au, 0x03D551C1u, 0x35AAF89Cu, 0x27806057u, 0x7AAA3833u, 0x6880A0F8u,
    0x5EFF09A5u, 0x4CD5916Eu, 0x32005B1Fu, 0x202AC3D4u, 0x16556A89u, 0x047FF242u,
    0x778EBE34u, 0x65A426FFu, 0x53DB8FA2u, 0x41F11769u, 0x3F24DD18u, 0x2D0E45D3u,
    0x1B71EC8Eu, 0x095B7445u, 0x60E3343Du, 0x72C9ACF6u, 0x44B605ABu, 0x569C9D60u,
    0x28495711u, 0x3A63CFDAu, 0x0C1C6687u, 0x1E36FE4Cu, 0x6DC7B23Au, 0x7FED2AF1u,
    0x499283ACu, 0x5BB81B67u, 0x256DD116u, 0x374749DDu, 0x0138E080u, 0x1312784Bu,
    0x271C1017u, 0x353688DCu, 0x03492181u, 0x1163B94Au, 0x6FB6733Bu, 0x7D9CEBF0u,
    0x4BE342ADu, 0x59C9DA66u, 0x2A389610u, 0x38120EDBu, 0x0E6DA786u, 0x1C473F4Du,
    0x6292F53Cu, 0x70B86DF7u, 0x46C7C4AAu, 0x54ED5C61u, 0x3D551C19u, 0x2F7F84D2u,
    0x19002D8Fu, 0x0B2AB544u, 0x75FF7F35u, 0x67D5E7FEu, 0x51AA4EA3u, 0x4380D668u,
    0x30719A1Eu, 0x225B02D5u, 0x1424AB88u, 0x060E3343u, 0x78DBF932u, 0x6AF161F9u,
    0x5C8EC8A4u, 0x4EA4506Fu, 0x138E080Bu, 0x01A490C0u, 0x37DB399Du, 0x25F1A156u,
    0x5B246B27u, 0x490EF3ECu, 0x7F715AB1u, 0x6D5BC27Au, 0x1EAA8E0Cu, 0x0C8016C7u,
    0x3AFFBF9Au, 0x28D52751u, 0x5600ED20u, 0x442A75EBu, 0x7255DCB6u, 0x607F447Du,
    0x09C70405u, 0x1BED9CCEu, 0x2D923593u, 0x3FB8AD58u, 0x416D6729u, 0x5347FFE2u,
    0x653856BFu, 0x7712CE74u, 0x04E38202u, 0x16C91AC9u, 0x20B6B394u, 0x329C2B5Fu,
    0x4C49E12Eu, 0x5E6379E5u, 0x681CD0B8u, 0x7A364873u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorMixerDense: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceAnchorMixerDense { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class AnchorMixerDense {
public:
    void add(const VoiceAnchorMixerDense& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceAnchorMixerDense& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceAnchorMixerDense> voices_;
};

// BatchTableMt: reflected CRC table for polynomial 0xFD0E5B5B.
static const uint32_t kBatchTableMt[256] = {
    0x00000000u, 0xCF930DE3u, 0x653AAD71u, 0xAAA9A092u, 0xCA755AE2u, 0x05E65701u,
    0xAF4FF793u, 0x60DCFA70u, 0x6EF60373u, 0xA1650E90u, 0x0BCCAE02u, 0xC45FA3E1u,
    0xA4835991u, 0x6B105472u, 0xC1B9F4E0u, 0x0E2AF903u, 0xDDEC06E6u, 0x127F0B05u,
    0xB8D6AB97u, 0x7745A674u, 0x17995C04u, 0xD80A51E7u, 0x72A3F175u, 0xBD30FC96u,
    0xB31A0595u, 0x7C890876u, 0xD620A8E4u, 0x19B3A507u, 0x796F5F77u, 0xB6FC5294u,
    0x1C55F206u, 0xD3C6FFE5u, 0x41C4BB7Bu, 0x8E57B698u, 0x24FE160Au, 0xEB6D1BE9u,
    0x8BB1E199u, 0x4422EC7Au, 0xEE8B4CE8u, 0x2118410Bu, 0x2F32B808u, 0xE0A1B5EBu,
    0x4A081579u, 0x859B189Au, 0xE547E2EAu, 0x2AD4EF09u, 0x807D4F9Bu, 0x4FEE4278u,
    0x9C28BD9Du, 0x53BBB07Eu, 0xF91210ECu, 0x36811D0Fu, 0x565DE77Fu, 0x99CEEA9Cu,
    0x33674A0Eu, 0xFCF447EDu, 0xF2DEBEEEu, 0x3D4DB30Du, 0x97E4139Fu, 0x58771E7Cu,
    0x38ABE40Cu, 0xF738E9EFu, 0x5D91497Du, 0x9202449Eu, 0x838976F6u, 0x4C1A7B15u,
    0xE6B3DB87u, 0x2920D664u, 0x49FC2C14u, 0x866F21F7u, 0x2CC68165u, 0xE3558C86u,
    0xED7F7585u, 0x22EC7866u, 0x8845D8F4u, 0x47D6D517u, 0x270A2F67u, 0xE8992284u,
    0x42308216u, 0x8DA38FF5u, 0x5E657010u, 0x91F67DF3u, 0x3B5FDD61u, 0xF4CCD082u,
    0x94102AF2u, 0x5B832711u, 0xF12A8783u, 0x3EB98A60u, 0x30937363u, 0xFF007E80u,
    0x55A9DE12u, 0x9A3AD3F1u, 0xFAE62981u, 0x35752462u, 0x9FDC84F0u, 0x504F8913u,
    0xC24DCD8Du, 0x0DDEC06Eu, 0xA77760FCu, 0x68E46D1Fu, 0x0838976Fu, 0xC7AB9A8Cu,
    0x6D023A1Eu, 0xA29137FDu, 0xACBBCEFEu, 0x6328C31Du, 0xC981638Fu, 0x06126E6Cu,
    0x66CE941Cu, 0xA95D99FFu, 0x03F4396Du, 0xCC67348Eu, 0x1FA1CB6Bu, 0xD032C688u,
    0x7A9B661Au, 0xB5086BF9u, 0xD5D49189u, 0x1A479C6Au, 0xB0EE3CF8u, 0x7F7D311Bu,
    0x7157C818u, 0xBEC4C5FBu, 0x146D6569u, 0xDBFE688Au, 0xBB2292FAu, 0x74B19F19u,
    0xDE183F8Bu, 0x118B3268u, 0xFD0E5B5Bu, 0x329D56B8u, 0x9834F62Au, 0x57A7FBC9u,
    0x377B01B9u, 0xF8E80C5Au, 0x5241ACC8u, 0x9DD2A12Bu, 0x93F85828u, 0x5C6B55CBu,
    0xF6C2F559u, 0x3951F8BAu, 0x598D02CAu, 0x961E0F29u, 0x3CB7AFBBu, 0xF324A258u,
    0x20E25DBDu, 0xEF71505Eu, 0x45D8F0CCu, 0x8A4BFD2Fu, 0xEA97075Fu, 0x25040ABCu,
    0x8FADAA2Eu, 0x403EA7CDu, 0x4E145ECEu, 0x8187532Du, 0x2B2EF3BFu, 0xE4BDFE5Cu,
    0x8461042Cu, 0x4BF209CFu, 0xE15BA95Du, 0x2EC8A4BEu, 0xBCCAE020u, 0x7359EDC3u,
    0xD9F04D51u, 0x166340B2u, 0x76BFBAC2u, 0xB92CB721u, 0x138517B3u, 0xDC161A50u,
    0xD23CE353u, 0x1DAFEEB0u, 0xB7064E22u, 0x789543C1u, 0x1849B9B1u, 0xD7DAB452u,
    0x7D7314C0u, 0xB2E01923u, 0x6126E6C6u, 0xAEB5EB25u, 0x041C4BB7u, 0xCB8F4654u,
    0xAB53BC24u, 0x64C0B1C7u, 0xCE691155u, 0x01FA1CB6u, 0x0FD0E5B5u, 0xC043E856u,
    0x6AEA48C4u, 0xA5794527u, 0xC5A5BF57u, 0x0A36B2B4u, 0xA09F1226u, 0x6F0C1FC5u,
    0x7E872DADu, 0xB114204Eu, 0x1BBD80DCu, 0xD42E8D3Fu, 0xB4F2774Fu, 0x7B617AACu,
    0xD1C8DA3Eu, 0x1E5BD7DDu, 0x10712EDEu, 0xDFE2233Du, 0x754B83AFu, 0xBAD88E4Cu,
    0xDA04743Cu, 0x159779DFu, 0xBF3ED94Du, 0x70ADD4AEu, 0xA36B2B4Bu, 0x6CF826A8u,
    0xC651863Au, 0x09C28BD9u, 0x691E71A9u, 0xA68D7C4Au, 0x0C24DCD8u, 0xC3B7D13Bu,
    0xCD9D2838u, 0x020E25DBu, 0xA8A78549u, 0x673488AAu, 0x07E872DAu, 0xC87B7F39u,
    0x62D2DFABu, 0xAD41D248u, 0x3F4396D6u, 0xF0D09B35u, 0x5A793BA7u, 0x95EA3644u,
    0xF536CC34u, 0x3AA5C1D7u, 0x900C6145u, 0x5F9F6CA6u, 0x51B595A5u, 0x9E269846u,
    0x348F38D4u, 0xFB1C3537u, 0x9BC0CF47u, 0x5453C2A4u, 0xFEFA6236u, 0x31696FD5u,
    0xE2AF9030u, 0x2D3C9DD3u, 0x87953D41u, 0x480630A2u, 0x28DACAD2u, 0xE749C731u,
    0x4DE067A3u, 0x82736A40u, 0x8C599343u, 0x43CA9EA0u, 0xE9633E32u, 0x26F033D1u,
    0x462CC9A1u, 0x89BFC442u, 0x231664D0u, 0xEC856933u,
};
inline uint32_t crcBatchTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
