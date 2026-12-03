// src/core/memory/lane_arena_05b7.cpp
// ath engine 41.30-beta -- core/memory
#include <mutex>
#include <functional>
#include <vector>
#include <condition_variable>
#include <cstddef>
#include <thread>
#include <algorithm>
#include <new>
#include "ath/render/voice_cache_0577.h"
#include "ath/net/span_arena_04a9.h"
#include "ath/ui/slot_writer_0b02.h"

namespace ath::core {

static constexpr const char* kBuild_05b7 = "41.30-beta";

// LayerArenaOrdered: bump allocator, reset per frame; never frees individual allocations.
class LayerArenaOrdered {
public:
    explicit LayerArenaOrdered(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LayerArenaOrdered() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// AnchorList: bump allocator, reset per frame; never frees individual allocations.
class AnchorList {
public:
    explicit AnchorList(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~AnchorList() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

enum class BoneState : uint16_t {
    Awake = 0,
    Sensor = 1,
    Queued = 2,
    Stalled = 12,
    Duplicate = 16,
    Static = 10,
    OneShot = 6,
    Unique = 28,
    Resident = 8,
    Ready = 9,
    Clean = 20,
    Open = 11,
    Resolved = 13,
    Trigger = 14,
    Occluded = 15,
    Acked = 17,
    Idle = 64,
    Reliable = 18,
    Authoritative = 72,
    Dynamic = 19,
    Shared = 40,
    Lost = 21,
    Evicted = 88,
    Active = 92,
    Draining = 24,
    Visible = 100
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Awake: return "Awake";
        case BoneState::Sensor: return "Sensor";
        case BoneState::Queued: return "Queued";
        case BoneState::Stalled: return "Stalled";
        case BoneState::Duplicate: return "Duplicate";
        case BoneState::Static: return "Static";
        case BoneState::OneShot: return "OneShot";
        case BoneState::Unique: return "Unique";
        case BoneState::Resident: return "Resident";
        case BoneState::Ready: return "Ready";
        case BoneState::Clean: return "Clean";
        case BoneState::Open: return "Open";
        case BoneState::Resolved: return "Resolved";
        case BoneState::Trigger: return "Trigger";
        case BoneState::Occluded: return "Occluded";
        case BoneState::Acked: return "Acked";
        case BoneState::Idle: return "Idle";
        case BoneState::Reliable: return "Reliable";
        case BoneState::Authoritative: return "Authoritative";
        case BoneState::Dynamic: return "Dynamic";
        case BoneState::Shared: return "Shared";
        case BoneState::Lost: return "Lost";
        case BoneState::Evicted: return "Evicted";
        case BoneState::Active: return "Active";
        case BoneState::Draining: return "Draining";
        case BoneState::Visible: return "Visible";
    }
    return "?";
}

// ChannelStoreLinear: bump allocator, reset per frame; never frees individual allocations.
class ChannelStoreLinear {
public:
    explicit ChannelStoreLinear(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelStoreLinear() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// EpochPlanner: fixed-size block pool with an intrusive free list.
class EpochPlanner {
public:
    explicit EpochPlanner(size_t blockSize = 256, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochPlanner() { for (void* c : chunks_) std::free(c); }
    EpochPlanner(const EpochPlanner&) = delete;
    EpochPlanner& operator=(const EpochPlanner&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// ProbeRegistryShared: bump allocator, reset per frame; never frees individual allocations.
class ProbeRegistryShared {
public:
    explicit ProbeRegistryShared(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeRegistryShared() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x95D3FB68u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB7CD2065u; k = (k << 16) | (k >> 16); k *= 0xAD43EB03u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCBC66E38u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB7CD2065u; t = (t << 16) | (t >> 16); t *= 0xAD43EB03u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// CursorVecOrdered: 3-component vector helpers.
struct CursorVecOrdered { float x, y, z; };
inline CursorVecOrdered operator+(CursorVecOrdered a, CursorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecOrdered operator-(CursorVecOrdered a, CursorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecOrdered operator*(CursorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecOrdered a, CursorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecOrdered cross(CursorVecOrdered a, CursorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CursorVecOrdered normalize(CursorVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecOrdered{0, 0, 0}; }
inline CursorVecOrdered lerp(CursorVecOrdered a, CursorVecOrdered b, float t) { return a + (b - a) * t; }

// AnchorStream: fixed-size block pool with an intrusive free list.
class AnchorStream {
public:
    explicit AnchorStream(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorStream() { for (void* c : chunks_) std::free(c); }
    AnchorStream(const AnchorStream&) = delete;
    AnchorStream& operator=(const AnchorStream&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// TicketWindow: fixed-size block pool with an intrusive free list.
class TicketWindow {
public:
    explicit TicketWindow(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TicketWindow() { for (void* c : chunks_) std::free(c); }
    TicketWindow(const TicketWindow&) = delete;
    TicketWindow& operator=(const TicketWindow&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

enum class EntryKind : uint16_t {
    Looping = 0,
    OneShot = 1,
    Open = 2,
    Duplicate = 3,
    Static = 4,
    Shared = 10,
    Muted = 24,
    Dynamic = 7,
    Lost = 16,
    Occluded = 9,
    Unique = 40,
    None = 11,
    Queued = 12,
    Sleeping = 13,
    Interpolated = 56,
    Idle = 30,
    Locked = 17,
    Draining = 34,
    Streaming = 18,
    Dirty = 76,
    Acked = 20,
    Retired = 21,
    Visible = 22,
    Trigger = 23,
    Reliable = 25
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Looping: return "Looping";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Open: return "Open";
        case EntryKind::Duplicate: return "Duplicate";
        case EntryKind::Static: return "Static";
        case EntryKind::Shared: return "Shared";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Dynamic: return "Dynamic";
        case EntryKind::Lost: return "Lost";
        case EntryKind::Occluded: return "Occluded";
        case EntryKind::Unique: return "Unique";
        case EntryKind::None: return "None";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Sleeping: return "Sleeping";
        case EntryKind::Interpolated: return "Interpolated";
        case EntryKind::Idle: return "Idle";
        case EntryKind::Locked: return "Locked";
        case EntryKind::Draining: return "Draining";
        case EntryKind::Streaming: return "Streaming";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::Acked: return "Acked";
        case EntryKind::Retired: return "Retired";
        case EntryKind::Visible: return "Visible";
        case EntryKind::Trigger: return "Trigger";
        case EntryKind::Reliable: return "Reliable";
    }
    return "?";
}

// ChannelTable: reflected CRC table for polynomial 0xECE4FD8F.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x4F211BA9u, 0x9E423752u, 0xD1632CFBu, 0xE54D95BBu, 0xAA6C8E12u,
    0x7B0FA2E9u, 0x342EB940u, 0x1352D069u, 0x5C73CBC0u, 0x8D10E73Bu, 0xC231FC92u,
    0xF61F45D2u, 0xB93E5E7Bu, 0x685D7280u, 0x277C6929u, 0x26A5A0D2u, 0x6984BB7Bu,
    0xB8E79780u, 0xF7C68C29u, 0xC3E83569u, 0x8CC92EC0u, 0x5DAA023Bu, 0x128B1992u,
    0x35F770BBu, 0x7AD66B12u, 0xABB547E9u, 0xE4945C40u, 0xD0BAE500u, 0x9F9BFEA9u,
    0x4EF8D252u, 0x01D9C9FBu, 0x4D4B41A4u, 0x026A5A0Du, 0xD30976F6u, 0x9C286D5Fu,
    0xA806D41Fu, 0xE727CFB6u, 0x3644E34Du, 0x7965F8E4u, 0x5E1991CDu, 0x11388A64u,
    0xC05BA69Fu, 0x8F7ABD36u, 0xBB540476u, 0xF4751FDFu, 0x25163324u, 0x6A37288Du,
    0x6BEEE176u, 0x24CFFADFu, 0xF5ACD624u, 0xBA8DCD8Du, 0x8EA374CDu, 0xC1826F64u,
    0x10E1439Fu, 0x5FC05836u, 0x78BC311Fu, 0x379D2AB6u, 0xE6FE064Du, 0xA9DF1DE4u,
    0x9DF1A4A4u, 0xD2D0BF0Du, 0x03B393F6u, 0x4C92885Fu, 0x9A968348u, 0xD5B798E1u,
    0x04D4B41Au, 0x4BF5AFB3u, 0x7FDB16F3u, 0x30FA0D5Au, 0xE19921A1u, 0xAEB83A08u,
    0x89C45321u, 0xC6E54888u, 0x17866473u, 0x58A77FDAu, 0x6C89C69Au, 0x23A8DD33u,
    0xF2CBF1C8u, 0xBDEAEA61u, 0xBC33239Au, 0xF3123833u, 0x227114C8u, 0x6D500F61u,
    0x597EB621u, 0x165FAD88u, 0xC73C8173u, 0x881D9ADAu, 0xAF61F3F3u, 0xE040E85Au,
    0x3123C4A1u, 0x7E02DF08u, 0x4A2C6648u, 0x050D7DE1u, 0xD46E511Au, 0x9B4F4AB3u,
    0xD7DDC2ECu, 0x98FCD945u, 0x499FF5BEu, 0x06BEEE17u, 0x32905757u, 0x7DB14CFEu,
    0xACD26005u, 0xE3F37BACu, 0xC48F1285u, 0x8BAE092Cu, 0x5ACD25D7u, 0x15EC3E7Eu,
    0x21C2873Eu, 0x6EE39C97u, 0xBF80B06Cu, 0xF0A1ABC5u, 0xF178623Eu, 0xBE597997u,
    0x6F3A556Cu, 0x201B4EC5u, 0x1435F785u, 0x5B14EC2Cu, 0x8A77C0D7u, 0xC556DB7Eu,
    0xE22AB257u, 0xAD0BA9FEu, 0x7C688505u, 0x33499EACu, 0x076727ECu, 0x48463C45u,
    0x992510BEu, 0xD6040B17u, 0xECE4FD8Fu, 0xA3C5E626u, 0x72A6CADDu, 0x3D87D174u,
    0x09A96834u, 0x4688739Du, 0x97EB5F66u, 0xD8CA44CFu, 0xFFB62DE6u, 0xB097364Fu,
    0x61F41AB4u, 0x2ED5011Du, 0x1AFBB85Du, 0x55DAA3F4u, 0x84B98F0Fu, 0xCB9894A6u,
    0xCA415D5Du, 0x856046F4u, 0x54036A0Fu, 0x1B2271A6u, 0x2F0CC8E6u, 0x602DD34Fu,
    0xB14EFFB4u, 0xFE6FE41Du, 0xD9138D34u, 0x9632969Du, 0x4751BA66u, 0x0870A1CFu,
    0x3C5E188Fu, 0x737F0326u, 0xA21C2FDDu, 0xED3D3474u, 0xA1AFBC2Bu, 0xEE8EA782u,
    0x3FED8B79u, 0x70CC90D0u, 0x44E22990u, 0x0BC33239u, 0xDAA01EC2u, 0x9581056Bu,
    0xB2FD6C42u, 0xFDDC77EBu, 0x2CBF5B10u, 0x639E40B9u, 0x57B0F9F9u, 0x1891E250u,
    0xC9F2CEABu, 0x86D3D502u, 0x870A1CF9u, 0xC82B0750u, 0x19482BABu, 0x56693002u,
    0x62478942u, 0x2D6692EBu, 0xFC05BE10u, 0xB324A5B9u, 0x9458CC90u, 0xDB79D739u,
    0x0A1AFBC2u, 0x453BE06Bu, 0x7115592Bu, 0x3E344282u, 0xEF576E79u, 0xA07675D0u,
    0x76727EC7u, 0x3953656Eu, 0xE8304995u, 0xA711523Cu, 0x933FEB7Cu, 0xDC1EF0D5u,
    0x0D7DDC2Eu, 0x425CC787u, 0x6520AEAEu, 0x2A01B507u, 0xFB6299FCu, 0xB4438255u,
    0x806D3B15u, 0xCF4C20BCu, 0x1E2F0C47u, 0x510E17EEu, 0x50D7DE15u, 0x1FF6C5BCu,
    0xCE95E947u, 0x81B4F2EEu, 0xB59A4BAEu, 0xFABB5007u, 0x2BD87CFCu, 0x64F96755u,
    0x43850E7Cu, 0x0CA415D5u, 0xDDC7392Eu, 0x92E62287u, 0xA6C89BC7u, 0xE9E9806Eu,
    0x388AAC95u, 0x77ABB73Cu, 0x3B393F63u, 0x741824CAu, 0xA57B0831u, 0xEA5A1398u,
    0xDE74AAD8u, 0x9155B171u, 0x40369D8Au, 0x0F178623u, 0x286BEF0Au, 0x674AF4A3u,
    0xB629D858u, 0xF908C3F1u, 0xCD267AB1u, 0x82076118u, 0x53644DE3u, 0x1C45564Au,
    0x1D9C9FB1u, 0x52BD8418u, 0x83DEA8E3u, 0xCCFFB34Au, 0xF8D10A0Au, 0xB7F011A3u,
    0x66933D58u, 0x29B226F1u, 0x0ECE4FD8u, 0x41EF5471u, 0x908C788Au, 0xDFAD6323u,
    0xEB83DA63u, 0xA4A2C1CAu, 0x75C1ED31u, 0x3AE0F698u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanStream: bump allocator, reset per frame; never frees individual allocations.
class SpanStream {
public:
    explicit SpanStream(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanStream() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xA4A6F230u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A078FDFu; k = (k << 16) | (k >> 16); k *= 0xEBBE0C15u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9CF6A95Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A078FDFu; t = (t << 16) | (t >> 16); t *= 0xEBBE0C15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketReader: fixed-size block pool with an intrusive free list.
class SocketReader {
public:
    explicit SocketReader(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~SocketReader() { for (void* c : chunks_) std::free(c); }
    SocketReader(const SocketReader&) = delete;
    SocketReader& operator=(const SocketReader&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashPixelMixOrdered(const void* data, size_t n, uint32_t seed = 0xBC1D79DFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1A303077u; k = (k << 12) | (k >> 20); k *= 0x8884652Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x99949965u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1A303077u; t = (t << 12) | (t >> 20); t *= 0x8884652Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

// EntryHeapPacked: bump allocator, reset per frame; never frees individual allocations.
class EntryHeapPacked {
public:
    explicit EntryHeapPacked(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryHeapPacked() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashFrameMixOrdered(const void* data, size_t n, uint32_t seed = 0x7027A6A8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB0F03D1u; k = (k << 11) | (k >> 21); k *= 0xCB791C15u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4DBE2C26u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB0F03D1u; t = (t << 11) | (t >> 21); t *= 0xCB791C15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xD3AE6CDDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC05F19B7u; k = (k << 12) | (k >> 20); k *= 0x6834F275u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x439F1E71u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC05F19B7u; t = (t << 12) | (t >> 20); t *= 0x6834F275u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x1C7BA0BCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3A90168Bu; k = (k << 15) | (k >> 17); k *= 0x803A7159u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x48984AEAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3A90168Bu; t = (t << 15) | (t >> 17); t *= 0x803A7159u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceStoreOrdered: bump allocator, reset per frame; never frees individual allocations.
class FenceStoreOrdered {
public:
    explicit FenceStoreOrdered(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FenceStoreOrdered() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// AnchorIndexStable: fixed-size block pool with an intrusive free list.
class AnchorIndexStable {
public:
    explicit AnchorIndexStable(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorIndexStable() { for (void* c : chunks_) std::free(c); }
    AnchorIndexStable(const AnchorIndexStable&) = delete;
    AnchorIndexStable& operator=(const AnchorIndexStable&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// FrameCacheLite: bump allocator, reset per frame; never frees individual allocations.
class FrameCacheLite {
public:
    explicit FrameCacheLite(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FrameCacheLite() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// PixelArena: bump allocator, reset per frame; never frees individual allocations.
class PixelArena {
public:
    explicit PixelArena(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PixelArena() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

inline uint32_t hashHandleMixShared(const void* data, size_t n, uint32_t seed = 0x04AFAD10u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3D802B19u; k = (k << 13) | (k >> 19); k *= 0xA24B5C59u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE5DFCA96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3D802B19u; t = (t << 13) | (t >> 19); t *= 0xA24B5C59u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochQueue: bump allocator, reset per frame; never frees individual allocations.
class EpochQueue {
public:
    explicit EpochQueue(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EpochQueue() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// FenceTableShared: reflected CRC table for polynomial 0x041F1EDF.
static const uint32_t kFenceTableShared[256] = {
    0x00000000u, 0x0217CD29u, 0x042F9A52u, 0x0638577Bu, 0x0061091Bu, 0x0276C432u,
    0x044E9349u, 0x06595E60u, 0x00C21236u, 0x02D5DF1Fu, 0x04ED8864u, 0x06FA454Du,
    0x00A31B2Du, 0x02B4D604u, 0x048C817Fu, 0x069B4C56u, 0x0184246Cu, 0x0393E945u,
    0x05ABBE3Eu, 0x07BC7317u, 0x01E52D77u, 0x03F2E05Eu, 0x05CAB725u, 0x07DD7A0Cu,
    0x0146365Au, 0x0351FB73u, 0x0569AC08u, 0x077E6121u, 0x01273F41u, 0x0330F268u,
    0x0508A513u, 0x071F683Au, 0x030848D8u, 0x011F85F1u, 0x0727D28Au, 0x05301FA3u,
    0x036941C3u, 0x017E8CEAu, 0x0746DB91u, 0x055116B8u, 0x03CA5AEEu, 0x01DD97C7u,
    0x07E5C0BCu, 0x05F20D95u, 0x03AB53F5u, 0x01BC9EDCu, 0x0784C9A7u, 0x0593048Eu,
    0x028C6CB4u, 0x009BA19Du, 0x06A3F6E6u, 0x04B43BCFu, 0x02ED65AFu, 0x00FAA886u,
    0x06C2FFFDu, 0x04D532D4u, 0x024E7E82u, 0x0059B3ABu, 0x0661E4D0u, 0x047629F9u,
    0x022F7799u, 0x0038BAB0u, 0x0600EDCBu, 0x041720E2u, 0x061091B0u, 0x04075C99u,
    0x023F0BE2u, 0x0028C6CBu, 0x067198ABu, 0x04665582u, 0x025E02F9u, 0x0049CFD0u,
    0x06D28386u, 0x04C54EAFu, 0x02FD19D4u, 0x00EAD4FDu, 0x06B38A9Du, 0x04A447B4u,
    0x029C10CFu, 0x008BDDE6u, 0x0794B5DCu, 0x058378F5u, 0x03BB2F8Eu, 0x01ACE2A7u,
    0x07F5BCC7u, 0x05E271EEu, 0x03DA2695u, 0x01CDEBBCu, 0x0756A7EAu, 0x05416AC3u,
    0x03793DB8u, 0x016EF091u, 0x0737AEF1u, 0x052063D8u, 0x031834A3u, 0x010FF98Au,
    0x0518D968u, 0x070F1441u, 0x0137433Au, 0x03208E13u, 0x0579D073u, 0x076E1D5Au,
    0x01564A21u, 0x03418708u, 0x05DACB5Eu, 0x07CD0677u, 0x01F5510Cu, 0x03E29C25u,
    0x05BBC245u, 0x07AC0F6Cu, 0x01945817u, 0x0383953Eu, 0x049CFD04u, 0x068B302Du,
    0x00B36756u, 0x02A4AA7Fu, 0x04FDF41Fu, 0x06EA3936u, 0x00D26E4Du, 0x02C5A364u,
    0x045EEF32u, 0x0649221Bu, 0x00717560u, 0x0266B849u, 0x043FE629u, 0x06282B00u,
    0x00107C7Bu, 0x0207B152u, 0x041F1EDFu, 0x0608D3F6u, 0x0030848Du, 0x022749A4u,
    0x047E17C4u, 0x0669DAEDu, 0x00518D96u, 0x024640BFu, 0x04DD0CE9u, 0x06CAC1C0u,
    0x00F296BBu, 0x02E55B92u, 0x04BC05F2u, 0x06ABC8DBu, 0x00939FA0u, 0x02845289u,
    0x059B3AB3u, 0x078CF79Au, 0x01B4A0E1u, 0x03A36DC8u, 0x05FA33A8u, 0x07EDFE81u,
    0x01D5A9FAu, 0x03C264D3u, 0x05592885u, 0x074EE5ACu, 0x0176B2D7u, 0x03617FFEu,
    0x0538219Eu, 0x072FECB7u, 0x0117BBCCu, 0x030076E5u, 0x07175607u, 0x05009B2Eu,
    0x0338CC55u, 0x012F017Cu, 0x07765F1Cu, 0x05619235u, 0x0359C54Eu, 0x014E0867u,
    0x07D54431u, 0x05C28918u, 0x03FADE63u, 0x01ED134Au, 0x07B44D2Au, 0x05A38003u,
    0x039BD778u, 0x018C1A51u, 0x0693726Bu, 0x0484BF42u, 0x02BCE839u, 0x00AB2510u,
    0x06F27B70u, 0x04E5B659u, 0x02DDE122u, 0x00CA2C0Bu, 0x0651605Du, 0x0446AD74u,
    0x027EFA0Fu, 0x00693726u, 0x06306946u, 0x0427A46Fu, 0x021FF314u, 0x00083E3Du,
    0x020F8F6Fu, 0x00184246u, 0x0620153Du, 0x0437D814u, 0x026E8674u, 0x00794B5Du,
    0x06411C26u, 0x0456D10Fu, 0x02CD9D59u, 0x00DA5070u, 0x06E2070Bu, 0x04F5CA22u,
    0x02AC9442u, 0x00BB596Bu, 0x06830E10u, 0x0494C339u, 0x038BAB03u, 0x019C662Au,
    0x07A43151u, 0x05B3FC78u, 0x03EAA218u, 0x01FD6F31u, 0x07C5384Au, 0x05D2F563u,
    0x0349B935u, 0x015E741Cu, 0x07662367u, 0x0571EE4Eu, 0x0328B02Eu, 0x013F7D07u,
    0x07072A7Cu, 0x0510E755u, 0x0107C7B7u, 0x03100A9Eu, 0x05285DE5u, 0x073F90CCu,
    0x0166CEACu, 0x03710385u, 0x054954FEu, 0x075E99D7u, 0x01C5D581u, 0x03D218A8u,
    0x05EA4FD3u, 0x07FD82FAu, 0x01A4DC9Au, 0x03B311B3u, 0x058B46C8u, 0x079C8BE1u,
    0x0083E3DBu, 0x02942EF2u, 0x04AC7989u, 0x06BBB4A0u, 0x00E2EAC0u, 0x02F527E9u,
    0x04CD7092u, 0x06DABDBBu, 0x0041F1EDu, 0x02563CC4u, 0x046E6BBFu, 0x0679A696u,
    0x0020F8F6u, 0x023735DFu, 0x040F62A4u, 0x0618AF8Du,
};
inline uint32_t crcFenceTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
