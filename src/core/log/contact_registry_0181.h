// src/core/log/contact_registry_0181.h
// ath engine 41.30-beta -- core/log
#pragma once
#include <cstring>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include "ath/render/cursor_queue_005c.h"
#include "ath/ui/slot_writer_0079.h"

namespace ath::core {

static constexpr const char* kBuild_0181 = "41.30-beta";

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xF1639928u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0344F021u; k = (k << 16) | (k >> 16); k *= 0x281BFE85u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4D2BF134u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0344F021u; t = (t << 16) | (t >> 16); t *= 0x281BFE85u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryTableDense: reflected CRC table for polynomial 0x9D4A1E0B.
static const uint32_t kEntryTableDense[256] = {
    0x00000000u, 0x97D103AFu, 0x15363B49u, 0x82E738E6u, 0x2A6C7692u, 0xBDBD753Du,
    0x3F5A4DDBu, 0xA88B4E74u, 0x54D8ED24u, 0xC309EE8Bu, 0x41EED66Du, 0xD63FD5C2u,
    0x7EB49BB6u, 0xE9659819u, 0x6B82A0FFu, 0xFC53A350u, 0xA9B1DA48u, 0x3E60D9E7u,
    0xBC87E101u, 0x2B56E2AEu, 0x83DDACDAu, 0x140CAF75u, 0x96EB9793u, 0x013A943Cu,
    0xFD69376Cu, 0x6AB834C3u, 0xE85F0C25u, 0x7F8E0F8Au, 0xD70541FEu, 0x40D44251u,
    0xC2337AB7u, 0x55E27918u, 0x69F78887u, 0xFE268B28u, 0x7CC1B3CEu, 0xEB10B061u,
    0x439BFE15u, 0xD44AFDBAu, 0x56ADC55Cu, 0xC17CC6F3u, 0x3D2F65A3u, 0xAAFE660Cu,
    0x28195EEAu, 0xBFC85D45u, 0x17431331u, 0x8092109Eu, 0x02752878u, 0x95A42BD7u,
    0xC04652CFu, 0x57975160u, 0xD5706986u, 0x42A16A29u, 0xEA2A245Du, 0x7DFB27F2u,
    0xFF1C1F14u, 0x68CD1CBBu, 0x949EBFEBu, 0x034FBC44u, 0x81A884A2u, 0x1679870Du,
    0xBEF2C979u, 0x2923CAD6u, 0xABC4F230u, 0x3C15F19Fu, 0xD3EF110Eu, 0x443E12A1u,
    0xC6D92A47u, 0x510829E8u, 0xF983679Cu, 0x6E526433u, 0xECB55CD5u, 0x7B645F7Au,
    0x8737FC2Au, 0x10E6FF85u, 0x9201C763u, 0x05D0C4CCu, 0xAD5B8AB8u, 0x3A8A8917u,
    0xB86DB1F1u, 0x2FBCB25Eu, 0x7A5ECB46u, 0xED8FC8E9u, 0x6F68F00Fu, 0xF8B9F3A0u,
    0x5032BDD4u, 0xC7E3BE7Bu, 0x4504869Du, 0xD2D58532u, 0x2E862662u, 0xB95725CDu,
    0x3BB01D2Bu, 0xAC611E84u, 0x04EA50F0u, 0x933B535Fu, 0x11DC6BB9u, 0x860D6816u,
    0xBA189989u, 0x2DC99A26u, 0xAF2EA2C0u, 0x38FFA16Fu, 0x9074EF1Bu, 0x07A5ECB4u,
    0x8542D452u, 0x1293D7FDu, 0xEEC074ADu, 0x79117702u, 0xFBF64FE4u, 0x6C274C4Bu,
    0xC4AC023Fu, 0x537D0190u, 0xD19A3976u, 0x464B3AD9u, 0x13A943C1u, 0x8478406Eu,
    0x069F7888u, 0x914E7B27u, 0x39C53553u, 0xAE1436FCu, 0x2CF30E1Au, 0xBB220DB5u,
    0x4771AEE5u, 0xD0A0AD4Au, 0x524795ACu, 0xC5969603u, 0x6D1DD877u, 0xFACCDBD8u,
    0x782BE33Eu, 0xEFFAE091u, 0x9D4A1E0Bu, 0x0A9B1DA4u, 0x887C2542u, 0x1FAD26EDu,
    0xB7266899u, 0x20F76B36u, 0xA21053D0u, 0x35C1507Fu, 0xC992F32Fu, 0x5E43F080u,
    0xDCA4C866u, 0x4B75CBC9u, 0xE3FE85BDu, 0x742F8612u, 0xF6C8BEF4u, 0x6119BD5Bu,
    0x34FBC443u, 0xA32AC7ECu, 0x21CDFF0Au, 0xB61CFCA5u, 0x1E97B2D1u, 0x8946B17Eu,
    0x0BA18998u, 0x9C708A37u, 0x60232967u, 0xF7F22AC8u, 0x7515122Eu, 0xE2C41181u,
    0x4A4F5FF5u, 0xDD9E5C5Au, 0x5F7964BCu, 0xC8A86713u, 0xF4BD968Cu, 0x636C9523u,
    0xE18BADC5u, 0x765AAE6Au, 0xDED1E01Eu, 0x4900E3B1u, 0xCBE7DB57u, 0x5C36D8F8u,
    0xA0657BA8u, 0x37B47807u, 0xB55340E1u, 0x2282434Eu, 0x8A090D3Au, 0x1DD80E95u,
    0x9F3F3673u, 0x08EE35DCu, 0x5D0C4CC4u, 0xCADD4F6Bu, 0x483A778Du, 0xDFEB7422u,
    0x77603A56u, 0xE0B139F9u, 0x6256011Fu, 0xF58702B0u, 0x09D4A1E0u, 0x9E05A24Fu,
    0x1CE29AA9u, 0x8B339906u, 0x23B8D772u, 0xB469D4DDu, 0x368EEC3Bu, 0xA15FEF94u,
    0x4EA50F05u, 0xD9740CAAu, 0x5B93344Cu, 0xCC4237E3u, 0x64C97997u, 0xF3187A38u,
    0x71FF42DEu, 0xE62E4171u, 0x1A7DE221u, 0x8DACE18Eu, 0x0F4BD968u, 0x989ADAC7u,
    0x301194B3u, 0xA7C0971Cu, 0x2527AFFAu, 0xB2F6AC55u, 0xE714D54Du, 0x70C5D6E2u,
    0xF222EE04u, 0x65F3EDABu, 0xCD78A3DFu, 0x5AA9A070u, 0xD84E9896u, 0x4F9F9B39u,
    0xB3CC3869u, 0x241D3BC6u, 0xA6FA0320u, 0x312B008Fu, 0x99A04EFBu, 0x0E714D54u,
    0x8C9675B2u, 0x1B47761Du, 0x27528782u, 0xB083842Du, 0x3264BCCBu, 0xA5B5BF64u,
    0x0D3EF110u, 0x9AEFF2BFu, 0x1808CA59u, 0x8FD9C9F6u, 0x738A6AA6u, 0xE45B6909u,
    0x66BC51EFu, 0xF16D5240u, 0x59E61C34u, 0xCE371F9Bu, 0x4CD0277Du, 0xDB0124D2u,
    0x8EE35DCAu, 0x19325E65u, 0x9BD56683u, 0x0C04652Cu, 0xA48F2B58u, 0x335E28F7u,
    0xB1B91011u, 0x266813BEu, 0xDA3BB0EEu, 0x4DEAB341u, 0xCF0D8BA7u, 0x58DC8808u,
    0xF057C67Cu, 0x6786C5D3u, 0xE561FD35u, 0x72B0FE9Au,
};
inline uint32_t crcEntryTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleSinkFast: ring of formatted log records; oldest overwritten when full.
class HandleSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneSinkDense: ring of formatted log records; oldest overwritten when full.
class LaneSinkDense {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// BucketAllocatorLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BucketAllocatorLocal {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// EpochSinkShared: ring of formatted log records; oldest overwritten when full.
class EpochSinkShared {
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

inline uint32_t hashPacketMixFast(const void* data, size_t n, uint32_t seed = 0xB16D1CEDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x80E52D65u; k = (k << 14) | (k >> 18); k *= 0x217D63CBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB2E280DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x80E52D65u; t = (t << 14) | (t >> 18); t *= 0x217D63CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class VoiceTable {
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

// FenceRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FenceRing {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandSinkStable: ring of formatted log records; oldest overwritten when full.
class IslandSinkStable {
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

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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
