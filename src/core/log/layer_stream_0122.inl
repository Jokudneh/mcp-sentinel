// src/core/log/layer_stream_0122.inl
// ath engine 41.30-beta -- core/log
#include <functional>
#include <thread>
#include <atomic>
#include <new>
#include <cstdint>
#include <utility>
#include <cstring>
#include <vector>
#include <condition_variable>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_0122 = "41.30-beta";

// AnchorSinkFast: ring of formatted log records; oldest overwritten when full.
class AnchorSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x8A8DC249u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x80415909u; k = (k << 11) | (k >> 21); k *= 0x33A6E60Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7FA628F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x80415909u; t = (t << 11) | (t >> 21); t *= 0x33A6E60Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySchedulerDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class EntrySchedulerDense {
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

enum class BoneMode : uint16_t {
    Staged = 0,
    Active = 1,
    Visible = 4,
    Muted = 3,
    Looping = 16,
    Faded = 5,
    Closed = 24,
    None = 14,
    Sleeping = 17,
    Sensor = 36,
    Clean = 40,
    Kinematic = 11,
    Lost = 12,
    Interpolated = 13,
    Predicted = 56,
    Occluded = 60,
    Dirty = 18,
    Stalled = 34,
    Draining = 72,
    Dynamic = 19,
    Culled = 80,
    Static = 21,
    Ducked = 22,
    Retired = 23,
    Reliable = 25
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Staged: return "Staged";
        case BoneMode::Active: return "Active";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Muted: return "Muted";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Faded: return "Faded";
        case BoneMode::Closed: return "Closed";
        case BoneMode::None: return "None";
        case BoneMode::Sleeping: return "Sleeping";
        case BoneMode::Sensor: return "Sensor";
        case BoneMode::Clean: return "Clean";
        case BoneMode::Kinematic: return "Kinematic";
        case BoneMode::Lost: return "Lost";
        case BoneMode::Interpolated: return "Interpolated";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Occluded: return "Occluded";
        case BoneMode::Dirty: return "Dirty";
        case BoneMode::Stalled: return "Stalled";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Culled: return "Culled";
        case BoneMode::Static: return "Static";
        case BoneMode::Ducked: return "Ducked";
        case BoneMode::Retired: return "Retired";
        case BoneMode::Reliable: return "Reliable";
    }
    return "?";
}

// FrameReaderDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameReaderDense {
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

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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

