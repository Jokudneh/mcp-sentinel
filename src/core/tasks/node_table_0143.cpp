// src/core/tasks/node_table_0143.cpp
// ath engine 41.30-beta -- core/tasks
#include <new>
#include <memory>
#include <vector>
#include <mutex>
#include <cstdlib>
#include <cmath>
#include <utility>

namespace ath::core {

static constexpr const char* kBuild_0143 = "41.30-beta";

// HandleTableOrdered: reflected CRC table for polynomial 0xDBE049B3.
static const uint32_t kHandleTableOrdered[256] = {
    0x00000000u, 0x22E25E74u, 0x45C4BCE8u, 0x6726E29Cu, 0x8B8979D0u, 0xA96B27A4u,
    0xCE4DC538u, 0xECAF9B4Cu, 0xA0D260C7u, 0x82303EB3u, 0xE516DC2Fu, 0xC7F4825Bu,
    0x2B5B1917u, 0x09B94763u, 0x6E9FA5FFu, 0x4C7DFB8Bu, 0xF66452E9u, 0xD4860C9Du,
    0xB3A0EE01u, 0x9142B075u, 0x7DED2B39u, 0x5F0F754Du, 0x382997D1u, 0x1ACBC9A5u,
    0x56B6322Eu, 0x74546C5Au, 0x13728EC6u, 0x3190D0B2u, 0xDD3F4BFEu, 0xFFDD158Au,
    0x98FBF716u, 0xBA19A962u, 0x5B0836B5u, 0x79EA68C1u, 0x1ECC8A5Du, 0x3C2ED429u,
    0xD0814F65u, 0xF2631111u, 0x9545F38Du, 0xB7A7ADF9u, 0xFBDA5672u, 0xD9380806u,
    0xBE1EEA9Au, 0x9CFCB4EEu, 0x70532FA2u, 0x52B171D6u, 0x3597934Au, 0x1775CD3Eu,
    0xAD6C645Cu, 0x8F8E3A28u, 0xE8A8D8B4u, 0xCA4A86C0u, 0x26E51D8Cu, 0x040743F8u,
    0x6321A164u, 0x41C3FF10u, 0x0DBE049Bu, 0x2F5C5AEFu, 0x487AB873u, 0x6A98E607u,
    0x86377D4Bu, 0xA4D5233Fu, 0xC3F3C1A3u, 0xE1119FD7u, 0xB6106D6Au, 0x94F2331Eu,
    0xF3D4D182u, 0xD1368FF6u, 0x3D9914BAu, 0x1F7B4ACEu, 0x785DA852u, 0x5ABFF626u,
    0x16C20DADu, 0x342053D9u, 0x5306B145u, 0x71E4EF31u, 0x9D4B747Du, 0xBFA92A09u,
    0xD88FC895u, 0xFA6D96E1u, 0x40743F83u, 0x629661F7u, 0x05B0836Bu, 0x2752DD1Fu,
    0xCBFD4653u, 0xE91F1827u, 0x8E39FABBu, 0xACDBA4CFu, 0xE0A65F44u, 0xC2440130u,
    0xA562E3ACu, 0x8780BDD8u, 0x6B2F2694u, 0x49CD78E0u, 0x2EEB9A7Cu, 0x0C09C408u,
    0xED185BDFu, 0xCFFA05ABu, 0xA8DCE737u, 0x8A3EB943u, 0x6691220Fu, 0x44737C7Bu,
    0x23559EE7u, 0x01B7C093u, 0x4DCA3B18u, 0x6F28656Cu, 0x080E87F0u, 0x2AECD984u,
    0xC64342C8u, 0xE4A11CBCu, 0x8387FE20u, 0xA165A054u, 0x1B7C0936u, 0x399E5742u,
    0x5EB8B5DEu, 0x7C5AEBAAu, 0x90F570E6u, 0xB2172E92u, 0xD531CC0Eu, 0xF7D3927Au,
    0xBBAE69F1u, 0x994C3785u, 0xFE6AD519u, 0xDC888B6Du, 0x30271021u, 0x12C54E55u,
    0x75E3ACC9u, 0x5701F2BDu, 0xDBE049B3u, 0xF90217C7u, 0x9E24F55Bu, 0xBCC6AB2Fu,
    0x50693063u, 0x728B6E17u, 0x15AD8C8Bu, 0x374FD2FFu, 0x7B322974u, 0x59D07700u,
    0x3EF6959Cu, 0x1C14CBE8u, 0xF0BB50A4u, 0xD2590ED0u, 0xB57FEC4Cu, 0x979DB238u,
    0x2D841B5Au, 0x0F66452Eu, 0x6840A7B2u, 0x4AA2F9C6u, 0xA60D628Au, 0x84EF3CFEu,
    0xE3C9DE62u, 0xC12B8016u, 0x8D567B9Du, 0xAFB425E9u, 0xC892C775u, 0xEA709901u,
    0x06DF024Du, 0x243D5C39u, 0x431BBEA5u, 0x61F9E0D1u, 0x80E87F06u, 0xA20A2172u,
    0xC52CC3EEu, 0xE7CE9D9Au, 0x0B6106D6u, 0x298358A2u, 0x4EA5BA3Eu, 0x6C47E44Au,
    0x203A1FC1u, 0x02D841B5u, 0x65FEA329u, 0x471CFD5Du, 0xABB36611u, 0x89513865u,
    0xEE77DAF9u, 0xCC95848Du, 0x768C2DEFu, 0x546E739Bu, 0x33489107u, 0x11AACF73u,
    0xFD05543Fu, 0xDFE70A4Bu, 0xB8C1E8D7u, 0x9A23B6A3u, 0xD65E4D28u, 0xF4BC135Cu,
    0x939AF1C0u, 0xB178AFB4u, 0x5DD734F8u, 0x7F356A8Cu, 0x18138810u, 0x3AF1D664u,
    0x6DF024D9u, 0x4F127AADu, 0x28349831u, 0x0AD6C645u, 0xE6795D09u, 0xC49B037Du,
    0xA3BDE1E1u, 0x815FBF95u, 0xCD22441Eu, 0xEFC01A6Au, 0x88E6F8F6u, 0xAA04A682u,
    0x46AB3DCEu, 0x644963BAu, 0x036F8126u, 0x218DDF52u, 0x9B947630u, 0xB9762844u,
    0xDE50CAD8u, 0xFCB294ACu, 0x101D0FE0u, 0x32FF5194u, 0x55D9B308u, 0x773BED7Cu,
    0x3B4616F7u, 0x19A44883u, 0x7E82AA1Fu, 0x5C60F46Bu, 0xB0CF6F27u, 0x922D3153u,
    0xF50BD3CFu, 0xD7E98DBBu, 0x36F8126Cu, 0x141A4C18u, 0x733CAE84u, 0x51DEF0F0u,
    0xBD716BBCu, 0x9F9335C8u, 0xF8B5D754u, 0xDA578920u, 0x962A72ABu, 0xB4C82CDFu,
    0xD3EECE43u, 0xF10C9037u, 0x1DA30B7Bu, 0x3F41550Fu, 0x5867B793u, 0x7A85E9E7u,
    0xC09C4085u, 0xE27E1EF1u, 0x8558FC6Du, 0xA7BAA219u, 0x4B153955u, 0x69F76721u,
    0x0ED185BDu, 0x2C33DBC9u, 0x604E2042u, 0x42AC7E36u, 0x258A9CAAu, 0x0768C2DEu,
    0xEBC75992u, 0xC92507E6u, 0xAE03E57Au, 0x8CE1BB0Eu,
};
inline uint32_t crcHandleTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochRegistrySparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochRegistrySparse {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenGrid: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TokenGrid {
public:
    explicit TokenGrid(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TokenGrid() {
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

// GlyphCodecPacked: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class GlyphCodecPacked {
public:
    explicit GlyphCodecPacked(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~GlyphCodecPacked() {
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

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
