// src/core/tasks/region_index_055a.inl
// ath engine 41.30-beta -- core/tasks
#include <functional>
#include <utility>
#include <memory>
#include <new>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <vector>
#include <atomic>
#include <thread>
#include "ath/audio/socket_buffer_02c7.h"

namespace ath::core {

static constexpr const char* kBuild_055a = "41.30-beta";

// SpanWindowShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanWindowShared {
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

// FrameTable: reflected CRC table for polynomial 0x6743E2A9.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x492F4227u, 0x5CD9411Du, 0x15F6033Au, 0x77354769u, 0x3E1A054Eu,
    0x2BEC0674u, 0x62C34453u, 0x20ED4B81u, 0x69C209A6u, 0x7C340A9Cu, 0x351B48BBu,
    0x57D80CE8u, 0x1EF74ECFu, 0x0B014DF5u, 0x422E0FD2u, 0x41DA9702u, 0x08F5D525u,
    0x1D03D61Fu, 0x542C9438u, 0x36EFD06Bu, 0x7FC0924Cu, 0x6A369176u, 0x2319D351u,
    0x6137DC83u, 0x28189EA4u, 0x3DEE9D9Eu, 0x74C1DFB9u, 0x16029BEAu, 0x5F2DD9CDu,
    0x4ADBDAF7u, 0x03F498D0u, 0x4D32EB57u, 0x041DA970u, 0x11EBAA4Au, 0x58C4E86Du,
    0x3A07AC3Eu, 0x7328EE19u, 0x66DEED23u, 0x2FF1AF04u, 0x6DDFA0D6u, 0x24F0E2F1u,
    0x3106E1CBu, 0x7829A3ECu, 0x1AEAE7BFu, 0x53C5A598u, 0x4633A6A2u, 0x0F1CE485u,
    0x0CE87C55u, 0x45C73E72u, 0x50313D48u, 0x191E7F6Fu, 0x7BDD3B3Cu, 0x32F2791Bu,
    0x27047A21u, 0x6E2B3806u, 0x2C0537D4u, 0x652A75F3u, 0x70DC76C9u, 0x39F334EEu,
    0x5B3070BDu, 0x121F329Au, 0x07E931A0u, 0x4EC67387u, 0x54E213FDu, 0x1DCD51DAu,
    0x083B52E0u, 0x411410C7u, 0x23D75494u, 0x6AF816B3u, 0x7F0E1589u, 0x362157AEu,
    0x740F587Cu, 0x3D201A5Bu, 0x28D61961u, 0x61F95B46u, 0x033A1F15u, 0x4A155D32u,
    0x5FE35E08u, 0x16CC1C2Fu, 0x153884FFu, 0x5C17C6D8u, 0x49E1C5E2u, 0x00CE87C5u,
    0x620DC396u, 0x2B2281B1u, 0x3ED4828Bu, 0x77FBC0ACu, 0x35D5CF7Eu, 0x7CFA8D59u,
    0x690C8E63u, 0x2023CC44u, 0x42E08817u, 0x0BCFCA30u, 0x1E39C90Au, 0x57168B2Du,
    0x19D0F8AAu, 0x50FFBA8Du, 0x4509B9B7u, 0x0C26FB90u, 0x6EE5BFC3u, 0x27CAFDE4u,
    0x323CFEDEu, 0x7B13BCF9u, 0x393DB32Bu, 0x7012F10Cu, 0x65E4F236u, 0x2CCBB011u,
    0x4E08F442u, 0x0727B665u, 0x12D1B55Fu, 0x5BFEF778u, 0x580A6FA8u, 0x11252D8Fu,
    0x04D32EB5u, 0x4DFC6C92u, 0x2F3F28C1u, 0x66106AE6u, 0x73E669DCu, 0x3AC92BFBu,
    0x78E72429u, 0x31C8660Eu, 0x243E6534u, 0x6D112713u, 0x0FD26340u, 0x46FD2167u,
    0x530B225Du, 0x1A24607Au, 0x6743E2A9u, 0x2E6CA08Eu, 0x3B9AA3B4u, 0x72B5E193u,
    0x1076A5C0u, 0x5959E7E7u, 0x4CAFE4DDu, 0x0580A6FAu, 0x47AEA928u, 0x0E81EB0Fu,
    0x1B77E835u, 0x5258AA12u, 0x309BEE41u, 0x79B4AC66u, 0x6C42AF5Cu, 0x256DED7Bu,
    0x269975ABu, 0x6FB6378Cu, 0x7A4034B6u, 0x336F7691u, 0x51AC32C2u, 0x188370E5u,
    0x0D7573DFu, 0x445A31F8u, 0x06743E2Au, 0x4F5B7C0Du, 0x5AAD7F37u, 0x13823D10u,
    0x71417943u, 0x386E3B64u, 0x2D98385Eu, 0x64B77A79u, 0x2A7109FEu, 0x635E4BD9u,
    0x76A848E3u, 0x3F870AC4u, 0x5D444E97u, 0x146B0CB0u, 0x019D0F8Au, 0x48B24DADu,
    0x0A9C427Fu, 0x43B30058u, 0x56450362u, 0x1F6A4145u, 0x7DA90516u, 0x34864731u,
    0x2170440Bu, 0x685F062Cu, 0x6BAB9EFCu, 0x2284DCDBu, 0x3772DFE1u, 0x7E5D9DC6u,
    0x1C9ED995u, 0x55B19BB2u, 0x40479888u, 0x0968DAAFu, 0x4B46D57Du, 0x0269975Au,
    0x179F9460u, 0x5EB0D647u, 0x3C739214u, 0x755CD033u, 0x60AAD309u, 0x2985912Eu,
    0x33A1F154u, 0x7A8EB373u, 0x6F78B049u, 0x2657F26Eu, 0x4494B63Du, 0x0DBBF41Au,
    0x184DF720u, 0x5162B507u, 0x134CBAD5u, 0x5A63F8F2u, 0x4F95FBC8u, 0x06BAB9EFu,
    0x6479FDBCu, 0x2D56BF9Bu, 0x38A0BCA1u, 0x718FFE86u, 0x727B6656u, 0x3B542471u,
    0x2EA2274Bu, 0x678D656Cu, 0x054E213Fu, 0x4C616318u, 0x59976022u, 0x10B82205u,
    0x52962DD7u, 0x1BB96FF0u, 0x0E4F6CCAu, 0x47602EEDu, 0x25A36ABEu, 0x6C8C2899u,
    0x797A2BA3u, 0x30556984u, 0x7E931A03u, 0x37BC5824u, 0x224A5B1Eu, 0x6B651939u,
    0x09A65D6Au, 0x40891F4Du, 0x557F1C77u, 0x1C505E50u, 0x5E7E5182u, 0x175113A5u,
    0x02A7109Fu, 0x4B8852B8u, 0x294B16EBu, 0x606454CCu, 0x759257F6u, 0x3CBD15D1u,
    0x3F498D01u, 0x7666CF26u, 0x6390CC1Cu, 0x2ABF8E3Bu, 0x487CCA68u, 0x0153884Fu,
    0x14A58B75u, 0x5D8AC952u, 0x1FA4C680u, 0x568B84A7u, 0x437D879Du, 0x0A52C5BAu,
    0x689181E9u, 0x21BEC3CEu, 0x3448C0F4u, 0x7D6782D3u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionListLite: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class RegionListLite {
public:
    explicit RegionListLite(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~RegionListLite() {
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
