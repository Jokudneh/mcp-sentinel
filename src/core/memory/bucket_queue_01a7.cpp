// src/core/memory/bucket_queue_01a7.cpp
// ath engine 41.30-beta -- core/memory
#include <thread>
#include <memory>
#include <vector>
#include <string>
#include <cstring>
#include <array>
#include <functional>
#include <condition_variable>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_01a7 = "41.30-beta";

// BoneBuffer: fixed-size block pool with an intrusive free list.
class BoneBuffer {
public:
    explicit BoneBuffer(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BoneBuffer() { for (void* c : chunks_) std::free(c); }
    BoneBuffer(const BoneBuffer&) = delete;
    BoneBuffer& operator=(const BoneBuffer&) = delete;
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

// IslandTable: reflected CRC table for polynomial 0xE3A407D9.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0xE8CABF8Au, 0x16DD70A7u, 0xFE17CF2Du, 0x2DBAE14Eu, 0xC5705EC4u,
    0x3B6791E9u, 0xD3AD2E63u, 0x5B75C29Cu, 0xB3BF7D16u, 0x4DA8B23Bu, 0xA5620DB1u,
    0x76CF23D2u, 0x9E059C58u, 0x60125375u, 0x88D8ECFFu, 0xB6EB8538u, 0x5E213AB2u,
    0xA036F59Fu, 0x48FC4A15u, 0x9B516476u, 0x739BDBFCu, 0x8D8C14D1u, 0x6546AB5Bu,
    0xED9E47A4u, 0x0554F82Eu, 0xFB433703u, 0x13898889u, 0xC024A6EAu, 0x28EE1960u,
    0xD6F9D64Du, 0x3E3369C7u, 0xAA9F05C3u, 0x4255BA49u, 0xBC427564u, 0x5488CAEEu,
    0x8725E48Du, 0x6FEF5B07u, 0x91F8942Au, 0x79322BA0u, 0xF1EAC75Fu, 0x192078D5u,
    0xE737B7F8u, 0x0FFD0872u, 0xDC502611u, 0x349A999Bu, 0xCA8D56B6u, 0x2247E93Cu,
    0x1C7480FBu, 0xF4BE3F71u, 0x0AA9F05Cu, 0xE2634FD6u, 0x31CE61B5u, 0xD904DE3Fu,
    0x27131112u, 0xCFD9AE98u, 0x47014267u, 0xAFCBFDEDu, 0x51DC32C0u, 0xB9168D4Au,
    0x6ABBA329u, 0x82711CA3u, 0x7C66D38Eu, 0x94AC6C04u, 0x92760435u, 0x7ABCBBBFu,
    0x84AB7492u, 0x6C61CB18u, 0xBFCCE57Bu, 0x57065AF1u, 0xA91195DCu, 0x41DB2A56u,
    0xC903C6A9u, 0x21C97923u, 0xDFDEB60Eu, 0x37140984u, 0xE4B927E7u, 0x0C73986Du,
    0xF2645740u, 0x1AAEE8CAu, 0x249D810Du, 0xCC573E87u, 0x3240F1AAu, 0xDA8A4E20u,
    0x09276043u, 0xE1EDDFC9u, 0x1FFA10E4u, 0xF730AF6Eu, 0x7FE84391u, 0x9722FC1Bu,
    0x69353336u, 0x81FF8CBCu, 0x5252A2DFu, 0xBA981D55u, 0x448FD278u, 0xAC456DF2u,
    0x38E901F6u, 0xD023BE7Cu, 0x2E347151u, 0xC6FECEDBu, 0x1553E0B8u, 0xFD995F32u,
    0x038E901Fu, 0xEB442F95u, 0x639CC36Au, 0x8B567CE0u, 0x7541B3CDu, 0x9D8B0C47u,
    0x4E262224u, 0xA6EC9DAEu, 0x58FB5283u, 0xB031ED09u, 0x8E0284CEu, 0x66C83B44u,
    0x98DFF469u, 0x70154BE3u, 0xA3B86580u, 0x4B72DA0Au, 0xB5651527u, 0x5DAFAAADu,
    0xD5774652u, 0x3DBDF9D8u, 0xC3AA36F5u, 0x2B60897Fu, 0xF8CDA71Cu, 0x10071896u,
    0xEE10D7BBu, 0x06DA6831u, 0xE3A407D9u, 0x0B6EB853u, 0xF579777Eu, 0x1DB3C8F4u,
    0xCE1EE697u, 0x26D4591Du, 0xD8C39630u, 0x300929BAu, 0xB8D1C545u, 0x501B7ACFu,
    0xAE0CB5E2u, 0x46C60A68u, 0x956B240Bu, 0x7DA19B81u, 0x83B654ACu, 0x6B7CEB26u,
    0x554F82E1u, 0xBD853D6Bu, 0x4392F246u, 0xAB584DCCu, 0x78F563AFu, 0x903FDC25u,
    0x6E281308u, 0x86E2AC82u, 0x0E3A407Du, 0xE6F0FFF7u, 0x18E730DAu, 0xF02D8F50u,
    0x2380A133u, 0xCB4A1EB9u, 0x355DD194u, 0xDD976E1Eu, 0x493B021Au, 0xA1F1BD90u,
    0x5FE672BDu, 0xB72CCD37u, 0x6481E354u, 0x8C4B5CDEu, 0x725C93F3u, 0x9A962C79u,
    0x124EC086u, 0xFA847F0Cu, 0x0493B021u, 0xEC590FABu, 0x3FF421C8u, 0xD73E9E42u,
    0x2929516Fu, 0xC1E3EEE5u, 0xFFD08722u, 0x171A38A8u, 0xE90DF785u, 0x01C7480Fu,
    0xD26A666Cu, 0x3AA0D9E6u, 0xC4B716CBu, 0x2C7DA941u, 0xA4A545BEu, 0x4C6FFA34u,
    0xB2783519u, 0x5AB28A93u, 0x891FA4F0u, 0x61D51B7Au, 0x9FC2D457u, 0x77086BDDu,
    0x71D203ECu, 0x9918BC66u, 0x670F734Bu, 0x8FC5CCC1u, 0x5C68E2A2u, 0xB4A25D28u,
    0x4AB59205u, 0xA27F2D8Fu, 0x2AA7C170u, 0xC26D7EFAu, 0x3C7AB1D7u, 0xD4B00E5Du,
    0x071D203Eu, 0xEFD79FB4u, 0x11C05099u, 0xF90AEF13u, 0xC73986D4u, 0x2FF3395Eu,
    0xD1E4F673u, 0x392E49F9u, 0xEA83679Au, 0x0249D810u, 0xFC5E173Du, 0x1494A8B7u,
    0x9C4C4448u, 0x7486FBC2u, 0x8A9134EFu, 0x625B8B65u, 0xB1F6A506u, 0x593C1A8Cu,
    0xA72BD5A1u, 0x4FE16A2Bu, 0xDB4D062Fu, 0x3387B9A5u, 0xCD907688u, 0x255AC902u,
    0xF6F7E761u, 0x1E3D58EBu, 0xE02A97C6u, 0x08E0284Cu, 0x8038C4B3u, 0x68F27B39u,
    0x96E5B414u, 0x7E2F0B9Eu, 0xAD8225FDu, 0x45489A77u, 0xBB5F555Au, 0x5395EAD0u,
    0x6DA68317u, 0x856C3C9Du, 0x7B7BF3B0u, 0x93B14C3Au, 0x401C6259u, 0xA8D6DDD3u,
    0x56C112FEu, 0xBE0BAD74u, 0x36D3418Bu, 0xDE19FE01u, 0x200E312Cu, 0xC8C48EA6u,
    0x1B69A0C5u, 0xF3A31F4Fu, 0x0DB4D062u, 0xE57E6FE8u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x4A3FF154u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71B33AA5u; k = (k << 14) | (k >> 18); k *= 0x69483233u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE80B5CA4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71B33AA5u; t = (t << 14) | (t >> 18); t *= 0x69483233u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMixLinear(const void* data, size_t n, uint32_t seed = 0x3371E789u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CB4B1FBu; k = (k << 14) | (k >> 18); k *= 0xF9736179u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x71706B8Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CB4B1FBu; t = (t << 14) | (t >> 18); t *= 0xF9736179u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xE5088D17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D89B5F5u; k = (k << 14) | (k >> 18); k *= 0x7D428DF5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF5757663u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D89B5F5u; t = (t << 14) | (t >> 18); t *= 0x7D428DF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xBEFD9531u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8EDFB5C3u; k = (k << 15) | (k >> 17); k *= 0x92CF1A7Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8D54C767u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8EDFB5C3u; t = (t << 15) | (t >> 17); t *= 0x92CF1A7Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xD8A065EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x48C7FFE3u; k = (k << 12) | (k >> 20); k *= 0x3B39E7E3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5BC97054u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x48C7FFE3u; t = (t << 12) | (t >> 20); t *= 0x3B39E7E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x3DC98085u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2491A283u; k = (k << 17) | (k >> 15); k *= 0x61AD2A73u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB0C46277u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2491A283u; t = (t << 17) | (t >> 15); t *= 0x61AD2A73u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketSampler: bump allocator, reset per frame; never frees individual allocations.
class TicketSampler {
public:
    explicit TicketSampler(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketSampler() { std::free(base_); }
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

// HandleTree: bump allocator, reset per frame; never frees individual allocations.
class HandleTree {
public:
    explicit HandleTree(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~HandleTree() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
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

// LayerTreeDense: bump allocator, reset per frame; never frees individual allocations.
class LayerTreeDense {
public:
    explicit LayerTreeDense(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LayerTreeDense() { std::free(base_); }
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

// BatchVecLite: 3-component vector helpers.
struct BatchVecLite { float x, y, z; };
inline BatchVecLite operator+(BatchVecLite a, BatchVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecLite operator-(BatchVecLite a, BatchVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecLite operator*(BatchVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecLite a, BatchVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecLite cross(BatchVecLite a, BatchVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecLite a) { return std::sqrt(dot(a, a)); }
inline BatchVecLite normalize(BatchVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecLite{0, 0, 0}; }
inline BatchVecLite lerp(BatchVecLite a, BatchVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMixOrdered(const void* data, size_t n, uint32_t seed = 0xC9C5AA0Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE0AF6E0Du; k = (k << 17) | (k >> 15); k *= 0xF28D9F4Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x11F1208Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE0AF6E0Du; t = (t << 17) | (t >> 15); t *= 0xF28D9F4Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMixLinear(const void* data, size_t n, uint32_t seed = 0xADA34162u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEEB96661u; k = (k << 14) | (k >> 18); k *= 0x572ED9F9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEB82BC9Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEEB96661u; t = (t << 14) | (t >> 18); t *= 0x572ED9F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaMixerOrdered: fixed-size block pool with an intrusive free list.
class ReplicaMixerOrdered {
public:
    explicit ReplicaMixerOrdered(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaMixerOrdered() { for (void* c : chunks_) std::free(c); }
    ReplicaMixerOrdered(const ReplicaMixerOrdered&) = delete;
    ReplicaMixerOrdered& operator=(const ReplicaMixerOrdered&) = delete;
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

// SlotVecLite: 3-component vector helpers.
struct SlotVecLite { float x, y, z; };
inline SlotVecLite operator+(SlotVecLite a, SlotVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecLite operator-(SlotVecLite a, SlotVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecLite operator*(SlotVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecLite a, SlotVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecLite cross(SlotVecLite a, SlotVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecLite a) { return std::sqrt(dot(a, a)); }
inline SlotVecLite normalize(SlotVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecLite{0, 0, 0}; }
inline SlotVecLite lerp(SlotVecLite a, SlotVecLite b, float t) { return a + (b - a) * t; }

// LaneSinkOrdered: ring of formatted log records; oldest overwritten when full.
class LaneSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceSinkSparse: ring of formatted log records; oldest overwritten when full.
class VoiceSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketReaderPacked: fixed-size block pool with an intrusive free list.
class TicketReaderPacked {
public:
    explicit TicketReaderPacked(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TicketReaderPacked() { for (void* c : chunks_) std::free(c); }
    TicketReaderPacked(const TicketReaderPacked&) = delete;
    TicketReaderPacked& operator=(const TicketReaderPacked&) = delete;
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

// VoiceWindowMt: fixed-size block pool with an intrusive free list.
class VoiceWindowMt {
public:
    explicit VoiceWindowMt(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceWindowMt() { for (void* c : chunks_) std::free(c); }
    VoiceWindowMt(const VoiceWindowMt&) = delete;
    VoiceWindowMt& operator=(const VoiceWindowMt&) = delete;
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

// TicketTableLinear: reflected CRC table for polynomial 0x319C7649.
static const uint32_t kTicketTableLinear[256] = {
    0x00000000u, 0x0E577071u, 0x1CAEE0E2u, 0x12F99093u, 0x395DC1C4u, 0x370AB1B5u,
    0x25F32126u, 0x2BA45157u, 0x11836F1Bu, 0x1FD41F6Au, 0x0D2D8FF9u, 0x037AFF88u,
    0x28DEAEDFu, 0x2689DEAEu, 0x34704E3Du, 0x3A273E4Cu, 0x2306DE36u, 0x2D51AE47u,
    0x3FA83ED4u, 0x31FF4EA5u, 0x1A5B1FF2u, 0x140C6F83u, 0x06F5FF10u, 0x08A28F61u,
    0x3285B12Du, 0x3CD2C15Cu, 0x2E2B51CFu, 0x207C21BEu, 0x0BD870E9u, 0x058F0098u,
    0x1776900Bu, 0x1921E07Au, 0x253550FFu, 0x2B62208Eu, 0x399BB01Du, 0x37CCC06Cu,
    0x1C68913Bu, 0x123FE14Au, 0x00C671D9u, 0x0E9101A8u, 0x34B63FE4u, 0x3AE14F95u,
    0x2818DF06u, 0x264FAF77u, 0x0DEBFE20u, 0x03BC8E51u, 0x11451EC2u, 0x1F126EB3u,
    0x06338EC9u, 0x0864FEB8u, 0x1A9D6E2Bu, 0x14CA1E5Au, 0x3F6E4F0Du, 0x31393F7Cu,
    0x23C0AFEFu, 0x2D97DF9Eu, 0x17B0E1D2u, 0x19E791A3u, 0x0B1E0130u, 0x05497141u,
    0x2EED2016u, 0x20BA5067u, 0x3243C0F4u, 0x3C14B085u, 0x29524D6Du, 0x27053D1Cu,
    0x35FCAD8Fu, 0x3BABDDFEu, 0x100F8CA9u, 0x1E58FCD8u, 0x0CA16C4Bu, 0x02F61C3Au,
    0x38D12276u, 0x36865207u, 0x247FC294u, 0x2A28B2E5u, 0x018CE3B2u, 0x0FDB93C3u,
    0x1D220350u, 0x13757321u, 0x0A54935Bu, 0x0403E32Au, 0x16FA73B9u, 0x18AD03C8u,
    0x3309529Fu, 0x3D5E22EEu, 0x2FA7B27Du, 0x21F0C20Cu, 0x1BD7FC40u, 0x15808C31u,
    0x07791CA2u, 0x092E6CD3u, 0x228A3D84u, 0x2CDD4DF5u, 0x3E24DD66u, 0x3073AD17u,
    0x0C671D92u, 0x02306DE3u, 0x10C9FD70u, 0x1E9E8D01u, 0x353ADC56u, 0x3B6DAC27u,
    0x29943CB4u, 0x27C34CC5u, 0x1DE47289u, 0x13B302F8u, 0x014A926Bu, 0x0F1DE21Au,
    0x24B9B34Du, 0x2AEEC33Cu, 0x381753AFu, 0x364023DEu, 0x2F61C3A4u, 0x2136B3D5u,
    0x33CF2346u, 0x3D985337u, 0x163C0260u, 0x186B7211u, 0x0A92E282u, 0x04C592F3u,
    0x3EE2ACBFu, 0x30B5DCCEu, 0x224C4C5Du, 0x2C1B3C2Cu, 0x07BF6D7Bu, 0x09E81D0Au,
    0x1B118D99u, 0x1546FDE8u, 0x319C7649u, 0x3FCB0638u, 0x2D3296ABu, 0x2365E6DAu,
    0x08C1B78Du, 0x0696C7FCu, 0x146F576Fu, 0x1A38271Eu, 0x201F1952u, 0x2E486923u,
    0x3CB1F9B0u, 0x32E689C1u, 0x1942D896u, 0x1715A8E7u, 0x05EC3874u, 0x0BBB4805u,
    0x129AA87Fu, 0x1CCDD80Eu, 0x0E34489Du, 0x006338ECu, 0x2BC769BBu, 0x259019CAu,
    0x37698959u, 0x393EF928u, 0x0319C764u, 0x0D4EB715u, 0x1FB72786u, 0x11E057F7u,
    0x3A4406A0u, 0x341376D1u, 0x26EAE642u, 0x28BD9633u, 0x14A926B6u, 0x1AFE56C7u,
    0x0807C654u, 0x0650B625u, 0x2DF4E772u, 0x23A39703u, 0x315A0790u, 0x3F0D77E1u,
    0x052A49ADu, 0x0B7D39DCu, 0x1984A94Fu, 0x17D3D93Eu, 0x3C778869u, 0x3220F818u,
    0x20D9688Bu, 0x2E8E18FAu, 0x37AFF880u, 0x39F888F1u, 0x2B011862u, 0x25566813u,
    0x0EF23944u, 0x00A54935u, 0x125CD9A6u, 0x1C0BA9D7u, 0x262C979Bu, 0x287BE7EAu,
    0x3A827779u, 0x34D50708u, 0x1F71565Fu, 0x1126262Eu, 0x03DFB6BDu, 0x0D88C6CCu,
    0x18CE3B24u, 0x16994B55u, 0x0460DBC6u, 0x0A37ABB7u, 0x2193FAE0u, 0x2FC48A91u,
    0x3D3D1A02u, 0x336A6A73u, 0x094D543Fu, 0x071A244Eu, 0x15E3B4DDu, 0x1BB4C4ACu,
    0x301095FBu, 0x3E47E58Au, 0x2CBE7519u, 0x22E90568u, 0x3BC8E512u, 0x359F9563u,
    0x276605F0u, 0x29317581u, 0x029524D6u, 0x0CC254A7u, 0x1E3BC434u, 0x106CB445u,
    0x2A4B8A09u, 0x241CFA78u, 0x36E56AEBu, 0x38B21A9Au, 0x13164BCDu, 0x1D413BBCu,
    0x0FB8AB2Fu, 0x01EFDB5Eu, 0x3DFB6BDBu, 0x33AC1BAAu, 0x21558B39u, 0x2F02FB48u,
    0x04A6AA1Fu, 0x0AF1DA6Eu, 0x18084AFDu, 0x165F3A8Cu, 0x2C7804C0u, 0x222F74B1u,
    0x30D6E422u, 0x3E819453u, 0x1525C504u, 0x1B72B575u, 0x098B25E6u, 0x07DC5597u,
    0x1EFDB5EDu, 0x10AAC59Cu, 0x0253550Fu, 0x0C04257Eu, 0x27A07429u, 0x29F70458u,
    0x3B0E94CBu, 0x3559E4BAu, 0x0F7EDAF6u, 0x0129AA87u, 0x13D03A14u, 0x1D874A65u,
    0x36231B32u, 0x38746B43u, 0x2A8DFBD0u, 0x24DA8BA1u,
};
inline uint32_t crcTicketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashShardMixFast(const void* data, size_t n, uint32_t seed = 0xA0B17B7Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7BADCEC1u; k = (k << 17) | (k >> 15); k *= 0x6D8AEFA1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0504C51Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7BADCEC1u; t = (t << 17) | (t >> 15); t *= 0x6D8AEFA1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