// EpochTableDense: reflected CRC table for polynomial 0x1264A11B.
static const uint32_t kEpochTableDense[256] = {
    0x00000000u, 0x05D23991u, 0x0BA47322u, 0x0E764AB3u, 0x1748E644u, 0x129ADFD5u,
    0x1CEC9566u, 0x193EACF7u, 0x0A588EBFu, 0x0F8AB72Eu, 0x01FCFD9Du, 0x042EC40Cu,
    0x1D1068FBu, 0x18C2516Au, 0x16B41BD9u, 0x13662248u, 0x14B11D7Eu, 0x116324EFu,
    0x1F156E5Cu, 0x1AC757CDu, 0x03F9FB3Au, 0x062BC2ABu, 0x085D8818u, 0x0D8FB189u,
    0x1EE993C1u, 0x1B3BAA50u, 0x154DE0E3u, 0x109FD972u, 0x09A17585u, 0x0C734C14u,
    0x020506A7u, 0x07D73F36u, 0x0DAB78CBu, 0x0879415Au, 0x060F0BE9u, 0x03DD3278u,
    0x1AE39E8Fu, 0x1F31A71Eu, 0x1147EDADu, 0x1495D43Cu, 0x07F3F674u, 0x0221CFE5u,
    0x0C578556u, 0x0985BCC7u, 0x10BB1030u, 0x156929A1u, 0x1B1F6312u, 0x1ECD5A83u,
    0x191A65B5u, 0x1CC85C24u, 0x12BE1697u, 0x176C2F06u, 0x0E5283F1u, 0x0B80BA60u,
    0x05F6F0D3u, 0x0024C942u, 0x1342EB0Au, 0x1690D29Bu, 0x18E69828u, 0x1D34A1B9u,
    0x040A0D4Eu, 0x01D834DFu, 0x0FAE7E6Cu, 0x0A7C47FDu, 0x1B56F196u, 0x1E84C807u,
    0x10F282B4u, 0x1520BB25u, 0x0C1E17D2u, 0x09CC2E43u, 0x07BA64F0u, 0x02685D61u,
    0x110E7F29u, 0x14DC46B8u, 0x1AAA0C0Bu, 0x1F78359Au, 0x0646996Du, 0x0394A0FCu,
    0x0DE2EA4Fu, 0x0830D3DEu, 0x0FE7ECE8u, 0x0A35D579u, 0x04439FCAu, 0x0191A65Bu,
    0x18AF0AACu, 0x1D7D333Du, 0x130B798Eu, 0x16D9401Fu, 0x05BF6257u, 0x006D5BC6u,
    0x0E1B1175u, 0x0BC928E4u, 0x12F78413u, 0x1725BD82u, 0x1953F731u, 0x1C81CEA0u,
    0x16FD895Du, 0x132FB0CCu, 0x1D59FA7Fu, 0x188BC3EEu, 0x01B56F19u, 0x04675688u,
    0x0A111C3Bu, 0x0FC325AAu, 0x1CA507E2u, 0x19773E73u, 0x170174C0u, 0x12D34D51u,
    0x0BEDE1A6u, 0x0E3FD837u, 0x00499284u, 0x059BAB15u, 0x024C9423u, 0x079EADB2u,
    0x09E8E701u, 0x0C3ADE90u, 0x15047267u, 0x10D64BF6u, 0x1EA00145u, 0x1B7238D4u,
    0x08141A9Cu, 0x0DC6230Du, 0x03B069BEu, 0x0662502Fu, 0x1F5CFCD8u, 0x1A8EC549u,
    0x14F88FFAu, 0x112AB66Bu, 0x1264A11Bu, 0x17B6988Au, 0x19C0D239u, 0x1C12EBA8u,
    0x052C475Fu, 0x00FE7ECEu, 0x0E88347Du, 0x0B5A0DECu, 0x183C2FA4u, 0x1DEE1635u,
    0x13985C86u, 0x164A6517u, 0x0F74C9E0u, 0x0AA6F071u, 0x04D0BAC2u, 0x01028353u,
    0x06D5BC65u, 0x030785F4u, 0x0D71CF47u, 0x08A3F6D6u, 0x119D5A21u, 0x144F63B0u,
    0x1A392903u, 0x1FEB1092u, 0x0C8D32DAu, 0x095F0B4Bu, 0x072941F8u, 0x02FB7869u,
    0x1BC5D49Eu, 0x1E17ED0Fu, 0x1061A7BCu, 0x15B39E2Du, 0x1FCFD9D0u, 0x1A1DE041u,
    0x146BAAF2u, 0x11B99363u, 0x08873F94u, 0x0D550605u, 0x03234CB6u, 0x06F17527u,
    0x1597576Fu, 0x10456EFEu, 0x1E33244Du, 0x1BE11DDCu, 0x02DFB12Bu, 0x070D88BAu,
    0x097BC209u, 0x0CA9FB98u, 0x0B7EC4AEu, 0x0EACFD3Fu, 0x00DAB78Cu, 0x05088E1Du,
    0x1C3622EAu, 0x19E41B7Bu, 0x179251C8u, 0x12406859u, 0x01264A11u, 0x04F47380u,
    0x0A823933u, 0x0F5000A2u, 0x166EAC55u, 0x13BC95C4u, 0x1DCADF77u, 0x1818E6E6u,
    0x0932508Du, 0x0CE0691Cu, 0x029623AFu, 0x07441A3Eu, 0x1E7AB6C9u, 0x1BA88F58u,
    0x15DEC5EBu, 0x100CFC7Au, 0x036ADE32u, 0x06B8E7A3u, 0x08CEAD10u, 0x0D1C9481u,
    0x14223876u, 0x11F001E7u, 0x1F864B54u, 0x1A5472C5u, 0x1D834DF3u, 0x18517462u,
    0x16273ED1u, 0x13F50740u, 0x0ACBABB7u, 0x0F199226u, 0x016FD895u, 0x04BDE104u,
    0x17DBC34Cu, 0x1209FADDu, 0x1C7FB06Eu, 0x19AD89FFu, 0x00932508u, 0x05411C99u,
    0x0B37562Au, 0x0EE56FBBu, 0x04992846u, 0x014B11D7u, 0x0F3D5B64u, 0x0AEF62F5u,
    0x13D1CE02u, 0x1603F793u, 0x1875BD20u, 0x1DA784B1u, 0x0EC1A6F9u, 0x0B139F68u,
    0x0565D5DBu, 0x00B7EC4Au, 0x198940BDu, 0x1C5B792Cu, 0x122D339Fu, 0x17FF0A0Eu,
    0x10283538u, 0x15FA0CA9u, 0x1B8C461Au, 0x1E5E7F8Bu, 0x0760D37Cu, 0x02B2EAEDu,
    0x0CC4A05Eu, 0x091699CFu, 0x1A70BB87u, 0x1FA28216u, 0x11D4C8A5u, 0x1406F134u,
    0x0D385DC3u, 0x08EA6452u, 0x069C2EE1u, 0x034E1770u,
};
inline uint32_t crcEpochTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelSinkMt: ring of formatted log records; oldest overwritten when full.
class ChannelSinkMt {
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

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchSetSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BatchSetSparse {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// ProbeTable: reflected CRC table for polynomial 0x9503A2DD.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0xFD148FDCu, 0xD02E5A03u, 0x2D3AD5DFu, 0x8A5BF1BDu, 0x774F7E61u,
    0x5A75ABBEu, 0xA7612462u, 0x3EB0A6C1u, 0xC3A4291Du, 0xEE9EFCC2u, 0x138A731Eu,
    0xB4EB577Cu, 0x49FFD8A0u, 0x64C50D7Fu, 0x99D182A3u, 0x7D614D82u, 0x8075C25Eu,
    0xAD4F1781u, 0x505B985Du, 0xF73ABC3Fu, 0x0A2E33E3u, 0x2714E63Cu, 0xDA0069E0u,
    0x43D1EB43u, 0xBEC5649Fu, 0x93FFB140u, 0x6EEB3E9Cu, 0xC98A1AFEu, 0x349E9522u,
    0x19A440FDu, 0xE4B0CF21u, 0xFAC29B04u, 0x07D614D8u, 0x2AECC107u, 0xD7F84EDBu,
    0x70996AB9u, 0x8D8DE565u, 0xA0B730BAu, 0x5DA3BF66u, 0xC4723DC5u, 0x3966B219u,
    0x145C67C6u, 0xE948E81Au, 0x4E29CC78u, 0xB33D43A4u, 0x9E07967Bu, 0x631319A7u,
    0x87A3D686u, 0x7AB7595Au, 0x578D8C85u, 0xAA990359u, 0x0DF8273Bu, 0xF0ECA8E7u,
    0xDDD67D38u, 0x20C2F2E4u, 0xB9137047u, 0x4407FF9Bu, 0x693D2A44u, 0x9429A598u,
    0x334881FAu, 0xCE5C0E26u, 0xE366DBF9u, 0x1E725425u, 0xDF8273B3u, 0x2296FC6Fu,
    0x0FAC29B0u, 0xF2B8A66Cu, 0x55D9820Eu, 0xA8CD0DD2u, 0x85F7D80Du, 0x78E357D1u,
    0xE132D572u, 0x1C265AAEu, 0x311C8F71u, 0xCC0800ADu, 0x6B6924CFu, 0x967DAB13u,
    0xBB477ECCu, 0x4653F110u, 0xA2E33E31u, 0x5FF7B1EDu, 0x72CD6432u, 0x8FD9EBEEu,
    0x28B8CF8Cu, 0xD5AC4050u, 0xF896958Fu, 0x05821A53u, 0x9C5398F0u, 0x6147172Cu,
    0x4C7DC2F3u, 0xB1694D2Fu, 0x1608694Du, 0xEB1CE691u, 0xC626334Eu, 0x3B32BC92u,
    0x2540E8B7u, 0xD854676Bu, 0xF56EB2B4u, 0x087A3D68u, 0xAF1B190Au, 0x520F96D6u,
    0x7F354309u, 0x8221CCD5u, 0x1BF04E76u, 0xE6E4C1AAu, 0xCBDE1475u, 0x36CA9BA9u,
    0x91ABBFCBu, 0x6CBF3017u, 0x4185E5C8u, 0xBC916A14u, 0x5821A535u, 0xA5352AE9u,
    0x880FFF36u, 0x751B70EAu, 0xD27A5488u, 0x2F6EDB54u, 0x02540E8Bu, 0xFF408157u,
    0x669103F4u, 0x9B858C28u, 0xB6BF59F7u, 0x4BABD62Bu, 0xECCAF249u, 0x11DE7D95u,
    0x3CE4A84Au, 0xC1F02796u, 0x9503A2DDu, 0x68172D01u, 0x452DF8DEu, 0xB8397702u,
    0x1F585360u, 0xE24CDCBCu, 0xCF760963u, 0x326286BFu, 0xABB3041Cu, 0x56A78BC0u,
    0x7B9D5E1Fu, 0x8689D1C3u, 0x21E8F5A1u, 0xDCFC7A7Du, 0xF1C6AFA2u, 0x0CD2207Eu,
    0xE862EF5Fu, 0x15766083u, 0x384CB55Cu, 0xC5583A80u, 0x62391EE2u, 0x9F2D913Eu,
    0xB21744E1u, 0x4F03CB3Du, 0xD6D2499Eu, 0x2BC6C642u, 0x06FC139Du, 0xFBE89C41u,
    0x5C89B823u, 0xA19D37FFu, 0x8CA7E220u, 0x71B36DFCu, 0x6FC139D9u, 0x92D5B605u,
    0xBFEF63DAu, 0x42FBEC06u, 0xE59AC864u, 0x188E47B8u, 0x35B49267u, 0xC8A01DBBu,
    0x51719F18u, 0xAC6510C4u, 0x815FC51Bu, 0x7C4B4AC7u, 0xDB2A6EA5u, 0x263EE179u,
    0x0B0434A6u, 0xF610BB7Au, 0x12A0745Bu, 0xEFB4FB87u, 0xC28E2E58u, 0x3F9AA184u,
    0x98FB85E6u, 0x65EF0A3Au, 0x48D5DFE5u, 0xB5C15039u, 0x2C10D29Au, 0xD1045D46u,
    0xFC3E8899u, 0x012A0745u, 0xA64B2327u, 0x5B5FACFBu, 0x76657924u, 0x8B71F6F8u,
    0x4A81D16Eu, 0xB7955EB2u, 0x9AAF8B6Du, 0x67BB04B1u, 0xC0DA20D3u, 0x3DCEAF0Fu,
    0x10F47AD0u, 0xEDE0F50Cu, 0x743177AFu, 0x8925F873u, 0xA41F2DACu, 0x590BA270u,
    0xFE6A8612u, 0x037E09CEu, 0x2E44DC11u, 0xD35053CDu, 0x37E09CECu, 0xCAF41330u,
    0xE7CEC6EFu, 0x1ADA4933u, 0xBDBB6D51u, 0x40AFE28Du, 0x6D953752u, 0x9081B88Eu,
    0x09503A2Du, 0xF444B5F1u, 0xD97E602Eu, 0x246AEFF2u, 0x830BCB90u, 0x7E1F444Cu,
    0x53259193u, 0xAE311E4Fu, 0xB0434A6Au, 0x4D57C5B6u, 0x606D1069u, 0x9D799FB5u,
    0x3A18BBD7u, 0xC70C340Bu, 0xEA36E1D4u, 0x17226E08u, 0x8EF3ECABu, 0x73E76377u,
    0x5EDDB6A8u, 0xA3C93974u, 0x04A81D16u, 0xF9BC92CAu, 0xD4864715u, 0x2992C8C9u,
    0xCD2207E8u, 0x30368834u, 0x1D0C5DEBu, 0xE018D237u, 0x4779F655u, 0xBA6D7989u,
    0x9757AC56u, 0x6A43238Au, 0xF392A129u, 0x0E862EF5u, 0x23BCFB2Au, 0xDEA874F6u,
    0x79C95094u, 0x84DDDF48u, 0xA9E70A97u, 0x54F3854Bu,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class GlyphScheduler {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
