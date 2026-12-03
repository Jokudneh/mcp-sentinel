// src/core/containers/tile_reader_0227.cpp
// ath engine 41.30-beta -- core/containers
#include <cmath>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <algorithm>
#include <new>
#include <cstddef>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_0227 = "41.30-beta";

// BoneCodec: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BoneCodec {
public:
    explicit BoneCodec(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4811115055012055399ull) >> 24) & mask_; }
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

// ProbeMixer: fixed-size block pool with an intrusive free list.
class ProbeMixer {
public:
    explicit ProbeMixer(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ProbeMixer() { for (void* c : chunks_) std::free(c); }
    ProbeMixer(const ProbeMixer&) = delete;
    ProbeMixer& operator=(const ProbeMixer&) = delete;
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

enum class LayerStateDense : uint16_t {
    None = 0,
    Sensor = 4,
    Dirty = 2,
    Duplicate = 12,
    Idle = 8,
    Static = 5,
    Late = 24,
    Dynamic = 28,
    OneShot = 32,
    Faded = 9,
    Muted = 10,
    Evicted = 11,
    Reliable = 25,
    Culled = 13,
    Pending = 14,
    Shared = 60,
    Unique = 64,
    Looping = 17,
    Corrected = 36,
    Trigger = 38,
    Occluded = 40,
    Streaming = 84,
    Kinematic = 22,
    Predicted = 23,
    Ordered = 96,
    Resident = 26,
    Stalled = 27,
    Open = 54,
    Unreliable = 112,
    Ducked = 29,
    Retired = 30
};
inline const char* toString(LayerStateDense v) {
    switch (v) {
        case LayerStateDense::None: return "None";
        case LayerStateDense::Sensor: return "Sensor";
        case LayerStateDense::Dirty: return "Dirty";
        case LayerStateDense::Duplicate: return "Duplicate";
        case LayerStateDense::Idle: return "Idle";
        case LayerStateDense::Static: return "Static";
        case LayerStateDense::Late: return "Late";
        case LayerStateDense::Dynamic: return "Dynamic";
        case LayerStateDense::OneShot: return "OneShot";
        case LayerStateDense::Faded: return "Faded";
        case LayerStateDense::Muted: return "Muted";
        case LayerStateDense::Evicted: return "Evicted";
        case LayerStateDense::Reliable: return "Reliable";
        case LayerStateDense::Culled: return "Culled";
        case LayerStateDense::Pending: return "Pending";
        case LayerStateDense::Shared: return "Shared";
        case LayerStateDense::Unique: return "Unique";
        case LayerStateDense::Looping: return "Looping";
        case LayerStateDense::Corrected: return "Corrected";
        case LayerStateDense::Trigger: return "Trigger";
        case LayerStateDense::Occluded: return "Occluded";
        case LayerStateDense::Streaming: return "Streaming";
        case LayerStateDense::Kinematic: return "Kinematic";
        case LayerStateDense::Predicted: return "Predicted";
        case LayerStateDense::Ordered: return "Ordered";
        case LayerStateDense::Resident: return "Resident";
        case LayerStateDense::Stalled: return "Stalled";
        case LayerStateDense::Open: return "Open";
        case LayerStateDense::Unreliable: return "Unreliable";
        case LayerStateDense::Ducked: return "Ducked";
        case LayerStateDense::Retired: return "Retired";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0xC18E715B.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0xFF702F3Fu, 0x7DFCBCC9u, 0x828C93F6u, 0xFBF97992u, 0x048956ADu,
    0x8605C55Bu, 0x7975EA64u, 0x74EE1193u, 0x8B9E3EACu, 0x0912AD5Au, 0xF6628265u,
    0x8F176801u, 0x7067473Eu, 0xF2EBD4C8u, 0x0D9BFBF7u, 0xE9DC2326u, 0x16AC0C19u,
    0x94209FEFu, 0x6B50B0D0u, 0x12255AB4u, 0xED55758Bu, 0x6FD9E67Du, 0x90A9C942u,
    0x9D3232B5u, 0x62421D8Au, 0xE0CE8E7Cu, 0x1FBEA143u, 0x66CB4B27u, 0x99BB6418u,
    0x1B37F7EEu, 0xE447D8D1u, 0x50A4A4FBu, 0xAFD48BC4u, 0x2D581832u, 0xD228370Du,
    0xAB5DDD69u, 0x542DF256u, 0xD6A161A0u, 0x29D14E9Fu, 0x244AB568u, 0xDB3A9A57u,
    0x59B609A1u, 0xA6C6269Eu, 0xDFB3CCFAu, 0x20C3E3C5u, 0xA24F7033u, 0x5D3F5F0Cu,
    0xB97887DDu, 0x4608A8E2u, 0xC4843B14u, 0x3BF4142Bu, 0x4281FE4Fu, 0xBDF1D170u,
    0x3F7D4286u, 0xC00D6DB9u, 0xCD96964Eu, 0x32E6B971u, 0xB06A2A87u, 0x4F1A05B8u,
    0x366FEFDCu, 0xC91FC0E3u, 0x4B935315u, 0xB4E37C2Au, 0xA14949F6u, 0x5E3966C9u,
    0xDCB5F53Fu, 0x23C5DA00u, 0x5AB03064u, 0xA5C01F5Bu, 0x274C8CADu, 0xD83CA392u,
    0xD5A75865u, 0x2AD7775Au, 0xA85BE4ACu, 0x572BCB93u, 0x2E5E21F7u, 0xD12E0EC8u,
    0x53A29D3Eu, 0xACD2B201u, 0x48956AD0u, 0xB7E545EFu, 0x3569D619u, 0xCA19F926u,
    0xB36C1342u, 0x4C1C3C7Du, 0xCE90AF8Bu, 0x31E080B4u, 0x3C7B7B43u, 0xC30B547Cu,
    0x4187C78Au, 0xBEF7E8B5u, 0xC78202D1u, 0x38F22DEEu, 0xBA7EBE18u, 0x450E9127u,
    0xF1EDED0Du, 0x0E9DC232u, 0x8C1151C4u, 0x73617EFBu, 0x0A14949Fu, 0xF564BBA0u,
    0x77E82856u, 0x88980769u, 0x8503FC9Eu, 0x7A73D3A1u, 0xF8FF4057u, 0x078F6F68u,
    0x7EFA850Cu, 0x818AAA33u, 0x030639C5u, 0xFC7616FAu, 0x1831CE2Bu, 0xE741E114u,
    0x65CD72E2u, 0x9ABD5DDDu, 0xE3C8B7B9u, 0x1CB89886u, 0x9E340B70u, 0x6144244Fu,
    0x6CDFDFB8u, 0x93AFF087u, 0x11236371u, 0xEE534C4Eu, 0x9726A62Au, 0x68568915u,
    0xEADA1AE3u, 0x15AA35DCu, 0xC18E715Bu, 0x3EFE5E64u, 0xBC72CD92u, 0x4302E2ADu,
    0x3A7708C9u, 0xC50727F6u, 0x478BB400u, 0xB8FB9B3Fu, 0xB56060C8u, 0x4A104FF7u,
    0xC89CDC01u, 0x37ECF33Eu, 0x4E99195Au, 0xB1E93665u, 0x3365A593u, 0xCC158AACu,
    0x2852527Du, 0xD7227D42u, 0x55AEEEB4u, 0xAADEC18Bu, 0xD3AB2BEFu, 0x2CDB04D0u,
    0xAE579726u, 0x5127B819u, 0x5CBC43EEu, 0xA3CC6CD1u, 0x2140FF27u, 0xDE30D018u,
    0xA7453A7Cu, 0x58351543u, 0xDAB986B5u, 0x25C9A98Au, 0x912AD5A0u, 0x6E5AFA9Fu,
    0xECD66969u, 0x13A64656u, 0x6AD3AC32u, 0x95A3830Du, 0x172F10FBu, 0xE85F3FC4u,
    0xE5C4C433u, 0x1AB4EB0Cu, 0x983878FAu, 0x674857C5u, 0x1E3DBDA1u, 0xE14D929Eu,
    0x63C10168u, 0x9CB12E57u, 0x78F6F686u, 0x8786D9B9u, 0x050A4A4Fu, 0xFA7A6570u,
    0x830F8F14u, 0x7C7FA02Bu, 0xFEF333DDu, 0x01831CE2u, 0x0C18E715u, 0xF368C82Au,
    0x71E45BDCu, 0x8E9474E3u, 0xF7E19E87u, 0x0891B1B8u, 0x8A1D224Eu, 0x756D0D71u,
    0x60C738ADu, 0x9FB71792u, 0x1D3B8464u, 0xE24BAB5Bu, 0x9B3E413Fu, 0x644E6E00u,
    0xE6C2FDF6u, 0x19B2D2C9u, 0x1429293Eu, 0xEB590601u, 0x69D595F7u, 0x96A5BAC8u,
    0xEFD050ACu, 0x10A07F93u, 0x922CEC65u, 0x6D5CC35Au, 0x891B1B8Bu, 0x766B34B4u,
    0xF4E7A742u, 0x0B97887Du, 0x72E26219u, 0x8D924D26u, 0x0F1EDED0u, 0xF06EF1EFu,
    0xFDF50A18u, 0x02852527u, 0x8009B6D1u, 0x7F7999EEu, 0x060C738Au, 0xF97C5CB5u,
    0x7BF0CF43u, 0x8480E07Cu, 0x30639C56u, 0xCF13B369u, 0x4D9F209Fu, 0xB2EF0FA0u,
    0xCB9AE5C4u, 0x34EACAFBu, 0xB666590Du, 0x49167632u, 0x448D8DC5u, 0xBBFDA2FAu,
    0x3971310Cu, 0xC6011E33u, 0xBF74F457u, 0x4004DB68u, 0xC288489Eu, 0x3DF867A1u,
    0xD9BFBF70u, 0x26CF904Fu, 0xA44303B9u, 0x5B332C86u, 0x2246C6E2u, 0xDD36E9DDu,
    0x5FBA7A2Bu, 0xA0CA5514u, 0xAD51AEE3u, 0x522181DCu, 0xD0AD122Au, 0x2FDD3D15u,
    0x56A8D771u, 0xA9D8F84Eu, 0x2B546BB8u, 0xD4244487u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorAllocator: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class CursorAllocator {
public:
    explicit CursorAllocator(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 122159566052636861ull) >> 30) & mask_; }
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

// TokenMap: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TokenMap {
public:
    explicit TokenMap(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7656450661062368793ull) >> 26) & mask_; }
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

// SpanSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanSet {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandFilterMt: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class IslandFilterMt {
public:
    explicit IslandFilterMt(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7055120216434843339ull) >> 25) & mask_; }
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

// RegionGrid: vector with 4 inline slots before it touches the heap.
template <typename T>
class RegionGrid {
public:
    RegionGrid() : data_(inline_()), size_(0), cap_(4) {}
    ~RegionGrid() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
