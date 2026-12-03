// src/core/log/node_reader_064d.cpp
// ath engine 41.30-beta -- core/log
#include <thread>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <string>
#include <cstdlib>
#include "ath/core/node_reader_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_064d = "41.30-beta";

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// LayerTable: reflected CRC table for polynomial 0x5F16F895.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x1F1DA0E0u, 0x3E3B41C0u, 0x2126E120u, 0x7C768380u, 0x636B2360u,
    0x424DC240u, 0x5D5062A0u, 0x46C0F62Bu, 0x59DD56CBu, 0x78FBB7EBu, 0x67E6170Bu,
    0x3AB675ABu, 0x25ABD54Bu, 0x048D346Bu, 0x1B90948Bu, 0x33AC1D7Du, 0x2CB1BD9Du,
    0x0D975CBDu, 0x128AFC5Du, 0x4FDA9EFDu, 0x50C73E1Du, 0x71E1DF3Du, 0x6EFC7FDDu,
    0x756CEB56u, 0x6A714BB6u, 0x4B57AA96u, 0x544A0A76u, 0x091A68D6u, 0x1607C836u,
    0x37212916u, 0x283C89F6u, 0x67583AFAu, 0x78459A1Au, 0x59637B3Au, 0x467EDBDAu,
    0x1B2EB97Au, 0x0433199Au, 0x2515F8BAu, 0x3A08585Au, 0x2198CCD1u, 0x3E856C31u,
    0x1FA38D11u, 0x00BE2DF1u, 0x5DEE4F51u, 0x42F3EFB1u, 0x63D50E91u, 0x7CC8AE71u,
    0x54F42787u, 0x4BE98767u, 0x6ACF6647u, 0x75D2C6A7u, 0x2882A407u, 0x379F04E7u,
    0x16B9E5C7u, 0x09A44527u, 0x1234D1ACu, 0x0D29714Cu, 0x2C0F906Cu, 0x3312308Cu,
    0x6E42522Cu, 0x715FF2CCu, 0x507913ECu, 0x4F64B30Cu, 0x709D84DFu, 0x6F80243Fu,
    0x4EA6C51Fu, 0x51BB65FFu, 0x0CEB075Fu, 0x13F6A7BFu, 0x32D0469Fu, 0x2DCDE67Fu,
    0x365D72F4u, 0x2940D214u, 0x08663334u, 0x177B93D4u, 0x4A2BF174u, 0x55365194u,
    0x7410B0B4u, 0x6B0D1054u, 0x433199A2u, 0x5C2C3942u, 0x7D0AD862u, 0x62177882u,
    0x3F471A22u, 0x205ABAC2u, 0x017C5BE2u, 0x1E61FB02u, 0x05F16F89u, 0x1AECCF69u,
    0x3BCA2E49u, 0x24D78EA9u, 0x7987EC09u, 0x669A4CE9u, 0x47BCADC9u, 0x58A10D29u,
    0x17C5BE25u, 0x08D81EC5u, 0x29FEFFE5u, 0x36E35F05u, 0x6BB33DA5u, 0x74AE9D45u,
    0x55887C65u, 0x4A95DC85u, 0x5105480Eu, 0x4E18E8EEu, 0x6F3E09CEu, 0x7023A92Eu,
    0x2D73CB8Eu, 0x326E6B6Eu, 0x13488A4Eu, 0x0C552AAEu, 0x2469A358u, 0x3B7403B8u,
    0x1A52E298u, 0x054F4278u, 0x581F20D8u, 0x47028038u, 0x66246118u, 0x7939C1F8u,
    0x62A95573u, 0x7DB4F593u, 0x5C9214B3u, 0x438FB453u, 0x1EDFD6F3u, 0x01C27613u,
    0x20E49733u, 0x3FF937D3u, 0x5F16F895u, 0x400B5875u, 0x612DB955u, 0x7E3019B5u,
    0x23607B15u, 0x3C7DDBF5u, 0x1D5B3AD5u, 0x02469A35u, 0x19D60EBEu, 0x06CBAE5Eu,
    0x27ED4F7Eu, 0x38F0EF9Eu, 0x65A08D3Eu, 0x7ABD2DDEu, 0x5B9BCCFEu, 0x44866C1Eu,
    0x6CBAE5E8u, 0x73A74508u, 0x5281A428u, 0x4D9C04C8u, 0x10CC6668u, 0x0FD1C688u,
    0x2EF727A8u, 0x31EA8748u, 0x2A7A13C3u, 0x3567B323u, 0x14415203u, 0x0B5CF2E3u,
    0x560C9043u, 0x491130A3u, 0x6837D183u, 0x772A7163u, 0x384EC26Fu, 0x2753628Fu,
    0x067583AFu, 0x1968234Fu, 0x443841EFu, 0x5B25E10Fu, 0x7A03002Fu, 0x651EA0CFu,
    0x7E8E3444u, 0x619394A4u, 0x40B57584u, 0x5FA8D564u, 0x02F8B7C4u, 0x1DE51724u,
    0x3CC3F604u, 0x23DE56E4u, 0x0BE2DF12u, 0x14FF7FF2u, 0x35D99ED2u, 0x2AC43E32u,
    0x77945C92u, 0x6889FC72u, 0x49AF1D52u, 0x56B2BDB2u, 0x4D222939u, 0x523F89D9u,
    0x731968F9u, 0x6C04C819u, 0x3154AAB9u, 0x2E490A59u, 0x0F6FEB79u, 0x10724B99u,
    0x2F8B7C4Au, 0x3096DCAAu, 0x11B03D8Au, 0x0EAD9D6Au, 0x53FDFFCAu, 0x4CE05F2Au,
    0x6DC6BE0Au, 0x72DB1EEAu, 0x694B8A61u, 0x76562A81u, 0x5770CBA1u, 0x486D6B41u,
    0x153D09E1u, 0x0A20A901u, 0x2B064821u, 0x341BE8C1u, 0x1C276137u, 0x033AC1D7u,
    0x221C20F7u, 0x3D018017u, 0x6051E2B7u, 0x7F4C4257u, 0x5E6AA377u, 0x41770397u,
    0x5AE7971Cu, 0x45FA37FCu, 0x64DCD6DCu, 0x7BC1763Cu, 0x2691149Cu, 0x398CB47Cu,
    0x18AA555Cu, 0x07B7F5BCu, 0x48D346B0u, 0x57CEE650u, 0x76E80770u, 0x69F5A790u,
    0x34A5C530u, 0x2BB865D0u, 0x0A9E84F0u, 0x15832410u, 0x0E13B09Bu, 0x110E107Bu,
    0x3028F15Bu, 0x2F3551BBu, 0x7265331Bu, 0x6D7893FBu, 0x4C5E72DBu, 0x5343D23Bu,
    0x7B7F5BCDu, 0x6462FB2Du, 0x45441A0Du, 0x5A59BAEDu, 0x0709D84Du, 0x181478ADu,
    0x3932998Du, 0x262F396Du, 0x3DBFADE6u, 0x22A20D06u, 0x0384EC26u, 0x1C994CC6u,
    0x41C92E66u, 0x5ED48E86u, 0x7FF26FA6u, 0x60EFCF46u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EpochRing {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotSinkLite: ring of formatted log records; oldest overwritten when full.
class SlotSinkLite {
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

// LayerSinkDense: ring of formatted log records; oldest overwritten when full.
class LayerSinkDense {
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

// TileSinkShared: ring of formatted log records; oldest overwritten when full.
class TileSinkShared {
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

// ChannelReaderEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChannelReaderEx {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
