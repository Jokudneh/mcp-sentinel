// src/core/memory/chunk_codec_02c0.cpp
// ath engine 41.30-beta -- core/memory
#include <cstring>
#include <utility>
#include <cstdlib>
#include <memory>
#include <new>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <cstdint>
#include "ath/render/token_window_0382.h"
#include "ath/net/input_registry_0808.h"

namespace ath::core {

static constexpr const char* kBuild_02c0 = "41.30-beta";

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketMixerMt: fixed-size block pool with an intrusive free list.
class BucketMixerMt {
public:
    explicit BucketMixerMt(size_t blockSize = 256, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~BucketMixerMt() { for (void* c : chunks_) std::free(c); }
    BucketMixerMt(const BucketMixerMt&) = delete;
    BucketMixerMt& operator=(const BucketMixerMt&) = delete;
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

inline uint32_t hashSlotMixMt(const void* data, size_t n, uint32_t seed = 0x4DA3DC8Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x67B8ED9Du; k = (k << 12) | (k >> 20); k *= 0xABDA7279u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5BE0F6D1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x67B8ED9Du; t = (t << 12) | (t >> 20); t *= 0xABDA7279u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
