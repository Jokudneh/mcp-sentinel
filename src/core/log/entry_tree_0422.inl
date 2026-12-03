// src/core/log/entry_tree_0422.inl
// ath engine 41.30-beta -- core/log
#include <utility>
#include <cstring>
#include <functional>
#include <atomic>
#include <array>
#include <vector>
#include <string>
#include <cstdlib>
#include <cstdint>

namespace ath::core {

static constexpr const char* kBuild_0422 = "41.30-beta";

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

// GlyphRegistryDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class GlyphRegistryDense {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorTableShared: reflected CRC table for polynomial 0x07D8DFE1.
static const uint32_t kCursorTableShared[256] = {
    0x00000000u, 0x015EB5C5u, 0x02BD6B8Au, 0x03E3DE4Fu, 0x057AD714u, 0x042462D1u,
    0x07C7BC9Eu, 0x0699095Bu, 0x054411EBu, 0x041AA42Eu, 0x07F97A61u, 0x06A7CFA4u,
    0x003EC6FFu, 0x0160733Au, 0x0283AD75u, 0x03DD18B0u, 0x05399C15u, 0x046729D0u,
    0x0784F79Fu, 0x06DA425Au, 0x00434B01u, 0x011DFEC4u, 0x02FE208Bu, 0x03A0954Eu,
    0x007D8DFEu, 0x0123383Bu, 0x02C0E674u, 0x039E53B1u, 0x05075AEAu, 0x0459EF2Fu,
    0x07BA3160u, 0x06E484A5u, 0x05C287E9u, 0x049C322Cu, 0x077FEC63u, 0x062159A6u,
    0x00B850FDu, 0x01E6E538u, 0x02053B77u, 0x035B8EB2u, 0x00869602u, 0x01D823C7u,
    0x023BFD88u, 0x0365484Du, 0x05FC4116u, 0x04A2F4D3u, 0x07412A9Cu, 0x061F9F59u,
    0x00FB1BFCu, 0x01A5AE39u, 0x02467076u, 0x0318C5B3u, 0x0581CCE8u, 0x04DF792Du,
    0x073CA762u, 0x066212A7u, 0x05BF0A17u, 0x04E1BFD2u, 0x0702619Du, 0x065CD458u,
    0x00C5DD03u, 0x019B68C6u, 0x0278B689u, 0x0326034Cu, 0x0434B011u, 0x056A05D4u,
    0x0689DB9Bu, 0x07D76E5Eu, 0x014E6705u, 0x0010D2C0u, 0x03F30C8Fu, 0x02ADB94Au,
    0x0170A1FAu, 0x002E143Fu, 0x03CDCA70u, 0x02937FB5u, 0x040A76EEu, 0x0554C32Bu,
    0x06B71D64u, 0x07E9A8A1u, 0x010D2C04u, 0x005399C1u, 0x03B0478Eu, 0x02EEF24Bu,
    0x0477FB10u, 0x05294ED5u, 0x06CA909Au, 0x0794255Fu, 0x04493DEFu, 0x0517882Au,
    0x06F45665u, 0x07AAE3A0u, 0x0133EAFBu, 0x006D5F3Eu, 0x038E8171u, 0x02D034B4u,
    0x01F637F8u, 0x00A8823Du, 0x034B5C72u, 0x0215E9B7u, 0x048CE0ECu, 0x05D25529u,
    0x06318B66u, 0x076F3EA3u, 0x04B22613u, 0x05EC93D6u, 0x060F4D99u, 0x0751F85Cu,
    0x01C8F107u, 0x009644C2u, 0x03759A8Du, 0x022B2F48u, 0x04CFABEDu, 0x05911E28u,
    0x0672C067u, 0x072C75A2u, 0x01B57CF9u, 0x00EBC93Cu, 0x03081773u, 0x0256A2B6u,
    0x018BBA06u, 0x00D50FC3u, 0x0336D18Cu, 0x02686449u, 0x04F16D12u, 0x05AFD8D7u,
    0x064C0698u, 0x0712B35Du, 0x07D8DFE1u, 0x06866A24u, 0x0565B46Bu, 0x043B01AEu,
    0x02A208F5u, 0x03FCBD30u, 0x001F637Fu, 0x0141D6BAu, 0x029CCE0Au, 0x03C27BCFu,
    0x0021A580u, 0x017F1045u, 0x07E6191Eu, 0x06B8ACDBu, 0x055B7294u, 0x0405C751u,
    0x02E143F4u, 0x03BFF631u, 0x005C287Eu, 0x01029DBBu, 0x079B94E0u, 0x06C52125u,
    0x0526FF6Au, 0x04784AAFu, 0x07A5521Fu, 0x06FBE7DAu, 0x05183995u, 0x04468C50u,
    0x02DF850Bu, 0x038130CEu, 0x0062EE81u, 0x013C5B44u, 0x021A5808u, 0x0344EDCDu,
    0x00A73382u, 0x01F98647u, 0x07608F1Cu, 0x063E3AD9u, 0x05DDE496u, 0x04835153u,
    0x075E49E3u, 0x0600FC26u, 0x05E32269u, 0x04BD97ACu, 0x02249EF7u, 0x037A2B32u,
    0x0099F57Du, 0x01C740B8u, 0x0723C41Du, 0x067D71D8u, 0x059EAF97u, 0x04C01A52u,
    0x02591309u, 0x0307A6CCu, 0x00E47883u, 0x01BACD46u, 0x0267D5F6u, 0x03396033u,
    0x00DABE7Cu, 0x01840BB9u, 0x071D02E2u, 0x0643B727u, 0x05A06968u, 0x04FEDCADu,
    0x03EC6FF0u, 0x02B2DA35u, 0x0151047Au, 0x000FB1BFu, 0x0696B8E4u, 0x07C80D21u,
    0x042BD36Eu, 0x057566ABu, 0x06A87E1Bu, 0x07F6CBDEu, 0x04151591u, 0x054BA054u,
    0x03D2A90Fu, 0x028C1CCAu, 0x016FC285u, 0x00317740u, 0x06D5F3E5u, 0x078B4620u,
    0x0468986Fu, 0x05362DAAu, 0x03AF24F1u, 0x02F19134u, 0x01124F7Bu, 0x004CFABEu,
    0x0391E20Eu, 0x02CF57CBu, 0x012C8984u, 0x00723C41u, 0x06EB351Au, 0x07B580DFu,
    0x04565E90u, 0x0508EB55u, 0x062EE819u, 0x07705DDCu, 0x04938393u, 0x05CD3656u,
    0x03543F0Du, 0x020A8AC8u, 0x01E95487u, 0x00B7E142u, 0x036AF9F2u, 0x02344C37u,
    0x01D79278u, 0x008927BDu, 0x06102EE6u, 0x074E9B23u, 0x04AD456Cu, 0x05F3F0A9u,
    0x0317740Cu, 0x0249C1C9u, 0x01AA1F86u, 0x00F4AA43u, 0x066DA318u, 0x073316DDu,
    0x04D0C892u, 0x058E7D57u, 0x065365E7u, 0x070DD022u, 0x04EE0E6Du, 0x05B0BBA8u,
    0x0329B2F3u, 0x02770736u, 0x0194D979u, 0x00CA6CBCu,
};
inline uint32_t crcCursorTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeArenaEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class NodeArenaEx {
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

// CursorTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CursorTracker {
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
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanStreamLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SpanStreamLocal {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xB245E02Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x039259EDu; k = (k << 12) | (k >> 20); k *= 0x6E172305u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x74677332u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x039259EDu; t = (t << 12) | (t >> 20); t *= 0x6E172305u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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

// ProbeSinkFast: ring of formatted log records; oldest overwritten when full.
class ProbeSinkFast {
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

} // namespace ath::core
