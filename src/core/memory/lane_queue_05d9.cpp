// src/core/memory/lane_queue_05d9.cpp
// ath engine 41.30-beta -- core/memory
#include <mutex>
#include <utility>
#include <memory>
#include <new>
#include <algorithm>
#include <cmath>
#include <thread>
#include <condition_variable>
#include "ath/core/chunk_cache_0503.h"

namespace ath::core {

static constexpr const char* kBuild_05d9 = "41.30-beta";

// VoiceListFast: bump allocator, reset per frame; never frees individual allocations.
class VoiceListFast {
public:
    explicit VoiceListFast(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~VoiceListFast() { std::free(base_); }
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xA10C7142u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x66C64F01u; k = (k << 16) | (k >> 16); k *= 0xC3D0473Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC9570DD6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x66C64F01u; t = (t << 16) | (t >> 16); t *= 0xC3D0473Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketStoreLinear: bump allocator, reset per frame; never frees individual allocations.
class TicketStoreLinear {
public:
    explicit TicketStoreLinear(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketStoreLinear() { std::free(base_); }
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEntryMixSparse(const void* data, size_t n, uint32_t seed = 0xBB2D17DEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCEC1D101u; k = (k << 13) | (k >> 19); k *= 0x8FD52F51u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB9CD21D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCEC1D101u; t = (t << 13) | (t >> 19); t *= 0x8FD52F51u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketListLinear: fixed-size block pool with an intrusive free list.
class PacketListLinear {
public:
    explicit PacketListLinear(size_t blockSize = 256, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~PacketListLinear() { for (void* c : chunks_) std::free(c); }
    PacketListLinear(const PacketListLinear&) = delete;
    PacketListLinear& operator=(const PacketListLinear&) = delete;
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

// CursorSampler: bump allocator, reset per frame; never frees individual allocations.
class CursorSampler {
public:
    explicit CursorSampler(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CursorSampler() { std::free(base_); }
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

// SpanSinkShared: ring of formatted log records; oldest overwritten when full.
class SpanSinkShared {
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

// BatchHeapSparse: fixed-size block pool with an intrusive free list.
class BatchHeapSparse {
public:
    explicit BatchHeapSparse(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~BatchHeapSparse() { for (void* c : chunks_) std::free(c); }
    BatchHeapSparse(const BatchHeapSparse&) = delete;
    BatchHeapSparse& operator=(const BatchHeapSparse&) = delete;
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

// RegionQueue: bump allocator, reset per frame; never frees individual allocations.
class RegionQueue {
public:
    explicit RegionQueue(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionQueue() { std::free(base_); }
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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x3EB20DB8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x61DF2B0Du; k = (k << 14) | (k >> 18); k *= 0xA14B567Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEBA78399u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x61DF2B0Du; t = (t << 14) | (t >> 18); t *= 0xA14B567Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryCursorEx: bump allocator, reset per frame; never frees individual allocations.
class EntryCursorEx {
public:
    explicit EntryCursorEx(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryCursorEx() { std::free(base_); }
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

inline uint32_t hashBucketMixShared(const void* data, size_t n, uint32_t seed = 0x659C4972u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE460E639u; k = (k << 14) | (k >> 18); k *= 0x1015F851u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDCEF7514u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE460E639u; t = (t << 14) | (t >> 18); t *= 0x1015F851u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputKind : uint16_t {
    Pending = 0,
    Locked = 4,
    Idle = 5,
    Resident = 3,
    Draining = 6,
    Kinematic = 7,
    Static = 12,
    Interpolated = 8,
    Trigger = 32,
    Visible = 9,
    Muted = 10,
    Resolved = 44,
    Dynamic = 48,
    Queued = 52,
    Lost = 28,
    Clean = 15,
    Open = 16,
    Corrected = 17,
    Sensor = 18,
    Ducked = 19,
    OneShot = 80,
    Ready = 42,
    Faded = 45,
    Acked = 92,
    Late = 24,
    Staged = 25,
    Reliable = 26,
    Predicted = 108,
    Culled = 56,
    Ordered = 29,
    Awake = 30,
    Occluded = 62,
    Authoritative = 64,
    Stalled = 33,
    Duplicate = 34,
    Unique = 140,
    Unreliable = 36,
    Active = 37,
    Closed = 76,
    Looping = 78
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Pending: return "Pending";
        case InputKind::Locked: return "Locked";
        case InputKind::Idle: return "Idle";
        case InputKind::Resident: return "Resident";
        case InputKind::Draining: return "Draining";
        case InputKind::Kinematic: return "Kinematic";
        case InputKind::Static: return "Static";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Visible: return "Visible";
        case InputKind::Muted: return "Muted";
        case InputKind::Resolved: return "Resolved";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Queued: return "Queued";
        case InputKind::Lost: return "Lost";
        case InputKind::Clean: return "Clean";
        case InputKind::Open: return "Open";
        case InputKind::Corrected: return "Corrected";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Ducked: return "Ducked";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Ready: return "Ready";
        case InputKind::Faded: return "Faded";
        case InputKind::Acked: return "Acked";
        case InputKind::Late: return "Late";
        case InputKind::Staged: return "Staged";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Predicted: return "Predicted";
        case InputKind::Culled: return "Culled";
        case InputKind::Ordered: return "Ordered";
        case InputKind::Awake: return "Awake";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Authoritative: return "Authoritative";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Duplicate: return "Duplicate";
        case InputKind::Unique: return "Unique";
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Active: return "Active";
        case InputKind::Closed: return "Closed";
        case InputKind::Looping: return "Looping";
    }
    return "?";
}

// AnchorTable: reflected CRC table for polynomial 0xA65017EF.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x8C11F264u, 0x5483CB17u, 0xD8923973u, 0xA907962Eu, 0x2516644Au,
    0xFD845D39u, 0x7195AF5Du, 0x1EAF0383u, 0x92BEF1E7u, 0x4A2CC894u, 0xC63D3AF0u,
    0xB7A895ADu, 0x3BB967C9u, 0xE32B5EBAu, 0x6F3AACDEu, 0x3D5E0706u, 0xB14FF562u,
    0x69DDCC11u, 0xE5CC3E75u, 0x94599128u, 0x1848634Cu, 0xC0DA5A3Fu, 0x4CCBA85Bu,
    0x23F10485u, 0xAFE0F6E1u, 0x7772CF92u, 0xFB633DF6u, 0x8AF692ABu, 0x06E760CFu,
    0xDE7559BCu, 0x5264ABD8u, 0x7ABC0E0Cu, 0xF6ADFC68u, 0x2E3FC51Bu, 0xA22E377Fu,
    0xD3BB9822u, 0x5FAA6A46u, 0x87385335u, 0x0B29A151u, 0x64130D8Fu, 0xE802FFEBu,
    0x3090C698u, 0xBC8134FCu, 0xCD149BA1u, 0x410569C5u, 0x999750B6u, 0x1586A2D2u,
    0x47E2090Au, 0xCBF3FB6Eu, 0x1361C21Du, 0x9F703079u, 0xEEE59F24u, 0x62F46D40u,
    0xBA665433u, 0x3677A657u, 0x594D0A89u, 0xD55CF8EDu, 0x0DCEC19Eu, 0x81DF33FAu,
    0xF04A9CA7u, 0x7C5B6EC3u, 0xA4C957B0u, 0x28D8A5D4u, 0xF5781C18u, 0x7969EE7Cu,
    0xA1FBD70Fu, 0x2DEA256Bu, 0x5C7F8A36u, 0xD06E7852u, 0x08FC4121u, 0x84EDB345u,
    0xEBD71F9Bu, 0x67C6EDFFu, 0xBF54D48Cu, 0x334526E8u, 0x42D089B5u, 0xCEC17BD1u,
    0x165342A2u, 0x9A42B0C6u, 0xC8261B1Eu, 0x4437E97Au, 0x9CA5D009u, 0x10B4226Du,
    0x61218D30u, 0xED307F54u, 0x35A24627u, 0xB9B3B443u, 0xD689189Du, 0x5A98EAF9u,
    0x820AD38Au, 0x0E1B21EEu, 0x7F8E8EB3u, 0xF39F7CD7u, 0x2B0D45A4u, 0xA71CB7C0u,
    0x8FC41214u, 0x03D5E070u, 0xDB47D903u, 0x57562B67u, 0x26C3843Au, 0xAAD2765Eu,
    0x72404F2Du, 0xFE51BD49u, 0x916B1197u, 0x1D7AE3F3u, 0xC5E8DA80u, 0x49F928E4u,
    0x386C87B9u, 0xB47D75DDu, 0x6CEF4CAEu, 0xE0FEBECAu, 0xB29A1512u, 0x3E8BE776u,
    0xE619DE05u, 0x6A082C61u, 0x1B9D833Cu, 0x978C7158u, 0x4F1E482Bu, 0xC30FBA4Fu,
    0xAC351691u, 0x2024E4F5u, 0xF8B6DD86u, 0x74A72FE2u, 0x053280BFu, 0x892372DBu,
    0x51B14BA8u, 0xDDA0B9CCu, 0xA65017EFu, 0x2A41E58Bu, 0xF2D3DCF8u, 0x7EC22E9Cu,
    0x0F5781C1u, 0x834673A5u, 0x5BD44AD6u, 0xD7C5B8B2u, 0xB8FF146Cu, 0x34EEE608u,
    0xEC7CDF7Bu, 0x606D2D1Fu, 0x11F88242u, 0x9DE97026u, 0x457B4955u, 0xC96ABB31u,
    0x9B0E10E9u, 0x171FE28Du, 0xCF8DDBFEu, 0x439C299Au, 0x320986C7u, 0xBE1874A3u,
    0x668A4DD0u, 0xEA9BBFB4u, 0x85A1136Au, 0x09B0E10Eu, 0xD122D87Du, 0x5D332A19u,
    0x2CA68544u, 0xA0B77720u, 0x78254E53u, 0xF434BC37u, 0xDCEC19E3u, 0x50FDEB87u,
    0x886FD2F4u, 0x047E2090u, 0x75EB8FCDu, 0xF9FA7DA9u, 0x216844DAu, 0xAD79B6BEu,
    0xC2431A60u, 0x4E52E804u, 0x96C0D177u, 0x1AD12313u, 0x6B448C4Eu, 0xE7557E2Au,
    0x3FC74759u, 0xB3D6B53Du, 0xE1B21EE5u, 0x6DA3EC81u, 0xB531D5F2u, 0x39202796u,
    0x48B588CBu, 0xC4A47AAFu, 0x1C3643DCu, 0x9027B1B8u, 0xFF1D1D66u, 0x730CEF02u,
    0xAB9ED671u, 0x278F2415u, 0x561A8B48u, 0xDA0B792Cu, 0x0299405Fu, 0x8E88B23Bu,
    0x53280BF7u, 0xDF39F993u, 0x07ABC0E0u, 0x8BBA3284u, 0xFA2F9DD9u, 0x763E6FBDu,
    0xAEAC56CEu, 0x22BDA4AAu, 0x4D870874u, 0xC196FA10u, 0x1904C363u, 0x95153107u,
    0xE4809E5Au, 0x68916C3Eu, 0xB003554Du, 0x3C12A729u, 0x6E760CF1u, 0xE267FE95u,
    0x3AF5C7E6u, 0xB6E43582u, 0xC7719ADFu, 0x4B6068BBu, 0x93F251C8u, 0x1FE3A3ACu,
    0x70D90F72u, 0xFCC8FD16u, 0x245AC465u, 0xA84B3601u, 0xD9DE995Cu, 0x55CF6B38u,
    0x8D5D524Bu, 0x014CA02Fu, 0x299405FBu, 0xA585F79Fu, 0x7D17CEECu, 0xF1063C88u,
    0x809393D5u, 0x0C8261B1u, 0xD41058C2u, 0x5801AAA6u, 0x373B0678u, 0xBB2AF41Cu,
    0x63B8CD6Fu, 0xEFA93F0Bu, 0x9E3C9056u, 0x122D6232u, 0xCABF5B41u, 0x46AEA925u,
    0x14CA02FDu, 0x98DBF099u, 0x4049C9EAu, 0xCC583B8Eu, 0xBDCD94D3u, 0x31DC66B7u,
    0xE94E5FC4u, 0x655FADA0u, 0x0A65017Eu, 0x8674F31Au, 0x5EE6CA69u, 0xD2F7380Du,
    0xA3629750u, 0x2F736534u, 0xF7E15C47u, 0x7BF0AE23u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkPool: bump allocator, reset per frame; never frees individual allocations.
class ChunkPool {
public:
    explicit ChunkPool(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkPool() { std::free(base_); }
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

// PixelSamplerShared: fixed-size block pool with an intrusive free list.
class PixelSamplerShared {
public:
    explicit PixelSamplerShared(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelSamplerShared() { for (void* c : chunks_) std::free(c); }
    PixelSamplerShared(const PixelSamplerShared&) = delete;
    PixelSamplerShared& operator=(const PixelSamplerShared&) = delete;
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

} // namespace ath::core
