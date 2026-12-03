// src/core/log/channel_list_0028.cpp
// ath engine 41.30-beta -- core/log
#include <cstdlib>
#include <atomic>
#include <thread>
#include <string>
#include <cstring>
#include <new>
#include <cstddef>
#include <algorithm>
#include "ath/ui/anchor_cache_07f3.h"

namespace ath::core {

static constexpr const char* kBuild_0028 = "41.30-beta";

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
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

// ChunkSinkLocal: ring of formatted log records; oldest overwritten when full.
class ChunkSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketMixerOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TicketMixerOrdered {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class BatchStateLinear : uint16_t {
    Closed = 0,
    Ready = 1,
    Pending = 4,
    Kinematic = 12,
    Staged = 8,
    Stalled = 10,
    Locked = 6,
    None = 7,
    Queued = 16,
    Awake = 9,
    Visible = 11,
    Late = 22,
    Retired = 24,
    Unique = 13,
    Shared = 28,
    OneShot = 15,
    Faded = 64,
    Muted = 68,
    Occluded = 36,
    Corrected = 19,
    Culled = 20,
    Resolved = 42,
    Authoritative = 88,
    Draining = 23,
    Idle = 48,
    Interpolated = 100,
    Ordered = 52,
    Sensor = 27,
    Trigger = 112,
    Ducked = 29,
    Resident = 30,
    Acked = 31,
    Dirty = 32,
    Lost = 66
};
inline const char* toString(BatchStateLinear v) {
    switch (v) {
        case BatchStateLinear::Closed: return "Closed";
        case BatchStateLinear::Ready: return "Ready";
        case BatchStateLinear::Pending: return "Pending";
        case BatchStateLinear::Kinematic: return "Kinematic";
        case BatchStateLinear::Staged: return "Staged";
        case BatchStateLinear::Stalled: return "Stalled";
        case BatchStateLinear::Locked: return "Locked";
        case BatchStateLinear::None: return "None";
        case BatchStateLinear::Queued: return "Queued";
        case BatchStateLinear::Awake: return "Awake";
        case BatchStateLinear::Visible: return "Visible";
        case BatchStateLinear::Late: return "Late";
        case BatchStateLinear::Retired: return "Retired";
        case BatchStateLinear::Unique: return "Unique";
        case BatchStateLinear::Shared: return "Shared";
        case BatchStateLinear::OneShot: return "OneShot";
        case BatchStateLinear::Faded: return "Faded";
        case BatchStateLinear::Muted: return "Muted";
        case BatchStateLinear::Occluded: return "Occluded";
        case BatchStateLinear::Corrected: return "Corrected";
        case BatchStateLinear::Culled: return "Culled";
        case BatchStateLinear::Resolved: return "Resolved";
        case BatchStateLinear::Authoritative: return "Authoritative";
        case BatchStateLinear::Draining: return "Draining";
        case BatchStateLinear::Idle: return "Idle";
        case BatchStateLinear::Interpolated: return "Interpolated";
        case BatchStateLinear::Ordered: return "Ordered";
        case BatchStateLinear::Sensor: return "Sensor";
        case BatchStateLinear::Trigger: return "Trigger";
        case BatchStateLinear::Ducked: return "Ducked";
        case BatchStateLinear::Resident: return "Resident";
        case BatchStateLinear::Acked: return "Acked";
        case BatchStateLinear::Dirty: return "Dirty";
        case BatchStateLinear::Lost: return "Lost";
    }
    return "?";
}

// TicketSinkEx: ring of formatted log records; oldest overwritten when full.
class TicketSinkEx {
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

enum class LaneKindDense : uint16_t {
    Active = 0,
    Unique = 1,
    Unreliable = 2,
    Reliable = 6,
    Streaming = 8,
    Trigger = 5,
    Ducked = 12,
    Queued = 28,
    Sleeping = 9,
    Retired = 36,
    Occluded = 20,
    Late = 44,
    Ordered = 24,
    Muted = 52,
    Duplicate = 14,
    Idle = 60,
    Lost = 32,
    Kinematic = 17,
    Staged = 72,
    Awake = 19,
    Predicted = 40,
    Evicted = 84,
    Acked = 45,
    Corrected = 92,
    Closed = 25,
    Sensor = 26,
    Ready = 27,
    Shared = 29,
    Dynamic = 30,
    Pending = 116,
    Draining = 31,
    Resolved = 33,
    None = 128,
    Interpolated = 66,
    Stalled = 34,
    Clean = 140,
    Static = 144,
    Resident = 37
};
inline const char* toString(LaneKindDense v) {
    switch (v) {
        case LaneKindDense::Active: return "Active";
        case LaneKindDense::Unique: return "Unique";
        case LaneKindDense::Unreliable: return "Unreliable";
        case LaneKindDense::Reliable: return "Reliable";
        case LaneKindDense::Streaming: return "Streaming";
        case LaneKindDense::Trigger: return "Trigger";
        case LaneKindDense::Ducked: return "Ducked";
        case LaneKindDense::Queued: return "Queued";
        case LaneKindDense::Sleeping: return "Sleeping";
        case LaneKindDense::Retired: return "Retired";
        case LaneKindDense::Occluded: return "Occluded";
        case LaneKindDense::Late: return "Late";
        case LaneKindDense::Ordered: return "Ordered";
        case LaneKindDense::Muted: return "Muted";
        case LaneKindDense::Duplicate: return "Duplicate";
        case LaneKindDense::Idle: return "Idle";
        case LaneKindDense::Lost: return "Lost";
        case LaneKindDense::Kinematic: return "Kinematic";
        case LaneKindDense::Staged: return "Staged";
        case LaneKindDense::Awake: return "Awake";
        case LaneKindDense::Predicted: return "Predicted";
        case LaneKindDense::Evicted: return "Evicted";
        case LaneKindDense::Acked: return "Acked";
        case LaneKindDense::Corrected: return "Corrected";
        case LaneKindDense::Closed: return "Closed";
        case LaneKindDense::Sensor: return "Sensor";
        case LaneKindDense::Ready: return "Ready";
        case LaneKindDense::Shared: return "Shared";
        case LaneKindDense::Dynamic: return "Dynamic";
        case LaneKindDense::Pending: return "Pending";
        case LaneKindDense::Draining: return "Draining";
        case LaneKindDense::Resolved: return "Resolved";
        case LaneKindDense::None: return "None";
        case LaneKindDense::Interpolated: return "Interpolated";
        case LaneKindDense::Stalled: return "Stalled";
        case LaneKindDense::Clean: return "Clean";
        case LaneKindDense::Static: return "Static";
        case LaneKindDense::Resident: return "Resident";
    }
    return "?";
}

// BoneCodecSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BoneCodecSparse {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileSinkLite: ring of formatted log records; oldest overwritten when full.
class TileSinkLite {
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

// ChannelTableSparse: reflected CRC table for polynomial 0x9758BD97.
static const uint32_t kChannelTableSparse[256] = {
    0x00000000u, 0x86C079A8u, 0x2331887Fu, 0xA5F1F1D7u, 0x466310FEu, 0xC0A36956u,
    0x65529881u, 0xE392E129u, 0x8CC621FCu, 0x0A065854u, 0xAFF7A983u, 0x2937D02Bu,
    0xCAA53102u, 0x4C6548AAu, 0xE994B97Du, 0x6F54C0D5u, 0x373D38D7u, 0xB1FD417Fu,
    0x140CB0A8u, 0x92CCC900u, 0x715E2829u, 0xF79E5181u, 0x526FA056u, 0xD4AFD9FEu,
    0xBBFB192Bu, 0x3D3B6083u, 0x98CA9154u, 0x1E0AE8FCu, 0xFD9809D5u, 0x7B58707Du,
    0xDEA981AAu, 0x5869F802u, 0x6E7A71AEu, 0xE8BA0806u, 0x4D4BF9D1u, 0xCB8B8079u,
    0x28196150u, 0xAED918F8u, 0x0B28E92Fu, 0x8DE89087u, 0xE2BC5052u, 0x647C29FAu,
    0xC18DD82Du, 0x474DA185u, 0xA4DF40ACu, 0x221F3904u, 0x87EEC8D3u, 0x012EB17Bu,
    0x59474979u, 0xDF8730D1u, 0x7A76C106u, 0xFCB6B8AEu, 0x1F245987u, 0x99E4202Fu,
    0x3C15D1F8u, 0xBAD5A850u, 0xD5816885u, 0x5341112Du, 0xF6B0E0FAu, 0x70709952u,
    0x93E2787Bu, 0x152201D3u, 0xB0D3F004u, 0x361389ACu, 0xDCF4E35Cu, 0x5A349AF4u,
    0xFFC56B23u, 0x7905128Bu, 0x9A97F3A2u, 0x1C578A0Au, 0xB9A67BDDu, 0x3F660275u,
    0x5032C2A0u, 0xD6F2BB08u, 0x73034ADFu, 0xF5C33377u, 0x1651D25Eu, 0x9091ABF6u,
    0x35605A21u, 0xB3A02389u, 0xEBC9DB8Bu, 0x6D09A223u, 0xC8F853F4u, 0x4E382A5Cu,
    0xADAACB75u, 0x2B6AB2DDu, 0x8E9B430Au, 0x085B3AA2u, 0x670FFA77u, 0xE1CF83DFu,
    0x443E7208u, 0xC2FE0BA0u, 0x216CEA89u, 0xA7AC9321u, 0x025D62F6u, 0x849D1B5Eu,
    0xB28E92F2u, 0x344EEB5Au, 0x91BF1A8Du, 0x177F6325u, 0xF4ED820Cu, 0x722DFBA4u,
    0xD7DC0A73u, 0x511C73DBu, 0x3E48B30Eu, 0xB888CAA6u, 0x1D793B71u, 0x9BB942D9u,
    0x782BA3F0u, 0xFEEBDA58u, 0x5B1A2B8Fu, 0xDDDA5227u, 0x85B3AA25u, 0x0373D38Du,
    0xA682225Au, 0x20425BF2u, 0xC3D0BADBu, 0x4510C373u, 0xE0E132A4u, 0x66214B0Cu,
    0x09758BD9u, 0x8FB5F271u, 0x2A4403A6u, 0xAC847A0Eu, 0x4F169B27u, 0xC9D6E28Fu,
    0x6C271358u, 0xEAE76AF0u, 0x9758BD97u, 0x1198C43Fu, 0xB46935E8u, 0x32A94C40u,
    0xD13BAD69u, 0x57FBD4C1u, 0xF20A2516u, 0x74CA5CBEu, 0x1B9E9C6Bu, 0x9D5EE5C3u,
    0x38AF1414u, 0xBE6F6DBCu, 0x5DFD8C95u, 0xDB3DF53Du, 0x7ECC04EAu, 0xF80C7D42u,
    0xA0658540u, 0x26A5FCE8u, 0x83540D3Fu, 0x05947497u, 0xE60695BEu, 0x60C6EC16u,
    0xC5371DC1u, 0x43F76469u, 0x2CA3A4BCu, 0xAA63DD14u, 0x0F922CC3u, 0x8952556Bu,
    0x6AC0B442u, 0xEC00CDEAu, 0x49F13C3Du, 0xCF314595u, 0xF922CC39u, 0x7FE2B591u,
    0xDA134446u, 0x5CD33DEEu, 0xBF41DCC7u, 0x3981A56Fu, 0x9C7054B8u, 0x1AB02D10u,
    0x75E4EDC5u, 0xF324946Du, 0x56D565BAu, 0xD0151C12u, 0x3387FD3Bu, 0xB5478493u,
    0x10B67544u, 0x96760CECu, 0xCE1FF4EEu, 0x48DF8D46u, 0xED2E7C91u, 0x6BEE0539u,
    0x887CE410u, 0x0EBC9DB8u, 0xAB4D6C6Fu, 0x2D8D15C7u, 0x42D9D512u, 0xC419ACBAu,
    0x61E85D6Du, 0xE72824C5u, 0x04BAC5ECu, 0x827ABC44u, 0x278B4D93u, 0xA14B343Bu,
    0x4BAC5ECBu, 0xCD6C2763u, 0x689DD6B4u, 0xEE5DAF1Cu, 0x0DCF4E35u, 0x8B0F379Du,
    0x2EFEC64Au, 0xA83EBFE2u, 0xC76A7F37u, 0x41AA069Fu, 0xE45BF748u, 0x629B8EE0u,
    0x81096FC9u, 0x07C91661u, 0xA238E7B6u, 0x24F89E1Eu, 0x7C91661Cu, 0xFA511FB4u,
    0x5FA0EE63u, 0xD96097CBu, 0x3AF276E2u, 0xBC320F4Au, 0x19C3FE9Du, 0x9F038735u,
    0xF05747E0u, 0x76973E48u, 0xD366CF9Fu, 0x55A6B637u, 0xB634571Eu, 0x30F42EB6u,
    0x9505DF61u, 0x13C5A6C9u, 0x25D62F65u, 0xA31656CDu, 0x06E7A71Au, 0x8027DEB2u,
    0x63B53F9Bu, 0xE5754633u, 0x4084B7E4u, 0xC644CE4Cu, 0xA9100E99u, 0x2FD07731u,
    0x8A2186E6u, 0x0CE1FF4Eu, 0xEF731E67u, 0x69B367CFu, 0xCC429618u, 0x4A82EFB0u,
    0x12EB17B2u, 0x942B6E1Au, 0x31DA9FCDu, 0xB71AE665u, 0x5488074Cu, 0xD2487EE4u,
    0x77B98F33u, 0xF179F69Bu, 0x9E2D364Eu, 0x18ED4FE6u, 0xBD1CBE31u, 0x3BDCC799u,
    0xD84E26B0u, 0x5E8E5F18u, 0xFB7FAECFu, 0x7DBFD767u,
};
inline uint32_t crcChannelTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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

// EpochSinkPacked: ring of formatted log records; oldest overwritten when full.
class EpochSinkPacked {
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

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class HandleWriter {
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

// SocketSinkLocal: ring of formatted log records; oldest overwritten when full.
class SocketSinkLocal {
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

// SlotPool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotPool {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorArenaStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class AnchorArenaStable {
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

// SlotIndexLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class SlotIndexLocal {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketSinkStable: ring of formatted log records; oldest overwritten when full.
class BucketSinkStable {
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

// InputVecShared: 3-component vector helpers.
struct InputVecShared { float x, y, z; };
inline InputVecShared operator+(InputVecShared a, InputVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecShared operator-(InputVecShared a, InputVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecShared operator*(InputVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecShared a, InputVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecShared cross(InputVecShared a, InputVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecShared a) { return std::sqrt(dot(a, a)); }
inline InputVecShared normalize(InputVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecShared{0, 0, 0}; }
inline InputVecShared lerp(InputVecShared a, InputVecShared b, float t) { return a + (b - a) * t; }

// ChannelHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChannelHeap {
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

// ShardSetPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ShardSetPacked {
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

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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

// ShardAllocatorFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ShardAllocatorFast {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeFilterFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeFilterFast {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
