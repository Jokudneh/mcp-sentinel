// src/core/memory/input_store_05ff.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <cmath>
#include <memory>
#include <cstdint>
#include <cstring>
#include <array>
#include <mutex>
#include "ath/render/span_list_05b6.h"

namespace ath::core {

static constexpr const char* kBuild_05ff = "41.30-beta";

// TicketReaderFast: bump allocator, reset per frame; never frees individual allocations.
class TicketReaderFast {
public:
    explicit TicketReaderFast(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketReaderFast() { std::free(base_); }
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

// FenceTable: reflected CRC table for polynomial 0x15B0F539.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x0B535058u, 0x16A6A0B0u, 0x1DF5F0E8u, 0x062CAB13u, 0x0D7FFB4Bu,
    0x108A0BA3u, 0x1BD95BFBu, 0x0C595626u, 0x070A067Eu, 0x1AFFF696u, 0x11ACA6CEu,
    0x0A75FD35u, 0x0126AD6Du, 0x1CD35D85u, 0x17800DDDu, 0x18B2AC4Cu, 0x13E1FC14u,
    0x0E140CFCu, 0x05475CA4u, 0x1E9E075Fu, 0x15CD5707u, 0x0838A7EFu, 0x036BF7B7u,
    0x14EBFA6Au, 0x1FB8AA32u, 0x024D5ADAu, 0x091E0A82u, 0x12C75179u, 0x19940121u,
    0x0461F1C9u, 0x0F32A191u, 0x1A04B2EBu, 0x1157E2B3u, 0x0CA2125Bu, 0x07F14203u,
    0x1C2819F8u, 0x177B49A0u, 0x0A8EB948u, 0x01DDE910u, 0x165DE4CDu, 0x1D0EB495u,
    0x00FB447Du, 0x0BA81425u, 0x10714FDEu, 0x1B221F86u, 0x06D7EF6Eu, 0x0D84BF36u,
    0x02B61EA7u, 0x09E54EFFu, 0x1410BE17u, 0x1F43EE4Fu, 0x049AB5B4u, 0x0FC9E5ECu,
    0x123C1504u, 0x196F455Cu, 0x0EEF4881u, 0x05BC18D9u, 0x1849E831u, 0x131AB869u,
    0x08C3E392u, 0x0390B3CAu, 0x1E654322u, 0x1536137Au, 0x1F688FA5u, 0x143BDFFDu,
    0x09CE2F15u, 0x029D7F4Du, 0x194424B6u, 0x121774EEu, 0x0FE28406u, 0x04B1D45Eu,
    0x1331D983u, 0x186289DBu, 0x05977933u, 0x0EC4296Bu, 0x151D7290u, 0x1E4E22C8u,
    0x03BBD220u, 0x08E88278u, 0x07DA23E9u, 0x0C8973B1u, 0x117C8359u, 0x1A2FD301u,
    0x01F688FAu, 0x0AA5D8A2u, 0x1750284Au, 0x1C037812u, 0x0B8375CFu, 0x00D02597u,
    0x1D25D57Fu, 0x16768527u, 0x0DAFDEDCu, 0x06FC8E84u, 0x1B097E6Cu, 0x105A2E34u,
    0x056C3D4Eu, 0x0E3F6D16u, 0x13CA9DFEu, 0x1899CDA6u, 0x0340965Du, 0x0813C605u,
    0x15E636EDu, 0x1EB566B5u, 0x09356B68u, 0x02663B30u, 0x1F93CBD8u, 0x14C09B80u,
    0x0F19C07Bu, 0x044A9023u, 0x19BF60CBu, 0x12EC3093u, 0x1DDE9102u, 0x168DC15Au,
    0x0B7831B2u, 0x002B61EAu, 0x1BF23A11u, 0x10A16A49u, 0x0D549AA1u, 0x0607CAF9u,
    0x1187C724u, 0x1AD4977Cu, 0x07216794u, 0x0C7237CCu, 0x17AB6C37u, 0x1CF83C6Fu,
    0x010DCC87u, 0x0A5E9CDFu, 0x15B0F539u, 0x1EE3A561u, 0x03165589u, 0x084505D1u,
    0x139C5E2Au, 0x18CF0E72u, 0x053AFE9Au, 0x0E69AEC2u, 0x19E9A31Fu, 0x12BAF347u,
    0x0F4F03AFu, 0x041C53F7u, 0x1FC5080Cu, 0x14965854u, 0x0963A8BCu, 0x0230F8E4u,
    0x0D025975u, 0x0651092Du, 0x1BA4F9C5u, 0x10F7A99Du, 0x0B2EF266u, 0x007DA23Eu,
    0x1D8852D6u, 0x16DB028Eu, 0x015B0F53u, 0x0A085F0Bu, 0x17FDAFE3u, 0x1CAEFFBBu,
    0x0777A440u, 0x0C24F418u, 0x11D104F0u, 0x1A8254A8u, 0x0FB447D2u, 0x04E7178Au,
    0x1912E762u, 0x1241B73Au, 0x0998ECC1u, 0x02CBBC99u, 0x1F3E4C71u, 0x146D1C29u,
    0x03ED11F4u, 0x08BE41ACu, 0x154BB144u, 0x1E18E11Cu, 0x05C1BAE7u, 0x0E92EABFu,
    0x13671A57u, 0x18344A0Fu, 0x1706EB9Eu, 0x1C55BBC6u, 0x01A04B2Eu, 0x0AF31B76u,
    0x112A408Du, 0x1A7910D5u, 0x078CE03Du, 0x0CDFB065u, 0x1B5FBDB8u, 0x100CEDE0u,
    0x0DF91D08u, 0x06AA4D50u, 0x1D7316ABu, 0x162046F3u, 0x0BD5B61Bu, 0x0086E643u,
    0x0AD87A9Cu, 0x018B2AC4u, 0x1C7EDA2Cu, 0x172D8A74u, 0x0CF4D18Fu, 0x07A781D7u,
    0x1A52713Fu, 0x11012167u, 0x06812CBAu, 0x0DD27CE2u, 0x10278C0Au, 0x1B74DC52u,
    0x00AD87A9u, 0x0BFED7F1u, 0x160B2719u, 0x1D587741u, 0x126AD6D0u, 0x19398688u,
    0x04CC7660u, 0x0F9F2638u, 0x14467DC3u, 0x1F152D9Bu, 0x02E0DD73u, 0x09B38D2Bu,
    0x1E3380F6u, 0x1560D0AEu, 0x08952046u, 0x03C6701Eu, 0x181F2BE5u, 0x134C7BBDu,
    0x0EB98B55u, 0x05EADB0Du, 0x10DCC877u, 0x1B8F982Fu, 0x067A68C7u, 0x0D29389Fu,
    0x16F06364u, 0x1DA3333Cu, 0x0056C3D4u, 0x0B05938Cu, 0x1C859E51u, 0x17D6CE09u,
    0x0A233EE1u, 0x01706EB9u, 0x1AA93542u, 0x11FA651Au, 0x0C0F95F2u, 0x075CC5AAu,
    0x086E643Bu, 0x033D3463u, 0x1EC8C48Bu, 0x159B94D3u, 0x0E42CF28u, 0x05119F70u,
    0x18E46F98u, 0x13B73FC0u, 0x0437321Du, 0x0F646245u, 0x129192ADu, 0x19C2C2F5u,
    0x021B990Eu, 0x0948C956u, 0x14BD39BEu, 0x1FEE69E6u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: bump allocator, reset per frame; never frees individual allocations.
class EntryTable {
public:
    explicit EntryTable(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryTable() { std::free(base_); }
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

enum class ChannelKind : uint16_t {
    Occluded = 0,
    Draining = 2,
    Dynamic = 4,
    Duplicate = 3,
    Ducked = 8,
    Ready = 20,
    Visible = 24,
    OneShot = 7,
    Open = 32,
    Kinematic = 9,
    Unreliable = 21,
    Idle = 44,
    Streaming = 12,
    Reliable = 52,
    Lost = 28,
    Queued = 15,
    Trigger = 33,
    None = 17,
    Unique = 18,
    Closed = 38,
    Pending = 40,
    Interpolated = 84,
    Clean = 22,
    Awake = 92,
    Sensor = 48,
    Resolved = 25,
    Authoritative = 26,
    Dirty = 27,
    Sequenced = 29,
    Shared = 58,
    Locked = 120,
    Faded = 31,
    Corrected = 34,
    Predicted = 35
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Occluded: return "Occluded";
        case ChannelKind::Draining: return "Draining";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Ducked: return "Ducked";
        case ChannelKind::Ready: return "Ready";
        case ChannelKind::Visible: return "Visible";
        case ChannelKind::OneShot: return "OneShot";
        case ChannelKind::Open: return "Open";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Streaming: return "Streaming";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Lost: return "Lost";
        case ChannelKind::Queued: return "Queued";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::None: return "None";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Closed: return "Closed";
        case ChannelKind::Pending: return "Pending";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Awake: return "Awake";
        case ChannelKind::Sensor: return "Sensor";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::Authoritative: return "Authoritative";
        case ChannelKind::Dirty: return "Dirty";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Shared: return "Shared";
        case ChannelKind::Locked: return "Locked";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Corrected: return "Corrected";
        case ChannelKind::Predicted: return "Predicted";
    }
    return "?";
}

inline uint32_t hashProbeMixSparse(const void* data, size_t n, uint32_t seed = 0x56F453B8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A7AED89u; k = (k << 17) | (k >> 15); k *= 0xB3A78D43u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x69E5BEE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A7AED89u; t = (t << 17) | (t >> 15); t *= 0xB3A78D43u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSamplerLinear: fixed-size block pool with an intrusive free list.
class InputSamplerLinear {
public:
    explicit InputSamplerLinear(size_t blockSize = 48, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~InputSamplerLinear() { for (void* c : chunks_) std::free(c); }
    InputSamplerLinear(const InputSamplerLinear&) = delete;
    InputSamplerLinear& operator=(const InputSamplerLinear&) = delete;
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

// ProbeRing: fixed-size block pool with an intrusive free list.
class ProbeRing {
public:
    explicit ProbeRing(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ProbeRing() { for (void* c : chunks_) std::free(c); }
    ProbeRing(const ProbeRing&) = delete;
    ProbeRing& operator=(const ProbeRing&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xF9C7F0A2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0D9174D1u; k = (k << 14) | (k >> 18); k *= 0x8EEEE1F5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x52F5B219u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0D9174D1u; t = (t << 14) | (t >> 18); t *= 0x8EEEE1F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMap: fixed-size block pool with an intrusive free list.
class CellMap {
public:
    explicit CellMap(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~CellMap() { for (void* c : chunks_) std::free(c); }
    CellMap(const CellMap&) = delete;
    CellMap& operator=(const CellMap&) = delete;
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

// ChannelTrackerShared: fixed-size block pool with an intrusive free list.
class ChannelTrackerShared {
public:
    explicit ChannelTrackerShared(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ChannelTrackerShared() { for (void* c : chunks_) std::free(c); }
    ChannelTrackerShared(const ChannelTrackerShared&) = delete;
    ChannelTrackerShared& operator=(const ChannelTrackerShared&) = delete;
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

inline uint32_t hashFrameMixFast(const void* data, size_t n, uint32_t seed = 0x2AB68365u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x77C0BD23u; k = (k << 14) | (k >> 18); k *= 0xBEDA8F35u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAC5221D7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x77C0BD23u; t = (t << 14) | (t >> 18); t *= 0xBEDA8F35u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionPlannerShared: bump allocator, reset per frame; never frees individual allocations.
class RegionPlannerShared {
public:
    explicit RegionPlannerShared(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionPlannerShared() { std::free(base_); }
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

// BoneCursor: fixed-size block pool with an intrusive free list.
class BoneCursor {
public:
    explicit BoneCursor(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BoneCursor() { for (void* c : chunks_) std::free(c); }
    BoneCursor(const BoneCursor&) = delete;
    BoneCursor& operator=(const BoneCursor&) = delete;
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMixDense(const void* data, size_t n, uint32_t seed = 0xB4CB6A29u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0E96D75Fu; k = (k << 11) | (k >> 21); k *= 0xAC1FF723u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF6AC0EF5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0E96D75Fu; t = (t << 11) | (t >> 21); t *= 0xAC1FF723u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// ProbeTree: bump allocator, reset per frame; never frees individual allocations.
class ProbeTree {
public:
    explicit ProbeTree(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeTree() { std::free(base_); }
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

// GlyphSchedulerEx: bump allocator, reset per frame; never frees individual allocations.
class GlyphSchedulerEx {
public:
    explicit GlyphSchedulerEx(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~GlyphSchedulerEx() { std::free(base_); }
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

// TokenPool: bump allocator, reset per frame; never frees individual allocations.
class TokenPool {
public:
    explicit TokenPool(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TokenPool() { std::free(base_); }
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

enum class TicketMode : uint16_t {
    Culled = 0,
    Pending = 1,
    Closed = 2,
    Authoritative = 3,
    Static = 16,
    Occluded = 5,
    Resident = 24,
    Dynamic = 14,
    Locked = 8,
    Ready = 9,
    Ducked = 40,
    Ordered = 11,
    Reliable = 48,
    None = 13,
    Unreliable = 15,
    Clean = 30,
    Shared = 64,
    Faded = 17,
    Draining = 18,
    Predicted = 38
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Culled: return "Culled";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Closed: return "Closed";
        case TicketMode::Authoritative: return "Authoritative";
        case TicketMode::Static: return "Static";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Locked: return "Locked";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Ducked: return "Ducked";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Reliable: return "Reliable";
        case TicketMode::None: return "None";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Draining: return "Draining";
        case TicketMode::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::core
