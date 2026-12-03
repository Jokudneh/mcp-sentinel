// src/core/memory/bone_registry_006e.inl
// ath engine 41.30-beta -- core/memory
#include <memory>
#include <functional>
#include <cstdlib>
#include <array>
#include <string>
#include <cmath>
#include <condition_variable>
#include <atomic>
#include <utility>
#include <vector>

namespace ath::core {

static constexpr const char* kBuild_006e = "41.30-beta";

// BucketRing: fixed-size block pool with an intrusive free list.
class BucketRing {
public:
    explicit BucketRing(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~BucketRing() { for (void* c : chunks_) std::free(c); }
    BucketRing(const BucketRing&) = delete;
    BucketRing& operator=(const BucketRing&) = delete;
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

// ChannelPlanner: bump allocator, reset per frame; never frees individual allocations.
class ChannelPlanner {
public:
    explicit ChannelPlanner(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelPlanner() { std::free(base_); }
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

// ProbeWriter: bump allocator, reset per frame; never frees individual allocations.
class ProbeWriter {
public:
    explicit ProbeWriter(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeWriter() { std::free(base_); }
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x1B3778D1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6DFEF15u; k = (k << 16) | (k >> 16); k *= 0x21103B05u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4AC7A625u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6DFEF15u; t = (t << 16) | (t >> 16); t *= 0x21103B05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanList: fixed-size block pool with an intrusive free list.
class SpanList {
public:
    explicit SpanList(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanList() { for (void* c : chunks_) std::free(c); }
    SpanList(const SpanList&) = delete;
    SpanList& operator=(const SpanList&) = delete;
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
    size_t chunkCount() const noexcept { return chunks_.size(); }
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

inline uint32_t hashLayerMixMt(const void* data, size_t n, uint32_t seed = 0xF2B29B62u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2AB2E60Fu; k = (k << 11) | (k >> 21); k *= 0x8C631AABu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x872E20FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2AB2E60Fu; t = (t << 11) | (t >> 21); t *= 0x8C631AABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0xE51012EEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAF212CFDu; k = (k << 17) | (k >> 15); k *= 0xD1966945u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xCE645FDAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAF212CFDu; t = (t << 17) | (t >> 15); t *= 0xD1966945u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotCursor: bump allocator, reset per frame; never frees individual allocations.
class SlotCursor {
public:
    explicit SlotCursor(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotCursor() { std::free(base_); }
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

enum class PixelKindDense : uint16_t {
    Sleeping = 0,
    Resident = 4,
    Unique = 2,
    Evicted = 6,
    Occluded = 5,
    None = 20,
    Trigger = 12,
    Draining = 7,
    Ducked = 8,
    Awake = 9,
    Dynamic = 21,
    Faded = 11,
    Sensor = 24,
    Sequenced = 52,
    Dirty = 56,
    Acked = 60,
    Resolved = 16,
    Visible = 68,
    Staged = 18,
    Ready = 38,
    Pending = 22,
    Unreliable = 23,
    Predicted = 88,
    Idle = 92,
    Locked = 25,
    Reliable = 26,
    Streaming = 27,
    Corrected = 28
};
inline const char* toString(PixelKindDense v) {
    switch (v) {
        case PixelKindDense::Sleeping: return "Sleeping";
        case PixelKindDense::Resident: return "Resident";
        case PixelKindDense::Unique: return "Unique";
        case PixelKindDense::Evicted: return "Evicted";
        case PixelKindDense::Occluded: return "Occluded";
        case PixelKindDense::None: return "None";
        case PixelKindDense::Trigger: return "Trigger";
        case PixelKindDense::Draining: return "Draining";
        case PixelKindDense::Ducked: return "Ducked";
        case PixelKindDense::Awake: return "Awake";
        case PixelKindDense::Dynamic: return "Dynamic";
        case PixelKindDense::Faded: return "Faded";
        case PixelKindDense::Sensor: return "Sensor";
        case PixelKindDense::Sequenced: return "Sequenced";
        case PixelKindDense::Dirty: return "Dirty";
        case PixelKindDense::Acked: return "Acked";
        case PixelKindDense::Resolved: return "Resolved";
        case PixelKindDense::Visible: return "Visible";
        case PixelKindDense::Staged: return "Staged";
        case PixelKindDense::Ready: return "Ready";
        case PixelKindDense::Pending: return "Pending";
        case PixelKindDense::Unreliable: return "Unreliable";
        case PixelKindDense::Predicted: return "Predicted";
        case PixelKindDense::Idle: return "Idle";
        case PixelKindDense::Locked: return "Locked";
        case PixelKindDense::Reliable: return "Reliable";
        case PixelKindDense::Streaming: return "Streaming";
        case PixelKindDense::Corrected: return "Corrected";
    }
    return "?";
}

// InputScheduler: bump allocator, reset per frame; never frees individual allocations.
class InputScheduler {
public:
    explicit InputScheduler(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputScheduler() { std::free(base_); }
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

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0xA3341410u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x31B1C2FFu; k = (k << 13) | (k >> 19); k *= 0x30253FD9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDEA569EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x31B1C2FFu; t = (t << 13) | (t >> 19); t *= 0x30253FD9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x797E2E9Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDAA0CDDBu; k = (k << 16) | (k >> 16); k *= 0x90F82EA9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x039CE7D3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDAA0CDDBu; t = (t << 16) | (t >> 16); t *= 0x90F82EA9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenTableMt: reflected CRC table for polynomial 0x3B8928E3.
static const uint32_t kTokenTableMt[256] = {
    0x00000000u, 0x04508160u, 0x08A102C0u, 0x0CF183A0u, 0x11420580u, 0x151284E0u,
    0x19E30740u, 0x1DB38620u, 0x22840B00u, 0x26D48A60u, 0x2A2509C0u, 0x2E7588A0u,
    0x33C60E80u, 0x37968FE0u, 0x3B670C40u, 0x3F378D20u, 0x321A47C7u, 0x364AC6A7u,
    0x3ABB4507u, 0x3EEBC467u, 0x23584247u, 0x2708C327u, 0x2BF94087u, 0x2FA9C1E7u,
    0x109E4CC7u, 0x14CECDA7u, 0x183F4E07u, 0x1C6FCF67u, 0x01DC4947u, 0x058CC827u,
    0x097D4B87u, 0x0D2DCAE7u, 0x1326DE49u, 0x17765F29u, 0x1B87DC89u, 0x1FD75DE9u,
    0x0264DBC9u, 0x06345AA9u, 0x0AC5D909u, 0x0E955869u, 0x31A2D549u, 0x35F25429u,
    0x3903D789u, 0x3D5356E9u, 0x20E0D0C9u, 0x24B051A9u, 0x2841D209u, 0x2C115369u,
    0x213C998Eu, 0x256C18EEu, 0x299D9B4Eu, 0x2DCD1A2Eu, 0x307E9C0Eu, 0x342E1D6Eu,
    0x38DF9ECEu, 0x3C8F1FAEu, 0x03B8928Eu, 0x07E813EEu, 0x0B19904Eu, 0x0F49112Eu,
    0x12FA970Eu, 0x16AA166Eu, 0x1A5B95CEu, 0x1E0B14AEu, 0x264DBC92u, 0x221D3DF2u,
    0x2EECBE52u, 0x2ABC3F32u, 0x370FB912u, 0x335F3872u, 0x3FAEBBD2u, 0x3BFE3AB2u,
    0x04C9B792u, 0x009936F2u, 0x0C68B552u, 0x08383432u, 0x158BB212u, 0x11DB3372u,
    0x1D2AB0D2u, 0x197A31B2u, 0x1457FB55u, 0x10077A35u, 0x1CF6F995u, 0x18A678F5u,
    0x0515FED5u, 0x01457FB5u, 0x0DB4FC15u, 0x09E47D75u, 0x36D3F055u, 0x32837135u,
    0x3E72F295u, 0x3A2273F5u, 0x2791F5D5u, 0x23C174B5u, 0x2F30F715u, 0x2B607675u,
    0x356B62DBu, 0x313BE3BBu, 0x3DCA601Bu, 0x399AE17Bu, 0x2429675Bu, 0x2079E63Bu,
    0x2C88659Bu, 0x28D8E4FBu, 0x17EF69DBu, 0x13BFE8BBu, 0x1F4E6B1Bu, 0x1B1EEA7Bu,
    0x06AD6C5Bu, 0x02FDED3Bu, 0x0E0C6E9Bu, 0x0A5CEFFBu, 0x0771251Cu, 0x0321A47Cu,
    0x0FD027DCu, 0x0B80A6BCu, 0x1633209Cu, 0x1263A1FCu, 0x1E92225Cu, 0x1AC2A33Cu,
    0x25F52E1Cu, 0x21A5AF7Cu, 0x2D542CDCu, 0x2904ADBCu, 0x34B72B9Cu, 0x30E7AAFCu,
    0x3C16295Cu, 0x3846A83Cu, 0x3B8928E3u, 0x3FD9A983u, 0x33282A23u, 0x3778AB43u,
    0x2ACB2D63u, 0x2E9BAC03u, 0x226A2FA3u, 0x263AAEC3u, 0x190D23E3u, 0x1D5DA283u,
    0x11AC2123u, 0x15FCA043u, 0x084F2663u, 0x0C1FA703u, 0x00EE24A3u, 0x04BEA5C3u,
    0x09936F24u, 0x0DC3EE44u, 0x01326DE4u, 0x0562EC84u, 0x18D16AA4u, 0x1C81EBC4u,
    0x10706864u, 0x1420E904u, 0x2B176424u, 0x2F47E544u, 0x23B666E4u, 0x27E6E784u,
    0x3A5561A4u, 0x3E05E0C4u, 0x32F46364u, 0x36A4E204u, 0x28AFF6AAu, 0x2CFF77CAu,
    0x200EF46Au, 0x245E750Au, 0x39EDF32Au, 0x3DBD724Au, 0x314CF1EAu, 0x351C708Au,
    0x0A2BFDAAu, 0x0E7B7CCAu, 0x028AFF6Au, 0x06DA7E0Au, 0x1B69F82Au, 0x1F39794Au,
    0x13C8FAEAu, 0x17987B8Au, 0x1AB5B16Du, 0x1EE5300Du, 0x1214B3ADu, 0x164432CDu,
    0x0BF7B4EDu, 0x0FA7358Du, 0x0356B62Du, 0x0706374Du, 0x3831BA6Du, 0x3C613B0Du,
    0x3090B8ADu, 0x34C039CDu, 0x2973BFEDu, 0x2D233E8Du, 0x21D2BD2Du, 0x25823C4Du,
    0x1DC49471u, 0x19941511u, 0x156596B1u, 0x113517D1u, 0x0C8691F1u, 0x08D61091u,
    0x04279331u, 0x00771251u, 0x3F409F71u, 0x3B101E11u, 0x37E19DB1u, 0x33B11CD1u,
    0x2E029AF1u, 0x2A521B91u, 0x26A39831u, 0x22F31951u, 0x2FDED3B6u, 0x2B8E52D6u,
    0x277FD176u, 0x232F5016u, 0x3E9CD636u, 0x3ACC5756u, 0x363DD4F6u, 0x326D5596u,
    0x0D5AD8B6u, 0x090A59D6u, 0x05FBDA76u, 0x01AB5B16u, 0x1C18DD36u, 0x18485C56u,
    0x14B9DFF6u, 0x10E95E96u, 0x0EE24A38u, 0x0AB2CB58u, 0x064348F8u, 0x0213C998u,
    0x1FA04FB8u, 0x1BF0CED8u, 0x17014D78u, 0x1351CC18u, 0x2C664138u, 0x2836C058u,
    0x24C743F8u, 0x2097C298u, 0x3D2444B8u, 0x3974C5D8u, 0x35854678u, 0x31D5C718u,
    0x3CF80DFFu, 0x38A88C9Fu, 0x34590F3Fu, 0x30098E5Fu, 0x2DBA087Fu, 0x29EA891Fu,
    0x251B0ABFu, 0x214B8BDFu, 0x1E7C06FFu, 0x1A2C879Fu, 0x16DD043Fu, 0x128D855Fu,
    0x0F3E037Fu, 0x0B6E821Fu, 0x079F01BFu, 0x03CF80DFu,
};
inline uint32_t crcTokenTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotPlannerLite: bump allocator, reset per frame; never frees individual allocations.
class SlotPlannerLite {
public:
    explicit SlotPlannerLite(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotPlannerLite() { std::free(base_); }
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

} // namespace ath::core
