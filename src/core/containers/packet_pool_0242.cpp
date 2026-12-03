// src/core/containers/packet_pool_0242.cpp
// ath engine 41.30-beta -- core/containers
#include <algorithm>
#include <cstring>
#include <string>
#include <condition_variable>
#include <mutex>
#include <new>
#include <thread>
#include "ath/core/contact_filter_0c54.h"

namespace ath::core {

static constexpr const char* kBuild_0242 = "41.30-beta";

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// SlotTableLinear: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SlotTableLinear {
public:
    explicit SlotTableLinear(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3852303694569442869ull) >> 35) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// ContactStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ContactStore {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorCache: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorCache {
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

// InputStreamDense: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class InputStreamDense {
public:
    explicit InputStreamDense(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5499709464423674443ull) >> 24) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// TicketTableMt: reflected CRC table for polynomial 0xAA4C13C1.
static const uint32_t kTicketTableMt[256] = {
    0x00000000u, 0x66F786A2u, 0xCDEF0D44u, 0xAB188BE6u, 0xCF463D0Bu, 0xA9B1BBA9u,
    0x02A9304Fu, 0x645EB6EDu, 0xCA145D95u, 0xACE3DB37u, 0x07FB50D1u, 0x610CD673u,
    0x0552609Eu, 0x63A5E63Cu, 0xC8BD6DDAu, 0xAE4AEB78u, 0xC0B09CA9u, 0xA6471A0Bu,
    0x0D5F91EDu, 0x6BA8174Fu, 0x0FF6A1A2u, 0x69012700u, 0xC219ACE6u, 0xA4EE2A44u,
    0x0AA4C13Cu, 0x6C53479Eu, 0xC74BCC78u, 0xA1BC4ADAu, 0xC5E2FC37u, 0xA3157A95u,
    0x080DF173u, 0x6EFA77D1u, 0xD5F91ED1u, 0xB30E9873u, 0x18161395u, 0x7EE19537u,
    0x1ABF23DAu, 0x7C48A578u, 0xD7502E9Eu, 0xB1A7A83Cu, 0x1FED4344u, 0x791AC5E6u,
    0xD2024E00u, 0xB4F5C8A2u, 0xD0AB7E4Fu, 0xB65CF8EDu, 0x1D44730Bu, 0x7BB3F5A9u,
    0x15498278u, 0x73BE04DAu, 0xD8A68F3Cu, 0xBE51099Eu, 0xDA0FBF73u, 0xBCF839D1u,
    0x17E0B237u, 0x71173495u, 0xDF5DDFEDu, 0xB9AA594Fu, 0x12B2D2A9u, 0x7445540Bu,
    0x101BE2E6u, 0x76EC6444u, 0xDDF4EFA2u, 0xBB036900u, 0xFF6A1A21u, 0x999D9C83u,
    0x32851765u, 0x547291C7u, 0x302C272Au, 0x56DBA188u, 0xFDC32A6Eu, 0x9B34ACCCu,
    0x357E47B4u, 0x5389C116u, 0xF8914AF0u, 0x9E66CC52u, 0xFA387ABFu, 0x9CCFFC1Du,
    0x37D777FBu, 0x5120F159u, 0x3FDA8688u, 0x592D002Au, 0xF2358BCCu, 0x94C20D6Eu,
    0xF09CBB83u, 0x966B3D21u, 0x3D73B6C7u, 0x5B843065u, 0xF5CEDB1Du, 0x93395DBFu,
    0x3821D659u, 0x5ED650FBu, 0x3A88E616u, 0x5C7F60B4u, 0xF767EB52u, 0x91906DF0u,
    0x2A9304F0u, 0x4C648252u, 0xE77C09B4u, 0x818B8F16u, 0xE5D539FBu, 0x8322BF59u,
    0x283A34BFu, 0x4ECDB21Du, 0xE0875965u, 0x8670DFC7u, 0x2D685421u, 0x4B9FD283u,
    0x2FC1646Eu, 0x4936E2CCu, 0xE22E692Au, 0x84D9EF88u, 0xEA239859u, 0x8CD41EFBu,
    0x27CC951Du, 0x413B13BFu, 0x2565A552u, 0x439223F0u, 0xE88AA816u, 0x8E7D2EB4u,
    0x2037C5CCu, 0x46C0436Eu, 0xEDD8C888u, 0x8B2F4E2Au, 0xEF71F8C7u, 0x89867E65u,
    0x229EF583u, 0x44697321u, 0xAA4C13C1u, 0xCCBB9563u, 0x67A31E85u, 0x01549827u,
    0x650A2ECAu, 0x03FDA868u, 0xA8E5238Eu, 0xCE12A52Cu, 0x60584E54u, 0x06AFC8F6u,
    0xADB74310u, 0xCB40C5B2u, 0xAF1E735Fu, 0xC9E9F5FDu, 0x62F17E1Bu, 0x0406F8B9u,
    0x6AFC8F68u, 0x0C0B09CAu, 0xA713822Cu, 0xC1E4048Eu, 0xA5BAB263u, 0xC34D34C1u,
    0x6855BF27u, 0x0EA23985u, 0xA0E8D2FDu, 0xC61F545Fu, 0x6D07DFB9u, 0x0BF0591Bu,
    0x6FAEEFF6u, 0x09596954u, 0xA241E2B2u, 0xC4B66410u, 0x7FB50D10u, 0x19428BB2u,
    0xB25A0054u, 0xD4AD86F6u, 0xB0F3301Bu, 0xD604B6B9u, 0x7D1C3D5Fu, 0x1BEBBBFDu,
    0xB5A15085u, 0xD356D627u, 0x784E5DC1u, 0x1EB9DB63u, 0x7AE76D8Eu, 0x1C10EB2Cu,
    0xB70860CAu, 0xD1FFE668u, 0xBF0591B9u, 0xD9F2171Bu, 0x72EA9CFDu, 0x141D1A5Fu,
    0x7043ACB2u, 0x16B42A10u, 0xBDACA1F6u, 0xDB5B2754u, 0x7511CC2Cu, 0x13E64A8Eu,
    0xB8FEC168u, 0xDE0947CAu, 0xBA57F127u, 0xDCA07785u, 0x77B8FC63u, 0x114F7AC1u,
    0x552609E0u, 0x33D18F42u, 0x98C904A4u, 0xFE3E8206u, 0x9A6034EBu, 0xFC97B249u,
    0x578F39AFu, 0x3178BF0Du, 0x9F325475u, 0xF9C5D2D7u, 0x52DD5931u, 0x342ADF93u,
    0x5074697Eu, 0x3683EFDCu, 0x9D9B643Au, 0xFB6CE298u, 0x95969549u, 0xF36113EBu,
    0x5879980Du, 0x3E8E1EAFu, 0x5AD0A842u, 0x3C272EE0u, 0x973FA506u, 0xF1C823A4u,
    0x5F82C8DCu, 0x39754E7Eu, 0x926DC598u, 0xF49A433Au, 0x90C4F5D7u, 0xF6337375u,
    0x5D2BF893u, 0x3BDC7E31u, 0x80DF1731u, 0xE6289193u, 0x4D301A75u, 0x2BC79CD7u,
    0x4F992A3Au, 0x296EAC98u, 0x8276277Eu, 0xE481A1DCu, 0x4ACB4AA4u, 0x2C3CCC06u,
    0x872447E0u, 0xE1D3C142u, 0x858D77AFu, 0xE37AF10Du, 0x48627AEBu, 0x2E95FC49u,
    0x406F8B98u, 0x26980D3Au, 0x8D8086DCu, 0xEB77007Eu, 0x8F29B693u, 0xE9DE3031u,
    0x42C6BBD7u, 0x24313D75u, 0x8A7BD60Du, 0xEC8C50AFu, 0x4794DB49u, 0x21635DEBu,
    0x453DEB06u, 0x23CA6DA4u, 0x88D2E642u, 0xEE2560E0u,
};
inline uint32_t crcTicketTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceGridOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FenceGridOrdered {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketSamplerFast: fixed-size block pool with an intrusive free list.
class TicketSamplerFast {
public:
    explicit TicketSamplerFast(size_t blockSize = 256, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TicketSamplerFast() { for (void* c : chunks_) std::free(c); }
    TicketSamplerFast(const TicketSamplerFast&) = delete;
    TicketSamplerFast& operator=(const TicketSamplerFast&) = delete;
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

// TokenSchedulerLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TokenSchedulerLocal {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TilePool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TilePool {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceRing: fixed-size block pool with an intrusive free list.
class VoiceRing {
public:
    explicit VoiceRing(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceRing() { for (void* c : chunks_) std::free(c); }
    VoiceRing(const VoiceRing&) = delete;
    VoiceRing& operator=(const VoiceRing&) = delete;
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

// ChunkPoolPacked: fixed-size block pool with an intrusive free list.
class ChunkPoolPacked {
public:
    explicit ChunkPoolPacked(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkPoolPacked() { for (void* c : chunks_) std::free(c); }
    ChunkPoolPacked(const ChunkPoolPacked&) = delete;
    ChunkPoolPacked& operator=(const ChunkPoolPacked&) = delete;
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

// ChunkBuffer: fixed-size block pool with an intrusive free list.
class ChunkBuffer {
public:
    explicit ChunkBuffer(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkBuffer() { for (void* c : chunks_) std::free(c); }
    ChunkBuffer(const ChunkBuffer&) = delete;
    ChunkBuffer& operator=(const ChunkBuffer&) = delete;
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

// SpanTable: reflected CRC table for polynomial 0xA26B0813.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x6409EDBEu, 0xC813DB7Cu, 0xAC1A36C2u, 0xD4F1A6DFu, 0xB0F84B61u,
    0x1CE27DA3u, 0x78EB901Du, 0xED355D99u, 0x893CB027u, 0x252686E5u, 0x412F6B5Bu,
    0x39C4FB46u, 0x5DCD16F8u, 0xF1D7203Au, 0x95DECD84u, 0x9EBCAB15u, 0xFAB546ABu,
    0x56AF7069u, 0x32A69DD7u, 0x4A4D0DCAu, 0x2E44E074u, 0x825ED6B6u, 0xE6573B08u,
    0x7389F68Cu, 0x17801B32u, 0xBB9A2DF0u, 0xDF93C04Eu, 0xA7785053u, 0xC371BDEDu,
    0x6F6B8B2Fu, 0x0B626691u, 0x79AF460Du, 0x1DA6ABB3u, 0xB1BC9D71u, 0xD5B570CFu,
    0xAD5EE0D2u, 0xC9570D6Cu, 0x654D3BAEu, 0x0144D610u, 0x949A1B94u, 0xF093F62Au,
    0x5C89C0E8u, 0x38802D56u, 0x406BBD4Bu, 0x246250F5u, 0x88786637u, 0xEC718B89u,
    0xE713ED18u, 0x831A00A6u, 0x2F003664u, 0x4B09DBDAu, 0x33E24BC7u, 0x57EBA679u,
    0xFBF190BBu, 0x9FF87D05u, 0x0A26B081u, 0x6E2F5D3Fu, 0xC2356BFDu, 0xA63C8643u,
    0xDED7165Eu, 0xBADEFBE0u, 0x16C4CD22u, 0x72CD209Cu, 0xF35E8C1Au, 0x975761A4u,
    0x3B4D5766u, 0x5F44BAD8u, 0x27AF2AC5u, 0x43A6C77Bu, 0xEFBCF1B9u, 0x8BB51C07u,
    0x1E6BD183u, 0x7A623C3Du, 0xD6780AFFu, 0xB271E741u, 0xCA9A775Cu, 0xAE939AE2u,
    0x0289AC20u, 0x6680419Eu, 0x6DE2270Fu, 0x09EBCAB1u, 0xA5F1FC73u, 0xC1F811CDu,
    0xB91381D0u, 0xDD1A6C6Eu, 0x71005AACu, 0x1509B712u, 0x80D77A96u, 0xE4DE9728u,
    0x48C4A1EAu, 0x2CCD4C54u, 0x5426DC49u, 0x302F31F7u, 0x9C350735u, 0xF83CEA8Bu,
    0x8AF1CA17u, 0xEEF827A9u, 0x42E2116Bu, 0x26EBFCD5u, 0x5E006CC8u, 0x3A098176u,
    0x9613B7B4u, 0xF21A5A0Au, 0x67C4978Eu, 0x03CD7A30u, 0xAFD74CF2u, 0xCBDEA14Cu,
    0xB3353151u, 0xD73CDCEFu, 0x7B26EA2Du, 0x1F2F0793u, 0x144D6102u, 0x70448CBCu,
    0xDC5EBA7Eu, 0xB85757C0u, 0xC0BCC7DDu, 0xA4B52A63u, 0x08AF1CA1u, 0x6CA6F11Fu,
    0xF9783C9Bu, 0x9D71D125u, 0x316BE7E7u, 0x55620A59u, 0x2D899A44u, 0x498077FAu,
    0xE59A4138u, 0x8193AC86u, 0xA26B0813u, 0xC662E5ADu, 0x6A78D36Fu, 0x0E713ED1u,
    0x769AAECCu, 0x12934372u, 0xBE8975B0u, 0xDA80980Eu, 0x4F5E558Au, 0x2B57B834u,
    0x874D8EF6u, 0xE3446348u, 0x9BAFF355u, 0xFFA61EEBu, 0x53BC2829u, 0x37B5C597u,
    0x3CD7A306u, 0x58DE4EB8u, 0xF4C4787Au, 0x90CD95C4u, 0xE82605D9u, 0x8C2FE867u,
    0x2035DEA5u, 0x443C331Bu, 0xD1E2FE9Fu, 0xB5EB1321u, 0x19F125E3u, 0x7DF8C85Du,
    0x05135840u, 0x611AB5FEu, 0xCD00833Cu, 0xA9096E82u, 0xDBC44E1Eu, 0xBFCDA3A0u,
    0x13D79562u, 0x77DE78DCu, 0x0F35E8C1u, 0x6B3C057Fu, 0xC72633BDu, 0xA32FDE03u,
    0x36F11387u, 0x52F8FE39u, 0xFEE2C8FBu, 0x9AEB2545u, 0xE200B558u, 0x860958E6u,
    0x2A136E24u, 0x4E1A839Au, 0x4578E50Bu, 0x217108B5u, 0x8D6B3E77u, 0xE962D3C9u,
    0x918943D4u, 0xF580AE6Au, 0x599A98A8u, 0x3D937516u, 0xA84DB892u, 0xCC44552Cu,
    0x605E63EEu, 0x04578E50u, 0x7CBC1E4Du, 0x18B5F3F3u, 0xB4AFC531u, 0xD0A6288Fu,
    0x51358409u, 0x353C69B7u, 0x99265F75u, 0xFD2FB2CBu, 0x85C422D6u, 0xE1CDCF68u,
    0x4DD7F9AAu, 0x29DE1414u, 0xBC00D990u, 0xD809342Eu, 0x741302ECu, 0x101AEF52u,
    0x68F17F4Fu, 0x0CF892F1u, 0xA0E2A433u, 0xC4EB498Du, 0xCF892F1Cu, 0xAB80C2A2u,
    0x079AF460u, 0x639319DEu, 0x1B7889C3u, 0x7F71647Du, 0xD36B52BFu, 0xB762BF01u,
    0x22BC7285u, 0x46B59F3Bu, 0xEAAFA9F9u, 0x8EA64447u, 0xF64DD45Au, 0x924439E4u,
    0x3E5E0F26u, 0x5A57E298u, 0x289AC204u, 0x4C932FBAu, 0xE0891978u, 0x8480F4C6u,
    0xFC6B64DBu, 0x98628965u, 0x3478BFA7u, 0x50715219u, 0xC5AF9F9Du, 0xA1A67223u,
    0x0DBC44E1u, 0x69B5A95Fu, 0x115E3942u, 0x7557D4FCu, 0xD94DE23Eu, 0xBD440F80u,
    0xB6266911u, 0xD22F84AFu, 0x7E35B26Du, 0x1A3C5FD3u, 0x62D7CFCEu, 0x06DE2270u,
    0xAAC414B2u, 0xCECDF90Cu, 0x5B133488u, 0x3F1AD936u, 0x9300EFF4u, 0xF709024Au,
    0x8FE29257u, 0xEBEB7FE9u, 0x47F1492Bu, 0x23F8A495u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashCursorMixStable(const void* data, size_t n, uint32_t seed = 0x2940F7E5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF306A579u; k = (k << 13) | (k >> 19); k *= 0x34D7DDFBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB19934AAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF306A579u; t = (t << 13) | (t >> 19); t *= 0x34D7DDFBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
