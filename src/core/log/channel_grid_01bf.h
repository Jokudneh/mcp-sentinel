// src/core/log/channel_grid_01bf.h
// ath engine 41.30-beta -- core/log
#pragma once
#include <vector>
#include <algorithm>
#include <memory>
#include <cstring>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_01bf = "41.30-beta";

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// FrameSinkPacked: ring of formatted log records; oldest overwritten when full.
class FrameSinkPacked {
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

// TileSinkShared: ring of formatted log records; oldest overwritten when full.
class TileSinkShared {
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

// VoiceReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class VoiceReader {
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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// SocketWriterLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SocketWriterLocal {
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

// BoneSinkPacked: ring of formatted log records; oldest overwritten when full.
class BoneSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// TicketTable: reflected CRC table for polynomial 0xCD7A4E5D.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x9C5D3533u, 0xA24EF6DDu, 0x3E13C3EEu, 0xDE697101u, 0x42344432u,
    0x7C2787DCu, 0xE07AB2EFu, 0x26267EB9u, 0xBA7B4B8Au, 0x84688864u, 0x1835BD57u,
    0xF84F0FB8u, 0x64123A8Bu, 0x5A01F965u, 0xC65CCC56u, 0x4C4CFD72u, 0xD011C841u,
    0xEE020BAFu, 0x725F3E9Cu, 0x92258C73u, 0x0E78B940u, 0x306B7AAEu, 0xAC364F9Du,
    0x6A6A83CBu, 0xF637B6F8u, 0xC8247516u, 0x54794025u, 0xB403F2CAu, 0x285EC7F9u,
    0x164D0417u, 0x8A103124u, 0x9899FAE4u, 0x04C4CFD7u, 0x3AD70C39u, 0xA68A390Au,
    0x46F08BE5u, 0xDAADBED6u, 0xE4BE7D38u, 0x78E3480Bu, 0xBEBF845Du, 0x22E2B16Eu,
    0x1CF17280u, 0x80AC47B3u, 0x60D6F55Cu, 0xFC8BC06Fu, 0xC2980381u, 0x5EC536B2u,
    0xD4D50796u, 0x488832A5u, 0x769BF14Bu, 0xEAC6C478u, 0x0ABC7697u, 0x96E143A4u,
    0xA8F2804Au, 0x34AFB579u, 0xF2F3792Fu, 0x6EAE4C1Cu, 0x50BD8FF2u, 0xCCE0BAC1u,
    0x2C9A082Eu, 0xB0C73D1Du, 0x8ED4FEF3u, 0x1289CBC0u, 0xABC76973u, 0x379A5C40u,
    0x09899FAEu, 0x95D4AA9Du, 0x75AE1872u, 0xE9F32D41u, 0xD7E0EEAFu, 0x4BBDDB9Cu,
    0x8DE117CAu, 0x11BC22F9u, 0x2FAFE117u, 0xB3F2D424u, 0x538866CBu, 0xCFD553F8u,
    0xF1C69016u, 0x6D9BA525u, 0xE78B9401u, 0x7BD6A132u, 0x45C562DCu, 0xD99857EFu,
    0x39E2E500u, 0xA5BFD033u, 0x9BAC13DDu, 0x07F126EEu, 0xC1ADEAB8u, 0x5DF0DF8Bu,
    0x63E31C65u, 0xFFBE2956u, 0x1FC49BB9u, 0x8399AE8Au, 0xBD8A6D64u, 0x21D75857u,
    0x335E9397u, 0xAF03A6A4u, 0x9110654Au, 0x0D4D5079u, 0xED37E296u, 0x716AD7A5u,
    0x4F79144Bu, 0xD3242178u, 0x1578ED2Eu, 0x8925D81Du, 0xB7361BF3u, 0x2B6B2EC0u,
    0xCB119C2Fu, 0x574CA91Cu, 0x695F6AF2u, 0xF5025FC1u, 0x7F126EE5u, 0xE34F5BD6u,
    0xDD5C9838u, 0x4101AD0Bu, 0xA17B1FE4u, 0x3D262AD7u, 0x0335E939u, 0x9F68DC0Au,
    0x5934105Cu, 0xC569256Fu, 0xFB7AE681u, 0x6727D3B2u, 0x875D615Du, 0x1B00546Eu,
    0x25139780u, 0xB94EA2B3u, 0xCD7A4E5Du, 0x51277B6Eu, 0x6F34B880u, 0xF3698DB3u,
    0x13133F5Cu, 0x8F4E0A6Fu, 0xB15DC981u, 0x2D00FCB2u, 0xEB5C30E4u, 0x770105D7u,
    0x4912C639u, 0xD54FF30Au, 0x353541E5u, 0xA96874D6u, 0x977BB738u, 0x0B26820Bu,
    0x8136B32Fu, 0x1D6B861Cu, 0x237845F2u, 0xBF2570C1u, 0x5F5FC22Eu, 0xC302F71Du,
    0xFD1134F3u, 0x614C01C0u, 0xA710CD96u, 0x3B4DF8A5u, 0x055E3B4Bu, 0x99030E78u,
    0x7979BC97u, 0xE52489A4u, 0xDB374A4Au, 0x476A7F79u, 0x55E3B4B9u, 0xC9BE818Au,
    0xF7AD4264u, 0x6BF07757u, 0x8B8AC5B8u, 0x17D7F08Bu, 0x29C43365u, 0xB5990656u,
    0x73C5CA00u, 0xEF98FF33u, 0xD18B3CDDu, 0x4DD609EEu, 0xADACBB01u, 0x31F18E32u,
    0x0FE24DDCu, 0x93BF78EFu, 0x19AF49CBu, 0x85F27CF8u, 0xBBE1BF16u, 0x27BC8A25u,
    0xC7C638CAu, 0x5B9B0DF9u, 0x6588CE17u, 0xF9D5FB24u, 0x3F893772u, 0xA3D40241u,
    0x9DC7C1AFu, 0x019AF49Cu, 0xE1E04673u, 0x7DBD7340u, 0x43AEB0AEu, 0xDFF3859Du,
    0x66BD272Eu, 0xFAE0121Du, 0xC4F3D1F3u, 0x58AEE4C0u, 0xB8D4562Fu, 0x2489631Cu,
    0x1A9AA0F2u, 0x86C795C1u, 0x409B5997u, 0xDCC66CA4u, 0xE2D5AF4Au, 0x7E889A79u,
    0x9EF22896u, 0x02AF1DA5u, 0x3CBCDE4Bu, 0xA0E1EB78u, 0x2AF1DA5Cu, 0xB6ACEF6Fu,
    0x88BF2C81u, 0x14E219B2u, 0xF498AB5Du, 0x68C59E6Eu, 0x56D65D80u, 0xCA8B68B3u,
    0x0CD7A4E5u, 0x908A91D6u, 0xAE995238u, 0x32C4670Bu, 0xD2BED5E4u, 0x4EE3E0D7u,
    0x70F02339u, 0xECAD160Au, 0xFE24DDCAu, 0x6279E8F9u, 0x5C6A2B17u, 0xC0371E24u,
    0x204DACCBu, 0xBC1099F8u, 0x82035A16u, 0x1E5E6F25u, 0xD802A373u, 0x445F9640u,
    0x7A4C55AEu, 0xE611609Du, 0x066BD272u, 0x9A36E741u, 0xA42524AFu, 0x3878119Cu,
    0xB26820B8u, 0x2E35158Bu, 0x1026D665u, 0x8C7BE356u, 0x6C0151B9u, 0xF05C648Au,
    0xCE4FA764u, 0x52129257u, 0x944E5E01u, 0x08136B32u, 0x3600A8DCu, 0xAA5D9DEFu,
    0x4A272F00u, 0xD67A1A33u, 0xE869D9DDu, 0x7434ECEEu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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

// IslandTreeDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class IslandTreeDense {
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

// ProbeTable: reflected CRC table for polynomial 0xB619B19B.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x2553A2DAu, 0x4AA745B4u, 0x6FF4E76Eu, 0x954E8B68u, 0xB01D29B2u,
    0xDFE9CEDCu, 0xFABA6C06u, 0x46AE75E7u, 0x63FDD73Du, 0x0C093053u, 0x295A9289u,
    0xD3E0FE8Fu, 0xF6B35C55u, 0x9947BB3Bu, 0xBC1419E1u, 0x8D5CEBCEu, 0xA80F4914u,
    0xC7FBAE7Au, 0xE2A80CA0u, 0x181260A6u, 0x3D41C27Cu, 0x52B52512u, 0x77E687C8u,
    0xCBF29E29u, 0xEEA13CF3u, 0x8155DB9Du, 0xA4067947u, 0x5EBC1541u, 0x7BEFB79Bu,
    0x141B50F5u, 0x3148F22Fu, 0x768AB4ABu, 0x53D91671u, 0x3C2DF11Fu, 0x197E53C5u,
    0xE3C43FC3u, 0xC6979D19u, 0xA9637A77u, 0x8C30D8ADu, 0x3024C14Cu, 0x15776396u,
    0x7A8384F8u, 0x5FD02622u, 0xA56A4A24u, 0x8039E8FEu, 0xEFCD0F90u, 0xCA9EAD4Au,
    0xFBD65F65u, 0xDE85FDBFu, 0xB1711AD1u, 0x9422B80Bu, 0x6E98D40Du, 0x4BCB76D7u,
    0x243F91B9u, 0x016C3363u, 0xBD782A82u, 0x982B8858u, 0xF7DF6F36u, 0xD28CCDECu,
    0x2836A1EAu, 0x0D650330u, 0x6291E45Eu, 0x47C24684u, 0xED156956u, 0xC846CB8Cu,
    0xA7B22CE2u, 0x82E18E38u, 0x785BE23Eu, 0x5D0840E4u, 0x32FCA78Au, 0x17AF0550u,
    0xABBB1CB1u, 0x8EE8BE6Bu, 0xE11C5905u, 0xC44FFBDFu, 0x3EF597D9u, 0x1BA63503u,
    0x7452D26Du, 0x510170B7u, 0x60498298u, 0x451A2042u, 0x2AEEC72Cu, 0x0FBD65F6u,
    0xF50709F0u, 0xD054AB2Au, 0xBFA04C44u, 0x9AF3EE9Eu, 0x26E7F77Fu, 0x03B455A5u,
    0x6C40B2CBu, 0x49131011u, 0xB3A97C17u, 0x96FADECDu, 0xF90E39A3u, 0xDC5D9B79u,
    0x9B9FDDFDu, 0xBECC7F27u, 0xD1389849u, 0xF46B3A93u, 0x0ED15695u, 0x2B82F44Fu,
    0x44761321u, 0x6125B1FBu, 0xDD31A81Au, 0xF8620AC0u, 0x9796EDAEu, 0xB2C54F74u,
    0x487F2372u, 0x6D2C81A8u, 0x02D866C6u, 0x278BC41Cu, 0x16C33633u, 0x339094E9u,
    0x5C647387u, 0x7937D15Du, 0x838DBD5Bu, 0xA6DE1F81u, 0xC92AF8EFu, 0xEC795A35u,
    0x506D43D4u, 0x753EE10Eu, 0x1ACA0660u, 0x3F99A4BAu, 0xC523C8BCu, 0xE0706A66u,
    0x8F848D08u, 0xAAD72FD2u, 0xB619B19Bu, 0x934A1341u, 0xFCBEF42Fu, 0xD9ED56F5u,
    0x23573AF3u, 0x06049829u, 0x69F07F47u, 0x4CA3DD9Du, 0xF0B7C47Cu, 0xD5E466A6u,
    0xBA1081C8u, 0x9F432312u, 0x65F94F14u, 0x40AAEDCEu, 0x2F5E0AA0u, 0x0A0DA87Au,
    0x3B455A55u, 0x1E16F88Fu, 0x71E21FE1u, 0x54B1BD3Bu, 0xAE0BD13Du, 0x8B5873E7u,
    0xE4AC9489u, 0xC1FF3653u, 0x7DEB2FB2u, 0x58B88D68u, 0x374C6A06u, 0x121FC8DCu,
    0xE8A5A4DAu, 0xCDF60600u, 0xA202E16Eu, 0x875143B4u, 0xC0930530u, 0xE5C0A7EAu,
    0x8A344084u, 0xAF67E25Eu, 0x55DD8E58u, 0x708E2C82u, 0x1F7ACBECu, 0x3A296936u,
    0x863D70D7u, 0xA36ED20Du, 0xCC9A3563u, 0xE9C997B9u, 0x1373FBBFu, 0x36205965u,
    0x59D4BE0Bu, 0x7C871CD1u, 0x4DCFEEFEu, 0x689C4C24u, 0x0768AB4Au, 0x223B0990u,
    0xD8816596u, 0xFDD2C74Cu, 0x92262022u, 0xB77582F8u, 0x0B619B19u, 0x2E3239C3u,
    0x41C6DEADu, 0x64957C77u, 0x9E2F1071u, 0xBB7CB2ABu, 0xD48855C5u, 0xF1DBF71Fu,
    0x5B0CD8CDu, 0x7E5F7A17u, 0x11AB9D79u, 0x34F83FA3u, 0xCE4253A5u, 0xEB11F17Fu,
    0x84E51611u, 0xA1B6B4CBu, 0x1DA2AD2Au, 0x38F10FF0u, 0x5705E89Eu, 0x72564A44u,
    0x88EC2642u, 0xADBF8498u, 0xC24B63F6u, 0xE718C12Cu, 0xD6503303u, 0xF30391D9u,
    0x9CF776B7u, 0xB9A4D46Du, 0x431EB86Bu, 0x664D1AB1u, 0x09B9FDDFu, 0x2CEA5F05u,
    0x90FE46E4u, 0xB5ADE43Eu, 0xDA590350u, 0xFF0AA18Au, 0x05B0CD8Cu, 0x20E36F56u,
    0x4F178838u, 0x6A442AE2u, 0x2D866C66u, 0x08D5CEBCu, 0x672129D2u, 0x42728B08u,
    0xB8C8E70Eu, 0x9D9B45D4u, 0xF26FA2BAu, 0xD73C0060u, 0x6B281981u, 0x4E7BBB5Bu,
    0x218F5C35u, 0x04DCFEEFu, 0xFE6692E9u, 0xDB353033u, 0xB4C1D75Du, 0x91927587u,
    0xA0DA87A8u, 0x85892572u, 0xEA7DC21Cu, 0xCF2E60C6u, 0x35940CC0u, 0x10C7AE1Au,
    0x7F334974u, 0x5A60EBAEu, 0xE674F24Fu, 0xC3275095u, 0xACD3B7FBu, 0x89801521u,
    0x733A7927u, 0x5669DBFDu, 0x399D3C93u, 0x1CCE9E49u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xE322C57Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5848D18Du; k = (k << 16) | (k >> 16); k *= 0x382E2845u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1150FF1Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5848D18Du; t = (t << 16) | (t >> 16); t *= 0x382E2845u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchSinkLocal: ring of formatted log records; oldest overwritten when full.
class BatchSinkLocal {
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

// GlyphStreamOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphStreamOrdered {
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

} // namespace ath::core
