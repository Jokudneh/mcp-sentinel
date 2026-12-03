// src/core/tasks/socket_heap_04e5.cpp
// ath engine 41.30-beta -- core/tasks
#include <string>
#include <array>
#include <utility>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <condition_variable>
#include "ath/render/layer_reader_0f1e.h"

namespace ath::core {

static constexpr const char* kBuild_04e5 = "41.30-beta";

// FrameStreamLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class FrameStreamLocal {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LaneTable: reflected CRC table for polynomial 0x2CEB8467.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x34D3AED8u, 0x3070557Fu, 0x04A3FBA7u, 0x3937A231u, 0x0DE40CE9u,
    0x0947F74Eu, 0x3D945996u, 0x2BB84CADu, 0x1F6BE275u, 0x1BC819D2u, 0x2F1BB70Au,
    0x128FEE9Cu, 0x265C4044u, 0x22FFBBE3u, 0x162C153Bu, 0x0EA79195u, 0x3A743F4Du,
    0x3ED7C4EAu, 0x0A046A32u, 0x379033A4u, 0x03439D7Cu, 0x07E066DBu, 0x3333C803u,
    0x251FDD38u, 0x11CC73E0u, 0x156F8847u, 0x21BC269Fu, 0x1C287F09u, 0x28FBD1D1u,
    0x2C582A76u, 0x188B84AEu, 0x1D4F232Au, 0x299C8DF2u, 0x2D3F7655u, 0x19ECD88Du,
    0x2478811Bu, 0x10AB2FC3u, 0x1408D464u, 0x20DB7ABCu, 0x36F76F87u, 0x0224C15Fu,
    0x06873AF8u, 0x32549420u, 0x0FC0CDB6u, 0x3B13636Eu, 0x3FB098C9u, 0x0B633611u,
    0x13E8B2BFu, 0x273B1C67u, 0x2398E7C0u, 0x174B4918u, 0x2ADF108Eu, 0x1E0CBE56u,
    0x1AAF45F1u, 0x2E7CEB29u, 0x3850FE12u, 0x0C8350CAu, 0x0820AB6Du, 0x3CF305B5u,
    0x01675C23u, 0x35B4F2FBu, 0x3117095Cu, 0x05C4A784u, 0x3A9E4654u, 0x0E4DE88Cu,
    0x0AEE132Bu, 0x3E3DBDF3u, 0x03A9E465u, 0x377A4ABDu, 0x33D9B11Au, 0x070A1FC2u,
    0x11260AF9u, 0x25F5A421u, 0x21565F86u, 0x1585F15Eu, 0x2811A8C8u, 0x1CC20610u,
    0x1861FDB7u, 0x2CB2536Fu, 0x3439D7C1u, 0x00EA7919u, 0x044982BEu, 0x309A2C66u,
    0x0D0E75F0u, 0x39DDDB28u, 0x3D7E208Fu, 0x09AD8E57u, 0x1F819B6Cu, 0x2B5235B4u,
    0x2FF1CE13u, 0x1B2260CBu, 0x26B6395Du, 0x12659785u, 0x16C66C22u, 0x2215C2FAu,
    0x27D1657Eu, 0x1302CBA6u, 0x17A13001u, 0x23729ED9u, 0x1EE6C74Fu, 0x2A356997u,
    0x2E969230u, 0x1A453CE8u, 0x0C6929D3u, 0x38BA870Bu, 0x3C197CACu, 0x08CAD274u,
    0x355E8BE2u, 0x018D253Au, 0x052EDE9Du, 0x31FD7045u, 0x2976F4EBu, 0x1DA55A33u,
    0x1906A194u, 0x2DD50F4Cu, 0x104156DAu, 0x2492F802u, 0x203103A5u, 0x14E2AD7Du,
    0x02CEB846u, 0x361D169Eu, 0x32BEED39u, 0x066D43E1u, 0x3BF91A77u, 0x0F2AB4AFu,
    0x0B894F08u, 0x3F5AE1D0u, 0x2CEB8467u, 0x18382ABFu, 0x1C9BD118u, 0x28487FC0u,
    0x15DC2656u, 0x210F888Eu, 0x25AC7329u, 0x117FDDF1u, 0x0753C8CAu, 0x33806612u,
    0x37239DB5u, 0x03F0336Du, 0x3E646AFBu, 0x0AB7C423u, 0x0E143F84u, 0x3AC7915Cu,
    0x224C15F2u, 0x169FBB2Au, 0x123C408Du, 0x26EFEE55u, 0x1B7BB7C3u, 0x2FA8191Bu,
    0x2B0BE2BCu, 0x1FD84C64u, 0x09F4595Fu, 0x3D27F787u, 0x39840C20u, 0x0D57A2F8u,
    0x30C3FB6Eu, 0x041055B6u, 0x00B3AE11u, 0x346000C9u, 0x31A4A74Du, 0x05770995u,
    0x01D4F232u, 0x35075CEAu, 0x0893057Cu, 0x3C40ABA4u, 0x38E35003u, 0x0C30FEDBu,
    0x1A1CEBE0u, 0x2ECF4538u, 0x2A6CBE9Fu, 0x1EBF1047u, 0x232B49D1u, 0x17F8E709u,
    0x135B1CAEu, 0x2788B276u, 0x3F0336D8u, 0x0BD09800u, 0x0F7363A7u, 0x3BA0CD7Fu,
    0x063494E9u, 0x32E73A31u, 0x3644C196u, 0x02976F4Eu, 0x14BB7A75u, 0x2068D4ADu,
    0x24CB2F0Au, 0x101881D2u, 0x2D8CD844u, 0x195F769Cu, 0x1DFC8D3Bu, 0x292F23E3u,
    0x1675C233u, 0x22A66CEBu, 0x2605974Cu, 0x12D63994u, 0x2F426002u, 0x1B91CEDAu,
    0x1F32357Du, 0x2BE19BA5u, 0x3DCD8E9Eu, 0x091E2046u, 0x0DBDDBE1u, 0x396E7539u,
    0x04FA2CAFu, 0x30298277u, 0x348A79D0u, 0x0059D708u, 0x18D253A6u, 0x2C01FD7Eu,
    0x28A206D9u, 0x1C71A801u, 0x21E5F197u, 0x15365F4Fu, 0x1195A4E8u, 0x25460A30u,
    0x336A1F0Bu, 0x07B9B1D3u, 0x031A4A74u, 0x37C9E4ACu, 0x0A5DBD3Au, 0x3E8E13E2u,
    0x3A2DE845u, 0x0EFE469Du, 0x0B3AE119u, 0x3FE94FC1u, 0x3B4AB466u, 0x0F991ABEu,
    0x320D4328u, 0x06DEEDF0u, 0x027D1657u, 0x36AEB88Fu, 0x2082ADB4u, 0x1451036Cu,
    0x10F2F8CBu, 0x24215613u, 0x19B50F85u, 0x2D66A15Du, 0x29C55AFAu, 0x1D16F422u,
    0x059D708Cu, 0x314EDE54u, 0x35ED25F3u, 0x013E8B2Bu, 0x3CAAD2BDu, 0x08797C65u,
    0x0CDA87C2u, 0x3809291Au, 0x2E253C21u, 0x1AF692F9u, 0x1E55695Eu, 0x2A86C786u,
    0x17129E10u, 0x23C130C8u, 0x2762CB6Fu, 0x13B165B7u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerResolverLite: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class LayerResolverLite {
public:
    explicit LayerResolverLite(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~LayerResolverLite() {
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

enum class AnchorModePacked : uint16_t {
    Awake = 0,
    Occluded = 1,
    Acked = 8,
    Idle = 6,
    Lost = 9,
    Kinematic = 5,
    Unique = 7,
    Stalled = 28,
    Authoritative = 32,
    Streaming = 18,
    Muted = 10,
    Dynamic = 22,
    Pending = 48,
    Closed = 52,
    Clean = 29,
    Reliable = 15,
    Locked = 16,
    Dirty = 34,
    Interpolated = 19,
    Late = 38,
    Resolved = 80,
    Unreliable = 21,
    Active = 44,
    Looping = 23,
    Shared = 96,
    Culled = 25,
    Trigger = 104,
    OneShot = 27,
    Static = 56,
    Faded = 30,
    Retired = 31,
    Resident = 124,
    Sensor = 128,
    Staged = 33,
    None = 35,
    Corrected = 140,
    Draining = 36,
    Ordered = 37,
    Sleeping = 152,
    Sequenced = 39
};
inline const char* toString(AnchorModePacked v) {
    switch (v) {
        case AnchorModePacked::Awake: return "Awake";
        case AnchorModePacked::Occluded: return "Occluded";
        case AnchorModePacked::Acked: return "Acked";
        case AnchorModePacked::Idle: return "Idle";
        case AnchorModePacked::Lost: return "Lost";
        case AnchorModePacked::Kinematic: return "Kinematic";
        case AnchorModePacked::Unique: return "Unique";
        case AnchorModePacked::Stalled: return "Stalled";
        case AnchorModePacked::Authoritative: return "Authoritative";
        case AnchorModePacked::Streaming: return "Streaming";
        case AnchorModePacked::Muted: return "Muted";
        case AnchorModePacked::Dynamic: return "Dynamic";
        case AnchorModePacked::Pending: return "Pending";
        case AnchorModePacked::Closed: return "Closed";
        case AnchorModePacked::Clean: return "Clean";
        case AnchorModePacked::Reliable: return "Reliable";
        case AnchorModePacked::Locked: return "Locked";
        case AnchorModePacked::Dirty: return "Dirty";
        case AnchorModePacked::Interpolated: return "Interpolated";
        case AnchorModePacked::Late: return "Late";
        case AnchorModePacked::Resolved: return "Resolved";
        case AnchorModePacked::Unreliable: return "Unreliable";
        case AnchorModePacked::Active: return "Active";
        case AnchorModePacked::Looping: return "Looping";
        case AnchorModePacked::Shared: return "Shared";
        case AnchorModePacked::Culled: return "Culled";
        case AnchorModePacked::Trigger: return "Trigger";
        case AnchorModePacked::OneShot: return "OneShot";
        case AnchorModePacked::Static: return "Static";
        case AnchorModePacked::Faded: return "Faded";
        case AnchorModePacked::Retired: return "Retired";
        case AnchorModePacked::Resident: return "Resident";
        case AnchorModePacked::Sensor: return "Sensor";
        case AnchorModePacked::Staged: return "Staged";
        case AnchorModePacked::None: return "None";
        case AnchorModePacked::Corrected: return "Corrected";
        case AnchorModePacked::Draining: return "Draining";
        case AnchorModePacked::Ordered: return "Ordered";
        case AnchorModePacked::Sleeping: return "Sleeping";
        case AnchorModePacked::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class SlotKind : uint16_t {
    Reliable = 0,
    Sequenced = 1,
    Active = 8,
    Lost = 3,
    Closed = 16,
    Retired = 20,
    Static = 6,
    Corrected = 14,
    None = 9,
    Streaming = 10,
    Idle = 11,
    Staged = 22,
    Ready = 48,
    Awake = 26,
    Locked = 28,
    Visible = 30,
    Dynamic = 17,
    Queued = 18,
    Clean = 36,
    Shared = 38,
    Ordered = 40,
    Sensor = 84,
    Occluded = 23,
    Interpolated = 92,
    Faded = 96
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Reliable: return "Reliable";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Active: return "Active";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Retired: return "Retired";
        case SlotKind::Static: return "Static";
        case SlotKind::Corrected: return "Corrected";
        case SlotKind::None: return "None";
        case SlotKind::Streaming: return "Streaming";
        case SlotKind::Idle: return "Idle";
        case SlotKind::Staged: return "Staged";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Locked: return "Locked";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Queued: return "Queued";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Shared: return "Shared";
        case SlotKind::Ordered: return "Ordered";
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Occluded: return "Occluded";
        case SlotKind::Interpolated: return "Interpolated";
        case SlotKind::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x638523D4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93B1B30Bu; k = (k << 12) | (k >> 20); k *= 0x13A79C03u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDB30C102u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93B1B30Bu; t = (t << 12) | (t >> 20); t *= 0x13A79C03u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellBufferStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CellBufferStable {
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

} // namespace ath::core
