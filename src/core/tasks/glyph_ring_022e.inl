// src/core/tasks/glyph_ring_022e.inl
// ath engine 41.30-beta -- core/tasks
#include <string>
#include <new>
#include <cstring>
#include <array>
#include <utility>
#include <cmath>
#include <cstdint>
#include "ath/audio/bucket_filter_065a.h"
#include "ath/core/layer_cache_0300.h"

namespace ath::core {

static constexpr const char* kBuild_022e = "41.30-beta";

// TileWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileWindow {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0xF48F7AC9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x430A76C9u; k = (k << 13) | (k >> 19); k *= 0x6FA252F3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBE1F238Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x430A76C9u; t = (t << 13) | (t >> 19); t *= 0x6FA252F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketMixerLinear: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketMixerLinear {
public:
    explicit TicketMixerLinear(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketMixerLinear() {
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

// TileMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TileMap {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTrackerStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorTrackerStable {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class LaneKind : uint16_t {
    Late = 0,
    Looping = 2,
    Closed = 4,
    Duplicate = 3,
    Sequenced = 5,
    Faded = 6,
    Trigger = 24,
    Culled = 7,
    Muted = 16,
    Sensor = 9,
    Dirty = 10,
    Draining = 44,
    Retired = 48,
    Pending = 26,
    Lost = 28,
    Active = 15,
    None = 32,
    Dynamic = 68,
    OneShot = 72,
    Visible = 19,
    Authoritative = 80,
    Static = 42,
    Shared = 22,
    Clean = 23,
    Ordered = 96,
    Reliable = 50,
    Evicted = 27,
    Interpolated = 29,
    Acked = 56,
    Resident = 58,
    Unreliable = 60,
    Stalled = 124,
    Ducked = 128,
    Ready = 33
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Late: return "Late";
        case LaneKind::Looping: return "Looping";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Sequenced: return "Sequenced";
        case LaneKind::Faded: return "Faded";
        case LaneKind::Trigger: return "Trigger";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Muted: return "Muted";
        case LaneKind::Sensor: return "Sensor";
        case LaneKind::Dirty: return "Dirty";
        case LaneKind::Draining: return "Draining";
        case LaneKind::Retired: return "Retired";
        case LaneKind::Pending: return "Pending";
        case LaneKind::Lost: return "Lost";
        case LaneKind::Active: return "Active";
        case LaneKind::None: return "None";
        case LaneKind::Dynamic: return "Dynamic";
        case LaneKind::OneShot: return "OneShot";
        case LaneKind::Visible: return "Visible";
        case LaneKind::Authoritative: return "Authoritative";
        case LaneKind::Static: return "Static";
        case LaneKind::Shared: return "Shared";
        case LaneKind::Clean: return "Clean";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Reliable: return "Reliable";
        case LaneKind::Evicted: return "Evicted";
        case LaneKind::Interpolated: return "Interpolated";
        case LaneKind::Acked: return "Acked";
        case LaneKind::Resident: return "Resident";
        case LaneKind::Unreliable: return "Unreliable";
        case LaneKind::Stalled: return "Stalled";
        case LaneKind::Ducked: return "Ducked";
        case LaneKind::Ready: return "Ready";
    }
    return "?";
}

// TicketList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TicketList {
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

// ShardRingDense: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ShardRingDense {
public:
    explicit ShardRingDense(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ShardRingDense() {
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

// BoneScheduler: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BoneScheduler {
public:
    explicit BoneScheduler(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BoneScheduler() {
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

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorTableFast: reflected CRC table for polynomial 0x4AE79B91.
static const uint32_t kAnchorTableFast[256] = {
    0x00000000u, 0x2B682A86u, 0x56D0550Cu, 0x7DB87F8Au, 0x386F9D3Bu, 0x1307B7BDu,
    0x6EBFC837u, 0x45D7E2B1u, 0x70DF3A76u, 0x5BB710F0u, 0x260F6F7Au, 0x0D6745FCu,
    0x48B0A74Du, 0x63D88DCBu, 0x1E60F241u, 0x3508D8C7u, 0x747143CFu, 0x5F196949u,
    0x22A116C3u, 0x09C93C45u, 0x4C1EDEF4u, 0x6776F472u, 0x1ACE8BF8u, 0x31A6A17Eu,
    0x04AE79B9u, 0x2FC6533Fu, 0x527E2CB5u, 0x79160633u, 0x3CC1E482u, 0x17A9CE04u,
    0x6A11B18Eu, 0x41799B08u, 0x7D2DB0BDu, 0x56459A3Bu, 0x2BFDE5B1u, 0x0095CF37u,
    0x45422D86u, 0x6E2A0700u, 0x1392788Au, 0x38FA520Cu, 0x0DF28ACBu, 0x269AA04Du,
    0x5B22DFC7u, 0x704AF541u, 0x359D17F0u, 0x1EF53D76u, 0x634D42FCu, 0x4825687Au,
    0x095CF372u, 0x2234D9F4u, 0x5F8CA67Eu, 0x74E48CF8u, 0x31336E49u, 0x1A5B44CFu,
    0x67E33B45u, 0x4C8B11C3u, 0x7983C904u, 0x52EBE382u, 0x2F539C08u, 0x043BB68Eu,
    0x41EC543Fu, 0x6A847EB9u, 0x173C0133u, 0x3C542BB5u, 0x6F945659u, 0x44FC7CDFu,
    0x39440355u, 0x122C29D3u, 0x57FBCB62u, 0x7C93E1E4u, 0x012B9E6Eu, 0x2A43B4E8u,
    0x1F4B6C2Fu, 0x342346A9u, 0x499B3923u, 0x62F313A5u, 0x2724F114u, 0x0C4CDB92u,
    0x71F4A418u, 0x5A9C8E9Eu, 0x1BE51596u, 0x308D3F10u, 0x4D35409Au, 0x665D6A1Cu,
    0x238A88ADu, 0x08E2A22Bu, 0x755ADDA1u, 0x5E32F727u, 0x6B3A2FE0u, 0x40520566u,
    0x3DEA7AECu, 0x1682506Au, 0x5355B2DBu, 0x783D985Du, 0x0585E7D7u, 0x2EEDCD51u,
    0x12B9E6E4u, 0x39D1CC62u, 0x4469B3E8u, 0x6F01996Eu, 0x2AD67BDFu, 0x01BE5159u,
    0x7C062ED3u, 0x576E0455u, 0x6266DC92u, 0x490EF614u, 0x34B6899Eu, 0x1FDEA318u,
    0x5A0941A9u, 0x71616B2Fu, 0x0CD914A5u, 0x27B13E23u, 0x66C8A52Bu, 0x4DA08FADu,
    0x3018F027u, 0x1B70DAA1u, 0x5EA73810u, 0x75CF1296u, 0x08776D1Cu, 0x231F479Au,
    0x16179F5Du, 0x3D7FB5DBu, 0x40C7CA51u, 0x6BAFE0D7u, 0x2E780266u, 0x051028E0u,
    0x78A8576Au, 0x53C07DECu, 0x4AE79B91u, 0x618FB117u, 0x1C37CE9Du, 0x375FE41Bu,
    0x728806AAu, 0x59E02C2Cu, 0x245853A6u, 0x0F307920u, 0x3A38A1E7u, 0x11508B61u,
    0x6CE8F4EBu, 0x4780DE6Du, 0x02573CDCu, 0x293F165Au, 0x548769D0u, 0x7FEF4356u,
    0x3E96D85Eu, 0x15FEF2D8u, 0x68468D52u, 0x432EA7D4u, 0x06F94565u, 0x2D916FE3u,
    0x50291069u, 0x7B413AEFu, 0x4E49E228u, 0x6521C8AEu, 0x1899B724u, 0x33F19DA2u,
    0x76267F13u, 0x5D4E5595u, 0x20F62A1Fu, 0x0B9E0099u, 0x37CA2B2Cu, 0x1CA201AAu,
    0x611A7E20u, 0x4A7254A6u, 0x0FA5B617u, 0x24CD9C91u, 0x5975E31Bu, 0x721DC99Du,
    0x4715115Au, 0x6C7D3BDCu, 0x11C54456u, 0x3AAD6ED0u, 0x7F7A8C61u, 0x5412A6E7u,
    0x29AAD96Du, 0x02C2F3EBu, 0x43BB68E3u, 0x68D34265u, 0x156B3DEFu, 0x3E031769u,
    0x7BD4F5D8u, 0x50BCDF5Eu, 0x2D04A0D4u, 0x066C8A52u, 0x33645295u, 0x180C7813u,
    0x65B40799u, 0x4EDC2D1Fu, 0x0B0BCFAEu, 0x2063E528u, 0x5DDB9AA2u, 0x76B3B024u,
    0x2573CDC8u, 0x0E1BE74Eu, 0x73A398C4u, 0x58CBB242u, 0x1D1C50F3u, 0x36747A75u,
    0x4BCC05FFu, 0x60A42F79u, 0x55ACF7BEu, 0x7EC4DD38u, 0x037CA2B2u, 0x28148834u,
    0x6DC36A85u, 0x46AB4003u, 0x3B133F89u, 0x107B150Fu, 0x51028E07u, 0x7A6AA481u,
    0x07D2DB0Bu, 0x2CBAF18Du, 0x696D133Cu, 0x420539BAu, 0x3FBD4630u, 0x14D56CB6u,
    0x21DDB471u, 0x0AB59EF7u, 0x770DE17Du, 0x5C65CBFBu, 0x19B2294Au, 0x32DA03CCu,
    0x4F627C46u, 0x640A56C0u, 0x585E7D75u, 0x733657F3u, 0x0E8E2879u, 0x25E602FFu,
    0x6031E04Eu, 0x4B59CAC8u, 0x36E1B542u, 0x1D899FC4u, 0x28814703u, 0x03E96D85u,
    0x7E51120Fu, 0x55393889u, 0x10EEDA38u, 0x3B86F0BEu, 0x463E8F34u, 0x6D56A5B2u,
    0x2C2F3EBAu, 0x0747143Cu, 0x7AFF6BB6u, 0x51974130u, 0x1440A381u, 0x3F288907u,
    0x4290F68Du, 0x69F8DC0Bu, 0x5CF004CCu, 0x77982E4Au, 0x0A2051C0u, 0x21487B46u,
    0x649F99F7u, 0x4FF7B371u, 0x324FCCFBu, 0x1927E67Du,
};
inline uint32_t crcAnchorTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellWriterShared: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class CellWriterShared {
public:
    explicit CellWriterShared(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~CellWriterShared() {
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

// PixelCodec: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class PixelCodec {
public:
    explicit PixelCodec(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~PixelCodec() {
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

// LayerPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class LayerPlanner {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchTracker: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BatchTracker {
public:
    explicit BatchTracker(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BatchTracker() {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x615FA47Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x80BACCB7u; k = (k << 11) | (k >> 21); k *= 0x6567CDE3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE4FD870Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x80BACCB7u; t = (t << 11) | (t >> 21); t *= 0x6567CDE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketArena: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class PacketArena {
public:
    explicit PacketArena(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~PacketArena() {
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

// TileVecSparse: 3-component vector helpers.
struct TileVecSparse { float x, y, z; };
inline TileVecSparse operator+(TileVecSparse a, TileVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecSparse operator-(TileVecSparse a, TileVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecSparse operator*(TileVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecSparse a, TileVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecSparse cross(TileVecSparse a, TileVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecSparse a) { return std::sqrt(dot(a, a)); }
inline TileVecSparse normalize(TileVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecSparse{0, 0, 0}; }
inline TileVecSparse lerp(TileVecSparse a, TileVecSparse b, float t) { return a + (b - a) * t; }

// FrameQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FrameQueue {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class InputReader {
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

// EntryQueueMt: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class EntryQueueMt {
public:
    explicit EntryQueueMt(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~EntryQueueMt() {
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
