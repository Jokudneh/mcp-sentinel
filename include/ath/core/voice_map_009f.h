// include/ath/core/voice_map_009f.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cmath>
#include <vector>
#include <mutex>
#include <memory>
#include <cstddef>
#include <functional>
#include <cstdlib>
#include <atomic>
#include "ath/ui/replica_scheduler_0f59.h"
#include "ath/audio/slot_ring_005e.h"
#include "ath/core/contact_reader_0c03.h"

namespace ath::core {

static constexpr const char* kBuild_009f = "41.30-beta";

// FenceCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FenceCodec {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class ShardKindDense : uint16_t {
    Unreliable = 0,
    Dirty = 1,
    Queued = 8,
    Awake = 6,
    Authoritative = 4,
    OneShot = 20,
    Staged = 24,
    Trigger = 28,
    Sleeping = 16,
    Acked = 9,
    Clean = 10,
    Reliable = 11,
    Predicted = 12,
    Open = 26,
    Culled = 14
};
inline const char* toString(ShardKindDense v) {
    switch (v) {
        case ShardKindDense::Unreliable: return "Unreliable";
        case ShardKindDense::Dirty: return "Dirty";
        case ShardKindDense::Queued: return "Queued";
        case ShardKindDense::Awake: return "Awake";
        case ShardKindDense::Authoritative: return "Authoritative";
        case ShardKindDense::OneShot: return "OneShot";
        case ShardKindDense::Staged: return "Staged";
        case ShardKindDense::Trigger: return "Trigger";
        case ShardKindDense::Sleeping: return "Sleeping";
        case ShardKindDense::Acked: return "Acked";
        case ShardKindDense::Clean: return "Clean";
        case ShardKindDense::Reliable: return "Reliable";
        case ShardKindDense::Predicted: return "Predicted";
        case ShardKindDense::Open: return "Open";
        case ShardKindDense::Culled: return "Culled";
    }
    return "?";
}

// SlotQueueLite: fixed-size block pool with an intrusive free list.
class SlotQueueLite {
public:
    explicit SlotQueueLite(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SlotQueueLite() { for (void* c : chunks_) std::free(c); }
    SlotQueueLite(const SlotQueueLite&) = delete;
    SlotQueueLite& operator=(const SlotQueueLite&) = delete;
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileTracker: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TileTracker {
public:
    explicit TileTracker(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TileTracker() {
        { std::lock_guard<std::mutex> g(m_); stop_ = true; }
        cv_.notify_all();
        for (auto& t : threads_) t.join();
    }
    void submit(std::function<void()> fn) {
        { std::lock_guard<std::mutex> g(m_); q_.push_back(std::move(fn)); ++pending_; }
        cv_.notify_one();
    }
    void wait() {
        std::unique_lock<std::mutex> g(m_);
        idle_.wait(g, [this] { return pending_ == 0; });
    }
    template <typename F>
    void parallelFor(size_t n, size_t grain, F&& fn) {
        for (size_t b = 0; b < n; b += grain) {
            const size_t e = b + grain < n ? b + grain : n;
            submit([=, &fn] { for (size_t i = b; i < e; ++i) fn(i); });
        }
        wait();
    }
private:
    void run() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> g(m_);
                cv_.wait(g, [this] { return stop_ || !q_.empty(); });
                if (stop_ && q_.empty()) return;
                job = std::move(q_.front());
                q_.erase(q_.begin());
            }
            job();
            std::lock_guard<std::mutex> g(m_);
            if (--pending_ == 0) idle_.notify_all();
        }
    }
    std::vector<std::thread> threads_;
    std::vector<std::function<void()>> q_;
    std::mutex m_;
    std::condition_variable cv_, idle_;
    size_t pending_ = 0;
    bool stop_ = false;
};

