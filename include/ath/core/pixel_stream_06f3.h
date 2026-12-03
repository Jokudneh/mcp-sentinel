// include/ath/core/pixel_stream_06f3.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <thread>
#include <cstring>
#include <cstdlib>
#include <new>
#include <functional>
#include "ath/ui/bone_filter_0504.h"

namespace ath::core {

static constexpr const char* kBuild_06f3 = "41.30-beta";

// InputStore: bump allocator, reset per frame; never frees individual allocations.
class InputStore {
public:
    explicit InputStore(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputStore() { std::free(base_); }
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

// BatchTableMt: reflected CRC table for polynomial 0x47314AF5.
static const uint32_t kBatchTableMt[256] = {
    0x00000000u, 0x7E28B985u, 0x7233E6E1u, 0x0C1B5F64u, 0x6A055829u, 0x142DE1ACu,
    0x1836BEC8u, 0x661E074Du, 0x5A6825B9u, 0x24409C3Cu, 0x285BC358u, 0x56737ADDu,
    0x306D7D90u, 0x4E45C415u, 0x425E9B71u, 0x3C7622F4u, 0x3AB2DE99u, 0x449A671Cu,
    0x48813878u, 0x36A981FDu, 0x50B786B0u, 0x2E9F3F35u, 0x22846051u, 0x5CACD9D4u,
    0x60DAFB20u, 0x1EF242A5u, 0x12E91DC1u, 0x6CC1A444u, 0x0ADFA309u, 0x74F71A8Cu,
    0x78EC45E8u, 0x06C4FC6Du, 0x7565BD32u, 0x0B4D04B7u, 0x07565BD3u, 0x797EE256u,
    0x1F60E51Bu, 0x61485C9Eu, 0x6D5303FAu, 0x137BBA7Fu, 0x2F0D988Bu, 0x5125210Eu,
    0x5D3E7E6Au, 0x2316C7EFu, 0x4508C0A2u, 0x3B207927u, 0x373B2643u, 0x49139FC6u,
    0x4FD763ABu, 0x31FFDA2Eu, 0x3DE4854Au, 0x43CC3CCFu, 0x25D23B82u, 0x5BFA8207u,
    0x57E1DD63u, 0x29C964E6u, 0x15BF4612u, 0x6B97FF97u, 0x678CA0F3u, 0x19A41976u,
    0x7FBA1E3Bu, 0x0192A7BEu, 0x0D89F8DAu, 0x73A1415Fu, 0x64A9EF8Fu, 0x1A81560Au,
    0x169A096Eu, 0x68B2B0EBu, 0x0EACB7A6u, 0x70840E23u, 0x7C9F5147u, 0x02B7E8C2u,
    0x3EC1CA36u, 0x40E973B3u, 0x4CF22CD7u, 0x32DA9552u, 0x54C4921Fu, 0x2AEC2B9Au,
    0x26F774FEu, 0x58DFCD7Bu, 0x5E1B3116u, 0x20338893u, 0x2C28D7F7u, 0x52006E72u,
    0x341E693Fu, 0x4A36D0BAu, 0x462D8FDEu, 0x3805365Bu, 0x047314AFu, 0x7A5BAD2Au,
    0x7640F24Eu, 0x08684BCBu, 0x6E764C86u, 0x105EF503u, 0x1C45AA67u, 0x626D13E2u,
    0x11CC52BDu, 0x6FE4EB38u, 0x63FFB45Cu, 0x1DD70DD9u, 0x7BC90A94u, 0x05E1B311u,
    0x09FAEC75u, 0x77D255F0u, 0x4BA47704u, 0x358CCE81u, 0x399791E5u, 0x47BF2860u,
    0x21A12F2Du, 0x5F8996A8u, 0x5392C9CCu, 0x2DBA7049u, 0x2B7E8C24u, 0x555635A1u,
    0x594D6AC5u, 0x2765D340u, 0x417BD40Du, 0x3F536D88u, 0x334832ECu, 0x4D608B69u,
    0x7116A99Du, 0x0F3E1018u, 0x03254F7Cu, 0x7D0DF6F9u, 0x1B13F1B4u, 0x653B4831u,
    0x69201755u, 0x1708AED0u, 0x47314AF5u, 0x3919F370u, 0x3502AC14u, 0x4B2A1591u,
    0x2D3412DCu, 0x531CAB59u, 0x5F07F43Du, 0x212F4DB8u, 0x1D596F4Cu, 0x6371D6C9u,
    0x6F6A89ADu, 0x11423028u, 0x775C3765u, 0x09748EE0u, 0x056FD184u, 0x7B476801u,
    0x7D83946Cu, 0x03AB2DE9u, 0x0FB0728Du, 0x7198CB08u, 0x1786CC45u, 0x69AE75C0u,
    0x65B52AA4u, 0x1B9D9321u, 0x27EBB1D5u, 0x59C30850u, 0x55D85734u, 0x2BF0EEB1u,
    0x4DEEE9FCu, 0x33C65079u, 0x3FDD0F1Du, 0x41F5B698u, 0x3254F7C7u, 0x4C7C4E42u,
    0x40671126u, 0x3E4FA8A3u, 0x5851AFEEu, 0x2679166Bu, 0x2A62490Fu, 0x544AF08Au,
    0x683CD27Eu, 0x16146BFBu, 0x1A0F349Fu, 0x64278D1Au, 0x02398A57u, 0x7C1133D2u,
    0x700A6CB6u, 0x0E22D533u, 0x08E6295Eu, 0x76CE90DBu, 0x7AD5CFBFu, 0x04FD763Au,
    0x62E37177u, 0x1CCBC8F2u, 0x10D09796u, 0x6EF82E13u, 0x528E0CE7u, 0x2CA6B562u,
    0x20BDEA06u, 0x5E955383u, 0x388B54CEu, 0x46A3ED4Bu, 0x4AB8B22Fu, 0x34900BAAu,
    0x2398A57Au, 0x5DB01CFFu, 0x51AB439Bu, 0x2F83FA1Eu, 0x499DFD53u, 0x37B544D6u,
    0x3BAE1BB2u, 0x4586A237u, 0x79F080C3u, 0x07D83946u, 0x0BC36622u, 0x75EBDFA7u,
    0x13F5D8EAu, 0x6DDD616Fu, 0x61C63E0Bu, 0x1FEE878Eu, 0x192A7BE3u, 0x6702C266u,
    0x6B199D02u, 0x15312487u, 0x732F23CAu, 0x0D079A4Fu, 0x011CC52Bu, 0x7F347CAEu,
    0x43425E5Au, 0x3D6AE7DFu, 0x3171B8BBu, 0x4F59013Eu, 0x29470673u, 0x576FBFF6u,
    0x5B74E092u, 0x255C5917u, 0x56FD1848u, 0x28D5A1CDu, 0x24CEFEA9u, 0x5AE6472Cu,
    0x3CF84061u, 0x42D0F9E4u, 0x4ECBA680u, 0x30E31F05u, 0x0C953DF1u, 0x72BD8474u,
    0x7EA6DB10u, 0x008E6295u, 0x669065D8u, 0x18B8DC5Du, 0x14A38339u, 0x6A8B3ABCu,
    0x6C4FC6D1u, 0x12677F54u, 0x1E7C2030u, 0x605499B5u, 0x064A9EF8u, 0x7862277Du,
    0x74797819u, 0x0A51C19Cu, 0x3627E368u, 0x480F5AEDu, 0x44140589u, 0x3A3CBC0Cu,
    0x5C22BB41u, 0x220A02C4u, 0x2E115DA0u, 0x5039E425u,
};
inline uint32_t crcBatchTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEntryMixShared(const void* data, size_t n, uint32_t seed = 0x1669E3B8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF6C7956Fu; k = (k << 12) | (k >> 20); k *= 0x14B5D8E1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAC26213Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF6C7956Fu; t = (t << 12) | (t >> 20); t *= 0x14B5D8E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkPlanner: fixed-size block pool with an intrusive free list.
class ChunkPlanner {
public:
    explicit ChunkPlanner(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkPlanner() { for (void* c : chunks_) std::free(c); }
    ChunkPlanner(const ChunkPlanner&) = delete;
    ChunkPlanner& operator=(const ChunkPlanner&) = delete;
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

// ContactStorePacked: fixed-size block pool with an intrusive free list.
class ContactStorePacked {
public:
    explicit ContactStorePacked(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ContactStorePacked() { for (void* c : chunks_) std::free(c); }
    ContactStorePacked(const ContactStorePacked&) = delete;
    ContactStorePacked& operator=(const ContactStorePacked&) = delete;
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

// ShardQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardQueue {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorCacheEx: fixed-size block pool with an intrusive free list.
class AnchorCacheEx {
public:
    explicit AnchorCacheEx(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorCacheEx() { for (void* c : chunks_) std::free(c); }
    AnchorCacheEx(const AnchorCacheEx&) = delete;
    AnchorCacheEx& operator=(const AnchorCacheEx&) = delete;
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

// BucketTreeShared: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BucketTreeShared {
public:
    explicit BucketTreeShared(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BucketTreeShared() {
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

// ContactIndexLinear: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ContactIndexLinear {
public:
    explicit ContactIndexLinear(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ContactIndexLinear() {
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

enum class TokenKindLinear : uint16_t {
    Resident = 0,
    Idle = 2,
    Open = 4,
    Culled = 6,
    Lost = 8,
    Dirty = 5,
    Dynamic = 12,
    Staged = 7,
    None = 9,
    Ready = 10,
    Evicted = 20,
    Corrected = 11,
    Pending = 13,
    OneShot = 52,
    Trigger = 14,
    Shared = 15,
    Clean = 16,
    Reliable = 17,
    Sleeping = 72,
    Occluded = 19,
    Sequenced = 40,
    Ducked = 21,
    Locked = 22,
    Closed = 46,
    Acked = 24,
    Unreliable = 50,
    Retired = 104,
    Predicted = 108,
    Stalled = 112,
    Muted = 116,
    Streaming = 30,
    Duplicate = 62,
    Kinematic = 32
};
inline const char* toString(TokenKindLinear v) {
    switch (v) {
        case TokenKindLinear::Resident: return "Resident";
        case TokenKindLinear::Idle: return "Idle";
        case TokenKindLinear::Open: return "Open";
        case TokenKindLinear::Culled: return "Culled";
        case TokenKindLinear::Lost: return "Lost";
        case TokenKindLinear::Dirty: return "Dirty";
        case TokenKindLinear::Dynamic: return "Dynamic";
        case TokenKindLinear::Staged: return "Staged";
        case TokenKindLinear::None: return "None";
        case TokenKindLinear::Ready: return "Ready";
        case TokenKindLinear::Evicted: return "Evicted";
        case TokenKindLinear::Corrected: return "Corrected";
        case TokenKindLinear::Pending: return "Pending";
        case TokenKindLinear::OneShot: return "OneShot";
        case TokenKindLinear::Trigger: return "Trigger";
        case TokenKindLinear::Shared: return "Shared";
        case TokenKindLinear::Clean: return "Clean";
        case TokenKindLinear::Reliable: return "Reliable";
        case TokenKindLinear::Sleeping: return "Sleeping";
        case TokenKindLinear::Occluded: return "Occluded";
        case TokenKindLinear::Sequenced: return "Sequenced";
        case TokenKindLinear::Ducked: return "Ducked";
        case TokenKindLinear::Locked: return "Locked";
        case TokenKindLinear::Closed: return "Closed";
        case TokenKindLinear::Acked: return "Acked";
        case TokenKindLinear::Unreliable: return "Unreliable";
        case TokenKindLinear::Retired: return "Retired";
        case TokenKindLinear::Predicted: return "Predicted";
        case TokenKindLinear::Stalled: return "Stalled";
        case TokenKindLinear::Muted: return "Muted";
        case TokenKindLinear::Streaming: return "Streaming";
        case TokenKindLinear::Duplicate: return "Duplicate";
        case TokenKindLinear::Kinematic: return "Kinematic";
    }
    return "?";
}

// BatchTree: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BatchTree {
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xF33CAC4Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3967CD09u; k = (k << 11) | (k >> 21); k *= 0x56042425u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x09AD8DFCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3967CD09u; t = (t << 11) | (t >> 21); t *= 0x56042425u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSetSparse: bump allocator, reset per frame; never frees individual allocations.
class InputSetSparse {
public:
    explicit InputSetSparse(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputSetSparse() { std::free(base_); }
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

enum class CellMode : uint16_t {
    Queued = 0,
    Muted = 2,
    Visible = 8,
    Streaming = 12,
    Trigger = 4,
    Sleeping = 5,
    Static = 6,
    Stalled = 7,
    Awake = 9,
    Idle = 36,
    Culled = 10,
    Closed = 44,
    Predicted = 48
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Queued: return "Queued";
        case CellMode::Muted: return "Muted";
        case CellMode::Visible: return "Visible";
        case CellMode::Streaming: return "Streaming";
        case CellMode::Trigger: return "Trigger";
        case CellMode::Sleeping: return "Sleeping";
        case CellMode::Static: return "Static";
        case CellMode::Stalled: return "Stalled";
        case CellMode::Awake: return "Awake";
        case CellMode::Idle: return "Idle";
        case CellMode::Culled: return "Culled";
        case CellMode::Closed: return "Closed";
        case CellMode::Predicted: return "Predicted";
    }
    return "?";
}

enum class TileStateSparse : uint16_t {
    Idle = 0,
    Evicted = 2,
    Open = 4,
    Dynamic = 3,
    Ordered = 8,
    Kinematic = 10,
    Looping = 6,
    Staged = 7,
    Queued = 32,
    None = 9,
    Resolved = 20,
    Late = 11,
    Shared = 48
};
inline const char* toString(TileStateSparse v) {
    switch (v) {
        case TileStateSparse::Idle: return "Idle";
        case TileStateSparse::Evicted: return "Evicted";
        case TileStateSparse::Open: return "Open";
        case TileStateSparse::Dynamic: return "Dynamic";
        case TileStateSparse::Ordered: return "Ordered";
        case TileStateSparse::Kinematic: return "Kinematic";
        case TileStateSparse::Looping: return "Looping";
        case TileStateSparse::Staged: return "Staged";
        case TileStateSparse::Queued: return "Queued";
        case TileStateSparse::None: return "None";
        case TileStateSparse::Resolved: return "Resolved";
        case TileStateSparse::Late: return "Late";
        case TileStateSparse::Shared: return "Shared";
    }
    return "?";
}

// SpanCursor: bump allocator, reset per frame; never frees individual allocations.
class SpanCursor {
public:
    explicit SpanCursor(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanCursor() { std::free(base_); }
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

// BonePool: fixed-size block pool with an intrusive free list.
class BonePool {
public:
    explicit BonePool(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~BonePool() { for (void* c : chunks_) std::free(c); }
    BonePool(const BonePool&) = delete;
    BonePool& operator=(const BonePool&) = delete;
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

// GlyphWriter: bump allocator, reset per frame; never frees individual allocations.
class GlyphWriter {
public:
    explicit GlyphWriter(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~GlyphWriter() { std::free(base_); }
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

// PixelFilter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class PixelFilter {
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
    bool empty() const noexcept { return size() == 0; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketTable: reflected CRC table for polynomial 0x9281794B.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x0A471083u, 0x148E2106u, 0x1EC93185u, 0x291C420Cu, 0x235B528Fu,
    0x3D92630Au, 0x37D57389u, 0x52388418u, 0x587F949Bu, 0x46B6A51Eu, 0x4CF1B59Du,
    0x7B24C614u, 0x7163D697u, 0x6FAAE712u, 0x65EDF791u, 0xA4710830u, 0xAE3618B3u,
    0xB0FF2936u, 0xBAB839B5u, 0x8D6D4A3Cu, 0x872A5ABFu, 0x99E36B3Au, 0x93A47BB9u,
    0xF6498C28u, 0xFC0E9CABu, 0xE2C7AD2Eu, 0xE880BDADu, 0xDF55CE24u, 0xD512DEA7u,
    0xCBDBEF22u, 0xC19CFFA1u, 0x6DE0E2F7u, 0x67A7F274u, 0x796EC3F1u, 0x7329D372u,
    0x44FCA0FBu, 0x4EBBB078u, 0x507281FDu, 0x5A35917Eu, 0x3FD866EFu, 0x359F766Cu,
    0x2B5647E9u, 0x2111576Au, 0x16C424E3u, 0x1C833460u, 0x024A05E5u, 0x080D1566u,
    0xC991EAC7u, 0xC3D6FA44u, 0xDD1FCBC1u, 0xD758DB42u, 0xE08DA8CBu, 0xEACAB848u,
    0xF40389CDu, 0xFE44994Eu, 0x9BA96EDFu, 0x91EE7E5Cu, 0x8F274FD9u, 0x85605F5Au,
    0xB2B52CD3u, 0xB8F23C50u, 0xA63B0DD5u, 0xAC7C1D56u, 0xDBC1C5EEu, 0xD186D56Du,
    0xCF4FE4E8u, 0xC508F46Bu, 0xF2DD87E2u, 0xF89A9761u, 0xE653A6E4u, 0xEC14B667u,
    0x89F941F6u, 0x83BE5175u, 0x9D7760F0u, 0x97307073u, 0xA0E503FAu, 0xAAA21379u,
    0xB46B22FCu, 0xBE2C327Fu, 0x7FB0CDDEu, 0x75F7DD5Du, 0x6B3EECD8u, 0x6179FC5Bu,
    0x56AC8FD2u, 0x5CEB9F51u, 0x4222AED4u, 0x4865BE57u, 0x2D8849C6u, 0x27CF5945u,
    0x390668C0u, 0x33417843u, 0x04940BCAu, 0x0ED31B49u, 0x101A2ACCu, 0x1A5D3A4Fu,
    0xB6212719u, 0xBC66379Au, 0xA2AF061Fu, 0xA8E8169Cu, 0x9F3D6515u, 0x957A7596u,
    0x8BB34413u, 0x81F45490u, 0xE419A301u, 0xEE5EB382u, 0xF0978207u, 0xFAD09284u,
    0xCD05E10Du, 0xC742F18Eu, 0xD98BC00Bu, 0xD3CCD088u, 0x12502F29u, 0x18173FAAu,
    0x06DE0E2Fu, 0x0C991EACu, 0x3B4C6D25u, 0x310B7DA6u, 0x2FC24C23u, 0x25855CA0u,
    0x4068AB31u, 0x4A2FBBB2u, 0x54E68A37u, 0x5EA19AB4u, 0x6974E93Du, 0x6333F9BEu,
    0x7DFAC83Bu, 0x77BDD8B8u, 0x9281794Bu, 0x98C669C8u, 0x860F584Du, 0x8C4848CEu,
    0xBB9D3B47u, 0xB1DA2BC4u, 0xAF131A41u, 0xA5540AC2u, 0xC0B9FD53u, 0xCAFEEDD0u,
    0xD437DC55u, 0xDE70CCD6u, 0xE9A5BF5Fu, 0xE3E2AFDCu, 0xFD2B9E59u, 0xF76C8EDAu,
    0x36F0717Bu, 0x3CB761F8u, 0x227E507Du, 0x283940FEu, 0x1FEC3377u, 0x15AB23F4u,
    0x0B621271u, 0x012502F2u, 0x64C8F563u, 0x6E8FE5E0u, 0x7046D465u, 0x7A01C4E6u,
    0x4DD4B76Fu, 0x4793A7ECu, 0x595A9669u, 0x531D86EAu, 0xFF619BBCu, 0xF5268B3Fu,
    0xEBEFBABAu, 0xE1A8AA39u, 0xD67DD9B0u, 0xDC3AC933u, 0xC2F3F8B6u, 0xC8B4E835u,
    0xAD591FA4u, 0xA71E0F27u, 0xB9D73EA2u, 0xB3902E21u, 0x84455DA8u, 0x8E024D2Bu,
    0x90CB7CAEu, 0x9A8C6C2Du, 0x5B10938Cu, 0x5157830Fu, 0x4F9EB28Au, 0x45D9A209u,
    0x720CD180u, 0x784BC103u, 0x6682F086u, 0x6CC5E005u, 0x09281794u, 0x036F0717u,
    0x1DA63692u, 0x17E12611u, 0x20345598u, 0x2A73451Bu, 0x34BA749Eu, 0x3EFD641Du,
    0x4940BCA5u, 0x4307AC26u, 0x5DCE9DA3u, 0x57898D20u, 0x605CFEA9u, 0x6A1BEE2Au,
    0x74D2DFAFu, 0x7E95CF2Cu, 0x1B7838BDu, 0x113F283Eu, 0x0FF619BBu, 0x05B10938u,
    0x32647AB1u, 0x38236A32u, 0x26EA5BB7u, 0x2CAD4B34u, 0xED31B495u, 0xE776A416u,
    0xF9BF9593u, 0xF3F88510u, 0xC42DF699u, 0xCE6AE61Au, 0xD0A3D79Fu, 0xDAE4C71Cu,
    0xBF09308Du, 0xB54E200Eu, 0xAB87118Bu, 0xA1C00108u, 0x96157281u, 0x9C526202u,
    0x829B5387u, 0x88DC4304u, 0x24A05E52u, 0x2EE74ED1u, 0x302E7F54u, 0x3A696FD7u,
    0x0DBC1C5Eu, 0x07FB0CDDu, 0x19323D58u, 0x13752DDBu, 0x7698DA4Au, 0x7CDFCAC9u,
    0x6216FB4Cu, 0x6851EBCFu, 0x5F849846u, 0x55C388C5u, 0x4B0AB940u, 0x414DA9C3u,
    0x80D15662u, 0x8A9646E1u, 0x945F7764u, 0x9E1867E7u, 0xA9CD146Eu, 0xA38A04EDu,
    0xBD433568u, 0xB70425EBu, 0xD2E9D27Au, 0xD8AEC2F9u, 0xC667F37Cu, 0xCC20E3FFu,
    0xFBF59076u, 0xF1B280F5u, 0xEF7BB170u, 0xE53CA1F3u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaCache: fixed-size block pool with an intrusive free list.
class ReplicaCache {
public:
    explicit ReplicaCache(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaCache() { for (void* c : chunks_) std::free(c); }
    ReplicaCache(const ReplicaCache&) = delete;
    ReplicaCache& operator=(const ReplicaCache&) = delete;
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

// ShardSet: vector with 8 inline slots before it touches the heap.
template <typename T>
class ShardSet {
public:
    ShardSet() : data_(inline_()), size_(0), cap_(8) {}
    ~ShardSet() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[8 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// LaneTracker: vector with 4 inline slots before it touches the heap.
template <typename T>
class LaneTracker {
public:
    LaneTracker() : data_(inline_()), size_(0), cap_(4) {}
    ~LaneTracker() { clear(); if (data_ != inline_()) std::free(data_); }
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

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// PixelPoolPacked: vector with 12 inline slots before it touches the heap.
template <typename T>
class PixelPoolPacked {
public:
    PixelPoolPacked() : data_(inline_()), size_(0), cap_(12) {}
    ~PixelPoolPacked() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[12 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
