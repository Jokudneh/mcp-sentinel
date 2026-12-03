// src/core/containers/glyph_reader_061a.inl
// ath engine 41.30-beta -- core/containers
#include <cstddef>
#include <cmath>
#include <vector>
#include <mutex>
#include <string>
#include <array>
#include "ath/render/chunk_resolver_05be.h"

namespace ath::core {

static constexpr const char* kBuild_061a = "41.30-beta";

// NodeTable: reflected CRC table for polynomial 0x4FAFEEFB.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x7EC8FCB1u, 0x62CE2495u, 0x1C06D824u, 0x5AC394DDu, 0x240B686Cu,
    0x380DB048u, 0x46C54CF9u, 0x2AD8F44Du, 0x541008FCu, 0x4816D0D8u, 0x36DE2C69u,
    0x701B6090u, 0x0ED39C21u, 0x12D54405u, 0x6C1DB8B4u, 0x55B1E89Au, 0x2B79142Bu,
    0x377FCC0Fu, 0x49B730BEu, 0x0F727C47u, 0x71BA80F6u, 0x6DBC58D2u, 0x1374A463u,
    0x7F691CD7u, 0x01A1E066u, 0x1DA73842u, 0x636FC4F3u, 0x25AA880Au, 0x5B6274BBu,
    0x4764AC9Fu, 0x39AC502Eu, 0x343C0CC3u, 0x4AF4F072u, 0x56F22856u, 0x283AD4E7u,
    0x6EFF981Eu, 0x103764AFu, 0x0C31BC8Bu, 0x72F9403Au, 0x1EE4F88Eu, 0x602C043Fu,
    0x7C2ADC1Bu, 0x02E220AAu, 0x44276C53u, 0x3AEF90E2u, 0x26E948C6u, 0x5821B477u,
    0x618DE459u, 0x1F4518E8u, 0x0343C0CCu, 0x7D8B3C7Du, 0x3B4E7084u, 0x45868C35u,
    0x59805411u, 0x2748A8A0u, 0x4B551014u, 0x359DECA5u, 0x299B3481u, 0x5753C830u,
    0x119684C9u, 0x6F5E7878u, 0x7358A05Cu, 0x0D905CEDu, 0x68781986u, 0x16B0E537u,
    0x0AB63D13u, 0x747EC1A2u, 0x32BB8D5Bu, 0x4C7371EAu, 0x5075A9CEu, 0x2EBD557Fu,
    0x42A0EDCBu, 0x3C68117Au, 0x206EC95Eu, 0x5EA635EFu, 0x18637916u, 0x66AB85A7u,
    0x7AAD5D83u, 0x0465A132u, 0x3DC9F11Cu, 0x43010DADu, 0x5F07D589u, 0x21CF2938u,
    0x670A65C1u, 0x19C29970u, 0x05C44154u, 0x7B0CBDE5u, 0x17110551u, 0x69D9F9E0u,
    0x75DF21C4u, 0x0B17DD75u, 0x4DD2918Cu, 0x331A6D3Du, 0x2F1CB519u, 0x51D449A8u,
    0x5C441545u, 0x228CE9F4u, 0x3E8A31D0u, 0x4042CD61u, 0x06878198u, 0x784F7D29u,
    0x6449A50Du, 0x1A8159BCu, 0x769CE108u, 0x08541DB9u, 0x1452C59Du, 0x6A9A392Cu,
    0x2C5F75D5u, 0x52978964u, 0x4E915140u, 0x3059ADF1u, 0x09F5FDDFu, 0x773D016Eu,
    0x6B3BD94Au, 0x15F325FBu, 0x53366902u, 0x2DFE95B3u, 0x31F84D97u, 0x4F30B126u,
    0x232D0992u, 0x5DE5F523u, 0x41E32D07u, 0x3F2BD1B6u, 0x79EE9D4Fu, 0x072661FEu,
    0x1B20B9DAu, 0x65E8456Bu, 0x4FAFEEFBu, 0x3167124Au, 0x2D61CA6Eu, 0x53A936DFu,
    0x156C7A26u, 0x6BA48697u, 0x77A25EB3u, 0x096AA202u, 0x65771AB6u, 0x1BBFE607u,
    0x07B93E23u, 0x7971C292u, 0x3FB48E6Bu, 0x417C72DAu, 0x5D7AAAFEu, 0x23B2564Fu,
    0x1A1E0661u, 0x64D6FAD0u, 0x78D022F4u, 0x0618DE45u, 0x40DD92BCu, 0x3E156E0Du,
    0x2213B629u, 0x5CDB4A98u, 0x30C6F22Cu, 0x4E0E0E9Du, 0x5208D6B9u, 0x2CC02A08u,
    0x6A0566F1u, 0x14CD9A40u, 0x08CB4264u, 0x7603BED5u, 0x7B93E238u, 0x055B1E89u,
    0x195DC6ADu, 0x67953A1Cu, 0x215076E5u, 0x5F988A54u, 0x439E5270u, 0x3D56AEC1u,
    0x514B1675u, 0x2F83EAC4u, 0x338532E0u, 0x4D4DCE51u, 0x0B8882A8u, 0x75407E19u,
    0x6946A63Du, 0x178E5A8Cu, 0x2E220AA2u, 0x50EAF613u, 0x4CEC2E37u, 0x3224D286u,
    0x74E19E7Fu, 0x0A2962CEu, 0x162FBAEAu, 0x68E7465Bu, 0x04FAFEEFu, 0x7A32025Eu,
    0x6634DA7Au, 0x18FC26CBu, 0x5E396A32u, 0x20F19683u, 0x3CF74EA7u, 0x423FB216u,
    0x27D7F77Du, 0x591F0BCCu, 0x4519D3E8u, 0x3BD12F59u, 0x7D1463A0u, 0x03DC9F11u,
    0x1FDA4735u, 0x6112BB84u, 0x0D0F0330u, 0x73C7FF81u, 0x6FC127A5u, 0x1109DB14u,
    0x57CC97EDu, 0x29046B5Cu, 0x3502B378u, 0x4BCA4FC9u, 0x72661FE7u, 0x0CAEE356u,
    0x10A83B72u, 0x6E60C7C3u, 0x28A58B3Au, 0x566D778Bu, 0x4A6BAFAFu, 0x34A3531Eu,
    0x58BEEBAAu, 0x2676171Bu, 0x3A70CF3Fu, 0x44B8338Eu, 0x027D7F77u, 0x7CB583C6u,
    0x60B35BE2u, 0x1E7BA753u, 0x13EBFBBEu, 0x6D23070Fu, 0x7125DF2Bu, 0x0FED239Au,
    0x49286F63u, 0x37E093D2u, 0x2BE64BF6u, 0x552EB747u, 0x39330FF3u, 0x47FBF342u,
    0x5BFD2B66u, 0x2535D7D7u, 0x63F09B2Eu, 0x1D38679Fu, 0x013EBFBBu, 0x7FF6430Au,
    0x465A1324u, 0x3892EF95u, 0x249437B1u, 0x5A5CCB00u, 0x1C9987F9u, 0x62517B48u,
    0x7E57A36Cu, 0x009F5FDDu, 0x6C82E769u, 0x124A1BD8u, 0x0E4CC3FCu, 0x70843F4Du,
    0x364173B4u, 0x48898F05u, 0x548F5721u, 0x2A47AB90u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkSetEx: fixed-size block pool with an intrusive free list.
class ChunkSetEx {
public:
    explicit ChunkSetEx(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ChunkSetEx() { for (void* c : chunks_) std::free(c); }
    ChunkSetEx(const ChunkSetEx&) = delete;
    ChunkSetEx& operator=(const ChunkSetEx&) = delete;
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

// ContactStreamLocal: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ContactStreamLocal {
public:
    explicit ContactStreamLocal(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1267819256509654105ull) >> 33) & mask_; }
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

// HandleSchedulerEx: fixed-size block pool with an intrusive free list.
class HandleSchedulerEx {
public:
    explicit HandleSchedulerEx(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleSchedulerEx() { for (void* c : chunks_) std::free(c); }
    HandleSchedulerEx(const HandleSchedulerEx&) = delete;
    HandleSchedulerEx& operator=(const HandleSchedulerEx&) = delete;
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

// HandleSinkFast: ring of formatted log records; oldest overwritten when full.
class HandleSinkFast {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeRegistryPacked: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class NodeRegistryPacked {
public:
    explicit NodeRegistryPacked(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5456689324090750655ull) >> 36) & mask_; }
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

// TicketCodecLite: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TicketCodecLite {
public:
    explicit TicketCodecLite(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1075360695609861823ull) >> 29) & mask_; }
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

enum class NodeKind : uint16_t {
    Streaming = 0,
    Visible = 2,
    Duplicate = 3,
    Predicted = 6,
    Sensor = 8,
    Sleeping = 5,
    Authoritative = 24,
    Draining = 7,
    Closed = 9,
    Awake = 36,
    Sequenced = 20,
    Dirty = 22
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Visible: return "Visible";
        case NodeKind::Duplicate: return "Duplicate";
        case NodeKind::Predicted: return "Predicted";
        case NodeKind::Sensor: return "Sensor";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Closed: return "Closed";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Dirty: return "Dirty";
    }
    return "?";
}

