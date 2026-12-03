// src/core/tasks/span_reader_01e3.h
// ath engine 41.30-beta -- core/tasks
#pragma once
#include <cmath>
#include <cstdlib>
#include <memory>
#include <cstdint>
#include <cstring>
#include "ath/render/packet_buffer_03a8.h"

namespace ath::core {

static constexpr const char* kBuild_01e3 = "41.30-beta";

// IslandTable: reflected CRC table for polynomial 0x79A68E1D.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x206207DDu, 0x40C40FBAu, 0x60A60867u, 0x72C5034Fu, 0x52A70492u,
    0x32010CF5u, 0x12630B28u, 0x16C71AA5u, 0x36A51D78u, 0x5603151Fu, 0x766112C2u,
    0x640219EAu, 0x44601E37u, 0x24C61650u, 0x04A4118Du, 0x2D8E354Au, 0x0DEC3297u,
    0x6D4A3AF0u, 0x4D283D2Du, 0x5F4B3605u, 0x7F2931D8u, 0x1F8F39BFu, 0x3FED3E62u,
    0x3B492FEFu, 0x1B2B2832u, 0x7B8D2055u, 0x5BEF2788u, 0x498C2CA0u, 0x69EE2B7Du,
    0x0948231Au, 0x292A24C7u, 0x5B1C6A94u, 0x7B7E6D49u, 0x1BD8652Eu, 0x3BBA62F3u,
    0x29D969DBu, 0x09BB6E06u, 0x691D6661u, 0x497F61BCu, 0x4DDB7031u, 0x6DB977ECu,
    0x0D1F7F8Bu, 0x2D7D7856u, 0x3F1E737Eu, 0x1F7C74A3u, 0x7FDA7CC4u, 0x5FB87B19u,
    0x76925FDEu, 0x56F05803u, 0x36565064u, 0x163457B9u, 0x04575C91u, 0x24355B4Cu,
    0x4493532Bu, 0x64F154F6u, 0x6055457Bu, 0x403742A6u, 0x20914AC1u, 0x00F34D1Cu,
    0x12904634u, 0x32F241E9u, 0x5254498Eu, 0x72364E53u, 0x4575C913u, 0x6517CECEu,
    0x05B1C6A9u, 0x25D3C174u, 0x37B0CA5Cu, 0x17D2CD81u, 0x7774C5E6u, 0x5716C23Bu,
    0x53B2D3B6u, 0x73D0D46Bu, 0x1376DC0Cu, 0x3314DBD1u, 0x2177D0F9u, 0x0115D724u,
    0x61B3DF43u, 0x41D1D89Eu, 0x68FBFC59u, 0x4899FB84u, 0x283FF3E3u, 0x085DF43Eu,
    0x1A3EFF16u, 0x3A5CF8CBu, 0x5AFAF0ACu, 0x7A98F771u, 0x7E3CE6FCu, 0x5E5EE121u,
    0x3EF8E946u, 0x1E9AEE9Bu, 0x0CF9E5B3u, 0x2C9BE26Eu, 0x4C3DEA09u, 0x6C5FEDD4u,
    0x1E69A387u, 0x3E0BA45Au, 0x5EADAC3Du, 0x7ECFABE0u, 0x6CACA0C8u, 0x4CCEA715u,
    0x2C68AF72u, 0x0C0AA8AFu, 0x08AEB922u, 0x28CCBEFFu, 0x486AB698u, 0x6808B145u,
    0x7A6BBA6Du, 0x5A09BDB0u, 0x3AAFB5D7u, 0x1ACDB20Au, 0x33E796CDu, 0x13859110u,
    0x73239977u, 0x53419EAAu, 0x41229582u, 0x6140925Fu, 0x01E69A38u, 0x21849DE5u,
    0x25208C68u, 0x05428BB5u, 0x65E483D2u, 0x4586840Fu, 0x57E58F27u, 0x778788FAu,
    0x1721809Du, 0x37438740u, 0x79A68E1Du, 0x59C489C0u, 0x396281A7u, 0x1900867Au,
    0x0B638D52u, 0x2B018A8Fu, 0x4BA782E8u, 0x6BC58535u, 0x6F6194B8u, 0x4F039365u,
    0x2FA59B02u, 0x0FC79CDFu, 0x1DA497F7u, 0x3DC6902Au, 0x5D60984Du, 0x7D029F90u,
    0x5428BB57u, 0x744ABC8Au, 0x14ECB4EDu, 0x348EB330u, 0x26EDB818u, 0x068FBFC5u,
    0x6629B7A2u, 0x464BB07Fu, 0x42EFA1F2u, 0x628DA62Fu, 0x022BAE48u, 0x2249A995u,
    0x302AA2BDu, 0x1048A560u, 0x70EEAD07u, 0x508CAADAu, 0x22BAE489u, 0x02D8E354u,
    0x627EEB33u, 0x421CECEEu, 0x507FE7C6u, 0x701DE01Bu, 0x10BBE87Cu, 0x30D9EFA1u,
    0x347DFE2Cu, 0x141FF9F1u, 0x74B9F196u, 0x54DBF64Bu, 0x46B8FD63u, 0x66DAFABEu,
    0x067CF2D9u, 0x261EF504u, 0x0F34D1C3u, 0x2F56D61Eu, 0x4FF0DE79u, 0x6F92D9A4u,
    0x7DF1D28Cu, 0x5D93D551u, 0x3D35DD36u, 0x1D57DAEBu, 0x19F3CB66u, 0x3991CCBBu,
    0x5937C4DCu, 0x7955C301u, 0x6B36C829u, 0x4B54CFF4u, 0x2BF2C793u, 0x0B90C04Eu,
    0x3CD3470Eu, 0x1CB140D3u, 0x7C1748B4u, 0x5C754F69u, 0x4E164441u, 0x6E74439Cu,
    0x0ED24BFBu, 0x2EB04C26u, 0x2A145DABu, 0x0A765A76u, 0x6AD05211u, 0x4AB255CCu,
    0x58D15EE4u, 0x78B35939u, 0x1815515Eu, 0x38775683u, 0x115D7244u, 0x313F7599u,
    0x51997DFEu, 0x71FB7A23u, 0x6398710Bu, 0x43FA76D6u, 0x235C7EB1u, 0x033E796Cu,
    0x079A68E1u, 0x27F86F3Cu, 0x475E675Bu, 0x673C6086u, 0x755F6BAEu, 0x553D6C73u,
    0x359B6414u, 0x15F963C9u, 0x67CF2D9Au, 0x47AD2A47u, 0x270B2220u, 0x076925FDu,
    0x150A2ED5u, 0x35682908u, 0x55CE216Fu, 0x75AC26B2u, 0x7108373Fu, 0x516A30E2u,
    0x31CC3885u, 0x11AE3F58u, 0x03CD3470u, 0x23AF33ADu, 0x43093BCAu, 0x636B3C17u,
    0x4A4118D0u, 0x6A231F0Du, 0x0A85176Au, 0x2AE710B7u, 0x38841B9Fu, 0x18E61C42u,
    0x78401425u, 0x582213F8u, 0x5C860275u, 0x7CE405A8u, 0x1C420DCFu, 0x3C200A12u,
    0x2E43013Au, 0x0E2106E7u, 0x6E870E80u, 0x4EE5095Du,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChannelQueue {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaList: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ReplicaList {
public:
    explicit ReplicaList(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ReplicaList() {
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

// TicketAllocatorLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketAllocatorLocal {
public:
    explicit TicketAllocatorLocal(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketAllocatorLocal() {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x58AFF8C4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB8EDBAF9u; k = (k << 11) | (k >> 21); k *= 0x42A64665u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x78310282u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB8EDBAF9u; t = (t << 11) | (t >> 21); t *= 0x42A64665u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameAllocator: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class FrameAllocator {
public:
    explicit FrameAllocator(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~FrameAllocator() {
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

// CursorResolver: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class CursorResolver {
public:
    explicit CursorResolver(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~CursorResolver() {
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

// TokenSinkDense: ring of formatted log records; oldest overwritten when full.
class TokenSinkDense {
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

inline uint32_t hashBoneMixMt(const void* data, size_t n, uint32_t seed = 0xCCA51468u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC3C1055Du; k = (k << 15) | (k >> 17); k *= 0x1D284687u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB418E6CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC3C1055Du; t = (t << 15) | (t >> 17); t *= 0x1D284687u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneCursorSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BoneCursorSparse {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ProbeHeap {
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

// HandleRegistryLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandleRegistryLocal {
public:
    explicit HandleRegistryLocal(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandleRegistryLocal() {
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

// ChunkCacheMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChunkCacheMt {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class IslandKindFast : uint16_t {
    Looping = 0,
    Staged = 1,
    Queued = 4,
    Ordered = 6,
    Muted = 8,
    Stalled = 10,
    Culled = 12,
    Acked = 7,
    Retired = 16,
    Closed = 36,
    Active = 40,
    Unique = 22,
    Predicted = 48,
    Trigger = 52,
    None = 56
};
inline const char* toString(IslandKindFast v) {
    switch (v) {
        case IslandKindFast::Looping: return "Looping";
        case IslandKindFast::Staged: return "Staged";
        case IslandKindFast::Queued: return "Queued";
        case IslandKindFast::Ordered: return "Ordered";
        case IslandKindFast::Muted: return "Muted";
        case IslandKindFast::Stalled: return "Stalled";
        case IslandKindFast::Culled: return "Culled";
        case IslandKindFast::Acked: return "Acked";
        case IslandKindFast::Retired: return "Retired";
        case IslandKindFast::Closed: return "Closed";
        case IslandKindFast::Active: return "Active";
        case IslandKindFast::Unique: return "Unique";
        case IslandKindFast::Predicted: return "Predicted";
        case IslandKindFast::Trigger: return "Trigger";
        case IslandKindFast::None: return "None";
    }
    return "?";
}

// GlyphReaderOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class GlyphReaderOrdered {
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

// RegionRegistrySparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class RegionRegistrySparse {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketListSparse: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BucketListSparse {
public:
    explicit BucketListSparse(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BucketListSparse() {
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

} // namespace ath::core
