// src/core/memory/handle_registry_0589.cpp
// ath engine 41.30-beta -- core/memory
#include <memory>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <algorithm>
#include "ath/ui/island_cursor_073c.h"

namespace ath::core {

static constexpr const char* kBuild_0589 = "41.30-beta";

// SocketHeap: bump allocator, reset per frame; never frees individual allocations.
class SocketHeap {
public:
    explicit SocketHeap(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SocketHeap() { std::free(base_); }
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

// SpanMap: fixed-size block pool with an intrusive free list.
class SpanMap {
public:
    explicit SpanMap(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanMap() { for (void* c : chunks_) std::free(c); }
    SpanMap(const SpanMap&) = delete;
    SpanMap& operator=(const SpanMap&) = delete;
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x4AE03D48u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8D8DBE49u; k = (k << 11) | (k >> 21); k *= 0x8E09FAA7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA7A63EC8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8D8DBE49u; t = (t << 11) | (t >> 21); t *= 0x8E09FAA7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeRingSparse: bump allocator, reset per frame; never frees individual allocations.
class NodeRingSparse {
public:
    explicit NodeRingSparse(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~NodeRingSparse() { std::free(base_); }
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

// BatchStore: bump allocator, reset per frame; never frees individual allocations.
class BatchStore {
public:
    explicit BatchStore(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BatchStore() { std::free(base_); }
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

// ProbeVecOrdered: 3-component vector helpers.
struct ProbeVecOrdered { float x, y, z; };
inline ProbeVecOrdered operator+(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecOrdered operator-(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecOrdered operator*(ProbeVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecOrdered a, ProbeVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecOrdered cross(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ProbeVecOrdered normalize(ProbeVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecOrdered{0, 0, 0}; }
inline ProbeVecOrdered lerp(ProbeVecOrdered a, ProbeVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xC47BA146u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x99D28219u; k = (k << 13) | (k >> 19); k *= 0x33A201B7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1A499BB6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x99D28219u; t = (t << 13) | (t >> 19); t *= 0x33A201B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSinkFast: ring of formatted log records; oldest overwritten when full.
class SocketSinkFast {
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

// ChannelTableLocal: reflected CRC table for polynomial 0x1B162199.
static const uint32_t kChannelTableLocal[256] = {
    0x00000000u, 0x0133A7D0u, 0x02674FA0u, 0x0354E870u, 0x04CE9F40u, 0x05FD3890u,
    0x06A9D0E0u, 0x079A7730u, 0x099D3E80u, 0x08AE9950u, 0x0BFA7120u, 0x0AC9D6F0u,
    0x0D53A1C0u, 0x0C600610u, 0x0F34EE60u, 0x0E0749B0u, 0x133A7D00u, 0x1209DAD0u,
    0x115D32A0u, 0x106E9570u, 0x17F4E240u, 0x16C74590u, 0x1593ADE0u, 0x14A00A30u,
    0x1AA74380u, 0x1B94E450u, 0x18C00C20u, 0x19F3ABF0u, 0x1E69DCC0u, 0x1F5A7B10u,
    0x1C0E9360u, 0x1D3D34B0u, 0x1058B933u, 0x116B1EE3u, 0x123FF693u, 0x130C5143u,
    0x14962673u, 0x15A581A3u, 0x16F169D3u, 0x17C2CE03u, 0x19C587B3u, 0x18F62063u,
    0x1BA2C813u, 0x1A916FC3u, 0x1D0B18F3u, 0x1C38BF23u, 0x1F6C5753u, 0x1E5FF083u,
    0x0362C433u, 0x025163E3u, 0x01058B93u, 0x00362C43u, 0x07AC5B73u, 0x069FFCA3u,
    0x05CB14D3u, 0x04F8B303u, 0x0AFFFAB3u, 0x0BCC5D63u, 0x0898B513u, 0x09AB12C3u,
    0x0E3165F3u, 0x0F02C223u, 0x0C562A53u, 0x0D658D83u, 0x169D3155u, 0x17AE9685u,
    0x14FA7EF5u, 0x15C9D925u, 0x1253AE15u, 0x136009C5u, 0x1034E1B5u, 0x11074665u,
    0x1F000FD5u, 0x1E33A805u, 0x1D674075u, 0x1C54E7A5u, 0x1BCE9095u, 0x1AFD3745u,
    0x19A9DF35u, 0x189A78E5u, 0x05A74C55u, 0x0494EB85u, 0x07C003F5u, 0x06F3A425u,
    0x0169D315u, 0x005A74C5u, 0x030E9CB5u, 0x023D3B65u, 0x0C3A72D5u, 0x0D09D505u,
    0x0E5D3D75u, 0x0F6E9AA5u, 0x08F4ED95u, 0x09C74A45u, 0x0A93A235u, 0x0BA005E5u,
    0x06C58866u, 0x07F62FB6u, 0x04A2C7C6u, 0x05916016u, 0x020B1726u, 0x0338B0F6u,
    0x006C5886u, 0x015FFF56u, 0x0F58B6E6u, 0x0E6B1136u, 0x0D3FF946u, 0x0C0C5E96u,
    0x0B9629A6u, 0x0AA58E76u, 0x09F16606u, 0x08C2C1D6u, 0x15FFF566u, 0x14CC52B6u,
    0x1798BAC6u, 0x16AB1D16u, 0x11316A26u, 0x1002CDF6u, 0x13562586u, 0x12658256u,
    0x1C62CBE6u, 0x1D516C36u, 0x1E058446u, 0x1F362396u, 0x18AC54A6u, 0x199FF376u,
    0x1ACB1B06u, 0x1BF8BCD6u, 0x1B162199u, 0x1A258649u, 0x19716E39u, 0x1842C9E9u,
    0x1FD8BED9u, 0x1EEB1909u, 0x1DBFF179u, 0x1C8C56A9u, 0x128B1F19u, 0x13B8B8C9u,
    0x10EC50B9u, 0x11DFF769u, 0x16458059u, 0x17762789u, 0x1422CFF9u, 0x15116829u,
    0x082C5C99u, 0x091FFB49u, 0x0A4B1339u, 0x0B78B4E9u, 0x0CE2C3D9u, 0x0DD16409u,
    0x0E858C79u, 0x0FB62BA9u, 0x01B16219u, 0x0082C5C9u, 0x03D62DB9u, 0x02E58A69u,
    0x057FFD59u, 0x044C5A89u, 0x0718B2F9u, 0x062B1529u, 0x0B4E98AAu, 0x0A7D3F7Au,
    0x0929D70Au, 0x081A70DAu, 0x0F8007EAu, 0x0EB3A03Au, 0x0DE7484Au, 0x0CD4EF9Au,
    0x02D3A62Au, 0x03E001FAu, 0x00B4E98Au, 0x01874E5Au, 0x061D396Au, 0x072E9EBAu,
    0x047A76CAu, 0x0549D11Au, 0x1874E5AAu, 0x1947427Au, 0x1A13AA0Au, 0x1B200DDAu,
    0x1CBA7AEAu, 0x1D89DD3Au, 0x1EDD354Au, 0x1FEE929Au, 0x11E9DB2Au, 0x10DA7CFAu,
    0x138E948Au, 0x12BD335Au, 0x1527446Au, 0x1414E3BAu, 0x17400BCAu, 0x1673AC1Au,
    0x0D8B10CCu, 0x0CB8B71Cu, 0x0FEC5F6Cu, 0x0EDFF8BCu, 0x09458F8Cu, 0x0876285Cu,
    0x0B22C02Cu, 0x0A1167FCu, 0x04162E4Cu, 0x0525899Cu, 0x067161ECu, 0x0742C63Cu,
    0x00D8B10Cu, 0x01EB16DCu, 0x02BFFEACu, 0x038C597Cu, 0x1EB16DCCu, 0x1F82CA1Cu,
    0x1CD6226Cu, 0x1DE585BCu, 0x1A7FF28Cu, 0x1B4C555Cu, 0x1818BD2Cu, 0x192B1AFCu,
    0x172C534Cu, 0x161FF49Cu, 0x154B1CECu, 0x1478BB3Cu, 0x13E2CC0Cu, 0x12D16BDCu,
    0x118583ACu, 0x10B6247Cu, 0x1DD3A9FFu, 0x1CE00E2Fu, 0x1FB4E65Fu, 0x1E87418Fu,
    0x191D36BFu, 0x182E916Fu, 0x1B7A791Fu, 0x1A49DECFu, 0x144E977Fu, 0x157D30AFu,
    0x1629D8DFu, 0x171A7F0Fu, 0x1080083Fu, 0x11B3AFEFu, 0x12E7479Fu, 0x13D4E04Fu,
    0x0EE9D4FFu, 0x0FDA732Fu, 0x0C8E9B5Fu, 0x0DBD3C8Fu, 0x0A274BBFu, 0x0B14EC6Fu,
    0x0840041Fu, 0x0973A3CFu, 0x0774EA7Fu, 0x06474DAFu, 0x0513A5DFu, 0x0420020Fu,
    0x03BA753Fu, 0x0289D2EFu, 0x01DD3A9Fu, 0x00EE9D4Fu,
};
inline uint32_t crcChannelTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelRing: bump allocator, reset per frame; never frees individual allocations.
class ChannelRing {
public:
    explicit ChannelRing(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelRing() { std::free(base_); }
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

// PacketCacheShared: fixed-size block pool with an intrusive free list.
class PacketCacheShared {
public:
    explicit PacketCacheShared(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~PacketCacheShared() { for (void* c : chunks_) std::free(c); }
    PacketCacheShared(const PacketCacheShared&) = delete;
    PacketCacheShared& operator=(const PacketCacheShared&) = delete;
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

// FenceTable: reflected CRC table for polynomial 0x94F81BE5.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x5F3EDE09u, 0xBE7DBC12u, 0xE143621Bu, 0x550B4FEFu, 0x0A3591E6u,
    0xEB76F3FDu, 0xB4482DF4u, 0xAA169FDEu, 0xF52841D7u, 0x146B23CCu, 0x4B55FDC5u,
    0xFF1DD031u, 0xA0230E38u, 0x41606C23u, 0x1E5EB22Au, 0x7DDD0877u, 0x22E3D67Eu,
    0xC3A0B465u, 0x9C9E6A6Cu, 0x28D64798u, 0x77E89991u, 0x96ABFB8Au, 0xC9952583u,
    0xD7CB97A9u, 0x88F549A0u, 0x69B62BBBu, 0x3688F5B2u, 0x82C0D846u, 0xDDFE064Fu,
    0x3CBD6454u, 0x6383BA5Du, 0xFBBA10EEu, 0xA484CEE7u, 0x45C7ACFCu, 0x1AF972F5u,
    0xAEB15F01u, 0xF18F8108u, 0x10CCE313u, 0x4FF23D1Au, 0x51AC8F30u, 0x0E925139u,
    0xEFD13322u, 0xB0EFED2Bu, 0x04A7C0DFu, 0x5B991ED6u, 0xBADA7CCDu, 0xE5E4A2C4u,
    0x86671899u, 0xD959C690u, 0x381AA48Bu, 0x67247A82u, 0xD36C5776u, 0x8C52897Fu,
    0x6D11EB64u, 0x322F356Du, 0x2C718747u, 0x734F594Eu, 0x920C3B55u, 0xCD32E55Cu,
    0x797AC8A8u, 0x264416A1u, 0xC70774BAu, 0x9839AAB3u, 0xDE841617u, 0x81BAC81Eu,
    0x60F9AA05u, 0x3FC7740Cu, 0x8B8F59F8u, 0xD4B187F1u, 0x35F2E5EAu, 0x6ACC3BE3u,
    0x749289C9u, 0x2BAC57C0u, 0xCAEF35DBu, 0x95D1EBD2u, 0x2199C626u, 0x7EA7182Fu,
    0x9FE47A34u, 0xC0DAA43Du, 0xA3591E60u, 0xFC67C069u, 0x1D24A272u, 0x421A7C7Bu,
    0xF652518Fu, 0xA96C8F86u, 0x482FED9Du, 0x17113394u, 0x094F81BEu, 0x56715FB7u,
    0xB7323DACu, 0xE80CE3A5u, 0x5C44CE51u, 0x037A1058u, 0xE2397243u, 0xBD07AC4Au,
    0x253E06F9u, 0x7A00D8F0u, 0x9B43BAEBu, 0xC47D64E2u, 0x70354916u, 0x2F0B971Fu,
    0xCE48F504u, 0x91762B0Du, 0x8F289927u, 0xD016472Eu, 0x31552535u, 0x6E6BFB3Cu,
    0xDA23D6C8u, 0x851D08C1u, 0x645E6ADAu, 0x3B60B4D3u, 0x58E30E8Eu, 0x07DDD087u,
    0xE69EB29Cu, 0xB9A06C95u, 0x0DE84161u, 0x52D69F68u, 0xB395FD73u, 0xECAB237Au,
    0xF2F59150u, 0xADCB4F59u, 0x4C882D42u, 0x13B6F34Bu, 0xA7FEDEBFu, 0xF8C000B6u,
    0x198362ADu, 0x46BDBCA4u, 0x94F81BE5u, 0xCBC6C5ECu, 0x2A85A7F7u, 0x75BB79FEu,
    0xC1F3540Au, 0x9ECD8A03u, 0x7F8EE818u, 0x20B03611u, 0x3EEE843Bu, 0x61D05A32u,
    0x80933829u, 0xDFADE620u, 0x6BE5CBD4u, 0x34DB15DDu, 0xD59877C6u, 0x8AA6A9CFu,
    0xE9251392u, 0xB61BCD9Bu, 0x5758AF80u, 0x08667189u, 0xBC2E5C7Du, 0xE3108274u,
    0x0253E06Fu, 0x5D6D3E66u, 0x43338C4Cu, 0x1C0D5245u, 0xFD4E305Eu, 0xA270EE57u,
    0x1638C3A3u, 0x49061DAAu, 0xA8457FB1u, 0xF77BA1B8u, 0x6F420B0Bu, 0x307CD502u,
    0xD13FB719u, 0x8E016910u, 0x3A4944E4u, 0x65779AEDu, 0x8434F8F6u, 0xDB0A26FFu,
    0xC55494D5u, 0x9A6A4ADCu, 0x7B2928C7u, 0x2417F6CEu, 0x905FDB3Au, 0xCF610533u,
    0x2E226728u, 0x711CB921u, 0x129F037Cu, 0x4DA1DD75u, 0xACE2BF6Eu, 0xF3DC6167u,
    0x47944C93u, 0x18AA929Au, 0xF9E9F081u, 0xA6D72E88u, 0xB8899CA2u, 0xE7B742ABu,
    0x06F420B0u, 0x59CAFEB9u, 0xED82D34Du, 0xB2BC0D44u, 0x53FF6F5Fu, 0x0CC1B156u,
    0x4A7C0DF2u, 0x1542D3FBu, 0xF401B1E0u, 0xAB3F6FE9u, 0x1F77421Du, 0x40499C14u,
    0xA10AFE0Fu, 0xFE342006u, 0xE06A922Cu, 0xBF544C25u, 0x5E172E3Eu, 0x0129F037u,
    0xB561DDC3u, 0xEA5F03CAu, 0x0B1C61D1u, 0x5422BFD8u, 0x37A10585u, 0x689FDB8Cu,
    0x89DCB997u, 0xD6E2679Eu, 0x62AA4A6Au, 0x3D949463u, 0xDCD7F678u, 0x83E92871u,
    0x9DB79A5Bu, 0xC2894452u, 0x23CA2649u, 0x7CF4F840u, 0xC8BCD5B4u, 0x97820BBDu,
    0x76C169A6u, 0x29FFB7AFu, 0xB1C61D1Cu, 0xEEF8C315u, 0x0FBBA10Eu, 0x50857F07u,
    0xE4CD52F3u, 0xBBF38CFAu, 0x5AB0EEE1u, 0x058E30E8u, 0x1BD082C2u, 0x44EE5CCBu,
    0xA5AD3ED0u, 0xFA93E0D9u, 0x4EDBCD2Du, 0x11E51324u, 0xF0A6713Fu, 0xAF98AF36u,
    0xCC1B156Bu, 0x9325CB62u, 0x7266A979u, 0x2D587770u, 0x99105A84u, 0xC62E848Du,
    0x276DE696u, 0x7853389Fu, 0x660D8AB5u, 0x393354BCu, 0xD87036A7u, 0x874EE8AEu,
    0x3306C55Au, 0x6C381B53u, 0x8D7B7948u, 0xD245A741u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMixPacked(const void* data, size_t n, uint32_t seed = 0x51F7CAAAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9336FFDu; k = (k << 17) | (k >> 15); k *= 0x4E31B217u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5443790Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9336FFDu; t = (t << 17) | (t >> 15); t *= 0x4E31B217u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryHeapPacked: fixed-size block pool with an intrusive free list.
class EntryHeapPacked {
public:
    explicit EntryHeapPacked(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryHeapPacked() { for (void* c : chunks_) std::free(c); }
    EntryHeapPacked(const EntryHeapPacked&) = delete;
    EntryHeapPacked& operator=(const EntryHeapPacked&) = delete;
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

// ChannelAllocator: bump allocator, reset per frame; never frees individual allocations.
class ChannelAllocator {
public:
    explicit ChannelAllocator(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelAllocator() { std::free(base_); }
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

// AnchorBuffer: fixed-size block pool with an intrusive free list.
class AnchorBuffer {
public:
    explicit AnchorBuffer(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorBuffer() { for (void* c : chunks_) std::free(c); }
    AnchorBuffer(const AnchorBuffer&) = delete;
    AnchorBuffer& operator=(const AnchorBuffer&) = delete;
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

// BoneVecSparse: 3-component vector helpers.
struct BoneVecSparse { float x, y, z; };
inline BoneVecSparse operator+(BoneVecSparse a, BoneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecSparse operator-(BoneVecSparse a, BoneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecSparse operator*(BoneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecSparse a, BoneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecSparse cross(BoneVecSparse a, BoneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecSparse a) { return std::sqrt(dot(a, a)); }
inline BoneVecSparse normalize(BoneVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecSparse{0, 0, 0}; }
inline BoneVecSparse lerp(BoneVecSparse a, BoneVecSparse b, float t) { return a + (b - a) * t; }

// LaneWindow: fixed-size block pool with an intrusive free list.
class LaneWindow {
public:
    explicit LaneWindow(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~LaneWindow() { for (void* c : chunks_) std::free(c); }
    LaneWindow(const LaneWindow&) = delete;
    LaneWindow& operator=(const LaneWindow&) = delete;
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

// PixelSinkStable: ring of formatted log records; oldest overwritten when full.
class PixelSinkStable {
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

} // namespace ath::core
