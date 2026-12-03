// include/ath/core/frame_window_0210.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <string>
#include <new>
#include <functional>
#include <vector>
#include <cstring>
#include <array>
#include <condition_variable>
#include "ath/core/packet_heap_0853.h"

namespace ath::core {

static constexpr const char* kBuild_0210 = "41.30-beta";

// SpanMixer: fixed-size block pool with an intrusive free list.
class SpanMixer {
public:
    explicit SpanMixer(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanMixer() { for (void* c : chunks_) std::free(c); }
    SpanMixer(const SpanMixer&) = delete;
    SpanMixer& operator=(const SpanMixer&) = delete;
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

// HandleRegistryOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class HandleRegistryOrdered {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphTable: reflected CRC table for polynomial 0x75780BFB.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x54F29C7Fu, 0x43152F09u, 0x17E7B376u, 0x6CDA49E5u, 0x3828D59Au,
    0x2FCF66ECu, 0x7B3DFA93u, 0x3344843Du, 0x67B61842u, 0x7051AB34u, 0x24A3374Bu,
    0x5F9ECDD8u, 0x0B6C51A7u, 0x1C8BE2D1u, 0x48797EAEu, 0x6689087Au, 0x327B9405u,
    0x259C2773u, 0x716EBB0Cu, 0x0A53419Fu, 0x5EA1DDE0u, 0x49466E96u, 0x1DB4F2E9u,
    0x55CD8C47u, 0x013F1038u, 0x16D8A34Eu, 0x422A3F31u, 0x3917C5A2u, 0x6DE559DDu,
    0x7A02EAABu, 0x2EF076D4u, 0x27E20703u, 0x73109B7Cu, 0x64F7280Au, 0x3005B475u,
    0x4B384EE6u, 0x1FCAD299u, 0x082D61EFu, 0x5CDFFD90u, 0x14A6833Eu, 0x40541F41u,
    0x57B3AC37u, 0x03413048u, 0x787CCADBu, 0x2C8E56A4u, 0x3B69E5D2u, 0x6F9B79ADu,
    0x416B0F79u, 0x15999306u, 0x027E2070u, 0x568CBC0Fu, 0x2DB1469Cu, 0x7943DAE3u,
    0x6EA46995u, 0x3A56F5EAu, 0x722F8B44u, 0x26DD173Bu, 0x313AA44Du, 0x65C83832u,
    0x1EF5C2A1u, 0x4A075EDEu, 0x5DE0EDA8u, 0x091271D7u, 0x4FC40E06u, 0x1B369279u,
    0x0CD1210Fu, 0x5823BD70u, 0x231E47E3u, 0x77ECDB9Cu, 0x600B68EAu, 0x34F9F495u,
    0x7C808A3Bu, 0x28721644u, 0x3F95A532u, 0x6B67394Du, 0x105AC3DEu, 0x44A85FA1u,
    0x534FECD7u, 0x07BD70A8u, 0x294D067Cu, 0x7DBF9A03u, 0x6A582975u, 0x3EAAB50Au,
    0x45974F99u, 0x1165D3E6u, 0x06826090u, 0x5270FCEFu, 0x1A098241u, 0x4EFB1E3Eu,
    0x591CAD48u, 0x0DEE3137u, 0x76D3CBA4u, 0x222157DBu, 0x35C6E4ADu, 0x613478D2u,
    0x68260905u, 0x3CD4957Au, 0x2B33260Cu, 0x7FC1BA73u, 0x04FC40E0u, 0x500EDC9Fu,
    0x47E96FE9u, 0x131BF396u, 0x5B628D38u, 0x0F901147u, 0x1877A231u, 0x4C853E4Eu,
    0x37B8C4DDu, 0x634A58A2u, 0x74ADEBD4u, 0x205F77ABu, 0x0EAF017Fu, 0x5A5D9D00u,
    0x4DBA2E76u, 0x1948B209u, 0x6275489Au, 0x3687D4E5u, 0x21606793u, 0x7592FBECu,
    0x3DEB8542u, 0x6919193Du, 0x7EFEAA4Bu, 0x2A0C3634u, 0x5131CCA7u, 0x05C350D8u,
    0x1224E3AEu, 0x46D67FD1u, 0x75780BFBu, 0x218A9784u, 0x366D24F2u, 0x629FB88Du,
    0x19A2421Eu, 0x4D50DE61u, 0x5AB76D17u, 0x0E45F168u, 0x463C8FC6u, 0x12CE13B9u,
    0x0529A0CFu, 0x51DB3CB0u, 0x2AE6C623u, 0x7E145A5Cu, 0x69F3E92Au, 0x3D017555u,
    0x13F10381u, 0x47039FFEu, 0x50E42C88u, 0x0416B0F7u, 0x7F2B4A64u, 0x2BD9D61Bu,
    0x3C3E656Du, 0x68CCF912u, 0x20B587BCu, 0x74471BC3u, 0x63A0A8B5u, 0x375234CAu,
    0x4C6FCE59u, 0x189D5226u, 0x0F7AE150u, 0x5B887D2Fu, 0x529A0CF8u, 0x06689087u,
    0x118F23F1u, 0x457DBF8Eu, 0x3E40451Du, 0x6AB2D962u, 0x7D556A14u, 0x29A7F66Bu,
    0x61DE88C5u, 0x352C14BAu, 0x22CBA7CCu, 0x76393BB3u, 0x0D04C120u, 0x59F65D5Fu,
    0x4E11EE29u, 0x1AE37256u, 0x34130482u, 0x60E198FDu, 0x77062B8Bu, 0x23F4B7F4u,
    0x58C94D67u, 0x0C3BD118u, 0x1BDC626Eu, 0x4F2EFE11u, 0x075780BFu, 0x53A51CC0u,
    0x4442AFB6u, 0x10B033C9u, 0x6B8DC95Au, 0x3F7F5525u, 0x2898E653u, 0x7C6A7A2Cu,
    0x3ABC05FDu, 0x6E4E9982u, 0x79A92AF4u, 0x2D5BB68Bu, 0x56664C18u, 0x0294D067u,
    0x15736311u, 0x4181FF6Eu, 0x09F881C0u, 0x5D0A1DBFu, 0x4AEDAEC9u, 0x1E1F32B6u,
    0x6522C825u, 0x31D0545Au, 0x2637E72Cu, 0x72C57B53u, 0x5C350D87u, 0x08C791F8u,
    0x1F20228Eu, 0x4BD2BEF1u, 0x30EF4462u, 0x641DD81Du, 0x73FA6B6Bu, 0x2708F714u,
    0x6F7189BAu, 0x3B8315C5u, 0x2C64A6B3u, 0x78963ACCu, 0x03ABC05Fu, 0x57595C20u,
    0x40BEEF56u, 0x144C7329u, 0x1D5E02FEu, 0x49AC9E81u, 0x5E4B2DF7u, 0x0AB9B188u,
    0x71844B1Bu, 0x2576D764u, 0x32916412u, 0x6663F86Du, 0x2E1A86C3u, 0x7AE81ABCu,
    0x6D0FA9CAu, 0x39FD35B5u, 0x42C0CF26u, 0x16325359u, 0x01D5E02Fu, 0x55277C50u,
    0x7BD70A84u, 0x2F2596FBu, 0x38C2258Du, 0x6C30B9F2u, 0x170D4361u, 0x43FFDF1Eu,
    0x54186C68u, 0x00EAF017u, 0x48938EB9u, 0x1C6112C6u, 0x0B86A1B0u, 0x5F743DCFu,
    0x2449C75Cu, 0x70BB5B23u, 0x675CE855u, 0x33AE742Au,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameArenaLocal: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class FrameArenaLocal {
public:
    explicit FrameArenaLocal(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4556705659738129863ull) >> 35) & mask_; }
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

// TileReaderFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileReaderFast {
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
