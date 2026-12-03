// src/core/tasks/node_filter_058a.h
// ath engine 41.30-beta -- core/tasks
#pragma once
#include <atomic>
#include <array>
#include <cstdint>
#include <functional>
#include <thread>
#include <mutex>
#include <string>
#include <memory>
#include <condition_variable>
#include <algorithm>
#include "ath/audio/entry_grid_0ea5.h"
#include "ath/render/socket_registry_0511.h"

namespace ath::core {

static constexpr const char* kBuild_058a = "41.30-beta";

// IslandQueueSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class IslandQueueSparse {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanStream: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SpanStream {
public:
    explicit SpanStream(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SpanStream() {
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

inline uint32_t hashShardMixStable(const void* data, size_t n, uint32_t seed = 0x4DD8C14Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD99CA491u; k = (k << 11) | (k >> 21); k *= 0x56C5ADC1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x24469C32u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD99CA491u; t = (t << 11) | (t >> 21); t *= 0x56C5ADC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardBufferOrdered: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ShardBufferOrdered {
public:
    explicit ShardBufferOrdered(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ShardBufferOrdered() {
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

// TicketGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TicketGrid {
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

// TicketTableShared: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketTableShared {
public:
    explicit TicketTableShared(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketTableShared() {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xDF30CF48u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB689EAABu; k = (k << 17) | (k >> 15); k *= 0x0D12A4D7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9FB54A90u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB689EAABu; t = (t << 17) | (t >> 15); t *= 0x0D12A4D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixEx(const void* data, size_t n, uint32_t seed = 0xC9A1E3AEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBCF93CF7u; k = (k << 15) | (k >> 17); k *= 0x91C473E7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x10772DCAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBCF93CF7u; t = (t << 15) | (t >> 17); t *= 0x91C473E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMixDense(const void* data, size_t n, uint32_t seed = 0xC1323536u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x056F4F81u; k = (k << 16) | (k >> 16); k *= 0x3F5708FDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9EBED6C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x056F4F81u; t = (t << 16) | (t >> 16); t *= 0x3F5708FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphPoolFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphPoolFast {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class CursorStore {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerTable: reflected CRC table for polynomial 0xC6DE6DD3.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x82262E45u, 0x89F0872Du, 0x0BD6A968u, 0x9E5DD5FDu, 0x1C7BFBB8u,
    0x17AD52D0u, 0x958B7C95u, 0xB107705Du, 0x33215E18u, 0x38F7F770u, 0xBAD1D935u,
    0x2F5AA5A0u, 0xAD7C8BE5u, 0xA6AA228Du, 0x248C0CC8u, 0xEFB23B1Du, 0x6D941558u,
    0x6642BC30u, 0xE4649275u, 0x71EFEEE0u, 0xF3C9C0A5u, 0xF81F69CDu, 0x7A394788u,
    0x5EB54B40u, 0xDC936505u, 0xD745CC6Du, 0x5563E228u, 0xC0E89EBDu, 0x42CEB0F8u,
    0x49181990u, 0xCB3E37D5u, 0x52D8AD9Du, 0xD0FE83D8u, 0xDB282AB0u, 0x590E04F5u,
    0xCC857860u, 0x4EA35625u, 0x4575FF4Du, 0xC753D108u, 0xE3DFDDC0u, 0x61F9F385u,
    0x6A2F5AEDu, 0xE80974A8u, 0x7D82083Du, 0xFFA42678u, 0xF4728F10u, 0x7654A155u,
    0xBD6A9680u, 0x3F4CB8C5u, 0x349A11ADu, 0xB6BC3FE8u, 0x2337437Du, 0xA1116D38u,
    0xAAC7C450u, 0x28E1EA15u, 0x0C6DE6DDu, 0x8E4BC898u, 0x859D61F0u, 0x07BB4FB5u,
    0x92303320u, 0x10161D65u, 0x1BC0B40Du, 0x99E69A48u, 0xA5B15B3Au, 0x2797757Fu,
    0x2C41DC17u, 0xAE67F252u, 0x3BEC8EC7u, 0xB9CAA082u, 0xB21C09EAu, 0x303A27AFu,
    0x14B62B67u, 0x96900522u, 0x9D46AC4Au, 0x1F60820Fu, 0x8AEBFE9Au, 0x08CDD0DFu,
    0x031B79B7u, 0x813D57F2u, 0x4A036027u, 0xC8254E62u, 0xC3F3E70Au, 0x41D5C94Fu,
    0xD45EB5DAu, 0x56789B9Fu, 0x5DAE32F7u, 0xDF881CB2u, 0xFB04107Au, 0x79223E3Fu,
    0x72F49757u, 0xF0D2B912u, 0x6559C587u, 0xE77FEBC2u, 0xECA942AAu, 0x6E8F6CEFu,
    0xF769F6A7u, 0x754FD8E2u, 0x7E99718Au, 0xFCBF5FCFu, 0x6934235Au, 0xEB120D1Fu,
    0xE0C4A477u, 0x62E28A32u, 0x466E86FAu, 0xC448A8BFu, 0xCF9E01D7u, 0x4DB82F92u,
    0xD8335307u, 0x5A157D42u, 0x51C3D42Au, 0xD3E5FA6Fu, 0x18DBCDBAu, 0x9AFDE3FFu,
    0x912B4A97u, 0x130D64D2u, 0x86861847u, 0x04A03602u, 0x0F769F6Au, 0x8D50B12Fu,
    0xA9DCBDE7u, 0x2BFA93A2u, 0x202C3ACAu, 0xA20A148Fu, 0x3781681Au, 0xB5A7465Fu,
    0xBE71EF37u, 0x3C57C172u, 0xC6DE6DD3u, 0x44F84396u, 0x4F2EEAFEu, 0xCD08C4BBu,
    0x5883B82Eu, 0xDAA5966Bu, 0xD1733F03u, 0x53551146u, 0x77D91D8Eu, 0xF5FF33CBu,
    0xFE299AA3u, 0x7C0FB4E6u, 0xE984C873u, 0x6BA2E636u, 0x60744F5Eu, 0xE252611Bu,
    0x296C56CEu, 0xAB4A788Bu, 0xA09CD1E3u, 0x22BAFFA6u, 0xB7318333u, 0x3517AD76u,
    0x3EC1041Eu, 0xBCE72A5Bu, 0x986B2693u, 0x1A4D08D6u, 0x119BA1BEu, 0x93BD8FFBu,
    0x0636F36Eu, 0x8410DD2Bu, 0x8FC67443u, 0x0DE05A06u, 0x9406C04Eu, 0x1620EE0Bu,
    0x1DF64763u, 0x9FD06926u, 0x0A5B15B3u, 0x887D3BF6u, 0x83AB929Eu, 0x018DBCDBu,
    0x2501B013u, 0xA7279E56u, 0xACF1373Eu, 0x2ED7197Bu, 0xBB5C65EEu, 0x397A4BABu,
    0x32ACE2C3u, 0xB08ACC86u, 0x7BB4FB53u, 0xF992D516u, 0xF2447C7Eu, 0x7062523Bu,
    0xE5E92EAEu, 0x67CF00EBu, 0x6C19A983u, 0xEE3F87C6u, 0xCAB38B0Eu, 0x4895A54Bu,
    0x43430C23u, 0xC1652266u, 0x54EE5EF3u, 0xD6C870B6u, 0xDD1ED9DEu, 0x5F38F79Bu,
    0x636F36E9u, 0xE14918ACu, 0xEA9FB1C4u, 0x68B99F81u, 0xFD32E314u, 0x7F14CD51u,
    0x74C26439u, 0xF6E44A7Cu, 0xD26846B4u, 0x504E68F1u, 0x5B98C199u, 0xD9BEEFDCu,
    0x4C359349u, 0xCE13BD0Cu, 0xC5C51464u, 0x47E33A21u, 0x8CDD0DF4u, 0x0EFB23B1u,
    0x052D8AD9u, 0x870BA49Cu, 0x1280D809u, 0x90A6F64Cu, 0x9B705F24u, 0x19567161u,
    0x3DDA7DA9u, 0xBFFC53ECu, 0xB42AFA84u, 0x360CD4C1u, 0xA387A854u, 0x21A18611u,
    0x2A772F79u, 0xA851013Cu, 0x31B79B74u, 0xB391B531u, 0xB8471C59u, 0x3A61321Cu,
    0xAFEA4E89u, 0x2DCC60CCu, 0x261AC9A4u, 0xA43CE7E1u, 0x80B0EB29u, 0x0296C56Cu,
    0x09406C04u, 0x8B664241u, 0x1EED3ED4u, 0x9CCB1091u, 0x971DB9F9u, 0x153B97BCu,
    0xDE05A069u, 0x5C238E2Cu, 0x57F52744u, 0xD5D30901u, 0x40587594u, 0xC27E5BD1u,
    0xC9A8F2B9u, 0x4B8EDCFCu, 0x6F02D034u, 0xED24FE71u, 0xE6F25719u, 0x64D4795Cu,
    0xF15F05C9u, 0x73792B8Cu, 0x78AF82E4u, 0xFA89ACA1u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class FrameAllocator {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ShardQueue: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ShardQueue {
public:
    explicit ShardQueue(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ShardQueue() {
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

// BatchReaderShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class BatchReaderShared {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneRingFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class LaneRingFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellStream: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class CellStream {
public:
    explicit CellStream(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~CellStream() {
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

// SpanTableLocal: reflected CRC table for polynomial 0xF040E19D.
static const uint32_t kSpanTableLocal[256] = {
    0x00000000u, 0x4193CDE0u, 0x83279BC0u, 0xC2B45620u, 0xE6CEF4BBu, 0xA75D395Bu,
    0x65E96F7Bu, 0x247AA29Bu, 0x2D1C2A4Du, 0x6C8FE7ADu, 0xAE3BB18Du, 0xEFA87C6Du,
    0xCBD2DEF6u, 0x8A411316u, 0x48F54536u, 0x096688D6u, 0x5A38549Au, 0x1BAB997Au,
    0xD91FCF5Au, 0x988C02BAu, 0xBCF6A021u, 0xFD656DC1u, 0x3FD13BE1u, 0x7E42F601u,
    0x77247ED7u, 0x36B7B337u, 0xF403E517u, 0xB59028F7u, 0x91EA8A6Cu, 0xD079478Cu,
    0x12CD11ACu, 0x535EDC4Cu, 0xB470A934u, 0xF5E364D4u, 0x375732F4u, 0x76C4FF14u,
    0x52BE5D8Fu, 0x132D906Fu, 0xD199C64Fu, 0x900A0BAFu, 0x996C8379u, 0xD8FF4E99u,
    0x1A4B18B9u, 0x5BD8D559u, 0x7FA277C2u, 0x3E31BA22u, 0xFC85EC02u, 0xBD1621E2u,
    0xEE48FDAEu, 0xAFDB304Eu, 0x6D6F666Eu, 0x2CFCAB8Eu, 0x08860915u, 0x4915C4F5u,
    0x8BA192D5u, 0xCA325F35u, 0xC354D7E3u, 0x82C71A03u, 0x40734C23u, 0x01E081C3u,
    0x259A2358u, 0x6409EEB8u, 0xA6BDB898u, 0xE72E7578u, 0x88609153u, 0xC9F35CB3u,
    0x0B470A93u, 0x4AD4C773u, 0x6EAE65E8u, 0x2F3DA808u, 0xED89FE28u, 0xAC1A33C8u,
    0xA57CBB1Eu, 0xE4EF76FEu, 0x265B20DEu, 0x67C8ED3Eu, 0x43B24FA5u, 0x02218245u,
    0xC095D465u, 0x81061985u, 0xD258C5C9u, 0x93CB0829u, 0x517F5E09u, 0x10EC93E9u,
    0x34963172u, 0x7505FC92u, 0xB7B1AAB2u, 0xF6226752u, 0xFF44EF84u, 0xBED72264u,
    0x7C637444u, 0x3DF0B9A4u, 0x198A1B3Fu, 0x5819D6DFu, 0x9AAD80FFu, 0xDB3E4D1Fu,
    0x3C103867u, 0x7D83F587u, 0xBF37A3A7u, 0xFEA46E47u, 0xDADECCDCu, 0x9B4D013Cu,
    0x59F9571Cu, 0x186A9AFCu, 0x110C122Au, 0x509FDFCAu, 0x922B89EAu, 0xD3B8440Au,
    0xF7C2E691u, 0xB6512B71u, 0x74E57D51u, 0x3576B0B1u, 0x66286CFDu, 0x27BBA11Du,
    0xE50FF73Du, 0xA49C3ADDu, 0x80E69846u, 0xC17555A6u, 0x03C10386u, 0x4252CE66u,
    0x4B3446B0u, 0x0AA78B50u, 0xC813DD70u, 0x89801090u, 0xADFAB20Bu, 0xEC697FEBu,
    0x2EDD29CBu, 0x6F4EE42Bu, 0xF040E19Du, 0xB1D32C7Du, 0x73677A5Du, 0x32F4B7BDu,
    0x168E1526u, 0x571DD8C6u, 0x95A98EE6u, 0xD43A4306u, 0xDD5CCBD0u, 0x9CCF0630u,
    0x5E7B5010u, 0x1FE89DF0u, 0x3B923F6Bu, 0x7A01F28Bu, 0xB8B5A4ABu, 0xF926694Bu,
    0xAA78B507u, 0xEBEB78E7u, 0x295F2EC7u, 0x68CCE327u, 0x4CB641BCu, 0x0D258C5Cu,
    0xCF91DA7Cu, 0x8E02179Cu, 0x87649F4Au, 0xC6F752AAu, 0x0443048Au, 0x45D0C96Au,
    0x61AA6BF1u, 0x2039A611u, 0xE28DF031u, 0xA31E3DD1u, 0x443048A9u, 0x05A38549u,
    0xC717D369u, 0x86841E89u, 0xA2FEBC12u, 0xE36D71F2u, 0x21D927D2u, 0x604AEA32u,
    0x692C62E4u, 0x28BFAF04u, 0xEA0BF924u, 0xAB9834C4u, 0x8FE2965Fu, 0xCE715BBFu,
    0x0CC50D9Fu, 0x4D56C07Fu, 0x1E081C33u, 0x5F9BD1D3u, 0x9D2F87F3u, 0xDCBC4A13u,
    0xF8C6E888u, 0xB9552568u, 0x7BE17348u, 0x3A72BEA8u, 0x3314367Eu, 0x7287FB9Eu,
    0xB033ADBEu, 0xF1A0605Eu, 0xD5DAC2C5u, 0x94490F25u, 0x56FD5905u, 0x176E94E5u,
    0x782070CEu, 0x39B3BD2Eu, 0xFB07EB0Eu, 0xBA9426EEu, 0x9EEE8475u, 0xDF7D4995u,
    0x1DC91FB5u, 0x5C5AD255u, 0x553C5A83u, 0x14AF9763u, 0xD61BC143u, 0x97880CA3u,
    0xB3F2AE38u, 0xF26163D8u, 0x30D535F8u, 0x7146F818u, 0x22182454u, 0x638BE9B4u,
    0xA13FBF94u, 0xE0AC7274u, 0xC4D6D0EFu, 0x85451D0Fu, 0x47F14B2Fu, 0x066286CFu,
    0x0F040E19u, 0x4E97C3F9u, 0x8C2395D9u, 0xCDB05839u, 0xE9CAFAA2u, 0xA8593742u,
    0x6AED6162u, 0x2B7EAC82u, 0xCC50D9FAu, 0x8DC3141Au, 0x4F77423Au, 0x0EE48FDAu,
    0x2A9E2D41u, 0x6B0DE0A1u, 0xA9B9B681u, 0xE82A7B61u, 0xE14CF3B7u, 0xA0DF3E57u,
    0x626B6877u, 0x23F8A597u, 0x0782070Cu, 0x4611CAECu, 0x84A59CCCu, 0xC536512Cu,
    0x96688D60u, 0xD7FB4080u, 0x154F16A0u, 0x54DCDB40u, 0x70A679DBu, 0x3135B43Bu,
    0xF381E21Bu, 0xB2122FFBu, 0xBB74A72Du, 0xFAE76ACDu, 0x38533CEDu, 0x79C0F10Du,
    0x5DBA5396u, 0x1C299E76u, 0xDE9DC856u, 0x9F0E05B6u,
};
inline uint32_t crcSpanTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileAllocator {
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

enum class BoneModeMt : uint16_t {
    Dirty = 0,
    Reliable = 4,
    Ordered = 2,
    Kinematic = 3,
    Stalled = 5,
    Staged = 6,
    Retired = 7,
    Locked = 28,
    Duplicate = 16,
    Authoritative = 36,
    Looping = 20,
    Predicted = 44,
    Clean = 24,
    Visible = 52,
    None = 14,
    Sequenced = 60,
    Queued = 32,
    Shared = 17,
    Resolved = 18,
    Trigger = 76,
    Lost = 40,
    OneShot = 21,
    Late = 22,
    Open = 23,
    Resident = 96,
    Interpolated = 25,
    Sleeping = 53,
    Awake = 27,
    Evicted = 56,
    Unreliable = 116,
    Static = 30,
    Acked = 31,
    Draining = 33
};
inline const char* toString(BoneModeMt v) {
    switch (v) {
        case BoneModeMt::Dirty: return "Dirty";
        case BoneModeMt::Reliable: return "Reliable";
        case BoneModeMt::Ordered: return "Ordered";
        case BoneModeMt::Kinematic: return "Kinematic";
        case BoneModeMt::Stalled: return "Stalled";
        case BoneModeMt::Staged: return "Staged";
        case BoneModeMt::Retired: return "Retired";
        case BoneModeMt::Locked: return "Locked";
        case BoneModeMt::Duplicate: return "Duplicate";
        case BoneModeMt::Authoritative: return "Authoritative";
        case BoneModeMt::Looping: return "Looping";
        case BoneModeMt::Predicted: return "Predicted";
        case BoneModeMt::Clean: return "Clean";
        case BoneModeMt::Visible: return "Visible";
        case BoneModeMt::None: return "None";
        case BoneModeMt::Sequenced: return "Sequenced";
        case BoneModeMt::Queued: return "Queued";
        case BoneModeMt::Shared: return "Shared";
        case BoneModeMt::Resolved: return "Resolved";
        case BoneModeMt::Trigger: return "Trigger";
        case BoneModeMt::Lost: return "Lost";
        case BoneModeMt::OneShot: return "OneShot";
        case BoneModeMt::Late: return "Late";
        case BoneModeMt::Open: return "Open";
        case BoneModeMt::Resident: return "Resident";
        case BoneModeMt::Interpolated: return "Interpolated";
        case BoneModeMt::Sleeping: return "Sleeping";
        case BoneModeMt::Awake: return "Awake";
        case BoneModeMt::Evicted: return "Evicted";
        case BoneModeMt::Unreliable: return "Unreliable";
        case BoneModeMt::Static: return "Static";
        case BoneModeMt::Acked: return "Acked";
        case BoneModeMt::Draining: return "Draining";
    }
    return "?";
}

// ChunkVecSparse: 3-component vector helpers.
struct ChunkVecSparse { float x, y, z; };
inline ChunkVecSparse operator+(ChunkVecSparse a, ChunkVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecSparse operator-(ChunkVecSparse a, ChunkVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecSparse operator*(ChunkVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecSparse a, ChunkVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecSparse cross(ChunkVecSparse a, ChunkVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecSparse a) { return std::sqrt(dot(a, a)); }
inline ChunkVecSparse normalize(ChunkVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecSparse{0, 0, 0}; }
inline ChunkVecSparse lerp(ChunkVecSparse a, ChunkVecSparse b, float t) { return a + (b - a) * t; }

// ContactIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ContactIndex {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
