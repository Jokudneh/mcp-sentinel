// include/ath/audio/packet_tree_060f.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cmath>
#include <condition_variable>
#include <utility>
#include <functional>
#include <array>

namespace ath::audio {

static constexpr const char* kBuild_060f = "41.30-beta";

// BatchPlannerLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class BatchPlannerLite {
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

// EntryTreeLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class EntryTreeLocal {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class SlotState : uint16_t {
    Sleeping = 0,
    Dirty = 2,
    Trigger = 3,
    Evicted = 4,
    Late = 5,
    Streaming = 10,
    Unreliable = 24,
    Ready = 28,
    Corrected = 32,
    Visible = 9,
    OneShot = 11,
    Open = 12,
    Static = 48,
    Muted = 52,
    Lost = 56,
    Authoritative = 15,
    Retired = 64,
    Draining = 17,
    Sequenced = 36,
    Awake = 19,
    Kinematic = 80,
    Occluded = 21,
    None = 22,
    Closed = 23,
    Resident = 96,
    Idle = 25,
    Interpolated = 53,
    Faded = 54,
    Queued = 29,
    Sensor = 30,
    Locked = 31,
    Duplicate = 33,
    Clean = 34,
    Acked = 35,
    Ordered = 37,
    Ducked = 70
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Dirty: return "Dirty";
        case SlotState::Trigger: return "Trigger";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Late: return "Late";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Unreliable: return "Unreliable";
        case SlotState::Ready: return "Ready";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Visible: return "Visible";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Open: return "Open";
        case SlotState::Static: return "Static";
        case SlotState::Muted: return "Muted";
        case SlotState::Lost: return "Lost";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Retired: return "Retired";
        case SlotState::Draining: return "Draining";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::Awake: return "Awake";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Occluded: return "Occluded";
        case SlotState::None: return "None";
        case SlotState::Closed: return "Closed";
        case SlotState::Resident: return "Resident";
        case SlotState::Idle: return "Idle";
        case SlotState::Interpolated: return "Interpolated";
        case SlotState::Faded: return "Faded";
        case SlotState::Queued: return "Queued";
        case SlotState::Sensor: return "Sensor";
        case SlotState::Locked: return "Locked";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Clean: return "Clean";
        case SlotState::Acked: return "Acked";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Ducked: return "Ducked";
    }
    return "?";
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// TicketVecMt: 3-component vector helpers.
struct TicketVecMt { float x, y, z; };
inline TicketVecMt operator+(TicketVecMt a, TicketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecMt operator-(TicketVecMt a, TicketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecMt operator*(TicketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecMt a, TicketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecMt cross(TicketVecMt a, TicketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecMt a) { return std::sqrt(dot(a, a)); }
inline TicketVecMt normalize(TicketVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecMt{0, 0, 0}; }
inline TicketVecMt lerp(TicketVecMt a, TicketVecMt b, float t) { return a + (b - a) * t; }

// SlotTableLocal: reflected CRC table for polynomial 0xEBB2D739.
static const uint32_t kSlotTableLocal[256] = {
    0x00000000u, 0x7E467EA4u, 0xFC8CFD48u, 0x82CA83ECu, 0x2E7C54E3u, 0x503A2A47u,
    0xD2F0A9ABu, 0xACB6D70Fu, 0x5CF8A9C6u, 0x22BED762u, 0xA074548Eu, 0xDE322A2Au,
    0x7284FD25u, 0x0CC28381u, 0x8E08006Du, 0xF04E7EC9u, 0xB9F1538Cu, 0xC7B72D28u,
    0x457DAEC4u, 0x3B3BD060u, 0x978D076Fu, 0xE9CB79CBu, 0x6B01FA27u, 0x15478483u,
    0xE509FA4Au, 0x9B4F84EEu, 0x19850702u, 0x67C379A6u, 0xCB75AEA9u, 0xB533D00Du,
    0x37F953E1u, 0x49BF2D45u, 0xA487096Bu, 0xDAC177CFu, 0x580BF423u, 0x264D8A87u,
    0x8AFB5D88u, 0xF4BD232Cu, 0x7677A0C0u, 0x0831DE64u, 0xF87FA0ADu, 0x8639DE09u,
    0x04F35DE5u, 0x7AB52341u, 0xD603F44Eu, 0xA8458AEAu, 0x2A8F0906u, 0x54C977A2u,
    0x1D765AE7u, 0x63302443u, 0xE1FAA7AFu, 0x9FBCD90Bu, 0x330A0E04u, 0x4D4C70A0u,
    0xCF86F34Cu, 0xB1C08DE8u, 0x418EF321u, 0x3FC88D85u, 0xBD020E69u, 0xC34470CDu,
    0x6FF2A7C2u, 0x11B4D966u, 0x937E5A8Au, 0xED38242Eu, 0x9E6BBCA5u, 0xE02DC201u,
    0x62E741EDu, 0x1CA13F49u, 0xB017E846u, 0xCE5196E2u, 0x4C9B150Eu, 0x32DD6BAAu,
    0xC2931563u, 0xBCD56BC7u, 0x3E1FE82Bu, 0x4059968Fu, 0xECEF4180u, 0x92A93F24u,
    0x1063BCC8u, 0x6E25C26Cu, 0x279AEF29u, 0x59DC918Du, 0xDB161261u, 0xA5506CC5u,
    0x09E6BBCAu, 0x77A0C56Eu, 0xF56A4682u, 0x8B2C3826u, 0x7B6246EFu, 0x0524384Bu,
    0x87EEBBA7u, 0xF9A8C503u, 0x551E120Cu, 0x2B586CA8u, 0xA992EF44u, 0xD7D491E0u,
    0x3AECB5CEu, 0x44AACB6Au, 0xC6604886u, 0xB8263622u, 0x1490E12Du, 0x6AD69F89u,
    0xE81C1C65u, 0x965A62C1u, 0x66141C08u, 0x185262ACu, 0x9A98E140u, 0xE4DE9FE4u,
    0x486848EBu, 0x362E364Fu, 0xB4E4B5A3u, 0xCAA2CB07u, 0x831DE642u, 0xFD5B98E6u,
    0x7F911B0Au, 0x01D765AEu, 0xAD61B2A1u, 0xD327CC05u, 0x51ED4FE9u, 0x2FAB314Du,
    0xDFE54F84u, 0xA1A33120u, 0x2369B2CCu, 0x5D2FCC68u, 0xF1991B67u, 0x8FDF65C3u,
    0x0D15E62Fu, 0x7353988Bu, 0xEBB2D739u, 0x95F4A99Du, 0x173E2A71u, 0x697854D5u,
    0xC5CE83DAu, 0xBB88FD7Eu, 0x39427E92u, 0x47040036u, 0xB74A7EFFu, 0xC90C005Bu,
    0x4BC683B7u, 0x3580FD13u, 0x99362A1Cu, 0xE77054B8u, 0x65BAD754u, 0x1BFCA9F0u,
    0x524384B5u, 0x2C05FA11u, 0xAECF79FDu, 0xD0890759u, 0x7C3FD056u, 0x0279AEF2u,
    0x80B32D1Eu, 0xFEF553BAu, 0x0EBB2D73u, 0x70FD53D7u, 0xF237D03Bu, 0x8C71AE9Fu,
    0x20C77990u, 0x5E810734u, 0xDC4B84D8u, 0xA20DFA7Cu, 0x4F35DE52u, 0x3173A0F6u,
    0xB3B9231Au, 0xCDFF5DBEu, 0x61498AB1u, 0x1F0FF415u, 0x9DC577F9u, 0xE383095Du,
    0x13CD7794u, 0x6D8B0930u, 0xEF418ADCu, 0x9107F478u, 0x3DB12377u, 0x43F75DD3u,
    0xC13DDE3Fu, 0xBF7BA09Bu, 0xF6C48DDEu, 0x8882F37Au, 0x0A487096u, 0x740E0E32u,
    0xD8B8D93Du, 0xA6FEA799u, 0x24342475u, 0x5A725AD1u, 0xAA3C2418u, 0xD47A5ABCu,
    0x56B0D950u, 0x28F6A7F4u, 0x844070FBu, 0xFA060E5Fu, 0x78CC8DB3u, 0x068AF317u,
    0x75D96B9Cu, 0x0B9F1538u, 0x895596D4u, 0xF713E870u, 0x5BA53F7Fu, 0x25E341DBu,
    0xA729C237u, 0xD96FBC93u, 0x2921C25Au, 0x5767BCFEu, 0xD5AD3F12u, 0xABEB41B6u,
    0x075D96B9u, 0x791BE81Du, 0xFBD16BF1u, 0x85971555u, 0xCC283810u, 0xB26E46B4u,
    0x30A4C558u, 0x4EE2BBFCu, 0xE2546CF3u, 0x9C121257u, 0x1ED891BBu, 0x609EEF1Fu,
    0x90D091D6u, 0xEE96EF72u, 0x6C5C6C9Eu, 0x121A123Au, 0xBEACC535u, 0xC0EABB91u,
    0x4220387Du, 0x3C6646D9u, 0xD15E62F7u, 0xAF181C53u, 0x2DD29FBFu, 0x5394E11Bu,
    0xFF223614u, 0x816448B0u, 0x03AECB5Cu, 0x7DE8B5F8u, 0x8DA6CB31u, 0xF3E0B595u,
    0x712A3679u, 0x0F6C48DDu, 0xA3DA9FD2u, 0xDD9CE176u, 0x5F56629Au, 0x21101C3Eu,
    0x68AF317Bu, 0x16E94FDFu, 0x9423CC33u, 0xEA65B297u, 0x46D36598u, 0x38951B3Cu,
    0xBA5F98D0u, 0xC419E674u, 0x345798BDu, 0x4A11E619u, 0xC8DB65F5u, 0xB69D1B51u,
    0x1A2BCC5Eu, 0x646DB2FAu, 0xE6A73116u, 0x98E14FB2u,
};
inline uint32_t crcSlotTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
