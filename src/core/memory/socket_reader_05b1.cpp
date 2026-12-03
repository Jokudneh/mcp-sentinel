// src/core/memory/socket_reader_05b1.cpp
// ath engine 41.30-beta -- core/memory
#include <string>
#include <memory>
#include <cstdint>
#include <algorithm>
#include <mutex>
#include <condition_variable>
#include <cstdlib>
#include <cstddef>
#include <new>

namespace ath::core {

static constexpr const char* kBuild_05b1 = "41.30-beta";

// PixelTableFast: fixed-size block pool with an intrusive free list.
class PixelTableFast {
public:
    explicit PixelTableFast(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelTableFast() { for (void* c : chunks_) std::free(c); }
    PixelTableFast(const PixelTableFast&) = delete;
    PixelTableFast& operator=(const PixelTableFast&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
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

// ChannelPlannerDense: bump allocator, reset per frame; never frees individual allocations.
class ChannelPlannerDense {
public:
    explicit ChannelPlannerDense(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelPlannerDense() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// CursorWindowShared: fixed-size block pool with an intrusive free list.
class CursorWindowShared {
public:
    explicit CursorWindowShared(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~CursorWindowShared() { for (void* c : chunks_) std::free(c); }
    CursorWindowShared(const CursorWindowShared&) = delete;
    CursorWindowShared& operator=(const CursorWindowShared&) = delete;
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

} // namespace ath::core
