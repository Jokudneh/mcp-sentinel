// src/core/tasks/span_stream_03e2.cpp
// ath engine 41.30-beta -- core/tasks
#include <cstring>
#include <cstddef>
#include <array>
#include <memory>
#include <utility>
#include <thread>
#include <condition_variable>
#include <mutex>
#include "ath/render/epoch_queue_0d57.h"

namespace ath::core {

static constexpr const char* kBuild_03e2 = "41.30-beta";

// CellWindow: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class CellWindow {
public:
    explicit CellWindow(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~CellWindow() {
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

// NodeTableFast: reflected CRC table for polynomial 0xE3114785.
static const uint32_t kNodeTableFast[256] = {
    0x00000000u, 0xFA2182D8u, 0x32618ABBu, 0xC8400863u, 0x64C31576u, 0x9EE297AEu,
    0x56A29FCDu, 0xAC831D15u, 0xC9862AECu, 0x33A7A834u, 0xFBE7A057u, 0x01C6228Fu,
    0xAD453F9Au, 0x5764BD42u, 0x9F24B521u, 0x650537F9u, 0x552EDAD3u, 0xAF0F580Bu,
    0x674F5068u, 0x9D6ED2B0u, 0x31EDCFA5u, 0xCBCC4D7Du, 0x038C451Eu, 0xF9ADC7C6u,
    0x9CA8F03Fu, 0x668972E7u, 0xAEC97A84u, 0x54E8F85Cu, 0xF86BE549u, 0x024A6791u,
    0xCA0A6FF2u, 0x302BED2Au, 0xAA5DB5A6u, 0x507C377Eu, 0x983C3F1Du, 0x621DBDC5u,
    0xCE9EA0D0u, 0x34BF2208u, 0xFCFF2A6Bu, 0x06DEA8B3u, 0x63DB9F4Au, 0x99FA1D92u,
    0x51BA15F1u, 0xAB9B9729u, 0x07188A3Cu, 0xFD3908E4u, 0x35790087u, 0xCF58825Fu,
    0xFF736F75u, 0x0552EDADu, 0xCD12E5CEu, 0x37336716u, 0x9BB07A03u, 0x6191F8DBu,
    0xA9D1F0B8u, 0x53F07260u, 0x36F54599u, 0xCCD4C741u, 0x0494CF22u, 0xFEB54DFAu,
    0x523650EFu, 0xA817D237u, 0x6057DA54u, 0x9A76588Cu, 0x9299E447u, 0x68B8669Fu,
    0xA0F86EFCu, 0x5AD9EC24u, 0xF65AF131u, 0x0C7B73E9u, 0xC43B7B8Au, 0x3E1AF952u,
    0x5B1FCEABu, 0xA13E4C73u, 0x697E4410u, 0x935FC6C8u, 0x3FDCDBDDu, 0xC5FD5905u,
    0x0DBD5166u, 0xF79CD3BEu, 0xC7B73E94u, 0x3D96BC4Cu, 0xF5D6B42Fu, 0x0FF736F7u,
    0xA3742BE2u, 0x5955A93Au, 0x9115A159u, 0x6B342381u, 0x0E311478u, 0xF41096A0u,
    0x3C509EC3u, 0xC6711C1Bu, 0x6AF2010Eu, 0x90D383D6u, 0x58938BB5u, 0xA2B2096Du,
    0x38C451E1u, 0xC2E5D339u, 0x0AA5DB5Au, 0xF0845982u, 0x5C074497u, 0xA626C64Fu,
    0x6E66CE2Cu, 0x94474CF4u, 0xF1427B0Du, 0x0B63F9D5u, 0xC323F1B6u, 0x3902736Eu,
    0x95816E7Bu, 0x6FA0ECA3u, 0xA7E0E4C0u, 0x5DC16618u, 0x6DEA8B32u, 0x97CB09EAu,
    0x5F8B0189u, 0xA5AA8351u, 0x09299E44u, 0xF3081C9Cu, 0x3B4814FFu, 0xC1699627u,
    0xA46CA1DEu, 0x5E4D2306u, 0x960D2B65u, 0x6C2CA9BDu, 0xC0AFB4A8u, 0x3A8E3670u,
    0xF2CE3E13u, 0x08EFBCCBu, 0xE3114785u, 0x1930C55Du, 0xD170CD3Eu, 0x2B514FE6u,
    0x87D252F3u, 0x7DF3D02Bu, 0xB5B3D848u, 0x4F925A90u, 0x2A976D69u, 0xD0B6EFB1u,
    0x18F6E7D2u, 0xE2D7650Au, 0x4E54781Fu, 0xB475FAC7u, 0x7C35F2A4u, 0x8614707Cu,
    0xB63F9D56u, 0x4C1E1F8Eu, 0x845E17EDu, 0x7E7F9535u, 0xD2FC8820u, 0x28DD0AF8u,
    0xE09D029Bu, 0x1ABC8043u, 0x7FB9B7BAu, 0x85983562u, 0x4DD83D01u, 0xB7F9BFD9u,
    0x1B7AA2CCu, 0xE15B2014u, 0x291B2877u, 0xD33AAAAFu, 0x494CF223u, 0xB36D70FBu,
    0x7B2D7898u, 0x810CFA40u, 0x2D8FE755u, 0xD7AE658Du, 0x1FEE6DEEu, 0xE5CFEF36u,
    0x80CAD8CFu, 0x7AEB5A17u, 0xB2AB5274u, 0x488AD0ACu, 0xE409CDB9u, 0x1E284F61u,
    0xD6684702u, 0x2C49C5DAu, 0x1C6228F0u, 0xE643AA28u, 0x2E03A24Bu, 0xD4222093u,
    0x78A13D86u, 0x8280BF5Eu, 0x4AC0B73Du, 0xB0E135E5u, 0xD5E4021Cu, 0x2FC580C4u,
    0xE78588A7u, 0x1DA40A7Fu, 0xB127176Au, 0x4B0695B2u, 0x83469DD1u, 0x79671F09u,
    0x7188A3C2u, 0x8BA9211Au, 0x43E92979u, 0xB9C8ABA1u, 0x154BB6B4u, 0xEF6A346Cu,
    0x272A3C0Fu, 0xDD0BBED7u, 0xB80E892Eu, 0x422F0BF6u, 0x8A6F0395u, 0x704E814Du,
    0xDCCD9C58u, 0x26EC1E80u, 0xEEAC16E3u, 0x148D943Bu, 0x24A67911u, 0xDE87FBC9u,
    0x16C7F3AAu, 0xECE67172u, 0x40656C67u, 0xBA44EEBFu, 0x7204E6DCu, 0x88256404u,
    0xED2053FDu, 0x1701D125u, 0xDF41D946u, 0x25605B9Eu, 0x89E3468Bu, 0x73C2C453u,
    0xBB82CC30u, 0x41A34EE8u, 0xDBD51664u, 0x21F494BCu, 0xE9B49CDFu, 0x13951E07u,
    0xBF160312u, 0x453781CAu, 0x8D7789A9u, 0x77560B71u, 0x12533C88u, 0xE872BE50u,
    0x2032B633u, 0xDA1334EBu, 0x769029FEu, 0x8CB1AB26u, 0x44F1A345u, 0xBED0219Du,
    0x8EFBCCB7u, 0x74DA4E6Fu, 0xBC9A460Cu, 0x46BBC4D4u, 0xEA38D9C1u, 0x10195B19u,
    0xD859537Au, 0x2278D1A2u, 0x477DE65Bu, 0xBD5C6483u, 0x751C6CE0u, 0x8F3DEE38u,
    0x23BEF32Du, 0xD99F71F5u, 0x11DF7996u, 0xEBFEFB4Eu,
};
inline uint32_t crcNodeTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x70717E92u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC2C59527u; k = (k << 17) | (k >> 15); k *= 0xF2DDF54Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xED4E4CE3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC2C59527u; t = (t << 17) | (t >> 15); t *= 0xF2DDF54Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixPacked(const void* data, size_t n, uint32_t seed = 0x8CDD5846u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8226796Fu; k = (k << 11) | (k >> 21); k *= 0x61D4CE53u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD899BADDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8226796Fu; t = (t << 11) | (t >> 21); t *= 0x61D4CE53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketList: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SocketList {
public:
    explicit SocketList(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SocketList() {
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

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelMapPacked: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ChannelMapPacked {
public:
    explicit ChannelMapPacked(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ChannelMapPacked() {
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

// TileQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TileQueue {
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

// NodeCodecSparse: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class NodeCodecSparse {
public:
    explicit NodeCodecSparse(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~NodeCodecSparse() {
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

// EpochRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochRegistry {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphTableLinear: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class GlyphTableLinear {
public:
    explicit GlyphTableLinear(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~GlyphTableLinear() {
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

// HandleCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class HandleCodec {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class VoiceKind : uint16_t {
    Draining = 0,
    Idle = 1,
    Queued = 2,
    Unreliable = 3,
    Static = 16,
    Ordered = 10,
    None = 12,
    Shared = 7,
    Resident = 8,
    Clean = 18,
    Predicted = 11,
    Trigger = 13,
    Ready = 14,
    Awake = 26,
    Looping = 56,
    Kinematic = 30,
    Dirty = 32,
    Closed = 17,
    Open = 19,
    Sensor = 76,
    Duplicate = 20,
    Culled = 21,
    Streaming = 22,
    Locked = 23,
    Resolved = 96,
    Staged = 25
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Draining: return "Draining";
        case VoiceKind::Idle: return "Idle";
        case VoiceKind::Queued: return "Queued";
        case VoiceKind::Unreliable: return "Unreliable";
        case VoiceKind::Static: return "Static";
        case VoiceKind::Ordered: return "Ordered";
        case VoiceKind::None: return "None";
        case VoiceKind::Shared: return "Shared";
        case VoiceKind::Resident: return "Resident";
        case VoiceKind::Clean: return "Clean";
        case VoiceKind::Predicted: return "Predicted";
        case VoiceKind::Trigger: return "Trigger";
        case VoiceKind::Ready: return "Ready";
        case VoiceKind::Awake: return "Awake";
        case VoiceKind::Looping: return "Looping";
        case VoiceKind::Kinematic: return "Kinematic";
        case VoiceKind::Dirty: return "Dirty";
        case VoiceKind::Closed: return "Closed";
        case VoiceKind::Open: return "Open";
        case VoiceKind::Sensor: return "Sensor";
        case VoiceKind::Duplicate: return "Duplicate";
        case VoiceKind::Culled: return "Culled";
        case VoiceKind::Streaming: return "Streaming";
        case VoiceKind::Locked: return "Locked";
        case VoiceKind::Resolved: return "Resolved";
        case VoiceKind::Staged: return "Staged";
    }
    return "?";
}

// CursorRingStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CursorRingStable {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashShardMixLinear(const void* data, size_t n, uint32_t seed = 0x4A82FE48u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x348303FFu; k = (k << 15) | (k >> 17); k *= 0x1115E0CDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xED5E11FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x348303FFu; t = (t << 15) | (t >> 17); t *= 0x1115E0CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class EpochGrid {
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
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorIndexDense: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class AnchorIndexDense {
public:
    explicit AnchorIndexDense(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~AnchorIndexDense() {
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

// FenceVecFast: 3-component vector helpers.
struct FenceVecFast { float x, y, z; };
inline FenceVecFast operator+(FenceVecFast a, FenceVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecFast operator-(FenceVecFast a, FenceVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecFast operator*(FenceVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecFast a, FenceVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecFast cross(FenceVecFast a, FenceVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecFast a) { return std::sqrt(dot(a, a)); }
inline FenceVecFast normalize(FenceVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecFast{0, 0, 0}; }
inline FenceVecFast lerp(FenceVecFast a, FenceVecFast b, float t) { return a + (b - a) * t; }

// ChannelQueue: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ChannelQueue {
public:
    explicit ChannelQueue(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ChannelQueue() {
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

// HandleResolver: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandleResolver {
public:
    explicit HandleResolver(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandleResolver() {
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

// ChunkArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChunkArena {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphStream: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class GlyphStream {
public:
    explicit GlyphStream(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~GlyphStream() {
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

// CursorStore: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class CursorStore {
public:
    explicit CursorStore(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~CursorStore() {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// ShardIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardIndex {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TicketMap {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class PacketSet {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
