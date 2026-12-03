// src/core/containers/shard_writer_0614.h
// ath engine 41.30-beta -- core/containers
#pragma once
#include <functional>
#include <cstddef>
#include <string>
#include <array>
#include <mutex>
#include <cmath>
#include <atomic>
#include <cstring>
#include <memory>
#include "ath/ui/token_tracker_0d77.h"

namespace ath::core {

static constexpr const char* kBuild_0614 = "41.30-beta";

// CellScheduler: fixed-size block pool with an intrusive free list.
class CellScheduler {
public:
    explicit CellScheduler(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~CellScheduler() { for (void* c : chunks_) std::free(c); }
    CellScheduler(const CellScheduler&) = delete;
    CellScheduler& operator=(const CellScheduler&) = delete;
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

// GlyphListEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class GlyphListEx {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTableDense: reflected CRC table for polynomial 0x5105C239.
static const uint32_t kSpanTableDense[256] = {
    0x00000000u, 0x2EFC8FA2u, 0x5DF91F44u, 0x730590E6u, 0x19F9BAFBu, 0x37053559u,
    0x4400A5BFu, 0x6AFC2A1Du, 0x33F375F6u, 0x1D0FFA54u, 0x6E0A6AB2u, 0x40F6E510u,
    0x2A0ACF0Du, 0x04F640AFu, 0x77F3D049u, 0x590F5FEBu, 0x67E6EBECu, 0x491A644Eu,
    0x3A1FF4A8u, 0x14E37B0Au, 0x7E1F5117u, 0x50E3DEB5u, 0x23E64E53u, 0x0D1AC1F1u,
    0x54159E1Au, 0x7AE911B8u, 0x09EC815Eu, 0x27100EFCu, 0x4DEC24E1u, 0x6310AB43u,
    0x10153BA5u, 0x3EE9B407u, 0x6DC653ABu, 0x433ADC09u, 0x303F4CEFu, 0x1EC3C34Du,
    0x743FE950u, 0x5AC366F2u, 0x29C6F614u, 0x073A79B6u, 0x5E35265Du, 0x70C9A9FFu,
    0x03CC3919u, 0x2D30B6BBu, 0x47CC9CA6u, 0x69301304u, 0x1A3583E2u, 0x34C90C40u,
    0x0A20B847u, 0x24DC37E5u, 0x57D9A703u, 0x792528A1u, 0x13D902BCu, 0x3D258D1Eu,
    0x4E201DF8u, 0x60DC925Au, 0x39D3CDB1u, 0x172F4213u, 0x642AD2F5u, 0x4AD65D57u,
    0x202A774Au, 0x0ED6F8E8u, 0x7DD3680Eu, 0x532FE7ACu, 0x79872325u, 0x577BAC87u,
    0x247E3C61u, 0x0A82B3C3u, 0x607E99DEu, 0x4E82167Cu, 0x3D87869Au, 0x137B0938u,
    0x4A7456D3u, 0x6488D971u, 0x178D4997u, 0x3971C635u, 0x538DEC28u, 0x7D71638Au,
    0x0E74F36Cu, 0x20887CCEu, 0x1E61C8C9u, 0x309D476Bu, 0x4398D78Du, 0x6D64582Fu,
    0x07987232u, 0x2964FD90u, 0x5A616D76u, 0x749DE2D4u, 0x2D92BD3Fu, 0x036E329Du,
    0x706BA27Bu, 0x5E972DD9u, 0x346B07C4u, 0x1A978866u, 0x69921880u, 0x476E9722u,
    0x1441708Eu, 0x3ABDFF2Cu, 0x49B86FCAu, 0x6744E068u, 0x0DB8CA75u, 0x234445D7u,
    0x5041D531u, 0x7EBD5A93u, 0x27B20578u, 0x094E8ADAu, 0x7A4B1A3Cu, 0x54B7959Eu,
    0x3E4BBF83u, 0x10B73021u, 0x63B2A0C7u, 0x4D4E2F65u, 0x73A79B62u, 0x5D5B14C0u,
    0x2E5E8426u, 0x00A20B84u, 0x6A5E2199u, 0x44A2AE3Bu, 0x37A73EDDu, 0x195BB17Fu,
    0x4054EE94u, 0x6EA86136u, 0x1DADF1D0u, 0x33517E72u, 0x59AD546Fu, 0x7751DBCDu,
    0x04544B2Bu, 0x2AA8C489u, 0x5105C239u, 0x7FF94D9Bu, 0x0CFCDD7Du, 0x220052DFu,
    0x48FC78C2u, 0x6600F760u, 0x15056786u, 0x3BF9E824u, 0x62F6B7CFu, 0x4C0A386Du,
    0x3F0FA88Bu, 0x11F32729u, 0x7B0F0D34u, 0x55F38296u, 0x26F61270u, 0x080A9DD2u,
    0x36E329D5u, 0x181FA677u, 0x6B1A3691u, 0x45E6B933u, 0x2F1A932Eu, 0x01E61C8Cu,
    0x72E38C6Au, 0x5C1F03C8u, 0x05105C23u, 0x2BECD381u, 0x58E94367u, 0x7615CCC5u,
    0x1CE9E6D8u, 0x3215697Au, 0x4110F99Cu, 0x6FEC763Eu, 0x3CC39192u, 0x123F1E30u,
    0x613A8ED6u, 0x4FC60174u, 0x253A2B69u, 0x0BC6A4CBu, 0x78C3342Du, 0x563FBB8Fu,
    0x0F30E464u, 0x21CC6BC6u, 0x52C9FB20u, 0x7C357482u, 0x16C95E9Fu, 0x3835D13Du,
    0x4B3041DBu, 0x65CCCE79u, 0x5B257A7Eu, 0x75D9F5DCu, 0x06DC653Au, 0x2820EA98u,
    0x42DCC085u, 0x6C204F27u, 0x1F25DFC1u, 0x31D95063u, 0x68D60F88u, 0x462A802Au,
    0x352F10CCu, 0x1BD39F6Eu, 0x712FB573u, 0x5FD33AD1u, 0x2CD6AA37u, 0x022A2595u,
    0x2882E11Cu, 0x067E6EBEu, 0x757BFE58u, 0x5B8771FAu, 0x317B5BE7u, 0x1F87D445u,
    0x6C8244A3u, 0x427ECB01u, 0x1B7194EAu, 0x358D1B48u, 0x46888BAEu, 0x6874040Cu,
    0x02882E11u, 0x2C74A1B3u, 0x5F713155u, 0x718DBEF7u, 0x4F640AF0u, 0x61988552u,
    0x129D15B4u, 0x3C619A16u, 0x569DB00Bu, 0x78613FA9u, 0x0B64AF4Fu, 0x259820EDu,
    0x7C977F06u, 0x526BF0A4u, 0x216E6042u, 0x0F92EFE0u, 0x656EC5FDu, 0x4B924A5Fu,
    0x3897DAB9u, 0x166B551Bu, 0x4544B2B7u, 0x6BB83D15u, 0x18BDADF3u, 0x36412251u,
    0x5CBD084Cu, 0x724187EEu, 0x01441708u, 0x2FB898AAu, 0x76B7C741u, 0x584B48E3u,
    0x2B4ED805u, 0x05B257A7u, 0x6F4E7DBAu, 0x41B2F218u, 0x32B762FEu, 0x1C4BED5Cu,
    0x22A2595Bu, 0x0C5ED6F9u, 0x7F5B461Fu, 0x51A7C9BDu, 0x3B5BE3A0u, 0x15A76C02u,
    0x66A2FCE4u, 0x485E7346u, 0x11512CADu, 0x3FADA30Fu, 0x4CA833E9u, 0x6254BC4Bu,
    0x08A89656u, 0x265419F4u, 0x55518912u, 0x7BAD06B0u,
};
inline uint32_t crcSpanTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorSchedulerOrdered: vector with 4 inline slots before it touches the heap.
template <typename T>
class CursorSchedulerOrdered {
public:
    CursorSchedulerOrdered() : data_(inline_()), size_(0), cap_(4) {}
    ~CursorSchedulerOrdered() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// PixelReader: fixed-size block pool with an intrusive free list.
class PixelReader {
public:
    explicit PixelReader(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelReader() { for (void* c : chunks_) std::free(c); }
    PixelReader(const PixelReader&) = delete;
    PixelReader& operator=(const PixelReader&) = delete;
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
    size_t blockSize() const noexcept { return blockSize_; }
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

// EntryRing: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class EntryRing {
public:
    explicit EntryRing(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2405326086648250447ull) >> 22) & mask_; }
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

// IslandSchedulerLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class IslandSchedulerLinear {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ShardMap {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorMapOrdered: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class AnchorMapOrdered {
public:
    explicit AnchorMapOrdered(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1605539865447972689ull) >> 28) & mask_; }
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

// ChunkCursor: vector with 4 inline slots before it touches the heap.
template <typename T>
class ChunkCursor {
public:
    ChunkCursor() : data_(inline_()), size_(0), cap_(4) {}
    ~ChunkCursor() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

enum class BatchModeSparse : uint16_t {
    Acked = 0,
    Muted = 4,
    Occluded = 8,
    Corrected = 3,
    Unique = 5,
    Trigger = 6,
    Looping = 7,
    Sleeping = 14,
    Ducked = 9,
    Stalled = 18,
    Pending = 10,
    Active = 11,
    Authoritative = 24,
    Visible = 52,
    Draining = 28,
    Static = 15,
    Kinematic = 64,
    Interpolated = 17,
    OneShot = 72,
    None = 19
};
inline const char* toString(BatchModeSparse v) {
    switch (v) {
        case BatchModeSparse::Acked: return "Acked";
        case BatchModeSparse::Muted: return "Muted";
        case BatchModeSparse::Occluded: return "Occluded";
        case BatchModeSparse::Corrected: return "Corrected";
        case BatchModeSparse::Unique: return "Unique";
        case BatchModeSparse::Trigger: return "Trigger";
        case BatchModeSparse::Looping: return "Looping";
        case BatchModeSparse::Sleeping: return "Sleeping";
        case BatchModeSparse::Ducked: return "Ducked";
        case BatchModeSparse::Stalled: return "Stalled";
        case BatchModeSparse::Pending: return "Pending";
        case BatchModeSparse::Active: return "Active";
        case BatchModeSparse::Authoritative: return "Authoritative";
        case BatchModeSparse::Visible: return "Visible";
        case BatchModeSparse::Draining: return "Draining";
        case BatchModeSparse::Static: return "Static";
        case BatchModeSparse::Kinematic: return "Kinematic";
        case BatchModeSparse::Interpolated: return "Interpolated";
        case BatchModeSparse::OneShot: return "OneShot";
        case BatchModeSparse::None: return "None";
    }
    return "?";
}

// ChannelWindowStable: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ChannelWindowStable {
public:
    explicit ChannelWindowStable(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6499206827262483953ull) >> 25) & mask_; }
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

// ShardResolver: fixed-size block pool with an intrusive free list.
class ShardResolver {
public:
    explicit ShardResolver(size_t blockSize = 256, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardResolver() { for (void* c : chunks_) std::free(c); }
    ShardResolver(const ShardResolver&) = delete;
    ShardResolver& operator=(const ShardResolver&) = delete;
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

// GlyphTableLocal: reflected CRC table for polynomial 0x63E3DEC9.
static const uint32_t kGlyphTableLocal[256] = {
    0x00000000u, 0x1C919C6Eu, 0x392338DCu, 0x25B2A4B2u, 0x724671B8u, 0x6ED7EDD6u,
    0x4B654964u, 0x57F4D50Au, 0x234B5EE3u, 0x3FDAC28Du, 0x1A68663Fu, 0x06F9FA51u,
    0x510D2F5Bu, 0x4D9CB335u, 0x682E1787u, 0x74BF8BE9u, 0x4696BDC6u, 0x5A0721A8u,
    0x7FB5851Au, 0x63241974u, 0x34D0CC7Eu, 0x28415010u, 0x0DF3F4A2u, 0x116268CCu,
    0x65DDE325u, 0x794C7F4Bu, 0x5CFEDBF9u, 0x406F4797u, 0x179B929Du, 0x0B0A0EF3u,
    0x2EB8AA41u, 0x3229362Fu, 0x4AEAC61Fu, 0x567B5A71u, 0x73C9FEC3u, 0x6F5862ADu,
    0x38ACB7A7u, 0x243D2BC9u, 0x018F8F7Bu, 0x1D1E1315u, 0x69A198FCu, 0x75300492u,
    0x5082A020u, 0x4C133C4Eu, 0x1BE7E944u, 0x0776752Au, 0x22C4D198u, 0x3E554DF6u,
    0x0C7C7BD9u, 0x10EDE7B7u, 0x355F4305u, 0x29CEDF6Bu, 0x7E3A0A61u, 0x62AB960Fu,
    0x471932BDu, 0x5B88AED3u, 0x2F37253Au, 0x33A6B954u, 0x16141DE6u, 0x0A858188u,
    0x5D715482u, 0x41E0C8ECu, 0x64526C5Eu, 0x78C3F030u, 0x521231ADu, 0x4E83ADC3u,
    0x6B310971u, 0x77A0951Fu, 0x20544015u, 0x3CC5DC7Bu, 0x197778C9u, 0x05E6E4A7u,
    0x71596F4Eu, 0x6DC8F320u, 0x487A5792u, 0x54EBCBFCu, 0x031F1EF6u, 0x1F8E8298u,
    0x3A3C262Au, 0x26ADBA44u, 0x14848C6Bu, 0x08151005u, 0x2DA7B4B7u, 0x313628D9u,
    0x66C2FDD3u, 0x7A5361BDu, 0x5FE1C50Fu, 0x43705961u, 0x37CFD288u, 0x2B5E4EE6u,
    0x0EECEA54u, 0x127D763Au, 0x4589A330u, 0x59183F5Eu, 0x7CAA9BECu, 0x603B0782u,
    0x18F8F7B2u, 0x04696BDCu, 0x21DBCF6Eu, 0x3D4A5300u, 0x6ABE860Au, 0x762F1A64u,
    0x539DBED6u, 0x4F0C22B8u, 0x3BB3A951u, 0x2722353Fu, 0x0290918Du, 0x1E010DE3u,
    0x49F5D8E9u, 0x55644487u, 0x70D6E035u, 0x6C477C5Bu, 0x5E6E4A74u, 0x42FFD61Au,
    0x674D72A8u, 0x7BDCEEC6u, 0x2C283BCCu, 0x30B9A7A2u, 0x150B0310u, 0x099A9F7Eu,
    0x7D251497u, 0x61B488F9u, 0x44062C4Bu, 0x5897B025u, 0x0F63652Fu, 0x13F2F941u,
    0x36405DF3u, 0x2AD1C19Du, 0x63E3DEC9u, 0x7F7242A7u, 0x5AC0E615u, 0x46517A7Bu,
    0x11A5AF71u, 0x0D34331Fu, 0x288697ADu, 0x34170BC3u, 0x40A8802Au, 0x5C391C44u,
    0x798BB8F6u, 0x651A2498u, 0x32EEF192u, 0x2E7F6DFCu, 0x0BCDC94Eu, 0x175C5520u,
    0x2575630Fu, 0x39E4FF61u, 0x1C565BD3u, 0x00C7C7BDu, 0x573312B7u, 0x4BA28ED9u,
    0x6E102A6Bu, 0x7281B605u, 0x063E3DECu, 0x1AAFA182u, 0x3F1D0530u, 0x238C995Eu,
    0x74784C54u, 0x68E9D03Au, 0x4D5B7488u, 0x51CAE8E6u, 0x290918D6u, 0x359884B8u,
    0x102A200Au, 0x0CBBBC64u, 0x5B4F696Eu, 0x47DEF500u, 0x626C51B2u, 0x7EFDCDDCu,
    0x0A424635u, 0x16D3DA5Bu, 0x33617EE9u, 0x2FF0E287u, 0x7804378Du, 0x6495ABE3u,
    0x41270F51u, 0x5DB6933Fu, 0x6F9FA510u, 0x730E397Eu, 0x56BC9DCCu, 0x4A2D01A2u,
    0x1DD9D4A8u, 0x014848C6u, 0x24FAEC74u, 0x386B701Au, 0x4CD4FBF3u, 0x5045679Du,
    0x75F7C32Fu, 0x69665F41u, 0x3E928A4Bu, 0x22031625u, 0x07B1B297u, 0x1B202EF9u,
    0x31F1EF64u, 0x2D60730Au, 0x08D2D7B8u, 0x14434BD6u, 0x43B79EDCu, 0x5F2602B2u,
    0x7A94A600u, 0x66053A6Eu, 0x12BAB187u, 0x0E2B2DE9u, 0x2B99895Bu, 0x37081535u,
    0x60FCC03Fu, 0x7C6D5C51u, 0x59DFF8E3u, 0x454E648Du, 0x776752A2u, 0x6BF6CECCu,
    0x4E446A7Eu, 0x52D5F610u, 0x0521231Au, 0x19B0BF74u, 0x3C021BC6u, 0x209387A8u,
    0x542C0C41u, 0x48BD902Fu, 0x6D0F349Du, 0x719EA8F3u, 0x266A7DF9u, 0x3AFBE197u,
    0x1F494525u, 0x03D8D94Bu, 0x7B1B297Bu, 0x678AB515u, 0x423811A7u, 0x5EA98DC9u,
    0x095D58C3u, 0x15CCC4ADu, 0x307E601Fu, 0x2CEFFC71u, 0x58507798u, 0x44C1EBF6u,
    0x61734F44u, 0x7DE2D32Au, 0x2A160620u, 0x36879A4Eu, 0x13353EFCu, 0x0FA4A292u,
    0x3D8D94BDu, 0x211C08D3u, 0x04AEAC61u, 0x183F300Fu, 0x4FCBE505u, 0x535A796Bu,
    0x76E8DDD9u, 0x6A7941B7u, 0x1EC6CA5Eu, 0x02575630u, 0x27E5F282u, 0x3B746EECu,
    0x6C80BBE6u, 0x70112788u, 0x55A3833Au, 0x49321F54u,
};
inline uint32_t crcGlyphTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenHeapLocal: vector with 16 inline slots before it touches the heap.
template <typename T>
class TokenHeapLocal {
public:
    TokenHeapLocal() : data_(inline_()), size_(0), cap_(16) {}
    ~TokenHeapLocal() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[16 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
