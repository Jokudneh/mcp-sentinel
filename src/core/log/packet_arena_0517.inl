// src/core/log/packet_arena_0517.inl
// ath engine 41.30-beta -- core/log
#include <cstdint>
#include <utility>
#include <vector>
#include <new>
#include <functional>
#include <cmath>
#include <algorithm>
#include <string>
#include "ath/core/packet_arena_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_0517 = "41.30-beta";

// FenceSinkLinear: ring of formatted log records; oldest overwritten when full.
class FenceSinkLinear {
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

// PacketRingLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class PacketRingLocal {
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

// EntrySchedulerDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class EntryIndex {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class NodeRing {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenFilterStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenFilterStable {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeTableFast: reflected CRC table for polynomial 0x804B6421.
static const uint32_t kProbeTableFast[256] = {
    0x00000000u, 0xBF578796u, 0x7E39C76Fu, 0xC16E40F9u, 0xFC738EDEu, 0x43240948u,
    0x824A49B1u, 0x3D1DCE27u, 0xF871D5FFu, 0x47265269u, 0x86481290u, 0x391F9506u,
    0x04025B21u, 0xBB55DCB7u, 0x7A3B9C4Eu, 0xC56C1BD8u, 0xF07563BDu, 0x4F22E42Bu,
    0x8E4CA4D2u, 0x311B2344u, 0x0C06ED63u, 0xB3516AF5u, 0x723F2A0Cu, 0xCD68AD9Au,
    0x0804B642u, 0xB75331D4u, 0x763D712Du, 0xC96AF6BBu, 0xF477389Cu, 0x4B20BF0Au,
    0x8A4EFFF3u, 0x35197865u, 0xE07C0F39u, 0x5F2B88AFu, 0x9E45C856u, 0x21124FC0u,
    0x1C0F81E7u, 0xA3580671u, 0x62364688u, 0xDD61C11Eu, 0x180DDAC6u, 0xA75A5D50u,
    0x66341DA9u, 0xD9639A3Fu, 0xE47E5418u, 0x5B29D38Eu, 0x9A479377u, 0x251014E1u,
    0x10096C84u, 0xAF5EEB12u, 0x6E30ABEBu, 0xD1672C7Du, 0xEC7AE25Au, 0x532D65CCu,
    0x92432535u, 0x2D14A2A3u, 0xE878B97Bu, 0x572F3EEDu, 0x96417E14u, 0x2916F982u,
    0x140B37A5u, 0xAB5CB033u, 0x6A32F0CAu, 0xD565775Cu, 0xC06ED631u, 0x7F3951A7u,
    0xBE57115Eu, 0x010096C8u, 0x3C1D58EFu, 0x834ADF79u, 0x42249F80u, 0xFD731816u,
    0x381F03CEu, 0x87488458u, 0x4626C4A1u, 0xF9714337u, 0xC46C8D10u, 0x7B3B0A86u,
    0xBA554A7Fu, 0x0502CDE9u, 0x301BB58Cu, 0x8F4C321Au, 0x4E2272E3u, 0xF175F575u,
    0xCC683B52u, 0x733FBCC4u, 0xB251FC3Du, 0x0D067BABu, 0xC86A6073u, 0x773DE7E5u,
    0xB653A71Cu, 0x0904208Au, 0x3419EEADu, 0x8B4E693Bu, 0x4A2029C2u, 0xF577AE54u,
    0x2012D908u, 0x9F455E9Eu, 0x5E2B1E67u, 0xE17C99F1u, 0xDC6157D6u, 0x6336D040u,
    0xA25890B9u, 0x1D0F172Fu, 0xD8630CF7u, 0x67348B61u, 0xA65ACB98u, 0x190D4C0Eu,
    0x24108229u, 0x9B4705BFu, 0x5A294546u, 0xE57EC2D0u, 0xD067BAB5u, 0x6F303D23u,
    0xAE5E7DDAu, 0x1109FA4Cu, 0x2C14346Bu, 0x9343B3FDu, 0x522DF304u, 0xED7A7492u,
    0x28166F4Au, 0x9741E8DCu, 0x562FA825u, 0xE9782FB3u, 0xD465E194u, 0x6B326602u,
    0xAA5C26FBu, 0x150BA16Du, 0x804B6421u, 0x3F1CE3B7u, 0xFE72A34Eu, 0x412524D8u,
    0x7C38EAFFu, 0xC36F6D69u, 0x02012D90u, 0xBD56AA06u, 0x783AB1DEu, 0xC76D3648u,
    0x060376B1u, 0xB954F127u, 0x84493F00u, 0x3B1EB896u, 0xFA70F86Fu, 0x45277FF9u,
    0x703E079Cu, 0xCF69800Au, 0x0E07C0F3u, 0xB1504765u, 0x8C4D8942u, 0x331A0ED4u,
    0xF2744E2Du, 0x4D23C9BBu, 0x884FD263u, 0x371855F5u, 0xF676150Cu, 0x4921929Au,
    0x743C5CBDu, 0xCB6BDB2Bu, 0x0A059BD2u, 0xB5521C44u, 0x60376B18u, 0xDF60EC8Eu,
    0x1E0EAC77u, 0xA1592BE1u, 0x9C44E5C6u, 0x23136250u, 0xE27D22A9u, 0x5D2AA53Fu,
    0x9846BEE7u, 0x27113971u, 0xE67F7988u, 0x5928FE1Eu, 0x64353039u, 0xDB62B7AFu,
    0x1A0CF756u, 0xA55B70C0u, 0x904208A5u, 0x2F158F33u, 0xEE7BCFCAu, 0x512C485Cu,
    0x6C31867Bu, 0xD36601EDu, 0x12084114u, 0xAD5FC682u, 0x6833DD5Au, 0xD7645ACCu,
    0x160A1A35u, 0xA95D9DA3u, 0x94405384u, 0x2B17D412u, 0xEA7994EBu, 0x552E137Du,
    0x4025B210u, 0xFF723586u, 0x3E1C757Fu, 0x814BF2E9u, 0xBC563CCEu, 0x0301BB58u,
    0xC26FFBA1u, 0x7D387C37u, 0xB85467EFu, 0x0703E079u, 0xC66DA080u, 0x793A2716u,
    0x4427E931u, 0xFB706EA7u, 0x3A1E2E5Eu, 0x8549A9C8u, 0xB050D1ADu, 0x0F07563Bu,
    0xCE6916C2u, 0x713E9154u, 0x4C235F73u, 0xF374D8E5u, 0x321A981Cu, 0x8D4D1F8Au,
    0x48210452u, 0xF77683C4u, 0x3618C33Du, 0x894F44ABu, 0xB4528A8Cu, 0x0B050D1Au,
    0xCA6B4DE3u, 0x753CCA75u, 0xA059BD29u, 0x1F0E3ABFu, 0xDE607A46u, 0x6137FDD0u,
    0x5C2A33F7u, 0xE37DB461u, 0x2213F498u, 0x9D44730Eu, 0x582868D6u, 0xE77FEF40u,
    0x2611AFB9u, 0x9946282Fu, 0xA45BE608u, 0x1B0C619Eu, 0xDA622167u, 0x6535A6F1u,
    0x502CDE94u, 0xEF7B5902u, 0x2E1519FBu, 0x91429E6Du, 0xAC5F504Au, 0x1308D7DCu,
    0xD2669725u, 0x6D3110B3u, 0xA85D0B6Bu, 0x170A8CFDu, 0xD664CC04u, 0x69334B92u,
    0x542E85B5u, 0xEB790223u, 0x2A1742DAu, 0x9540C54Cu,
};
inline uint32_t crcProbeTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

// SpanSinkSparse: ring of formatted log records; oldest overwritten when full.
class SpanSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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

// IslandSinkOrdered: ring of formatted log records; oldest overwritten when full.
class IslandSinkOrdered {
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

// CursorVecSparse: 3-component vector helpers.
struct CursorVecSparse { float x, y, z; };
inline CursorVecSparse operator+(CursorVecSparse a, CursorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecSparse operator-(CursorVecSparse a, CursorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecSparse operator*(CursorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecSparse a, CursorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecSparse cross(CursorVecSparse a, CursorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecSparse a) { return std::sqrt(dot(a, a)); }
inline CursorVecSparse normalize(CursorVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecSparse{0, 0, 0}; }
inline CursorVecSparse lerp(CursorVecSparse a, CursorVecSparse b, float t) { return a + (b - a) * t; }

// SpanWriterLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SpanWriterLocal {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketSinkShared: ring of formatted log records; oldest overwritten when full.
class BucketSinkShared {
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

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ChannelSinkOrdered {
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

// InputWriterOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class InputWriterOrdered {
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

// HandleSinkLinear: ring of formatted log records; oldest overwritten when full.
class HandleSinkLinear {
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

// ReplicaSinkMt: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkMt {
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

// AnchorWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class AnchorWriter {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x0E9F4352u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB1B9201Bu; k = (k << 14) | (k >> 18); k *= 0x487D1677u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE4D6C915u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB1B9201Bu; t = (t << 14) | (t >> 18); t *= 0x487D1677u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellGridFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class CellGridFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// LaneTableShared: reflected CRC table for polynomial 0xD949046D.
static const uint32_t kLaneTableShared[256] = {
    0x00000000u, 0x041DFE3Au, 0x083BFC74u, 0x0C26024Eu, 0x1077F8E8u, 0x146A06D2u,
    0x184C049Cu, 0x1C51FAA6u, 0x20EFF1D0u, 0x24F20FEAu, 0x28D40DA4u, 0x2CC9F39Eu,
    0x30980938u, 0x3485F702u, 0x38A3F54Cu, 0x3CBE0B76u, 0x41DFE3A0u, 0x45C21D9Au,
    0x49E41FD4u, 0x4DF9E1EEu, 0x51A81B48u, 0x55B5E572u, 0x5993E73Cu, 0x5D8E1906u,
    0x61301270u, 0x652DEC4Au, 0x690BEE04u, 0x6D16103Eu, 0x7147EA98u, 0x755A14A2u,
    0x797C16ECu, 0x7D61E8D6u, 0x83BFC740u, 0x87A2397Au, 0x8B843B34u, 0x8F99C50Eu,
    0x93C83FA8u, 0x97D5C192u, 0x9BF3C3DCu, 0x9FEE3DE6u, 0xA3503690u, 0xA74DC8AAu,
    0xAB6BCAE4u, 0xAF7634DEu, 0xB327CE78u, 0xB73A3042u, 0xBB1C320Cu, 0xBF01CC36u,
    0xC26024E0u, 0xC67DDADAu, 0xCA5BD894u, 0xCE4626AEu, 0xD217DC08u, 0xD60A2232u,
    0xDA2C207Cu, 0xDE31DE46u, 0xE28FD530u, 0xE6922B0Au, 0xEAB42944u, 0xEEA9D77Eu,
    0xF2F82DD8u, 0xF6E5D3E2u, 0xFAC3D1ACu, 0xFEDE2F96u, 0xB5ED865Bu, 0xB1F07861u,
    0xBDD67A2Fu, 0xB9CB8415u, 0xA59A7EB3u, 0xA1878089u, 0xADA182C7u, 0xA9BC7CFDu,
    0x9502778Bu, 0x911F89B1u, 0x9D398BFFu, 0x992475C5u, 0x85758F63u, 0x81687159u,
    0x8D4E7317u, 0x89538D2Du, 0xF43265FBu, 0xF02F9BC1u, 0xFC09998Fu, 0xF81467B5u,
    0xE4459D13u, 0xE0586329u, 0xEC7E6167u, 0xE8639F5Du, 0xD4DD942Bu, 0xD0C06A11u,
    0xDCE6685Fu, 0xD8FB9665u, 0xC4AA6CC3u, 0xC0B792F9u, 0xCC9190B7u, 0xC88C6E8Du,
    0x3652411Bu, 0x324FBF21u, 0x3E69BD6Fu, 0x3A744355u, 0x2625B9F3u, 0x223847C9u,
    0x2E1E4587u, 0x2A03BBBDu, 0x16BDB0CBu, 0x12A04EF1u, 0x1E864CBFu, 0x1A9BB285u,
    0x06CA4823u, 0x02D7B619u, 0x0EF1B457u, 0x0AEC4A6Du, 0x778DA2BBu, 0x73905C81u,
    0x7FB65ECFu, 0x7BABA0F5u, 0x67FA5A53u, 0x63E7A469u, 0x6FC1A627u, 0x6BDC581Du,
    0x5762536Bu, 0x537FAD51u, 0x5F59AF1Fu, 0x5B445125u, 0x4715AB83u, 0x430855B9u,
    0x4F2E57F7u, 0x4B33A9CDu, 0xD949046Du, 0xDD54FA57u, 0xD172F819u, 0xD56F0623u,
    0xC93EFC85u, 0xCD2302BFu, 0xC10500F1u, 0xC518FECBu, 0xF9A6F5BDu, 0xFDBB0B87u,
    0xF19D09C9u, 0xF580F7F3u, 0xE9D10D55u, 0xEDCCF36Fu, 0xE1EAF121u, 0xE5F70F1Bu,
    0x9896E7CDu, 0x9C8B19F7u, 0x90AD1BB9u, 0x94B0E583u, 0x88E11F25u, 0x8CFCE11Fu,
    0x80DAE351u, 0x84C71D6Bu, 0xB879161Du, 0xBC64E827u, 0xB042EA69u, 0xB45F1453u,
    0xA80EEEF5u, 0xAC1310CFu, 0xA0351281u, 0xA428ECBBu, 0x5AF6C32Du, 0x5EEB3D17u,
    0x52CD3F59u, 0x56D0C163u, 0x4A813BC5u, 0x4E9CC5FFu, 0x42BAC7B1u, 0x46A7398Bu,
    0x7A1932FDu, 0x7E04CCC7u, 0x7222CE89u, 0x763F30B3u, 0x6A6ECA15u, 0x6E73342Fu,
    0x62553661u, 0x6648C85Bu, 0x1B29208Du, 0x1F34DEB7u, 0x1312DCF9u, 0x170F22C3u,
    0x0B5ED865u, 0x0F43265Fu, 0x03652411u, 0x0778DA2Bu, 0x3BC6D15Du, 0x3FDB2F67u,
    0x33FD2D29u, 0x37E0D313u, 0x2BB129B5u, 0x2FACD78Fu, 0x238AD5C1u, 0x27972BFBu,
    0x6CA48236u, 0x68B97C0Cu, 0x649F7E42u, 0x60828078u, 0x7CD37ADEu, 0x78CE84E4u,
    0x74E886AAu, 0x70F57890u, 0x4C4B73E6u, 0x48568DDCu, 0x44708F92u, 0x406D71A8u,
    0x5C3C8B0Eu, 0x58217534u, 0x5407777Au, 0x501A8940u, 0x2D7B6196u, 0x29669FACu,
    0x25409DE2u, 0x215D63D8u, 0x3D0C997Eu, 0x39116744u, 0x3537650Au, 0x312A9B30u,
    0x0D949046u, 0x09896E7Cu, 0x05AF6C32u, 0x01B29208u, 0x1DE368AEu, 0x19FE9694u,
    0x15D894DAu, 0x11C56AE0u, 0xEF1B4576u, 0xEB06BB4Cu, 0xE720B902u, 0xE33D4738u,
    0xFF6CBD9Eu, 0xFB7143A4u, 0xF75741EAu, 0xF34ABFD0u, 0xCFF4B4A6u, 0xCBE94A9Cu,
    0xC7CF48D2u, 0xC3D2B6E8u, 0xDF834C4Eu, 0xDB9EB274u, 0xD7B8B03Au, 0xD3A54E00u,
    0xAEC4A6D6u, 0xAAD958ECu, 0xA6FF5AA2u, 0xA2E2A498u, 0xBEB35E3Eu, 0xBAAEA004u,
    0xB688A24Au, 0xB2955C70u, 0x8E2B5706u, 0x8A36A93Cu, 0x8610AB72u, 0x820D5548u,
    0x9E5CAFEEu, 0x9A4151D4u, 0x9667539Au, 0x927AADA0u,
};
inline uint32_t crcLaneTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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

} // namespace ath::core
