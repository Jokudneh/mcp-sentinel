// src/core/tasks/probe_stream_00c9.cpp
// ath engine 41.30-beta -- core/tasks
#include <memory>
#include <condition_variable>
#include <new>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <cstddef>

namespace ath::core {

static constexpr const char* kBuild_00c9 = "41.30-beta";

// SlotMapPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class SlotMapPacked {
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeTableLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeTableLinear {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class CellArena {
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

// SocketTreeLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SocketTreeLocal {
public:
    explicit SocketTreeLocal(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SocketTreeLocal() {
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

// ProbeListShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ProbeListShared {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketCursor: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketCursor {
public:
    explicit TicketCursor(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketCursor() {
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

// NodeSinkLinear: ring of formatted log records; oldest overwritten when full.
class NodeSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketWriterPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TicketWriterPacked {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTableLite: reflected CRC table for polynomial 0xD71C8AC9.
static const uint32_t kAnchorTableLite[256] = {
    0x00000000u, 0x3CFC4576u, 0x79F88AECu, 0x4504CF9Au, 0xF3F115D8u, 0xCF0D50AEu,
    0x8A099F34u, 0xB6F5DA42u, 0x49DB3E23u, 0x75277B55u, 0x3023B4CFu, 0x0CDFF1B9u,
    0xBA2A2BFBu, 0x86D66E8Du, 0xC3D2A117u, 0xFF2EE461u, 0x93B67C46u, 0xAF4A3930u,
    0xEA4EF6AAu, 0xD6B2B3DCu, 0x6047699Eu, 0x5CBB2CE8u, 0x19BFE372u, 0x2543A604u,
    0xDA6D4265u, 0xE6910713u, 0xA395C889u, 0x9F698DFFu, 0x299C57BDu, 0x156012CBu,
    0x5064DD51u, 0x6C989827u, 0x8955ED1Fu, 0xB5A9A869u, 0xF0AD67F3u, 0xCC512285u,
    0x7AA4F8C7u, 0x4658BDB1u, 0x035C722Bu, 0x3FA0375Du, 0xC08ED33Cu, 0xFC72964Au,
    0xB97659D0u, 0x858A1CA6u, 0x337FC6E4u, 0x0F838392u, 0x4A874C08u, 0x767B097Eu,
    0x1AE39159u, 0x261FD42Fu, 0x631B1BB5u, 0x5FE75EC3u, 0xE9128481u, 0xD5EEC1F7u,
    0x90EA0E6Du, 0xAC164B1Bu, 0x5338AF7Au, 0x6FC4EA0Cu, 0x2AC02596u, 0x163C60E0u,
    0xA0C9BAA2u, 0x9C35FFD4u, 0xD931304Eu, 0xE5CD7538u, 0xBC92CFADu, 0x806E8ADBu,
    0xC56A4541u, 0xF9960037u, 0x4F63DA75u, 0x739F9F03u, 0x369B5099u, 0x0A6715EFu,
    0xF549F18Eu, 0xC9B5B4F8u, 0x8CB17B62u, 0xB04D3E14u, 0x06B8E456u, 0x3A44A120u,
    0x7F406EBAu, 0x43BC2BCCu, 0x2F24B3EBu, 0x13D8F69Du, 0x56DC3907u, 0x6A207C71u,
    0xDCD5A633u, 0xE029E345u, 0xA52D2CDFu, 0x99D169A9u, 0x66FF8DC8u, 0x5A03C8BEu,
    0x1F070724u, 0x23FB4252u, 0x950E9810u, 0xA9F2DD66u, 0xECF612FCu, 0xD00A578Au,
    0x35C722B2u, 0x093B67C4u, 0x4C3FA85Eu, 0x70C3ED28u, 0xC636376Au, 0xFACA721Cu,
    0xBFCEBD86u, 0x8332F8F0u, 0x7C1C1C91u, 0x40E059E7u, 0x05E4967Du, 0x3918D30Bu,
    0x8FED0949u, 0xB3114C3Fu, 0xF61583A5u, 0xCAE9C6D3u, 0xA6715EF4u, 0x9A8D1B82u,
    0xDF89D418u, 0xE375916Eu, 0x55804B2Cu, 0x697C0E5Au, 0x2C78C1C0u, 0x108484B6u,
    0xEFAA60D7u, 0xD35625A1u, 0x9652EA3Bu, 0xAAAEAF4Du, 0x1C5B750Fu, 0x20A73079u,
    0x65A3FFE3u, 0x595FBA95u, 0xD71C8AC9u, 0xEBE0CFBFu, 0xAEE40025u, 0x92184553u,
    0x24ED9F11u, 0x1811DA67u, 0x5D1515FDu, 0x61E9508Bu, 0x9EC7B4EAu, 0xA23BF19Cu,
    0xE73F3E06u, 0xDBC37B70u, 0x6D36A132u, 0x51CAE444u, 0x14CE2BDEu, 0x28326EA8u,
    0x44AAF68Fu, 0x7856B3F9u, 0x3D527C63u, 0x01AE3915u, 0xB75BE357u, 0x8BA7A621u,
    0xCEA369BBu, 0xF25F2CCDu, 0x0D71C8ACu, 0x318D8DDAu, 0x74894240u, 0x48750736u,
    0xFE80DD74u, 0xC27C9802u, 0x87785798u, 0xBB8412EEu, 0x5E4967D6u, 0x62B522A0u,
    0x27B1ED3Au, 0x1B4DA84Cu, 0xADB8720Eu, 0x91443778u, 0xD440F8E2u, 0xE8BCBD94u,
    0x179259F5u, 0x2B6E1C83u, 0x6E6AD319u, 0x5296966Fu, 0xE4634C2Du, 0xD89F095Bu,
    0x9D9BC6C1u, 0xA16783B7u, 0xCDFF1B90u, 0xF1035EE6u, 0xB407917Cu, 0x88FBD40Au,
    0x3E0E0E48u, 0x02F24B3Eu, 0x47F684A4u, 0x7B0AC1D2u, 0x842425B3u, 0xB8D860C5u,
    0xFDDCAF5Fu, 0xC120EA29u, 0x77D5306Bu, 0x4B29751Du, 0x0E2DBA87u, 0x32D1FFF1u,
    0x6B8E4564u, 0x57720012u, 0x1276CF88u, 0x2E8A8AFEu, 0x987F50BCu, 0xA48315CAu,
    0xE187DA50u, 0xDD7B9F26u, 0x22557B47u, 0x1EA93E31u, 0x5BADF1ABu, 0x6751B4DDu,
    0xD1A46E9Fu, 0xED582BE9u, 0xA85CE473u, 0x94A0A105u, 0xF8383922u, 0xC4C47C54u,
    0x81C0B3CEu, 0xBD3CF6B8u, 0x0BC92CFAu, 0x3735698Cu, 0x7231A616u, 0x4ECDE360u,
    0xB1E30701u, 0x8D1F4277u, 0xC81B8DEDu, 0xF4E7C89Bu, 0x421212D9u, 0x7EEE57AFu,
    0x3BEA9835u, 0x0716DD43u, 0xE2DBA87Bu, 0xDE27ED0Du, 0x9B232297u, 0xA7DF67E1u,
    0x112ABDA3u, 0x2DD6F8D5u, 0x68D2374Fu, 0x542E7239u, 0xAB009658u, 0x97FCD32Eu,
    0xD2F81CB4u, 0xEE0459C2u, 0x58F18380u, 0x640DC6F6u, 0x2109096Cu, 0x1DF54C1Au,
    0x716DD43Du, 0x4D91914Bu, 0x08955ED1u, 0x34691BA7u, 0x829CC1E5u, 0xBE608493u,
    0xFB644B09u, 0xC7980E7Fu, 0x38B6EA1Eu, 0x044AAF68u, 0x414E60F2u, 0x7DB22584u,
    0xCB47FFC6u, 0xF7BBBAB0u, 0xB2BF752Au, 0x8E43305Cu,
};
inline uint32_t crcAnchorTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileCursorLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TileCursorLocal {
public:
    explicit TileCursorLocal(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TileCursorLocal() {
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

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandTableShared: reflected CRC table for polynomial 0xD9B07B97.
static const uint32_t kIslandTableShared[256] = {
    0x00000000u, 0xC053D5FCu, 0x33C75CD7u, 0xF394892Bu, 0x678EB9AEu, 0xA7DD6C52u,
    0x5449E579u, 0x941A3085u, 0xCF1D735Cu, 0x0F4EA6A0u, 0xFCDA2F8Bu, 0x3C89FA77u,
    0xA893CAF2u, 0x68C01F0Eu, 0x9B549625u, 0x5B0743D9u, 0x2D5A1197u, 0xED09C46Bu,
    0x1E9D4D40u, 0xDECE98BCu, 0x4AD4A839u, 0x8A877DC5u, 0x7913F4EEu, 0xB9402112u,
    0xE24762CBu, 0x2214B737u, 0xD1803E1Cu, 0x11D3EBE0u, 0x85C9DB65u, 0x459A0E99u,
    0xB60E87B2u, 0x765D524Eu, 0x5AB4232Eu, 0x9AE7F6D2u, 0x69737FF9u, 0xA920AA05u,
    0x3D3A9A80u, 0xFD694F7Cu, 0x0EFDC657u, 0xCEAE13ABu, 0x95A95072u, 0x55FA858Eu,
    0xA66E0CA5u, 0x663DD959u, 0xF227E9DCu, 0x32743C20u, 0xC1E0B50Bu, 0x01B360F7u,
    0x77EE32B9u, 0xB7BDE745u, 0x44296E6Eu, 0x847ABB92u, 0x10608B17u, 0xD0335EEBu,
    0x23A7D7C0u, 0xE3F4023Cu, 0xB8F341E5u, 0x78A09419u, 0x8B341D32u, 0x4B67C8CEu,
    0xDF7DF84Bu, 0x1F2E2DB7u, 0xECBAA49Cu, 0x2CE97160u, 0xB568465Cu, 0x753B93A0u,
    0x86AF1A8Bu, 0x46FCCF77u, 0xD2E6FFF2u, 0x12B52A0Eu, 0xE121A325u, 0x217276D9u,
    0x7A753500u, 0xBA26E0FCu, 0x49B269D7u, 0x89E1BC2Bu, 0x1DFB8CAEu, 0xDDA85952u,
    0x2E3CD079u, 0xEE6F0585u, 0x983257CBu, 0x58618237u, 0xABF50B1Cu, 0x6BA6DEE0u,
    0xFFBCEE65u, 0x3FEF3B99u, 0xCC7BB2B2u, 0x0C28674Eu, 0x572F2497u, 0x977CF16Bu,
    0x64E87840u, 0xA4BBADBCu, 0x30A19D39u, 0xF0F248C5u, 0x0366C1EEu, 0xC3351412u,
    0xEFDC6572u, 0x2F8FB08Eu, 0xDC1B39A5u, 0x1C48EC59u, 0x8852DCDCu, 0x48010920u,
    0xBB95800Bu, 0x7BC655F7u, 0x20C1162Eu, 0xE092C3D2u, 0x13064AF9u, 0xD3559F05u,
    0x474FAF80u, 0x871C7A7Cu, 0x7488F357u, 0xB4DB26ABu, 0xC28674E5u, 0x02D5A119u,
    0xF1412832u, 0x3112FDCEu, 0xA508CD4Bu, 0x655B18B7u, 0x96CF919Cu, 0x569C4460u,
    0x0D9B07B9u, 0xCDC8D245u, 0x3E5C5B6Eu, 0xFE0F8E92u, 0x6A15BE17u, 0xAA466BEBu,
    0x59D2E2C0u, 0x9981373Cu, 0xD9B07B97u, 0x19E3AE6Bu, 0xEA772740u, 0x2A24F2BCu,
    0xBE3EC239u, 0x7E6D17C5u, 0x8DF99EEEu, 0x4DAA4B12u, 0x16AD08CBu, 0xD6FEDD37u,
    0x256A541Cu, 0xE53981E0u, 0x7123B165u, 0xB1706499u, 0x42E4EDB2u, 0x82B7384Eu,
    0xF4EA6A00u, 0x34B9BFFCu, 0xC72D36D7u, 0x077EE32Bu, 0x9364D3AEu, 0x53370652u,
    0xA0A38F79u, 0x60F05A85u, 0x3BF7195Cu, 0xFBA4CCA0u, 0x0830458Bu, 0xC8639077u,
    0x5C79A0F2u, 0x9C2A750Eu, 0x6FBEFC25u, 0xAFED29D9u, 0x830458B9u, 0x43578D45u,
    0xB0C3046Eu, 0x7090D192u, 0xE48AE117u, 0x24D934EBu, 0xD74DBDC0u, 0x171E683Cu,
    0x4C192BE5u, 0x8C4AFE19u, 0x7FDE7732u, 0xBF8DA2CEu, 0x2B97924Bu, 0xEBC447B7u,
    0x1850CE9Cu, 0xD8031B60u, 0xAE5E492Eu, 0x6E0D9CD2u, 0x9D9915F9u, 0x5DCAC005u,
    0xC9D0F080u, 0x0983257Cu, 0xFA17AC57u, 0x3A4479ABu, 0x61433A72u, 0xA110EF8Eu,
    0x528466A5u, 0x92D7B359u, 0x06CD83DCu, 0xC69E5620u, 0x350ADF0Bu, 0xF5590AF7u,
    0x6CD83DCBu, 0xAC8BE837u, 0x5F1F611Cu, 0x9F4CB4E0u, 0x0B568465u, 0xCB055199u,
    0x3891D8B2u, 0xF8C20D4Eu, 0xA3C54E97u, 0x63969B6Bu, 0x90021240u, 0x5051C7BCu,
    0xC44BF739u, 0x041822C5u, 0xF78CABEEu, 0x37DF7E12u, 0x41822C5Cu, 0x81D1F9A0u,
    0x7245708Bu, 0xB216A577u, 0x260C95F2u, 0xE65F400Eu, 0x15CBC925u, 0xD5981CD9u,
    0x8E9F5F00u, 0x4ECC8AFCu, 0xBD5803D7u, 0x7D0BD62Bu, 0xE911E6AEu, 0x29423352u,
    0xDAD6BA79u, 0x1A856F85u, 0x366C1EE5u, 0xF63FCB19u, 0x05AB4232u, 0xC5F897CEu,
    0x51E2A74Bu, 0x91B172B7u, 0x6225FB9Cu, 0xA2762E60u, 0xF9716DB9u, 0x3922B845u,
    0xCAB6316Eu, 0x0AE5E492u, 0x9EFFD417u, 0x5EAC01EBu, 0xAD3888C0u, 0x6D6B5D3Cu,
    0x1B360F72u, 0xDB65DA8Eu, 0x28F153A5u, 0xE8A28659u, 0x7CB8B6DCu, 0xBCEB6320u,
    0x4F7FEA0Bu, 0x8F2C3FF7u, 0xD42B7C2Eu, 0x1478A9D2u, 0xE7EC20F9u, 0x27BFF505u,
    0xB3A5C580u, 0x73F6107Cu, 0x80629957u, 0x40314CABu,
};
inline uint32_t crcIslandTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// NodeTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class NodeTracker {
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

// FrameList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FrameList {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FencePool: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class FencePool {
public:
    explicit FencePool(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~FencePool() {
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