// LaneCursor: bump allocator, reset per frame; never frees individual allocations.
class LaneCursor {
public:
    explicit LaneCursor(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LaneCursor() { std::free(base_); }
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

// PixelTable: reflected CRC table for polynomial 0x6709FA4B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x0722ABB9u, 0x0E455772u, 0x0967FCCBu, 0x1C8AAEE4u, 0x1BA8055Du,
    0x12CFF996u, 0x15ED522Fu, 0x39155DC8u, 0x3E37F671u, 0x37500ABAu, 0x3072A103u,
    0x259FF32Cu, 0x22BD5895u, 0x2BDAA45Eu, 0x2CF80FE7u, 0x722ABB90u, 0x75081029u,
    0x7C6FECE2u, 0x7B4D475Bu, 0x6EA01574u, 0x6982BECDu, 0x60E54206u, 0x67C7E9BFu,
    0x4B3FE658u, 0x4C1D4DE1u, 0x457AB12Au, 0x42581A93u, 0x57B548BCu, 0x5097E305u,
    0x59F01FCEu, 0x5ED2B477u, 0x2A4683B7u, 0x2D64280Eu, 0x2403D4C5u, 0x23217F7Cu,
    0x36CC2D53u, 0x31EE86EAu, 0x38897A21u, 0x3FABD198u, 0x1353DE7Fu, 0x147175C6u,
    0x1D16890Du, 0x1A3422B4u, 0x0FD9709Bu, 0x08FBDB22u, 0x019C27E9u, 0x06BE8C50u,
    0x586C3827u, 0x5F4E939Eu, 0x56296F55u, 0x510BC4ECu, 0x44E696C3u, 0x43C43D7Au,
    0x4AA3C1B1u, 0x4D816A08u, 0x617965EFu, 0x665BCE56u, 0x6F3C329Du, 0x681E9924u,
    0x7DF3CB0Bu, 0x7AD160B2u, 0x73B69C79u, 0x749437C0u, 0x548D076Eu, 0x53AFACD7u,
    0x5AC8501Cu, 0x5DEAFBA5u, 0x4807A98Au, 0x4F250233u, 0x4642FEF8u, 0x41605541u,
    0x6D985AA6u, 0x6ABAF11Fu, 0x63DD0DD4u, 0x64FFA66Du, 0x7112F442u, 0x76305FFBu,
    0x7F57A330u, 0x78750889u, 0x26A7BCFEu, 0x21851747u, 0x28E2EB8Cu, 0x2FC04035u,
    0x3A2D121Au, 0x3D0FB9A3u, 0x34684568u, 0x334AEED1u, 0x1FB2E136u, 0x18904A8Fu,
    0x11F7B644u, 0x16D51DFDu, 0x03384FD2u, 0x041AE46Bu, 0x0D7D18A0u, 0x0A5FB319u,
    0x7ECB84D9u, 0x79E92F60u, 0x708ED3ABu, 0x77AC7812u, 0x62412A3Du, 0x65638184u,
    0x6C047D4Fu, 0x6B26D6F6u, 0x47DED911u, 0x40FC72A8u, 0x499B8E63u, 0x4EB925DAu,
    0x5B5477F5u, 0x5C76DC4Cu, 0x55112087u, 0x52338B3Eu, 0x0CE13F49u, 0x0BC394F0u,
    0x02A4683Bu, 0x0586C382u, 0x106B91ADu, 0x17493A14u, 0x1E2EC6DFu, 0x190C6D66u,
    0x35F46281u, 0x32D6C938u, 0x3BB135F3u, 0x3C939E4Au, 0x297ECC65u, 0x2E5C67DCu,
    0x273B9B17u, 0x201930AEu, 0x6709FA4Bu, 0x602B51F2u, 0x694CAD39u, 0x6E6E0680u,
    0x7B8354AFu, 0x7CA1FF16u, 0x75C603DDu, 0x72E4A864u, 0x5E1CA783u, 0x593E0C3Au,
    0x5059F0F1u, 0x577B5B48u, 0x42960967u, 0x45B4A2DEu, 0x4CD35E15u, 0x4BF1F5ACu,
    0x152341DBu, 0x1201EA62u, 0x1B6616A9u, 0x1C44BD10u, 0x09A9EF3Fu, 0x0E8B4486u,
    0x07ECB84Du, 0x00CE13F4u, 0x2C361C13u, 0x2B14B7AAu, 0x22734B61u, 0x2551E0D8u,
    0x30BCB2F7u, 0x379E194Eu, 0x3EF9E585u, 0x39DB4E3Cu, 0x4D4F79FCu, 0x4A6DD245u,
    0x430A2E8Eu, 0x44288537u, 0x51C5D718u, 0x56E77CA1u, 0x5F80806Au, 0x58A22BD3u,
    0x745A2434u, 0x73788F8Du, 0x7A1F7346u, 0x7D3DD8FFu, 0x68D08AD0u, 0x6FF22169u,
    0x6695DDA2u, 0x61B7761Bu, 0x3F65C26Cu, 0x384769D5u, 0x3120951Eu, 0x36023EA7u,
    0x23EF6C88u, 0x24CDC731u, 0x2DAA3BFAu, 0x2A889043u, 0x06709FA4u, 0x0152341Du,
    0x0835C8D6u, 0x0F17636Fu, 0x1AFA3140u, 0x1DD89AF9u, 0x14BF6632u, 0x139DCD8Bu,
    0x3384FD25u, 0x34A6569Cu, 0x3DC1AA57u, 0x3AE301EEu, 0x2F0E53C1u, 0x282CF878u,
    0x214B04B3u, 0x2669AF0Au, 0x0A91A0EDu, 0x0DB30B54u, 0x04D4F79Fu, 0x03F65C26u,
    0x161B0E09u, 0x1139A5B0u, 0x185E597Bu, 0x1F7CF2C2u, 0x41AE46B5u, 0x468CED0Cu,
    0x4FEB11C7u, 0x48C9BA7Eu, 0x5D24E851u, 0x5A0643E8u, 0x5361BF23u, 0x5443149Au,
    0x78BB1B7Du, 0x7F99B0C4u, 0x76FE4C0Fu, 0x71DCE7B6u, 0x6431B599u, 0x63131E20u,
    0x6A74E2EBu, 0x6D564952u, 0x19C27E92u, 0x1EE0D52Bu, 0x178729E0u, 0x10A58259u,
    0x0548D076u, 0x026A7BCFu, 0x0B0D8704u, 0x0C2F2CBDu, 0x20D7235Au, 0x27F588E3u,
    0x2E927428u, 0x29B0DF91u, 0x3C5D8DBEu, 0x3B7F2607u, 0x3218DACCu, 0x353A7175u,
    0x6BE8C502u, 0x6CCA6EBBu, 0x65AD9270u, 0x628F39C9u, 0x77626BE6u, 0x7040C05Fu,
    0x79273C94u, 0x7E05972Du, 0x52FD98CAu, 0x55DF3373u, 0x5CB8CFB8u, 0x5B9A6401u,
    0x4E77362Eu, 0x49559D97u, 0x4032615Cu, 0x4710CAE5u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorPool: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CursorPool {
public:
    explicit CursorPool(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4397031441520163989ull) >> 38) & mask_; }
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

} // namespace ath::core
