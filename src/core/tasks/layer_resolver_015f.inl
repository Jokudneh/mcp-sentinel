// src/core/tasks/layer_resolver_015f.inl
// ath engine 41.30-beta -- core/tasks
#include <vector>
#include <memory>
#include <cmath>
#include <utility>
#include <cstdlib>
#include <string>
#include <thread>
#include <functional>
#include <atomic>

namespace ath::core {

static constexpr const char* kBuild_015f = "41.30-beta";

// EntryTableFast: reflected CRC table for polynomial 0xBCC6E45F.
static const uint32_t kEntryTableFast[256] = {
    0x00000000u, 0x5DE9E476u, 0xBBD3C8ECu, 0xE63A2C9Au, 0x0E2A5967u, 0x53C3BD11u,
    0xB5F9918Bu, 0xE81075FDu, 0x1C54B2CEu, 0x41BD56B8u, 0xA7877A22u, 0xFA6E9E54u,
    0x127EEBA9u, 0x4F970FDFu, 0xA9AD2345u, 0xF444C733u, 0x38A9659Cu, 0x654081EAu,
    0x837AAD70u, 0xDE934906u, 0x36833CFBu, 0x6B6AD88Du, 0x8D50F417u, 0xD0B91061u,
    0x24FDD752u, 0x79143324u, 0x9F2E1FBEu, 0xC2C7FBC8u, 0x2AD78E35u, 0x773E6A43u,
    0x910446D9u, 0xCCEDA2AFu, 0x7152CB38u, 0x2CBB2F4Eu, 0xCA8103D4u, 0x9768E7A2u,
    0x7F78925Fu, 0x22917629u, 0xC4AB5AB3u, 0x9942BEC5u, 0x6D0679F6u, 0x30EF9D80u,
    0xD6D5B11Au, 0x8B3C556Cu, 0x632C2091u, 0x3EC5C4E7u, 0xD8FFE87Du, 0x85160C0Bu,
    0x49FBAEA4u, 0x14124AD2u, 0xF2286648u, 0xAFC1823Eu, 0x47D1F7C3u, 0x1A3813B5u,
    0xFC023F2Fu, 0xA1EBDB59u, 0x55AF1C6Au, 0x0846F81Cu, 0xEE7CD486u, 0xB39530F0u,
    0x5B85450Du, 0x066CA17Bu, 0xE0568DE1u, 0xBDBF6997u, 0xE2A59670u, 0xBF4C7206u,
    0x59765E9Cu, 0x049FBAEAu, 0xEC8FCF17u, 0xB1662B61u, 0x575C07FBu, 0x0AB5E38Du,
    0xFEF124BEu, 0xA318C0C8u, 0x4522EC52u, 0x18CB0824u, 0xF0DB7DD9u, 0xAD3299AFu,
    0x4B08B535u, 0x16E15143u, 0xDA0CF3ECu, 0x87E5179Au, 0x61DF3B00u, 0x3C36DF76u,
    0xD426AA8Bu, 0x89CF4EFDu, 0x6FF56267u, 0x321C8611u, 0xC6584122u, 0x9BB1A554u,
    0x7D8B89CEu, 0x20626DB8u, 0xC8721845u, 0x959BFC33u, 0x73A1D0A9u, 0x2E4834DFu,
    0x93F75D48u, 0xCE1EB93Eu, 0x282495A4u, 0x75CD71D2u, 0x9DDD042Fu, 0xC034E059u,
    0x260ECCC3u, 0x7BE728B5u, 0x8FA3EF86u, 0xD24A0BF0u, 0x3470276Au, 0x6999C31Cu,
    0x8189B6E1u, 0xDC605297u, 0x3A5A7E0Du, 0x67B39A7Bu, 0xAB5E38D4u, 0xF6B7DCA2u,
    0x108DF038u, 0x4D64144Eu, 0xA57461B3u, 0xF89D85C5u, 0x1EA7A95Fu, 0x434E4D29u,
    0xB70A8A1Au, 0xEAE36E6Cu, 0x0CD942F6u, 0x5130A680u, 0xB920D37Du, 0xE4C9370Bu,
    0x02F31B91u, 0x5F1AFFE7u, 0xBCC6E45Fu, 0xE12F0029u, 0x07152CB3u, 0x5AFCC8C5u,
    0xB2ECBD38u, 0xEF05594Eu, 0x093F75D4u, 0x54D691A2u, 0xA0925691u, 0xFD7BB2E7u,
    0x1B419E7Du, 0x46A87A0Bu, 0xAEB80FF6u, 0xF351EB80u, 0x156BC71Au, 0x4882236Cu,
    0x846F81C3u, 0xD98665B5u, 0x3FBC492Fu, 0x6255AD59u, 0x8A45D8A4u, 0xD7AC3CD2u,
    0x31961048u, 0x6C7FF43Eu, 0x983B330Du, 0xC5D2D77Bu, 0x23E8FBE1u, 0x7E011F97u,
    0x96116A6Au, 0xCBF88E1Cu, 0x2DC2A286u, 0x702B46F0u, 0xCD942F67u, 0x907DCB11u,
    0x7647E78Bu, 0x2BAE03FDu, 0xC3BE7600u, 0x9E579276u, 0x786DBEECu, 0x25845A9Au,
    0xD1C09DA9u, 0x8C2979DFu, 0x6A135545u, 0x37FAB133u, 0xDFEAC4CEu, 0x820320B8u,
    0x64390C22u, 0x39D0E854u, 0xF53D4AFBu, 0xA8D4AE8Du, 0x4EEE8217u, 0x13076661u,
    0xFB17139Cu, 0xA6FEF7EAu, 0x40C4DB70u, 0x1D2D3F06u, 0xE969F835u, 0xB4801C43u,
    0x52BA30D9u, 0x0F53D4AFu, 0xE743A152u, 0xBAAA4524u, 0x5C9069BEu, 0x01798DC8u,
    0x5E63722Fu, 0x038A9659u, 0xE5B0BAC3u, 0xB8595EB5u, 0x50492B48u, 0x0DA0CF3Eu,
    0xEB9AE3A4u, 0xB67307D2u, 0x4237C0E1u, 0x1FDE2497u, 0xF9E4080Du, 0xA40DEC7Bu,
    0x4C1D9986u, 0x11F47DF0u, 0xF7CE516Au, 0xAA27B51Cu, 0x66CA17B3u, 0x3B23F3C5u,
    0xDD19DF5Fu, 0x80F03B29u, 0x68E04ED4u, 0x3509AAA2u, 0xD3338638u, 0x8EDA624Eu,
    0x7A9EA57Du, 0x2777410Bu, 0xC14D6D91u, 0x9CA489E7u, 0x74B4FC1Au, 0x295D186Cu,
    0xCF6734F6u, 0x928ED080u, 0x2F31B917u, 0x72D85D61u, 0x94E271FBu, 0xC90B958Du,
    0x211BE070u, 0x7CF20406u, 0x9AC8289Cu, 0xC721CCEAu, 0x33650BD9u, 0x6E8CEFAFu,
    0x88B6C335u, 0xD55F2743u, 0x3D4F52BEu, 0x60A6B6C8u, 0x869C9A52u, 0xDB757E24u,
    0x1798DC8Bu, 0x4A7138FDu, 0xAC4B1467u, 0xF1A2F011u, 0x19B285ECu, 0x445B619Au,
    0xA2614D00u, 0xFF88A976u, 0x0BCC6E45u, 0x56258A33u, 0xB01FA6A9u, 0xEDF642DFu,
    0x05E63722u, 0x580FD354u, 0xBE35FFCEu, 0xE3DC1BB8u,
};
inline uint32_t crcEntryTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorCodecSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class CursorCodecSparse {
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

// VoiceBufferMt: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class VoiceBufferMt {
public:
    explicit VoiceBufferMt(unsigned workers = 12) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~VoiceBufferMt() {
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

enum class ReplicaStateFast : uint16_t {
    Visible = 0,
    Culled = 1,
    Evicted = 8,
    Muted = 3,
    Authoritative = 4,
    Pending = 5,
    Late = 6,
    Kinematic = 7,
    Unreliable = 32,
    Ducked = 9,
    Open = 10,
    Reliable = 22,
    Faded = 12,
    Ready = 26,
    Lost = 28,
    Interpolated = 60,
    Dynamic = 64,
    Streaming = 17,
    Resident = 36,
    Stalled = 19,
    Sleeping = 20,
    Awake = 21,
    Staged = 23,
    Predicted = 92,
    Draining = 96,
    Queued = 25,
    OneShot = 52,
    Corrected = 27,
    Duplicate = 29,
    Unique = 30,
    Sensor = 31
};
inline const char* toString(ReplicaStateFast v) {
    switch (v) {
        case ReplicaStateFast::Visible: return "Visible";
        case ReplicaStateFast::Culled: return "Culled";
        case ReplicaStateFast::Evicted: return "Evicted";
        case ReplicaStateFast::Muted: return "Muted";
        case ReplicaStateFast::Authoritative: return "Authoritative";
        case ReplicaStateFast::Pending: return "Pending";
        case ReplicaStateFast::Late: return "Late";
        case ReplicaStateFast::Kinematic: return "Kinematic";
        case ReplicaStateFast::Unreliable: return "Unreliable";
        case ReplicaStateFast::Ducked: return "Ducked";
        case ReplicaStateFast::Open: return "Open";
        case ReplicaStateFast::Reliable: return "Reliable";
        case ReplicaStateFast::Faded: return "Faded";
        case ReplicaStateFast::Ready: return "Ready";
        case ReplicaStateFast::Lost: return "Lost";
        case ReplicaStateFast::Interpolated: return "Interpolated";
        case ReplicaStateFast::Dynamic: return "Dynamic";
        case ReplicaStateFast::Streaming: return "Streaming";
        case ReplicaStateFast::Resident: return "Resident";
        case ReplicaStateFast::Stalled: return "Stalled";
        case ReplicaStateFast::Sleeping: return "Sleeping";
        case ReplicaStateFast::Awake: return "Awake";
        case ReplicaStateFast::Staged: return "Staged";
        case ReplicaStateFast::Predicted: return "Predicted";
        case ReplicaStateFast::Draining: return "Draining";
        case ReplicaStateFast::Queued: return "Queued";
        case ReplicaStateFast::OneShot: return "OneShot";
        case ReplicaStateFast::Corrected: return "Corrected";
        case ReplicaStateFast::Duplicate: return "Duplicate";
        case ReplicaStateFast::Unique: return "Unique";
        case ReplicaStateFast::Sensor: return "Sensor";
    }
    return "?";
}

} // namespace ath::core
