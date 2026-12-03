// include/ath/core/bucket_set_0219.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <utility>
#include <mutex>
#include <cstddef>
#include <atomic>
#include <string>
#include <memory>
#include <cmath>
#include <cstdint>
#include <array>
#include "ath/core/chunk_writer_0065.h"
#include "ath/core/bucket_set_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_0219 = "41.30-beta";

// CellTable: fixed-size block pool with an intrusive free list.
class CellTable {
public:
    explicit CellTable(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~CellTable() { for (void* c : chunks_) std::free(c); }
    CellTable(const CellTable&) = delete;
    CellTable& operator=(const CellTable&) = delete;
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
    size_t blockSize() const noexcept { return blockSize_; }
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

enum class InputModeStable : uint16_t {
    Locked = 0,
    Faded = 4,
    Resolved = 2,
    Reliable = 12,
    Sensor = 8,
    None = 5,
    Late = 6,
    Corrected = 7,
    Interpolated = 16,
    OneShot = 9,
    Trigger = 10,
    Visible = 44,
    Unreliable = 48,
    Looping = 52,
    Lost = 56,
    Ducked = 30,
    Acked = 32,
    Closed = 34,
    Queued = 72,
    Resident = 76,
    Active = 20
};
inline const char* toString(InputModeStable v) {
    switch (v) {
        case InputModeStable::Locked: return "Locked";
        case InputModeStable::Faded: return "Faded";
        case InputModeStable::Resolved: return "Resolved";
        case InputModeStable::Reliable: return "Reliable";
        case InputModeStable::Sensor: return "Sensor";
        case InputModeStable::None: return "None";
        case InputModeStable::Late: return "Late";
        case InputModeStable::Corrected: return "Corrected";
        case InputModeStable::Interpolated: return "Interpolated";
        case InputModeStable::OneShot: return "OneShot";
        case InputModeStable::Trigger: return "Trigger";
        case InputModeStable::Visible: return "Visible";
        case InputModeStable::Unreliable: return "Unreliable";
        case InputModeStable::Looping: return "Looping";
        case InputModeStable::Lost: return "Lost";
        case InputModeStable::Ducked: return "Ducked";
        case InputModeStable::Acked: return "Acked";
        case InputModeStable::Closed: return "Closed";
        case InputModeStable::Queued: return "Queued";
        case InputModeStable::Resident: return "Resident";
        case InputModeStable::Active: return "Active";
    }
    return "?";
}

// SpanStore: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SpanStore {
public:
    explicit SpanStore(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2444841009331699381ull) >> 21) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

} // namespace ath::core
