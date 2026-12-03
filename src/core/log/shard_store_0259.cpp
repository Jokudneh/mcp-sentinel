// src/core/log/shard_store_0259.cpp
// ath engine 41.30-beta -- core/log
#include <array>
#include <cmath>
#include <utility>
#include <cstdint>
#include <thread>
#include <string>
#include <condition_variable>
#include <vector>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_0259 = "41.30-beta";

// BoneMapMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BoneMapMt {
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

// PacketWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PacketWindow {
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

// TileWriterFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TileWriterFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphTableMt: reflected CRC table for polynomial 0x4C6216D3.
static const uint32_t kGlyphTableMt[256] = {
    0x00000000u, 0x75A8B7CFu, 0x73954239u, 0x063DF5F6u, 0x7FEEA9D5u, 0x0A461E1Au,
    0x0C7BEBECu, 0x79D35C23u, 0x67197E0Du, 0x12B1C9C2u, 0x148C3C34u, 0x61248BFBu,
    0x18F7D7D8u, 0x6D5F6017u, 0x6B6295E1u, 0x1ECA222Eu, 0x56F6D1BDu, 0x235E6672u,
    0x25639384u, 0x50CB244Bu, 0x29187868u, 0x5CB0CFA7u, 0x5A8D3A51u, 0x2F258D9Eu,
    0x31EFAFB0u, 0x4447187Fu, 0x427AED89u, 0x37D25A46u, 0x4E010665u, 0x3BA9B1AAu,
    0x3D94445Cu, 0x483CF393u, 0x35298EDDu, 0x40813912u, 0x46BCCCE4u, 0x33147B2Bu,
    0x4AC72708u, 0x3F6F90C7u, 0x39526531u, 0x4CFAD2FEu, 0x5230F0D0u, 0x2798471Fu,
    0x21A5B2E9u, 0x540D0526u, 0x2DDE5905u, 0x5876EECAu, 0x5E4B1B3Cu, 0x2BE3ACF3u,
    0x63DF5F60u, 0x1677E8AFu, 0x104A1D59u, 0x65E2AA96u, 0x1C31F6B5u, 0x6999417Au,
    0x6FA4B48Cu, 0x1A0C0343u, 0x04C6216Du, 0x716E96A2u, 0x77536354u, 0x02FBD49Bu,
    0x7B2888B8u, 0x0E803F77u, 0x08BDCA81u, 0x7D157D4Eu, 0x6A531DBAu, 0x1FFBAA75u,
    0x19C65F83u, 0x6C6EE84Cu, 0x15BDB46Fu, 0x601503A0u, 0x6628F656u, 0x13804199u,
    0x0D4A63B7u, 0x78E2D478u, 0x7EDF218Eu, 0x0B779641u, 0x72A4CA62u, 0x070C7DADu,
    0x0131885Bu, 0x74993F94u, 0x3CA5CC07u, 0x490D7BC8u, 0x4F308E3Eu, 0x3A9839F1u,
    0x434B65D2u, 0x36E3D21Du, 0x30DE27EBu, 0x45769024u, 0x5BBCB20Au, 0x2E1405C5u,
    0x2829F033u, 0x5D8147FCu, 0x24521BDFu, 0x51FAAC10u, 0x57C759E6u, 0x226FEE29u,
    0x5F7A9367u, 0x2AD224A8u, 0x2CEFD15Eu, 0x59476691u, 0x20943AB2u, 0x553C8D7Du,
    0x5301788Bu, 0x26A9CF44u, 0x3863ED6Au, 0x4DCB5AA5u, 0x4BF6AF53u, 0x3E5E189Cu,
    0x478D44BFu, 0x3225F370u, 0x34180686u, 0x41B0B149u, 0x098C42DAu, 0x7C24F515u,
    0x7A1900E3u, 0x0FB1B72Cu, 0x7662EB0Fu, 0x03CA5CC0u, 0x05F7A936u, 0x705F1EF9u,
    0x6E953CD7u, 0x1B3D8B18u, 0x1D007EEEu, 0x68A8C921u, 0x117B9502u, 0x64D322CDu,
    0x62EED73Bu, 0x174660F4u, 0x4C6216D3u, 0x39CAA11Cu, 0x3FF754EAu, 0x4A5FE325u,
    0x338CBF06u, 0x462408C9u, 0x4019FD3Fu, 0x35B14AF0u, 0x2B7B68DEu, 0x5ED3DF11u,
    0x58EE2AE7u, 0x2D469D28u, 0x5495C10Bu, 0x213D76C4u, 0x27008332u, 0x52A834FDu,
    0x1A94C76Eu, 0x6F3C70A1u, 0x69018557u, 0x1CA93298u, 0x657A6EBBu, 0x10D2D974u,
    0x16EF2C82u, 0x63479B4Du, 0x7D8DB963u, 0x08250EACu, 0x0E18FB5Au, 0x7BB04C95u,
    0x026310B6u, 0x77CBA779u, 0x71F6528Fu, 0x045EE540u, 0x794B980Eu, 0x0CE32FC1u,
    0x0ADEDA37u, 0x7F766DF8u, 0x06A531DBu, 0x730D8614u, 0x753073E2u, 0x0098C42Du,
    0x1E52E603u, 0x6BFA51CCu, 0x6DC7A43Au, 0x186F13F5u, 0x61BC4FD6u, 0x1414F819u,
    0x12290DEFu, 0x6781BA20u, 0x2FBD49B3u, 0x5A15FE7Cu, 0x5C280B8Au, 0x2980BC45u,
    0x5053E066u, 0x25FB57A9u, 0x23C6A25Fu, 0x566E1590u, 0x48A437BEu, 0x3D0C8071u,
    0x3B317587u, 0x4E99C248u, 0x374A9E6Bu, 0x42E229A4u, 0x44DFDC52u, 0x31776B9Du,
    0x26310B69u, 0x5399BCA6u, 0x55A44950u, 0x200CFE9Fu, 0x59DFA2BCu, 0x2C771573u,
    0x2A4AE085u, 0x5FE2574Au, 0x41287564u, 0x3480C2ABu, 0x32BD375Du, 0x47158092u,
    0x3EC6DCB1u, 0x4B6E6B7Eu, 0x4D539E88u, 0x38FB2947u, 0x70C7DAD4u, 0x056F6D1Bu,
    0x035298EDu, 0x76FA2F22u, 0x0F297301u, 0x7A81C4CEu, 0x7CBC3138u, 0x091486F7u,
    0x17DEA4D9u, 0x62761316u, 0x644BE6E0u, 0x11E3512Fu, 0x68300D0Cu, 0x1D98BAC3u,
    0x1BA54F35u, 0x6E0DF8FAu, 0x131885B4u, 0x66B0327Bu, 0x608DC78Du, 0x15257042u,
    0x6CF62C61u, 0x195E9BAEu, 0x1F636E58u, 0x6ACBD997u, 0x7401FBB9u, 0x01A94C76u,
    0x0794B980u, 0x723C0E4Fu, 0x0BEF526Cu, 0x7E47E5A3u, 0x787A1055u, 0x0DD2A79Au,
    0x45EE5409u, 0x3046E3C6u, 0x367B1630u, 0x43D3A1FFu, 0x3A00FDDCu, 0x4FA84A13u,
    0x4995BFE5u, 0x3C3D082Au, 0x22F72A04u, 0x575F9DCBu, 0x5162683Du, 0x24CADFF2u,
    0x5D1983D1u, 0x28B1341Eu, 0x2E8CC1E8u, 0x5B247627u,
};
inline uint32_t crcGlyphTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x3AB5F2BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D7870CFu; k = (k << 11) | (k >> 21); k *= 0x33CB7953u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x55067A73u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D7870CFu; t = (t << 11) | (t >> 21); t *= 0x33CB7953u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandCodecLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class IslandCodecLinear {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleAllocatorLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class HandleAllocatorLocal {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class PixelWriter {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TokenTracker {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneRegistryLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class LaneRegistryLite {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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

} // namespace ath::core