// ShardResolverPacked: fixed-size block pool with an intrusive free list.
class ShardResolverPacked {
public:
    explicit ShardResolverPacked(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardResolverPacked() { for (void* c : chunks_) std::free(c); }
    ShardResolverPacked(const ShardResolverPacked&) = delete;
    ShardResolverPacked& operator=(const ShardResolverPacked&) = delete;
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

// ChannelTable: vector with 4 inline slots before it touches the heap.
template <typename T>
class ChannelTable {
public:
    ChannelTable() : data_(inline_()), size_(0), cap_(4) {}
    ~ChannelTable() { clear(); if (data_ != inline_()) std::free(data_); }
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

inline uint32_t hashIslandMixPacked(const void* data, size_t n, uint32_t seed = 0xBCB0A71Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5BD79397u; k = (k << 16) | (k >> 16); k *= 0xBF1BCB53u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4E2923ECu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5BD79397u; t = (t << 16) | (t >> 16); t *= 0xBF1BCB53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketArenaDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TicketArenaDense {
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
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryTable: reflected CRC table for polynomial 0x85ADCD1F.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0xC466C73Eu, 0x83961443u, 0x47F0D37Du, 0x0C77B2B9u, 0xC8117587u,
    0x8FE1A6FAu, 0x4B8761C4u, 0x18EF6572u, 0xDC89A24Cu, 0x9B797131u, 0x5F1FB60Fu,
    0x1498D7CBu, 0xD0FE10F5u, 0x970EC388u, 0x536804B6u, 0x31DECAE4u, 0xF5B80DDAu,
    0xB248DEA7u, 0x762E1999u, 0x3DA9785Du, 0xF9CFBF63u, 0xBE3F6C1Eu, 0x7A59AB20u,
    0x2931AF96u, 0xED5768A8u, 0xAAA7BBD5u, 0x6EC17CEBu, 0x25461D2Fu, 0xE120DA11u,
    0xA6D0096Cu, 0x62B6CE52u, 0x63BD95C8u, 0xA7DB52F6u, 0xE02B818Bu, 0x244D46B5u,
    0x6FCA2771u, 0xABACE04Fu, 0xEC5C3332u, 0x283AF40Cu, 0x7B52F0BAu, 0xBF343784u,
    0xF8C4E4F9u, 0x3CA223C7u, 0x77254203u, 0xB343853Du, 0xF4B35640u, 0x30D5917Eu,
    0x52635F2Cu, 0x96059812u, 0xD1F54B6Fu, 0x15938C51u, 0x5E14ED95u, 0x9A722AABu,
    0xDD82F9D6u, 0x19E43EE8u, 0x4A8C3A5Eu, 0x8EEAFD60u, 0xC91A2E1Du, 0x0D7CE923u,
    0x46FB88E7u, 0x829D4FD9u, 0xC56D9CA4u, 0x010B5B9Au, 0xC77B2B90u, 0x031DECAEu,
    0x44ED3FD3u, 0x808BF8EDu, 0xCB0C9929u, 0x0F6A5E17u, 0x489A8D6Au, 0x8CFC4A54u,
    0xDF944EE2u, 0x1BF289DCu, 0x5C025AA1u, 0x98649D9Fu, 0xD3E3FC5Bu, 0x17853B65u,
    0x5075E818u, 0x94132F26u, 0xF6A5E174u, 0x32C3264Au, 0x7533F537u, 0xB1553209u,
    0xFAD253CDu, 0x3EB494F3u, 0x7944478Eu, 0xBD2280B0u, 0xEE4A8406u, 0x2A2C4338u,
    0x6DDC9045u, 0xA9BA577Bu, 0xE23D36BFu, 0x265BF181u, 0x61AB22FCu, 0xA5CDE5C2u,
    0xA4C6BE58u, 0x60A07966u, 0x2750AA1Bu, 0xE3366D25u, 0xA8B10CE1u, 0x6CD7CBDFu,
    0x2B2718A2u, 0xEF41DF9Cu, 0xBC29DB2Au, 0x784F1C14u, 0x3FBFCF69u, 0xFBD90857u,
    0xB05E6993u, 0x7438AEADu, 0x33C87DD0u, 0xF7AEBAEEu, 0x951874BCu, 0x517EB382u,
    0x168E60FFu, 0xD2E8A7C1u, 0x996FC605u, 0x5D09013Bu, 0x1AF9D246u, 0xDE9F1578u,
    0x8DF711CEu, 0x4991D6F0u, 0x0E61058Du, 0xCA07C2B3u, 0x8180A377u, 0x45E66449u,
    0x0216B734u, 0xC670700Au, 0x85ADCD1Fu, 0x41CB0A21u, 0x063BD95Cu, 0xC25D1E62u,
    0x89DA7FA6u, 0x4DBCB898u, 0x0A4C6BE5u, 0xCE2AACDBu, 0x9D42A86Du, 0x59246F53u,
    0x1ED4BC2Eu, 0xDAB27B10u, 0x91351AD4u, 0x5553DDEAu, 0x12A30E97u, 0xD6C5C9A9u,
    0xB47307FBu, 0x7015C0C5u, 0x37E513B8u, 0xF383D486u, 0xB804B542u, 0x7C62727Cu,
    0x3B92A101u, 0xFFF4663Fu, 0xAC9C6289u, 0x68FAA5B7u, 0x2F0A76CAu, 0xEB6CB1F4u,
    0xA0EBD030u, 0x648D170Eu, 0x237DC473u, 0xE71B034Du, 0xE61058D7u, 0x22769FE9u,
    0x65864C94u, 0xA1E08BAAu, 0xEA67EA6Eu, 0x2E012D50u, 0x69F1FE2Du, 0xAD973913u,
    0xFEFF3DA5u, 0x3A99FA9Bu, 0x7D6929E6u, 0xB90FEED8u, 0xF2888F1Cu, 0x36EE4822u,
    0x711E9B5Fu, 0xB5785C61u, 0xD7CE9233u, 0x13A8550Du, 0x54588670u, 0x903E414Eu,
    0xDBB9208Au, 0x1FDFE7B4u, 0x582F34C9u, 0x9C49F3F7u, 0xCF21F741u, 0x0B47307Fu,
    0x4CB7E302u, 0x88D1243Cu, 0xC35645F8u, 0x073082C6u, 0x40C051BBu, 0x84A69685u,
    0x42D6E68Fu, 0x86B021B1u, 0xC140F2CCu, 0x052635F2u, 0x4EA15436u, 0x8AC79308u,
    0xCD374075u, 0x0951874Bu, 0x5A3983FDu, 0x9E5F44C3u, 0xD9AF97BEu, 0x1DC95080u,
    0x564E3144u, 0x9228F67Au, 0xD5D82507u, 0x11BEE239u, 0x73082C6Bu, 0xB76EEB55u,
    0xF09E3828u, 0x34F8FF16u, 0x7F7F9ED2u, 0xBB1959ECu, 0xFCE98A91u, 0x388F4DAFu,
    0x6BE74919u, 0xAF818E27u, 0xE8715D5Au, 0x2C179A64u, 0x6790FBA0u, 0xA3F63C9Eu,
    0xE406EFE3u, 0x206028DDu, 0x216B7347u, 0xE50DB479u, 0xA2FD6704u, 0x669BA03Au,
    0x2D1CC1FEu, 0xE97A06C0u, 0xAE8AD5BDu, 0x6AEC1283u, 0x39841635u, 0xFDE2D10Bu,
    0xBA120276u, 0x7E74C548u, 0x35F3A48Cu, 0xF19563B2u, 0xB665B0CFu, 0x720377F1u,
    0x10B5B9A3u, 0xD4D37E9Du, 0x9323ADE0u, 0x57456ADEu, 0x1CC20B1Au, 0xD8A4CC24u,
    0x9F541F59u, 0x5B32D867u, 0x085ADCD1u, 0xCC3C1BEFu, 0x8BCCC892u, 0x4FAA0FACu,
    0x042D6E68u, 0xC04BA956u, 0x87BB7A2Bu, 0x43DDBD15u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
