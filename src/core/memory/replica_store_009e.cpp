// src/core/memory/replica_store_009e.cpp
// ath engine 41.30-beta -- core/memory
#include <condition_variable>
#include <thread>
#include <mutex>
#include <cmath>
#include <memory>
#include <cstddef>
#include "ath/core/anchor_stream_044c.h"

namespace ath::core {

static constexpr const char* kBuild_009e = "41.30-beta";

// ProbeTable: reflected CRC table for polynomial 0x8A209705.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x9C09422Fu, 0x2C53AA55u, 0xB05AE87Au, 0x58A754AAu, 0xC4AE1685u,
    0x74F4FEFFu, 0xE8FDBCD0u, 0xB14EA954u, 0x2D47EB7Bu, 0x9D1D0301u, 0x0114412Eu,
    0xE9E9FDFEu, 0x75E0BFD1u, 0xC5BA57ABu, 0x59B31584u, 0x76DC7CA3u, 0xEAD53E8Cu,
    0x5A8FD6F6u, 0xC68694D9u, 0x2E7B2809u, 0xB2726A26u, 0x0228825Cu, 0x9E21C073u,
    0xC792D5F7u, 0x5B9B97D8u, 0xEBC17FA2u, 0x77C83D8Du, 0x9F35815Du, 0x033CC372u,
    0xB3662B08u, 0x2F6F6927u, 0xEDB8F946u, 0x71B1BB69u, 0xC1EB5313u, 0x5DE2113Cu,
    0xB51FADECu, 0x2916EFC3u, 0x994C07B9u, 0x05454596u, 0x5CF65012u, 0xC0FF123Du,
    0x70A5FA47u, 0xECACB868u, 0x045104B8u, 0x98584697u, 0x2802AEEDu, 0xB40BECC2u,
    0x9B6485E5u, 0x076DC7CAu, 0xB7372FB0u, 0x2B3E6D9Fu, 0xC3C3D14Fu, 0x5FCA9360u,
    0xEF907B1Au, 0x73993935u, 0x2A2A2CB1u, 0xB6236E9Eu, 0x067986E4u, 0x9A70C4CBu,
    0x728D781Bu, 0xEE843A34u, 0x5EDED24Eu, 0xC2D79061u, 0xCF30DC87u, 0x53399EA8u,
    0xE36376D2u, 0x7F6A34FDu, 0x9797882Du, 0x0B9ECA02u, 0xBBC42278u, 0x27CD6057u,
    0x7E7E75D3u, 0xE27737FCu, 0x522DDF86u, 0xCE249DA9u, 0x26D92179u, 0xBAD06356u,
    0x0A8A8B2Cu, 0x9683C903u, 0xB9ECA024u, 0x25E5E20Bu, 0x95BF0A71u, 0x09B6485Eu,
    0xE14BF48Eu, 0x7D42B6A1u, 0xCD185EDBu, 0x51111CF4u, 0x08A20970u, 0x94AB4B5Fu,
    0x24F1A325u, 0xB8F8E10Au, 0x50055DDAu, 0xCC0C1FF5u, 0x7C56F78Fu, 0xE05FB5A0u,
    0x228825C1u, 0xBE8167EEu, 0x0EDB8F94u, 0x92D2CDBBu, 0x7A2F716Bu, 0xE6263344u,
    0x567CDB3Eu, 0xCA759911u, 0x93C68C95u, 0x0FCFCEBAu, 0xBF9526C0u, 0x239C64EFu,
    0xCB61D83Fu, 0x57689A10u, 0xE732726Au, 0x7B3B3045u, 0x54545962u, 0xC85D1B4Du,
    0x7807F337u, 0xE40EB118u, 0x0CF30DC8u, 0x90FA4FE7u, 0x20A0A79Du, 0xBCA9E5B2u,
    0xE51AF036u, 0x7913B219u, 0xC9495A63u, 0x5540184Cu, 0xBDBDA49Cu, 0x21B4E6B3u,
    0x91EE0EC9u, 0x0DE74CE6u, 0x8A209705u, 0x1629D52Au, 0xA6733D50u, 0x3A7A7F7Fu,
    0xD287C3AFu, 0x4E8E8180u, 0xFED469FAu, 0x62DD2BD5u, 0x3B6E3E51u, 0xA7677C7Eu,
    0x173D9404u, 0x8B34D62Bu, 0x63C96AFBu, 0xFFC028D4u, 0x4F9AC0AEu, 0xD3938281u,
    0xFCFCEBA6u, 0x60F5A989u, 0xD0AF41F3u, 0x4CA603DCu, 0xA45BBF0Cu, 0x3852FD23u,
    0x88081559u, 0x14015776u, 0x4DB242F2u, 0xD1BB00DDu, 0x61E1E8A7u, 0xFDE8AA88u,
    0x15151658u, 0x891C5477u, 0x3946BC0Du, 0xA54FFE22u, 0x67986E43u, 0xFB912C6Cu,
    0x4BCBC416u, 0xD7C28639u, 0x3F3F3AE9u, 0xA33678C6u, 0x136C90BCu, 0x8F65D293u,
    0xD6D6C717u, 0x4ADF8538u, 0xFA856D42u, 0x668C2F6Du, 0x8E7193BDu, 0x1278D192u,
    0xA22239E8u, 0x3E2B7BC7u, 0x114412E0u, 0x8D4D50CFu, 0x3D17B8B5u, 0xA11EFA9Au,
    0x49E3464Au, 0xD5EA0465u, 0x65B0EC1Fu, 0xF9B9AE30u, 0xA00ABBB4u, 0x3C03F99Bu,
    0x8C5911E1u, 0x105053CEu, 0xF8ADEF1Eu, 0x64A4AD31u, 0xD4FE454Bu, 0x48F70764u,
    0x45104B82u, 0xD91909ADu, 0x6943E1D7u, 0xF54AA3F8u, 0x1DB71F28u, 0x81BE5D07u,
    0x31E4B57Du, 0xADEDF752u, 0xF45EE2D6u, 0x6857A0F9u, 0xD80D4883u, 0x44040AACu,
    0xACF9B67Cu, 0x30F0F453u, 0x80AA1C29u, 0x1CA35E06u, 0x33CC3721u, 0xAFC5750Eu,
    0x1F9F9D74u, 0x8396DF5Bu, 0x6B6B638Bu, 0xF76221A4u, 0x4738C9DEu, 0xDB318BF1u,
    0x82829E75u, 0x1E8BDC5Au, 0xAED13420u, 0x32D8760Fu, 0xDA25CADFu, 0x462C88F0u,
    0xF676608Au, 0x6A7F22A5u, 0xA8A8B2C4u, 0x34A1F0EBu, 0x84FB1891u, 0x18F25ABEu,
    0xF00FE66Eu, 0x6C06A441u, 0xDC5C4C3Bu, 0x40550E14u, 0x19E61B90u, 0x85EF59BFu,
    0x35B5B1C5u, 0xA9BCF3EAu, 0x41414F3Au, 0xDD480D15u, 0x6D12E56Fu, 0xF11BA740u,
    0xDE74CE67u, 0x427D8C48u, 0xF2276432u, 0x6E2E261Du, 0x86D39ACDu, 0x1ADAD8E2u,
    0xAA803098u, 0x368972B7u, 0x6F3A6733u, 0xF333251Cu, 0x4369CD66u, 0xDF608F49u,
    0x379D3399u, 0xAB9471B6u, 0x1BCE99CCu, 0x87C7DBE3u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class InputKind : uint16_t {
    OneShot = 0,
    Ducked = 1,
    Clean = 2,
    Streaming = 12,
    Idle = 8,
    Dynamic = 5,
    Awake = 6,
    Active = 7,
    Unreliable = 9,
    Dirty = 10,
    Acked = 11,
    Sleeping = 13,
    Shared = 24,
    Faded = 14,
    Reliable = 28,
    Resolved = 60,
    Corrected = 16,
    Occluded = 17,
    Trigger = 72,
    Visible = 19,
    Looping = 40,
    Retired = 42,
    Locked = 44,
    None = 92,
    Open = 96,
    Draining = 25,
    Lost = 52,
    Stalled = 54,
    Interpolated = 56,
    Culled = 29,
    Duplicate = 30
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::OneShot: return "OneShot";
        case InputKind::Ducked: return "Ducked";
        case InputKind::Clean: return "Clean";
        case InputKind::Streaming: return "Streaming";
        case InputKind::Idle: return "Idle";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Awake: return "Awake";
        case InputKind::Active: return "Active";
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Dirty: return "Dirty";
        case InputKind::Acked: return "Acked";
        case InputKind::Sleeping: return "Sleeping";
        case InputKind::Shared: return "Shared";
        case InputKind::Faded: return "Faded";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Resolved: return "Resolved";
        case InputKind::Corrected: return "Corrected";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Visible: return "Visible";
        case InputKind::Looping: return "Looping";
        case InputKind::Retired: return "Retired";
        case InputKind::Locked: return "Locked";
        case InputKind::None: return "None";
        case InputKind::Open: return "Open";
        case InputKind::Draining: return "Draining";
        case InputKind::Lost: return "Lost";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Culled: return "Culled";
        case InputKind::Duplicate: return "Duplicate";
    }
    return "?";
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x241268C7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0D00F18Bu; k = (k << 12) | (k >> 20); k *= 0xC0E4CBB7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2D24756Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0D00F18Bu; t = (t << 12) | (t >> 20); t *= 0xC0E4CBB7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x6D7FA16Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6CD9775Du; k = (k << 14) | (k >> 18); k *= 0xA770DD31u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5E5AFEE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6CD9775Du; t = (t << 14) | (t >> 18); t *= 0xA770DD31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTree: bump allocator, reset per frame; never frees individual allocations.
class ChunkTree {
public:
    explicit ChunkTree(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkTree() { std::free(base_); }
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xD7A14E2Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDFB61A89u; k = (k << 11) | (k >> 21); k *= 0x40E2E9E9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBB2E4156u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDFB61A89u; t = (t << 11) | (t >> 21); t *= 0x40E2E9E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xF4757936u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0DD59307u; k = (k << 13) | (k >> 19); k *= 0xBF559443u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD1B712C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0DD59307u; t = (t << 13) | (t >> 19); t *= 0xBF559443u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneReader: bump allocator, reset per frame; never frees individual allocations.
class LaneReader {
public:
    explicit LaneReader(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~LaneReader() { std::free(base_); }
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x60632A73u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2220C559u; k = (k << 11) | (k >> 21); k *= 0xA21B0891u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x65A5EC95u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2220C559u; t = (t << 11) | (t >> 21); t *= 0xA21B0891u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixShared(const void* data, size_t n, uint32_t seed = 0x249F05D5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA8A3F63Fu; k = (k << 16) | (k >> 16); k *= 0x1F3805A1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x870A5B7Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA8A3F63Fu; t = (t << 16) | (t >> 16); t *= 0x1F3805A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceMixerStable: fixed-size block pool with an intrusive free list.
class FenceMixerStable {
public:
    explicit FenceMixerStable(size_t blockSize = 256, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceMixerStable() { for (void* c : chunks_) std::free(c); }
    FenceMixerStable(const FenceMixerStable&) = delete;
    FenceMixerStable& operator=(const FenceMixerStable&) = delete;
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

// ProbeTableLite: reflected CRC table for polynomial 0x20D35BE5.
static const uint32_t kProbeTableLite[256] = {
    0x00000000u, 0x15B7B789u, 0x2B6F6F12u, 0x3ED8D89Bu, 0x177869EFu, 0x02CFDE66u,
    0x3C1706FDu, 0x29A0B174u, 0x2EF0D3DEu, 0x3B476457u, 0x059FBCCCu, 0x10280B45u,
    0x3988BA31u, 0x2C3F0DB8u, 0x12E7D523u, 0x075062AAu, 0x1C471077u, 0x09F0A7FEu,
    0x37287F65u, 0x229FC8ECu, 0x0B3F7998u, 0x1E88CE11u, 0x2050168Au, 0x35E7A103u,
    0x32B7C3A9u, 0x27007420u, 0x19D8ACBBu, 0x0C6F1B32u, 0x25CFAA46u, 0x30781DCFu,
    0x0EA0C554u, 0x1B1772DDu, 0x388E20EEu, 0x2D399767u, 0x13E14FFCu, 0x0656F875u,
    0x2FF64901u, 0x3A41FE88u, 0x04992613u, 0x112E919Au, 0x167EF330u, 0x03C944B9u,
    0x3D119C22u, 0x28A62BABu, 0x01069ADFu, 0x14B12D56u, 0x2A69F5CDu, 0x3FDE4244u,
    0x24C93099u, 0x317E8710u, 0x0FA65F8Bu, 0x1A11E802u, 0x33B15976u, 0x2606EEFFu,
    0x18DE3664u, 0x0D6981EDu, 0x0A39E347u, 0x1F8E54CEu, 0x21568C55u, 0x34E13BDCu,
    0x1D418AA8u, 0x08F63D21u, 0x362EE5BAu, 0x23995233u, 0x30BAF617u, 0x250D419Eu,
    0x1BD59905u, 0x0E622E8Cu, 0x27C29FF8u, 0x32752871u, 0x0CADF0EAu, 0x191A4763u,
    0x1E4A25C9u, 0x0BFD9240u, 0x35254ADBu, 0x2092FD52u, 0x09324C26u, 0x1C85FBAFu,
    0x225D2334u, 0x37EA94BDu, 0x2CFDE660u, 0x394A51E9u, 0x07928972u, 0x12253EFBu,
    0x3B858F8Fu, 0x2E323806u, 0x10EAE09Du, 0x055D5714u, 0x020D35BEu, 0x17BA8237u,
    0x29625AACu, 0x3CD5ED25u, 0x15755C51u, 0x00C2EBD8u, 0x3E1A3343u, 0x2BAD84CAu,
    0x0834D6F9u, 0x1D836170u, 0x235BB9EBu, 0x36EC0E62u, 0x1F4CBF16u, 0x0AFB089Fu,
    0x3423D004u, 0x2194678Du, 0x26C40527u, 0x3373B2AEu, 0x0DAB6A35u, 0x181CDDBCu,
    0x31BC6CC8u, 0x240BDB41u, 0x1AD303DAu, 0x0F64B453u, 0x1473C68Eu, 0x01C47107u,
    0x3F1CA99Cu, 0x2AAB1E15u, 0x030BAF61u, 0x16BC18E8u, 0x2864C073u, 0x3DD377FAu,
    0x3A831550u, 0x2F34A2D9u, 0x11EC7A42u, 0x045BCDCBu, 0x2DFB7CBFu, 0x384CCB36u,
    0x069413ADu, 0x1323A424u, 0x20D35BE5u, 0x3564EC6Cu, 0x0BBC34F7u, 0x1E0B837Eu,
    0x37AB320Au, 0x221C8583u, 0x1CC45D18u, 0x0973EA91u, 0x0E23883Bu, 0x1B943FB2u,
    0x254CE729u, 0x30FB50A0u, 0x195BE1D4u, 0x0CEC565Du, 0x32348EC6u, 0x2783394Fu,
    0x3C944B92u, 0x2923FC1Bu, 0x17FB2480u, 0x024C9309u, 0x2BEC227Du, 0x3E5B95F4u,
    0x00834D6Fu, 0x1534FAE6u, 0x1264984Cu, 0x07D32FC5u, 0x390BF75Eu, 0x2CBC40D7u,
    0x051CF1A3u, 0x10AB462Au, 0x2E739EB1u, 0x3BC42938u, 0x185D7B0Bu, 0x0DEACC82u,
    0x33321419u, 0x2685A390u, 0x0F2512E4u, 0x1A92A56Du, 0x244A7DF6u, 0x31FDCA7Fu,
    0x36ADA8D5u, 0x231A1F5Cu, 0x1DC2C7C7u, 0x0875704Eu, 0x21D5C13Au, 0x346276B3u,
    0x0ABAAE28u, 0x1F0D19A1u, 0x041A6B7Cu, 0x11ADDCF5u, 0x2F75046Eu, 0x3AC2B3E7u,
    0x13620293u, 0x06D5B51Au, 0x380D6D81u, 0x2DBADA08u, 0x2AEAB8A2u, 0x3F5D0F2Bu,
    0x0185D7B0u, 0x14326039u, 0x3D92D14Du, 0x282566C4u, 0x16FDBE5Fu, 0x034A09D6u,
    0x1069ADF2u, 0x05DE1A7Bu, 0x3B06C2E0u, 0x2EB17569u, 0x0711C41Du, 0x12A67394u,
    0x2C7EAB0Fu, 0x39C91C86u, 0x3E997E2Cu, 0x2B2EC9A5u, 0x15F6113Eu, 0x0041A6B7u,
    0x29E117C3u, 0x3C56A04Au, 0x028E78D1u, 0x1739CF58u, 0x0C2EBD85u, 0x19990A0Cu,
    0x2741D297u, 0x32F6651Eu, 0x1B56D46Au, 0x0EE163E3u, 0x3039BB78u, 0x258E0CF1u,
    0x22DE6E5Bu, 0x3769D9D2u, 0x09B10149u, 0x1C06B6C0u, 0x35A607B4u, 0x2011B03Du,
    0x1EC968A6u, 0x0B7EDF2Fu, 0x28E78D1Cu, 0x3D503A95u, 0x0388E20Eu, 0x163F5587u,
    0x3F9FE4F3u, 0x2A28537Au, 0x14F08BE1u, 0x01473C68u, 0x06175EC2u, 0x13A0E94Bu,
    0x2D7831D0u, 0x38CF8659u, 0x116F372Du, 0x04D880A4u, 0x3A00583Fu, 0x2FB7EFB6u,
    0x34A09D6Bu, 0x21172AE2u, 0x1FCFF279u, 0x0A7845F0u, 0x23D8F484u, 0x366F430Du,
    0x08B79B96u, 0x1D002C1Fu, 0x1A504EB5u, 0x0FE7F93Cu, 0x313F21A7u, 0x2488962Eu,
    0x0D28275Au, 0x189F90D3u, 0x26474848u, 0x33F0FFC1u,
};
inline uint32_t crcProbeTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashCursorMixEx(const void* data, size_t n, uint32_t seed = 0x696EAF62u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2018CB2Fu; k = (k << 12) | (k >> 20); k *= 0x496DF80Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4369D876u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2018CB2Fu; t = (t << 12) | (t >> 20); t *= 0x496DF80Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTree: bump allocator, reset per frame; never frees individual allocations.
class SocketTree {
public:
    explicit SocketTree(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SocketTree() { std::free(base_); }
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

// LaneBuffer: fixed-size block pool with an intrusive free list.
class LaneBuffer {
public:
    explicit LaneBuffer(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~LaneBuffer() { for (void* c : chunks_) std::free(c); }
    LaneBuffer(const LaneBuffer&) = delete;
    LaneBuffer& operator=(const LaneBuffer&) = delete;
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

inline uint32_t hashGlyphMixLinear(const void* data, size_t n, uint32_t seed = 0x2A546F21u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x080F9E15u; k = (k << 14) | (k >> 18); k *= 0xDF2F9277u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x40CA0991u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x080F9E15u; t = (t << 14) | (t >> 18); t *= 0xDF2F9277u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandTreeEx: fixed-size block pool with an intrusive free list.
class IslandTreeEx {
public:
    explicit IslandTreeEx(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~IslandTreeEx() { for (void* c : chunks_) std::free(c); }
    IslandTreeEx(const IslandTreeEx&) = delete;
    IslandTreeEx& operator=(const IslandTreeEx&) = delete;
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

inline uint32_t hashCursorMixLocal(const void* data, size_t n, uint32_t seed = 0x29008FD1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x48B1B529u; k = (k << 12) | (k >> 20); k *= 0xC7405731u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8DC9D509u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x48B1B529u; t = (t << 12) | (t >> 20); t *= 0xC7405731u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x18ECF8FBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x779229A3u; k = (k << 17) | (k >> 15); k *= 0xED19919Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x71476EB2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x779229A3u; t = (t << 17) | (t >> 15); t *= 0xED19919Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellSinkDense: ring of formatted log records; oldest overwritten when full.
class CellSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x1F063864u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8E2F3F3Bu; k = (k << 16) | (k >> 16); k *= 0xEFA856A9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xFD37F890u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8E2F3F3Bu; t = (t << 16) | (t >> 16); t *= 0xEFA856A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// ChannelWindow: bump allocator, reset per frame; never frees individual allocations.
class ChannelWindow {
public:
    explicit ChannelWindow(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelWindow() { std::free(base_); }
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

inline uint32_t hashSpanMixShared(const void* data, size_t n, uint32_t seed = 0x85C0A93Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x797578A7u; k = (k << 17) | (k >> 15); k *= 0x5528416Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAC8A4339u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x797578A7u; t = (t << 17) | (t >> 15); t *= 0x5528416Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphSinkMt: ring of formatted log records; oldest overwritten when full.
class GlyphSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
