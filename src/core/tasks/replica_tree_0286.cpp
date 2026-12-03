// src/core/tasks/replica_tree_0286.cpp
// ath engine 41.30-beta -- core/tasks
#include <utility>
#include <array>
#include <condition_variable>
#include <cstdlib>
#include <atomic>
#include <new>
#include <string>
#include <mutex>
#include <memory>
#include <vector>

namespace ath::core {

static constexpr const char* kBuild_0286 = "41.30-beta";

// BoneReaderLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BoneReaderLinear {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorVecFast: 3-component vector helpers.
struct AnchorVecFast { float x, y, z; };
inline AnchorVecFast operator+(AnchorVecFast a, AnchorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecFast operator-(AnchorVecFast a, AnchorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecFast operator*(AnchorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecFast a, AnchorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecFast cross(AnchorVecFast a, AnchorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecFast a) { return std::sqrt(dot(a, a)); }
inline AnchorVecFast normalize(AnchorVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecFast{0, 0, 0}; }
inline AnchorVecFast lerp(AnchorVecFast a, AnchorVecFast b, float t) { return a + (b - a) * t; }

// ChunkStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChunkStore {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeMapDense: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ProbeMapDense {
public:
    explicit ProbeMapDense(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ProbeMapDense() {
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

// CursorAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorAllocator {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelTablePacked: reflected CRC table for polynomial 0xD9BF7DE7.
static const uint32_t kChannelTablePacked[256] = {
    0x00000000u, 0x9AED70DDu, 0x86A41A75u, 0x1C496AA8u, 0xBE36CF25u, 0x24DBBFF8u,
    0x3892D550u, 0xA27FA58Du, 0xCF136585u, 0x55FE1558u, 0x49B77FF0u, 0xD35A0F2Du,
    0x7125AAA0u, 0xEBC8DA7Du, 0xF781B0D5u, 0x6D6CC008u, 0x2D5830C5u, 0xB7B54018u,
    0xABFC2AB0u, 0x31115A6Du, 0x936EFFE0u, 0x09838F3Du, 0x15CAE595u, 0x8F279548u,
    0xE24B5540u, 0x78A6259Du, 0x64EF4F35u, 0xFE023FE8u, 0x5C7D9A65u, 0xC690EAB8u,
    0xDAD98010u, 0x4034F0CDu, 0x5AB0618Au, 0xC05D1157u, 0xDC147BFFu, 0x46F90B22u,
    0xE486AEAFu, 0x7E6BDE72u, 0x6222B4DAu, 0xF8CFC407u, 0x95A3040Fu, 0x0F4E74D2u,
    0x13071E7Au, 0x89EA6EA7u, 0x2B95CB2Au, 0xB178BBF7u, 0xAD31D15Fu, 0x37DCA182u,
    0x77E8514Fu, 0xED052192u, 0xF14C4B3Au, 0x6BA13BE7u, 0xC9DE9E6Au, 0x5333EEB7u,
    0x4F7A841Fu, 0xD597F4C2u, 0xB8FB34CAu, 0x22164417u, 0x3E5F2EBFu, 0xA4B25E62u,
    0x06CDFBEFu, 0x9C208B32u, 0x8069E19Au, 0x1A849147u, 0xB560C314u, 0x2F8DB3C9u,
    0x33C4D961u, 0xA929A9BCu, 0x0B560C31u, 0x91BB7CECu, 0x8DF21644u, 0x171F6699u,
    0x7A73A691u, 0xE09ED64Cu, 0xFCD7BCE4u, 0x663ACC39u, 0xC44569B4u, 0x5EA81969u,
    0x42E173C1u, 0xD80C031Cu, 0x9838F3D1u, 0x02D5830Cu, 0x1E9CE9A4u, 0x84719979u,
    0x260E3CF4u, 0xBCE34C29u, 0xA0AA2681u, 0x3A47565Cu, 0x572B9654u, 0xCDC6E689u,
    0xD18F8C21u, 0x4B62FCFCu, 0xE91D5971u, 0x73F029ACu, 0x6FB94304u, 0xF55433D9u,
    0xEFD0A29Eu, 0x753DD243u, 0x6974B8EBu, 0xF399C836u, 0x51E66DBBu, 0xCB0B1D66u,
    0xD74277CEu, 0x4DAF0713u, 0x20C3C71Bu, 0xBA2EB7C6u, 0xA667DD6Eu, 0x3C8AADB3u,
    0x9EF5083Eu, 0x041878E3u, 0x1851124Bu, 0x82BC6296u, 0xC288925Bu, 0x5865E286u,
    0x442C882Eu, 0xDEC1F8F3u, 0x7CBE5D7Eu, 0xE6532DA3u, 0xFA1A470Bu, 0x60F737D6u,
    0x0D9BF7DEu, 0x97768703u, 0x8B3FEDABu, 0x11D29D76u, 0xB3AD38FBu, 0x29404826u,
    0x3509228Eu, 0xAFE45253u, 0xD9BF7DE7u, 0x43520D3Au, 0x5F1B6792u, 0xC5F6174Fu,
    0x6789B2C2u, 0xFD64C21Fu, 0xE12DA8B7u, 0x7BC0D86Au, 0x16AC1862u, 0x8C4168BFu,
    0x90080217u, 0x0AE572CAu, 0xA89AD747u, 0x3277A79Au, 0x2E3ECD32u, 0xB4D3BDEFu,
    0xF4E74D22u, 0x6E0A3DFFu, 0x72435757u, 0xE8AE278Au, 0x4AD18207u, 0xD03CF2DAu,
    0xCC759872u, 0x5698E8AFu, 0x3BF428A7u, 0xA119587Au, 0xBD5032D2u, 0x27BD420Fu,
    0x85C2E782u, 0x1F2F975Fu, 0x0366FDF7u, 0x998B8D2Au, 0x830F1C6Du, 0x19E26CB0u,
    0x05AB0618u, 0x9F4676C5u, 0x3D39D348u, 0xA7D4A395u, 0xBB9DC93Du, 0x2170B9E0u,
    0x4C1C79E8u, 0xD6F10935u, 0xCAB8639Du, 0x50551340u, 0xF22AB6CDu, 0x68C7C610u,
    0x748EACB8u, 0xEE63DC65u, 0xAE572CA8u, 0x34BA5C75u, 0x28F336DDu, 0xB21E4600u,
    0x1061E38Du, 0x8A8C9350u, 0x96C5F9F8u, 0x0C288925u, 0x6144492Du, 0xFBA939F0u,
    0xE7E05358u, 0x7D0D2385u, 0xDF728608u, 0x459FF6D5u, 0x59D69C7Du, 0xC33BECA0u,
    0x6CDFBEF3u, 0xF632CE2Eu, 0xEA7BA486u, 0x7096D45Bu, 0xD2E971D6u, 0x4804010Bu,
    0x544D6BA3u, 0xCEA01B7Eu, 0xA3CCDB76u, 0x3921ABABu, 0x2568C103u, 0xBF85B1DEu,
    0x1DFA1453u, 0x8717648Eu, 0x9B5E0E26u, 0x01B37EFBu, 0x41878E36u, 0xDB6AFEEBu,
    0xC7239443u, 0x5DCEE49Eu, 0xFFB14113u, 0x655C31CEu, 0x79155B66u, 0xE3F82BBBu,
    0x8E94EBB3u, 0x14799B6Eu, 0x0830F1C6u, 0x92DD811Bu, 0x30A22496u, 0xAA4F544Bu,
    0xB6063EE3u, 0x2CEB4E3Eu, 0x366FDF79u, 0xAC82AFA4u, 0xB0CBC50Cu, 0x2A26B5D1u,
    0x8859105Cu, 0x12B46081u, 0x0EFD0A29u, 0x94107AF4u, 0xF97CBAFCu, 0x6391CA21u,
    0x7FD8A089u, 0xE535D054u, 0x474A75D9u, 0xDDA70504u, 0xC1EE6FACu, 0x5B031F71u,
    0x1B37EFBCu, 0x81DA9F61u, 0x9D93F5C9u, 0x077E8514u, 0xA5012099u, 0x3FEC5044u,
    0x23A53AECu, 0xB9484A31u, 0xD4248A39u, 0x4EC9FAE4u, 0x5280904Cu, 0xC86DE091u,
    0x6A12451Cu, 0xF0FF35C1u, 0xECB65F69u, 0x765B2FB4u,
};
inline uint32_t crcChannelTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
