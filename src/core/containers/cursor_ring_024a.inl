// src/core/containers/cursor_ring_024a.inl
// ath engine 41.30-beta -- core/containers
#include <new>
#include <atomic>
#include <thread>
#include <cstdlib>
#include <cmath>
#include <memory>
#include <utility>
#include <cstring>
#include <condition_variable>
#include <vector>

namespace ath::core {

static constexpr const char* kBuild_024a = "41.30-beta";

// PacketCursor: fixed-size block pool with an intrusive free list.
class PacketCursor {
public:
    explicit PacketCursor(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~PacketCursor() { for (void* c : chunks_) std::free(c); }
    PacketCursor(const PacketCursor&) = delete;
    PacketCursor& operator=(const PacketCursor&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

enum class TicketModeStable : uint16_t {
    Ducked = 0,
    Closed = 2,
    Culled = 4,
    Queued = 12,
    Stalled = 8,
    Ready = 10,
    Lost = 24,
    Muted = 7,
    Acked = 32,
    Clean = 9,
    Pending = 40,
    Looping = 11,
    Staged = 25,
    Static = 52,
    Faded = 14
};
inline const char* toString(TicketModeStable v) {
    switch (v) {
        case TicketModeStable::Ducked: return "Ducked";
        case TicketModeStable::Closed: return "Closed";
        case TicketModeStable::Culled: return "Culled";
        case TicketModeStable::Queued: return "Queued";
        case TicketModeStable::Stalled: return "Stalled";
        case TicketModeStable::Ready: return "Ready";
        case TicketModeStable::Lost: return "Lost";
        case TicketModeStable::Muted: return "Muted";
        case TicketModeStable::Acked: return "Acked";
        case TicketModeStable::Clean: return "Clean";
        case TicketModeStable::Pending: return "Pending";
        case TicketModeStable::Looping: return "Looping";
        case TicketModeStable::Staged: return "Staged";
        case TicketModeStable::Static: return "Static";
        case TicketModeStable::Faded: return "Faded";
    }
    return "?";
}

// IslandPoolLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class IslandPoolLocal {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
