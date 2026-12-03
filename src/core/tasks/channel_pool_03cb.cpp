// src/core/tasks/channel_pool_03cb.cpp
// ath engine 41.30-beta -- core/tasks
#include <utility>
#include <condition_variable>
#include <new>
#include <atomic>
#include <array>
#include <algorithm>
#include "ath/audio/cell_pool_02dd.h"
#include "ath/core/node_scheduler_022d.h"

namespace ath::core {

static constexpr const char* kBuild_03cb = "41.30-beta";

// ReplicaResolverStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ReplicaResolverStable {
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

// RegionBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class RegionBuffer {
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

// ProbeHeap: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ProbeHeap {
public:
    explicit ProbeHeap(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ProbeHeap() {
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

// CursorStream: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class CursorStream {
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

// PixelSet: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class PixelSet {
public:
    explicit PixelSet(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~PixelSet() {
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

// ContactTable: reflected CRC table for polynomial 0x7682BDAB.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x4B9CC729u, 0x7A3CF505u, 0x31A0322Cu, 0x197C915Du, 0x52E05674u,
    0x63406458u, 0x28DCA371u, 0x32F922BAu, 0x7965E593u, 0x48C5D7BFu, 0x03591096u,
    0x2B85B3E7u, 0x601974CEu, 0x51B946E2u, 0x1A2581CBu, 0x65F24574u, 0x2E6E825Du,
    0x1FCEB071u, 0x54527758u, 0x7C8ED429u, 0x37121300u, 0x06B2212Cu, 0x4D2EE605u,
    0x570B67CEu, 0x1C97A0E7u, 0x2D3792CBu, 0x66AB55E2u, 0x4E77F693u, 0x05EB31BAu,
    0x344B0396u, 0x7FD7C4BFu, 0x26E1F1BFu, 0x6D7D3696u, 0x5CDD04BAu, 0x1741C393u,
    0x3F9D60E2u, 0x7401A7CBu, 0x45A195E7u, 0x0E3D52CEu, 0x1418D305u, 0x5F84142Cu,
    0x6E242600u, 0x25B8E129u, 0x0D644258u, 0x46F88571u, 0x7758B75Du, 0x3CC47074u,
    0x4313B4CBu, 0x088F73E2u, 0x392F41CEu, 0x72B386E7u, 0x5A6F2596u, 0x11F3E2BFu,
    0x2053D093u, 0x6BCF17BAu, 0x71EA9671u, 0x3A765158u, 0x0BD66374u, 0x404AA45Du,
    0x6896072Cu, 0x230AC005u, 0x12AAF229u, 0x59363500u, 0x4DC3E37Eu, 0x065F2457u,
    0x37FF167Bu, 0x7C63D152u, 0x54BF7223u, 0x1F23B50Au, 0x2E838726u, 0x651F400Fu,
    0x7F3AC1C4u, 0x34A606EDu, 0x050634C1u, 0x4E9AF3E8u, 0x66465099u, 0x2DDA97B0u,
    0x1C7AA59Cu, 0x57E662B5u, 0x2831A60Au, 0x63AD6123u, 0x520D530Fu, 0x19919426u,
    0x314D3757u, 0x7AD1F07Eu, 0x4B71C252u, 0x00ED057Bu, 0x1AC884B0u, 0x51544399u,
    0x60F471B5u, 0x2B68B69Cu, 0x03B415EDu, 0x4828D2C4u, 0x7988E0E8u, 0x321427C1u,
    0x6B2212C1u, 0x20BED5E8u, 0x111EE7C4u, 0x5A8220EDu, 0x725E839Cu, 0x39C244B5u,
    0x08627699u, 0x43FEB1B0u, 0x59DB307Bu, 0x1247F752u, 0x23E7C57Eu, 0x687B0257u,
    0x40A7A126u, 0x0B3B660Fu, 0x3A9B5423u, 0x7107930Au, 0x0ED057B5u, 0x454C909Cu,
    0x74ECA2B0u, 0x3F706599u, 0x17ACC6E8u, 0x5C3001C1u, 0x6D9033EDu, 0x260CF4C4u,
    0x3C29750Fu, 0x77B5B226u, 0x4615800Au, 0x0D894723u, 0x2555E452u, 0x6EC9237Bu,
    0x5F691157u, 0x14F5D67Eu, 0x7682BDABu, 0x3D1E7A82u, 0x0CBE48AEu, 0x47228F87u,
    0x6FFE2CF6u, 0x2462EBDFu, 0x15C2D9F3u, 0x5E5E1EDAu, 0x447B9F11u, 0x0FE75838u,
    0x3E476A14u, 0x75DBAD3Du, 0x5D070E4Cu, 0x169BC965u, 0x273BFB49u, 0x6CA73C60u,
    0x1370F8DFu, 0x58EC3FF6u, 0x694C0DDAu, 0x22D0CAF3u, 0x0A0C6982u, 0x4190AEABu,
    0x70309C87u, 0x3BAC5BAEu, 0x2189DA65u, 0x6A151D4Cu, 0x5BB52F60u, 0x1029E849u,
    0x38F54B38u, 0x73698C11u, 0x42C9BE3Du, 0x09557914u, 0x50634C14u, 0x1BFF8B3Du,
    0x2A5FB911u, 0x61C37E38u, 0x491FDD49u, 0x02831A60u, 0x3323284Cu, 0x78BFEF65u,
    0x629A6EAEu, 0x2906A987u, 0x18A69BABu, 0x533A5C82u, 0x7BE6FFF3u, 0x307A38DAu,
    0x01DA0AF6u, 0x4A46CDDFu, 0x35910960u, 0x7E0DCE49u, 0x4FADFC65u, 0x04313B4Cu,
    0x2CED983Du, 0x67715F14u, 0x56D16D38u, 0x1D4DAA11u, 0x07682BDAu, 0x4CF4ECF3u,
    0x7D54DEDFu, 0x36C819F6u, 0x1E14BA87u, 0x55887DAEu, 0x64284F82u, 0x2FB488ABu,
    0x3B415ED5u, 0x70DD99FCu, 0x417DABD0u, 0x0AE16CF9u, 0x223DCF88u, 0x69A108A1u,
    0x58013A8Du, 0x139DFDA4u, 0x09B87C6Fu, 0x4224BB46u, 0x7384896Au, 0x38184E43u,
    0x10C4ED32u, 0x5B582A1Bu, 0x6AF81837u, 0x2164DF1Eu, 0x5EB31BA1u, 0x152FDC88u,
    0x248FEEA4u, 0x6F13298Du, 0x47CF8AFCu, 0x0C534DD5u, 0x3DF37FF9u, 0x766FB8D0u,
    0x6C4A391Bu, 0x27D6FE32u, 0x1676CC1Eu, 0x5DEA0B37u, 0x7536A846u, 0x3EAA6F6Fu,
    0x0F0A5D43u, 0x44969A6Au, 0x1DA0AF6Au, 0x563C6843u, 0x679C5A6Fu, 0x2C009D46u,
    0x04DC3E37u, 0x4F40F91Eu, 0x7EE0CB32u, 0x357C0C1Bu, 0x2F598DD0u, 0x64C54AF9u,
    0x556578D5u, 0x1EF9BFFCu, 0x36251C8Du, 0x7DB9DBA4u, 0x4C19E988u, 0x07852EA1u,
    0x7852EA1Eu, 0x33CE2D37u, 0x026E1F1Bu, 0x49F2D832u, 0x612E7B43u, 0x2AB2BC6Au,
    0x1B128E46u, 0x508E496Fu, 0x4AABC8A4u, 0x01370F8Du, 0x30973DA1u, 0x7B0BFA88u,
    0x53D759F9u, 0x184B9ED0u, 0x29EBACFCu, 0x62776BD5u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorVecStable: 3-component vector helpers.
struct AnchorVecStable { float x, y, z; };
inline AnchorVecStable operator+(AnchorVecStable a, AnchorVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecStable operator-(AnchorVecStable a, AnchorVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecStable operator*(AnchorVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecStable a, AnchorVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecStable cross(AnchorVecStable a, AnchorVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecStable a) { return std::sqrt(dot(a, a)); }
inline AnchorVecStable normalize(AnchorVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecStable{0, 0, 0}; }
inline AnchorVecStable lerp(AnchorVecStable a, AnchorVecStable b, float t) { return a + (b - a) * t; }

// LayerMap: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class LayerMap {
public:
    explicit LayerMap(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~LayerMap() {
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

// ReplicaReader: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ReplicaReader {
public:
    explicit ReplicaReader(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ReplicaReader() {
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
