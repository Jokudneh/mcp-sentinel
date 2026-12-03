// src/core/memory/tile_writer_01ec.cpp
// ath engine 41.30-beta -- core/memory
#include <mutex>
#include <cmath>
#include <vector>
#include <memory>
#include <cstdlib>
#include <cstdint>
#include <condition_variable>
#include <atomic>

namespace ath::core {

static constexpr const char* kBuild_01ec = "41.30-beta";

// ProbeVecPacked: 3-component vector helpers.
struct ProbeVecPacked { float x, y, z; };
inline ProbeVecPacked operator+(ProbeVecPacked a, ProbeVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecPacked operator-(ProbeVecPacked a, ProbeVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecPacked operator*(ProbeVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecPacked a, ProbeVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecPacked cross(ProbeVecPacked a, ProbeVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecPacked a) { return std::sqrt(dot(a, a)); }
inline ProbeVecPacked normalize(ProbeVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVecPacked{0, 0, 0}; }
inline ProbeVecPacked lerp(ProbeVecPacked a, ProbeVecPacked b, float t) { return a + (b - a) * t; }

// BatchResolverMt: fixed-size block pool with an intrusive free list.
class BatchResolverMt {
public:
    explicit BatchResolverMt(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~BatchResolverMt() { for (void* c : chunks_) std::free(c); }
    BatchResolverMt(const BatchResolverMt&) = delete;
    BatchResolverMt& operator=(const BatchResolverMt&) = delete;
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

// LaneTableOrdered: reflected CRC table for polynomial 0x7E3849F9.
static const uint32_t kLaneTableOrdered[256] = {
    0x00000000u, 0x4432BA61u, 0x7415E731u, 0x30275D50u, 0x145B5D91u, 0x5069E7F0u,
    0x604EBAA0u, 0x247C00C1u, 0x28B6BB22u, 0x6C840143u, 0x5CA35C13u, 0x1891E672u,
    0x3CEDE6B3u, 0x78DF5CD2u, 0x48F80182u, 0x0CCABBE3u, 0x516D7644u, 0x155FCC25u,
    0x25789175u, 0x614A2B14u, 0x45362BD5u, 0x010491B4u, 0x3123CCE4u, 0x75117685u,
    0x79DBCD66u, 0x3DE97707u, 0x0DCE2A57u, 0x49FC9036u, 0x6D8090F7u, 0x29B22A96u,
    0x199577C6u, 0x5DA7CDA7u, 0x5EAA7F7Bu, 0x1A98C51Au, 0x2ABF984Au, 0x6E8D222Bu,
    0x4AF122EAu, 0x0EC3988Bu, 0x3EE4C5DBu, 0x7AD67FBAu, 0x761CC459u, 0x322E7E38u,
    0x02092368u, 0x463B9909u, 0x624799C8u, 0x267523A9u, 0x16527EF9u, 0x5260C498u,
    0x0FC7093Fu, 0x4BF5B35Eu, 0x7BD2EE0Eu, 0x3FE0546Fu, 0x1B9C54AEu, 0x5FAEEECFu,
    0x6F89B39Fu, 0x2BBB09FEu, 0x2771B21Du, 0x6343087Cu, 0x5364552Cu, 0x1756EF4Du,
    0x332AEF8Cu, 0x771855EDu, 0x473F08BDu, 0x030DB2DCu, 0x41246D05u, 0x0516D764u,
    0x35318A34u, 0x71033055u, 0x557F3094u, 0x114D8AF5u, 0x216AD7A5u, 0x65586DC4u,
    0x6992D627u, 0x2DA06C46u, 0x1D873116u, 0x59B58B77u, 0x7DC98BB6u, 0x39FB31D7u,
    0x09DC6C87u, 0x4DEED6E6u, 0x10491B41u, 0x547BA120u, 0x645CFC70u, 0x206E4611u,
    0x041246D0u, 0x4020FCB1u, 0x7007A1E1u, 0x34351B80u, 0x38FFA063u, 0x7CCD1A02u,
    0x4CEA4752u, 0x08D8FD33u, 0x2CA4FDF2u, 0x68964793u, 0x58B11AC3u, 0x1C83A0A2u,
    0x1F8E127Eu, 0x5BBCA81Fu, 0x6B9BF54Fu, 0x2FA94F2Eu, 0x0BD54FEFu, 0x4FE7F58Eu,
    0x7FC0A8DEu, 0x3BF212BFu, 0x3738A95Cu, 0x730A133Du, 0x432D4E6Du, 0x071FF40Cu,
    0x2363F4CDu, 0x67514EACu, 0x577613FCu, 0x1344A99Du, 0x4EE3643Au, 0x0AD1DE5Bu,
    0x3AF6830Bu, 0x7EC4396Au, 0x5AB839ABu, 0x1E8A83CAu, 0x2EADDE9Au, 0x6A9F64FBu,
    0x6655DF18u, 0x22676579u, 0x12403829u, 0x56728248u, 0x720E8289u, 0x363C38E8u,
    0x061B65B8u, 0x4229DFD9u, 0x7E3849F9u, 0x3A0AF398u, 0x0A2DAEC8u, 0x4E1F14A9u,
    0x6A631468u, 0x2E51AE09u, 0x1E76F359u, 0x5A444938u, 0x568EF2DBu, 0x12BC48BAu,
    0x229B15EAu, 0x66A9AF8Bu, 0x42D5AF4Au, 0x06E7152Bu, 0x36C0487Bu, 0x72F2F21Au,
    0x2F553FBDu, 0x6B6785DCu, 0x5B40D88Cu, 0x1F7262EDu, 0x3B0E622Cu, 0x7F3CD84Du,
    0x4F1B851Du, 0x0B293F7Cu, 0x07E3849Fu, 0x43D13EFEu, 0x73F663AEu, 0x37C4D9CFu,
    0x13B8D90Eu, 0x578A636Fu, 0x67AD3E3Fu, 0x239F845Eu, 0x20923682u, 0x64A08CE3u,
    0x5487D1B3u, 0x10B56BD2u, 0x34C96B13u, 0x70FBD172u, 0x40DC8C22u, 0x04EE3643u,
    0x08248DA0u, 0x4C1637C1u, 0x7C316A91u, 0x3803D0F0u, 0x1C7FD031u, 0x584D6A50u,
    0x686A3700u, 0x2C588D61u, 0x71FF40C6u, 0x35CDFAA7u, 0x05EAA7F7u, 0x41D81D96u,
    0x65A41D57u, 0x2196A736u, 0x11B1FA66u, 0x55834007u, 0x5949FBE4u, 0x1D7B4185u,
    0x2D5C1CD5u, 0x696EA6B4u, 0x4D12A675u, 0x09201C14u, 0x39074144u, 0x7D35FB25u,
    0x3F1C24FCu, 0x7B2E9E9Du, 0x4B09C3CDu, 0x0F3B79ACu, 0x2B47796Du, 0x6F75C30Cu,
    0x5F529E5Cu, 0x1B60243Du, 0x17AA9FDEu, 0x539825BFu, 0x63BF78EFu, 0x278DC28Eu,
    0x03F1C24Fu, 0x47C3782Eu, 0x77E4257Eu, 0x33D69F1Fu, 0x6E7152B8u, 0x2A43E8D9u,
    0x1A64B589u, 0x5E560FE8u, 0x7A2A0F29u, 0x3E18B548u, 0x0E3FE818u, 0x4A0D5279u,
    0x46C7E99Au, 0x02F553FBu, 0x32D20EABu, 0x76E0B4CAu, 0x529CB40Bu, 0x16AE0E6Au,
    0x2689533Au, 0x62BBE95Bu, 0x61B65B87u, 0x2584E1E6u, 0x15A3BCB6u, 0x519106D7u,
    0x75ED0616u, 0x31DFBC77u, 0x01F8E127u, 0x45CA5B46u, 0x4900E0A5u, 0x0D325AC4u,
    0x3D150794u, 0x7927BDF5u, 0x5D5BBD34u, 0x19690755u, 0x294E5A05u, 0x6D7CE064u,
    0x30DB2DC3u, 0x74E997A2u, 0x44CECAF2u, 0x00FC7093u, 0x24807052u, 0x60B2CA33u,
    0x50959763u, 0x14A72D02u, 0x186D96E1u, 0x5C5F2C80u, 0x6C7871D0u, 0x284ACBB1u,
    0x0C36CB70u, 0x48047111u, 0x78232C41u, 0x3C119620u,
};
inline uint32_t crcLaneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactCursor: fixed-size block pool with an intrusive free list.
class ContactCursor {
public:
    explicit ContactCursor(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ContactCursor() { for (void* c : chunks_) std::free(c); }
    ContactCursor(const ContactCursor&) = delete;
    ContactCursor& operator=(const ContactCursor&) = delete;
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

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x458FDCF0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDA40539Bu; k = (k << 15) | (k >> 17); k *= 0x5272AC47u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC7B87F88u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDA40539Bu; t = (t << 15) | (t >> 17); t *= 0x5272AC47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMixer: bump allocator, reset per frame; never frees individual allocations.
class CellMixer {
public:
    explicit CellMixer(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CellMixer() { std::free(base_); }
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

// RegionTable: reflected CRC table for polynomial 0x5CC27E77.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x2433FDF0u, 0x4867FBE0u, 0x6C540610u, 0x294B0B2Fu, 0x0D78F6DFu,
    0x612CF0CFu, 0x451F0D3Fu, 0x5296165Eu, 0x76A5EBAEu, 0x1AF1EDBEu, 0x3EC2104Eu,
    0x7BDD1D71u, 0x5FEEE081u, 0x33BAE691u, 0x17891B61u, 0x1CA8D053u, 0x389B2DA3u,
    0x54CF2BB3u, 0x70FCD643u, 0x35E3DB7Cu, 0x11D0268Cu, 0x7D84209Cu, 0x59B7DD6Cu,
    0x4E3EC60Du, 0x6A0D3BFDu, 0x06593DEDu, 0x226AC01Du, 0x6775CD22u, 0x434630D2u,
    0x2F1236C2u, 0x0B21CB32u, 0x3951A0A6u, 0x1D625D56u, 0x71365B46u, 0x5505A6B6u,
    0x101AAB89u, 0x34295679u, 0x587D5069u, 0x7C4EAD99u, 0x6BC7B6F8u, 0x4FF44B08u,
    0x23A04D18u, 0x0793B0E8u, 0x428CBDD7u, 0x66BF4027u, 0x0AEB4637u, 0x2ED8BBC7u,
    0x25F970F5u, 0x01CA8D05u, 0x6D9E8B15u, 0x49AD76E5u, 0x0CB27BDAu, 0x2881862Au,
    0x44D5803Au, 0x60E67DCAu, 0x776F66ABu, 0x535C9B5Bu, 0x3F089D4Bu, 0x1B3B60BBu,
    0x5E246D84u, 0x7A179074u, 0x16439664u, 0x32706B94u, 0x72A3414Cu, 0x5690BCBCu,
    0x3AC4BAACu, 0x1EF7475Cu, 0x5BE84A63u, 0x7FDBB793u, 0x138FB183u, 0x37BC4C73u,
    0x20355712u, 0x0406AAE2u, 0x6852ACF2u, 0x4C615102u, 0x097E5C3Du, 0x2D4DA1CDu,
    0x4119A7DDu, 0x652A5A2Du, 0x6E0B911Fu, 0x4A386CEFu, 0x266C6AFFu, 0x025F970Fu,
    0x47409A30u, 0x637367C0u, 0x0F2761D0u, 0x2B149C20u, 0x3C9D8741u, 0x18AE7AB1u,
    0x74FA7CA1u, 0x50C98151u, 0x15D68C6Eu, 0x31E5719Eu, 0x5DB1778Eu, 0x79828A7Eu,
    0x4BF2E1EAu, 0x6FC11C1Au, 0x03951A0Au, 0x27A6E7FAu, 0x62B9EAC5u, 0x468A1735u,
    0x2ADE1125u, 0x0EEDECD5u, 0x1964F7B4u, 0x3D570A44u, 0x51030C54u, 0x7530F1A4u,
    0x302FFC9Bu, 0x141C016Bu, 0x7848077Bu, 0x5C7BFA8Bu, 0x575A31B9u, 0x7369CC49u,
    0x1F3DCA59u, 0x3B0E37A9u, 0x7E113A96u, 0x5A22C766u, 0x3676C176u, 0x12453C86u,
    0x05CC27E7u, 0x21FFDA17u, 0x4DABDC07u, 0x699821F7u, 0x2C872CC8u, 0x08B4D138u,
    0x64E0D728u, 0x40D32AD8u, 0x5CC27E77u, 0x78F18387u, 0x14A58597u, 0x30967867u,
    0x75897558u, 0x51BA88A8u, 0x3DEE8EB8u, 0x19DD7348u, 0x0E546829u, 0x2A6795D9u,
    0x463393C9u, 0x62006E39u, 0x271F6306u, 0x032C9EF6u, 0x6F7898E6u, 0x4B4B6516u,
    0x406AAE24u, 0x645953D4u, 0x080D55C4u, 0x2C3EA834u, 0x6921A50Bu, 0x4D1258FBu,
    0x21465EEBu, 0x0575A31Bu, 0x12FCB87Au, 0x36CF458Au, 0x5A9B439Au, 0x7EA8BE6Au,
    0x3BB7B355u, 0x1F844EA5u, 0x73D048B5u, 0x57E3B545u, 0x6593DED1u, 0x41A02321u,
    0x2DF42531u, 0x09C7D8C1u, 0x4CD8D5FEu, 0x68EB280Eu, 0x04BF2E1Eu, 0x208CD3EEu,
    0x3705C88Fu, 0x1336357Fu, 0x7F62336Fu, 0x5B51CE9Fu, 0x1E4EC3A0u, 0x3A7D3E50u,
    0x56293840u, 0x721AC5B0u, 0x793B0E82u, 0x5D08F372u, 0x315CF562u, 0x156F0892u,
    0x507005ADu, 0x7443F85Du, 0x1817FE4Du, 0x3C2403BDu, 0x2BAD18DCu, 0x0F9EE52Cu,
    0x63CAE33Cu, 0x47F91ECCu, 0x02E613F3u, 0x26D5EE03u, 0x4A81E813u, 0x6EB215E3u,
    0x2E613F3Bu, 0x0A52C2CBu, 0x6606C4DBu, 0x4235392Bu, 0x072A3414u, 0x2319C9E4u,
    0x4F4DCFF4u, 0x6B7E3204u, 0x7CF72965u, 0x58C4D495u, 0x3490D285u, 0x10A32F75u,
    0x55BC224Au, 0x718FDFBAu, 0x1DDBD9AAu, 0x39E8245Au, 0x32C9EF68u, 0x16FA1298u,
    0x7AAE1488u, 0x5E9DE978u, 0x1B82E447u, 0x3FB119B7u, 0x53E51FA7u, 0x77D6E257u,
    0x605FF936u, 0x446C04C6u, 0x283802D6u, 0x0C0BFF26u, 0x4914F219u, 0x6D270FE9u,
    0x017309F9u, 0x2540F409u, 0x17309F9Du, 0x3303626Du, 0x5F57647Du, 0x7B64998Du,
    0x3E7B94B2u, 0x1A486942u, 0x761C6F52u, 0x522F92A2u, 0x45A689C3u, 0x61957433u,
    0x0DC17223u, 0x29F28FD3u, 0x6CED82ECu, 0x48DE7F1Cu, 0x248A790Cu, 0x00B984FCu,
    0x0B984FCEu, 0x2FABB23Eu, 0x43FFB42Eu, 0x67CC49DEu, 0x22D344E1u, 0x06E0B911u,
    0x6AB4BF01u, 0x4E8742F1u, 0x590E5990u, 0x7D3DA460u, 0x1169A270u, 0x355A5F80u,
    0x704552BFu, 0x5476AF4Fu, 0x3822A95Fu, 0x1C1154AFu,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionAllocator: bump allocator, reset per frame; never frees individual allocations.
class RegionAllocator {
public:
    explicit RegionAllocator(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~RegionAllocator() { std::free(base_); }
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x2C7B312Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x26516F87u; k = (k << 12) | (k >> 20); k *= 0x1BA89BBFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAA275D06u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x26516F87u; t = (t << 12) | (t >> 20); t *= 0x1BA89BBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenTableLocal: reflected CRC table for polynomial 0x0BABF0F9.
static const uint32_t kTokenTableLocal[256] = {
    0x00000000u, 0x0EA0102Fu, 0x0A17C1ADu, 0x04B7D182u, 0x037862A9u, 0x0DD87286u,
    0x096FA304u, 0x07CFB32Bu, 0x06F0C552u, 0x0850D57Du, 0x0CE704FFu, 0x024714D0u,
    0x0588A7FBu, 0x0B28B7D4u, 0x0F9F6656u, 0x013F7679u, 0x0DE18AA4u, 0x03419A8Bu,
    0x07F64B09u, 0x09565B26u, 0x0E99E80Du, 0x0039F822u, 0x048E29A0u, 0x0A2E398Fu,
    0x0B114FF6u, 0x05B15FD9u, 0x01068E5Bu, 0x0FA69E74u, 0x08692D5Fu, 0x06C93D70u,
    0x027EECF2u, 0x0CDEFCDDu, 0x0C94F4BBu, 0x0234E494u, 0x06833516u, 0x08232539u,
    0x0FEC9612u, 0x014C863Du, 0x05FB57BFu, 0x0B5B4790u, 0x0A6431E9u, 0x04C421C6u,
    0x0073F044u, 0x0ED3E06Bu, 0x091C5340u, 0x07BC436Fu, 0x030B92EDu, 0x0DAB82C2u,
    0x01757E1Fu, 0x0FD56E30u, 0x0B62BFB2u, 0x05C2AF9Du, 0x020D1CB6u, 0x0CAD0C99u,
    0x081ADD1Bu, 0x06BACD34u, 0x0785BB4Du, 0x0925AB62u, 0x0D927AE0u, 0x03326ACFu,
    0x04FDD9E4u, 0x0A5DC9CBu, 0x0EEA1849u, 0x004A0866u, 0x0E7E0885u, 0x00DE18AAu,
    0x0469C928u, 0x0AC9D907u, 0x0D066A2Cu, 0x03A67A03u, 0x0711AB81u, 0x09B1BBAEu,
    0x088ECDD7u, 0x062EDDF8u, 0x02990C7Au, 0x0C391C55u, 0x0BF6AF7Eu, 0x0556BF51u,
    0x01E16ED3u, 0x0F417EFCu, 0x039F8221u, 0x0D3F920Eu, 0x0988438Cu, 0x072853A3u,
    0x00E7E088u, 0x0E47F0A7u, 0x0AF02125u, 0x0450310Au, 0x056F4773u, 0x0BCF575Cu,
    0x0F7886DEu, 0x01D896F1u, 0x061725DAu, 0x08B735F5u, 0x0C00E477u, 0x02A0F458u,
    0x02EAFC3Eu, 0x0C4AEC11u, 0x08FD3D93u, 0x065D2DBCu, 0x01929E97u, 0x0F328EB8u,
    0x0B855F3Au, 0x05254F15u, 0x041A396Cu, 0x0ABA2943u, 0x0E0DF8C1u, 0x00ADE8EEu,
    0x07625BC5u, 0x09C24BEAu, 0x0D759A68u, 0x03D58A47u, 0x0F0B769Au, 0x01AB66B5u,
    0x051CB737u, 0x0BBCA718u, 0x0C731433u, 0x02D3041Cu, 0x0664D59Eu, 0x08C4C5B1u,
    0x09FBB3C8u, 0x075BA3E7u, 0x03EC7265u, 0x0D4C624Au, 0x0A83D161u, 0x0423C14Eu,
    0x009410CCu, 0x0E3400E3u, 0x0BABF0F9u, 0x050BE0D6u, 0x01BC3154u, 0x0F1C217Bu,
    0x08D39250u, 0x0673827Fu, 0x02C453FDu, 0x0C6443D2u, 0x0D5B35ABu, 0x03FB2584u,
    0x074CF406u, 0x09ECE429u, 0x0E235702u, 0x0083472Du, 0x043496AFu, 0x0A948680u,
    0x064A7A5Du, 0x08EA6A72u, 0x0C5DBBF0u, 0x02FDABDFu, 0x053218F4u, 0x0B9208DBu,
    0x0F25D959u, 0x0185C976u, 0x00BABF0Fu, 0x0E1AAF20u, 0x0AAD7EA2u, 0x040D6E8Du,
    0x03C2DDA6u, 0x0D62CD89u, 0x09D51C0Bu, 0x07750C24u, 0x073F0442u, 0x099F146Du,
    0x0D28C5EFu, 0x0388D5C0u, 0x044766EBu, 0x0AE776C4u, 0x0E50A746u, 0x00F0B769u,
    0x01CFC110u, 0x0F6FD13Fu, 0x0BD800BDu, 0x05781092u, 0x02B7A3B9u, 0x0C17B396u,
    0x08A06214u, 0x0600723Bu, 0x0ADE8EE6u, 0x047E9EC9u, 0x00C94F4Bu, 0x0E695F64u,
    0x09A6EC4Fu, 0x0706FC60u, 0x03B12DE2u, 0x0D113DCDu, 0x0C2E4BB4u, 0x028E5B9Bu,
    0x06398A19u, 0x08999A36u, 0x0F56291Du, 0x01F63932u, 0x0541E8B0u, 0x0BE1F89Fu,
    0x05D5F87Cu, 0x0B75E853u, 0x0FC239D1u, 0x016229FEu, 0x06AD9AD5u, 0x080D8AFAu,
    0x0CBA5B78u, 0x021A4B57u, 0x03253D2Eu, 0x0D852D01u, 0x0932FC83u, 0x0792ECACu,
    0x005D5F87u, 0x0EFD4FA8u, 0x0A4A9E2Au, 0x04EA8E05u, 0x083472D8u, 0x069462F7u,
    0x0223B375u, 0x0C83A35Au, 0x0B4C1071u, 0x05EC005Eu, 0x015BD1DCu, 0x0FFBC1F3u,
    0x0EC4B78Au, 0x0064A7A5u, 0x04D37627u, 0x0A736608u, 0x0DBCD523u, 0x031CC50Cu,
    0x07AB148Eu, 0x090B04A1u, 0x09410CC7u, 0x07E11CE8u, 0x0356CD6Au, 0x0DF6DD45u,
    0x0A396E6Eu, 0x04997E41u, 0x002EAFC3u, 0x0E8EBFECu, 0x0FB1C995u, 0x0111D9BAu,
    0x05A60838u, 0x0B061817u, 0x0CC9AB3Cu, 0x0269BB13u, 0x06DE6A91u, 0x087E7ABEu,
    0x04A08663u, 0x0A00964Cu, 0x0EB747CEu, 0x001757E1u, 0x07D8E4CAu, 0x0978F4E5u,
    0x0DCF2567u, 0x036F3548u, 0x02504331u, 0x0CF0531Eu, 0x0847829Cu, 0x06E792B3u,
    0x01282198u, 0x0F8831B7u, 0x0B3FE035u, 0x059FF01Au,
};
inline uint32_t crcTokenTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanTable: reflected CRC table for polynomial 0x2667CF7F.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x00D550A3u, 0x01AAA146u, 0x017FF1E5u, 0x0355428Cu, 0x0380122Fu,
    0x02FFE3CAu, 0x022AB369u, 0x06AA8518u, 0x067FD5BBu, 0x0700245Eu, 0x07D574FDu,
    0x05FFC794u, 0x052A9737u, 0x045566D2u, 0x04803671u, 0x0D550A30u, 0x0D805A93u,
    0x0CFFAB76u, 0x0C2AFBD5u, 0x0E0048BCu, 0x0ED5181Fu, 0x0FAAE9FAu, 0x0F7FB959u,
    0x0BFF8F28u, 0x0B2ADF8Bu, 0x0A552E6Eu, 0x0A807ECDu, 0x08AACDA4u, 0x087F9D07u,
    0x09006CE2u, 0x09D53C41u, 0x1AAA1460u, 0x1A7F44C3u, 0x1B00B526u, 0x1BD5E585u,
    0x19FF56ECu, 0x192A064Fu, 0x1855F7AAu, 0x1880A709u, 0x1C009178u, 0x1CD5C1DBu,
    0x1DAA303Eu, 0x1D7F609Du, 0x1F55D3F4u, 0x1F808357u, 0x1EFF72B2u, 0x1E2A2211u,
    0x17FF1E50u, 0x172A4EF3u, 0x1655BF16u, 0x1680EFB5u, 0x14AA5CDCu, 0x147F0C7Fu,
    0x1500FD9Au, 0x15D5AD39u, 0x11559B48u, 0x1180CBEBu, 0x10FF3A0Eu, 0x102A6AADu,
    0x1200D9C4u, 0x12D58967u, 0x13AA7882u, 0x137F2821u, 0x355428C0u, 0x35817863u,
    0x34FE8986u, 0x342BD925u, 0x36016A4Cu, 0x36D43AEFu, 0x37ABCB0Au, 0x377E9BA9u,
    0x33FEADD8u, 0x332BFD7Bu, 0x32540C9Eu, 0x32815C3Du, 0x30ABEF54u, 0x307EBFF7u,
    0x31014E12u, 0x31D41EB1u, 0x380122F0u, 0x38D47253u, 0x39AB83B6u, 0x397ED315u,
    0x3B54607Cu, 0x3B8130DFu, 0x3AFEC13Au, 0x3A2B9199u, 0x3EABA7E8u, 0x3E7EF74Bu,
    0x3F0106AEu, 0x3FD4560Du, 0x3DFEE564u, 0x3D2BB5C7u, 0x3C544422u, 0x3C811481u,
    0x2FFE3CA0u, 0x2F2B6C03u, 0x2E549DE6u, 0x2E81CD45u, 0x2CAB7E2Cu, 0x2C7E2E8Fu,
    0x2D01DF6Au, 0x2DD48FC9u, 0x2954B9B8u, 0x2981E91Bu, 0x28FE18FEu, 0x282B485Du,
    0x2A01FB34u, 0x2AD4AB97u, 0x2BAB5A72u, 0x2B7E0AD1u, 0x22AB3690u, 0x227E6633u,
    0x230197D6u, 0x23D4C775u, 0x21FE741Cu, 0x212B24BFu, 0x2054D55Au, 0x208185F9u,
    0x2401B388u, 0x24D4E32Bu, 0x25AB12CEu, 0x257E426Du, 0x2754F104u, 0x2781A1A7u,
    0x26FE5042u, 0x262B00E1u, 0x2667CF7Fu, 0x26B29FDCu, 0x27CD6E39u, 0x27183E9Au,
    0x25328DF3u, 0x25E7DD50u, 0x24982CB5u, 0x244D7C16u, 0x20CD4A67u, 0x20181AC4u,
    0x2167EB21u, 0x21B2BB82u, 0x239808EBu, 0x234D5848u, 0x2232A9ADu, 0x22E7F90Eu,
    0x2B32C54Fu, 0x2BE795ECu, 0x2A986409u, 0x2A4D34AAu, 0x286787C3u, 0x28B2D760u,
    0x29CD2685u, 0x29187626u, 0x2D984057u, 0x2D4D10F4u, 0x2C32E111u, 0x2CE7B1B2u,
    0x2ECD02DBu, 0x2E185278u, 0x2F67A39Du, 0x2FB2F33Eu, 0x3CCDDB1Fu, 0x3C188BBCu,
    0x3D677A59u, 0x3DB22AFAu, 0x3F989993u, 0x3F4DC930u, 0x3E3238D5u, 0x3EE76876u,
    0x3A675E07u, 0x3AB20EA4u, 0x3BCDFF41u, 0x3B18AFE2u, 0x39321C8Bu, 0x39E74C28u,
    0x3898BDCDu, 0x384DED6Eu, 0x3198D12Fu, 0x314D818Cu, 0x30327069u, 0x30E720CAu,
    0x32CD93A3u, 0x3218C300u, 0x336732E5u, 0x33B26246u, 0x37325437u, 0x37E70494u,
    0x3698F571u, 0x364DA5D2u, 0x346716BBu, 0x34B24618u, 0x35CDB7FDu, 0x3518E75Eu,
    0x1333E7BFu, 0x13E6B71Cu, 0x129946F9u, 0x124C165Au, 0x1066A533u, 0x10B3F590u,
    0x11CC0475u, 0x111954D6u, 0x159962A7u, 0x154C3204u, 0x1433C3E1u, 0x14E69342u,
    0x16CC202Bu, 0x16197088u, 0x1766816Du, 0x17B3D1CEu, 0x1E66ED8Fu, 0x1EB3BD2Cu,
    0x1FCC4CC9u, 0x1F191C6Au, 0x1D33AF03u, 0x1DE6FFA0u, 0x1C990E45u, 0x1C4C5EE6u,
    0x18CC6897u, 0x18193834u, 0x1966C9D1u, 0x19B39972u, 0x1B992A1Bu, 0x1B4C7AB8u,
    0x1A338B5Du, 0x1AE6DBFEu, 0x0999F3DFu, 0x094CA37Cu, 0x08335299u, 0x08E6023Au,
    0x0ACCB153u, 0x0A19E1F0u, 0x0B661015u, 0x0BB340B6u, 0x0F3376C7u, 0x0FE62664u,
    0x0E99D781u, 0x0E4C8722u, 0x0C66344Bu, 0x0CB364E8u, 0x0DCC950Du, 0x0D19C5AEu,
    0x04CCF9EFu, 0x0419A94Cu, 0x056658A9u, 0x05B3080Au, 0x0799BB63u, 0x074CEBC0u,
    0x06331A25u, 0x06E64A86u, 0x02667CF7u, 0x02B32C54u, 0x03CCDDB1u, 0x03198D12u,
    0x01333E7Bu, 0x01E66ED8u, 0x00999F3Du, 0x004CCF9Eu,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TilePool: bump allocator, reset per frame; never frees individual allocations.
class TilePool {
public:
    explicit TilePool(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TilePool() { std::free(base_); }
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

// ReplicaTable: reflected CRC table for polynomial 0xE5F59867.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0xB090BC10u, 0xAACA48EFu, 0x1A5AF4FFu, 0x9E7FA111u, 0x2EEF1D01u,
    0x34B5E9FEu, 0x842555EEu, 0xF71472EDu, 0x4784CEFDu, 0x5DDE3A02u, 0xED4E8612u,
    0x696BD3FCu, 0xD9FB6FECu, 0xC3A19B13u, 0x73312703u, 0x25C3D515u, 0x95536905u,
    0x8F099DFAu, 0x3F9921EAu, 0xBBBC7404u, 0x0B2CC814u, 0x11763CEBu, 0xA1E680FBu,
    0xD2D7A7F8u, 0x62471BE8u, 0x781DEF17u, 0xC88D5307u, 0x4CA806E9u, 0xFC38BAF9u,
    0xE6624E06u, 0x56F2F216u, 0x4B87AA2Au, 0xFB17163Au, 0xE14DE2C5u, 0x51DD5ED5u,
    0xD5F80B3Bu, 0x6568B72Bu, 0x7F3243D4u, 0xCFA2FFC4u, 0xBC93D8C7u, 0x0C0364D7u,
    0x16599028u, 0xA6C92C38u, 0x22EC79D6u, 0x927CC5C6u, 0x88263139u, 0x38B68D29u,
    0x6E447F3Fu, 0xDED4C32Fu, 0xC48E37D0u, 0x741E8BC0u, 0xF03BDE2Eu, 0x40AB623Eu,
    0x5AF196C1u, 0xEA612AD1u, 0x99500DD2u, 0x29C0B1C2u, 0x339A453Du, 0x830AF92Du,
    0x072FACC3u, 0xB7BF10D3u, 0xADE5E42Cu, 0x1D75583Cu, 0x970F5454u, 0x279FE844u,
    0x3DC51CBBu, 0x8D55A0ABu, 0x0970F545u, 0xB9E04955u, 0xA3BABDAAu, 0x132A01BAu,
    0x601B26B9u, 0xD08B9AA9u, 0xCAD16E56u, 0x7A41D246u, 0xFE6487A8u, 0x4EF43BB8u,
    0x54AECF47u, 0xE43E7357u, 0xB2CC8141u, 0x025C3D51u, 0x1806C9AEu, 0xA89675BEu,
    0x2CB32050u, 0x9C239C40u, 0x867968BFu, 0x36E9D4AFu, 0x45D8F3ACu, 0xF5484FBCu,
    0xEF12BB43u, 0x5F820753u, 0xDBA752BDu, 0x6B37EEADu, 0x716D1A52u, 0xC1FDA642u,
    0xDC88FE7Eu, 0x6C18426Eu, 0x7642B691u, 0xC6D20A81u, 0x42F75F6Fu, 0xF267E37Fu,
    0xE83D1780u, 0x58ADAB90u, 0x2B9C8C93u, 0x9B0C3083u, 0x8156C47Cu, 0x31C6786Cu,
    0xB5E32D82u, 0x05739192u, 0x1F29656Du, 0xAFB9D97Du, 0xF94B2B6Bu, 0x49DB977Bu,
    0x53816384u, 0xE311DF94u, 0x67348A7Au, 0xD7A4366Au, 0xCDFEC295u, 0x7D6E7E85u,
    0x0E5F5986u, 0xBECFE596u, 0xA4951169u, 0x1405AD79u, 0x9020F897u, 0x20B04487u,
    0x3AEAB078u, 0x8A7A0C68u, 0xE5F59867u, 0x55652477u, 0x4F3FD088u, 0xFFAF6C98u,
    0x7B8A3976u, 0xCB1A8566u, 0xD1407199u, 0x61D0CD89u, 0x12E1EA8Au, 0xA271569Au,
    0xB82BA265u, 0x08BB1E75u, 0x8C9E4B9Bu, 0x3C0EF78Bu, 0x26540374u, 0x96C4BF64u,
    0xC0364D72u, 0x70A6F162u, 0x6AFC059Du, 0xDA6CB98Du, 0x5E49EC63u, 0xEED95073u,
    0xF483A48Cu, 0x4413189Cu, 0x37223F9Fu, 0x87B2838Fu, 0x9DE87770u, 0x2D78CB60u,
    0xA95D9E8Eu, 0x19CD229Eu, 0x0397D661u, 0xB3076A71u, 0xAE72324Du, 0x1EE28E5Du,
    0x04B87AA2u, 0xB428C6B2u, 0x300D935Cu, 0x809D2F4Cu, 0x9AC7DBB3u, 0x2A5767A3u,
    0x596640A0u, 0xE9F6FCB0u, 0xF3AC084Fu, 0x433CB45Fu, 0xC719E1B1u, 0x77895DA1u,
    0x6DD3A95Eu, 0xDD43154Eu, 0x8BB1E758u, 0x3B215B48u, 0x217BAFB7u, 0x91EB13A7u,
    0x15CE4649u, 0xA55EFA59u, 0xBF040EA6u, 0x0F94B2B6u, 0x7CA595B5u, 0xCC3529A5u,
    0xD66FDD5Au, 0x66FF614Au, 0xE2DA34A4u, 0x524A88B4u, 0x48107C4Bu, 0xF880C05Bu,
    0x72FACC33u, 0xC26A7023u, 0xD83084DCu, 0x68A038CCu, 0xEC856D22u, 0x5C15D132u,
    0x464F25CDu, 0xF6DF99DDu, 0x85EEBEDEu, 0x357E02CEu, 0x2F24F631u, 0x9FB44A21u,
    0x1B911FCFu, 0xAB01A3DFu, 0xB15B5720u, 0x01CBEB30u, 0x57391926u, 0xE7A9A536u,
    0xFDF351C9u, 0x4D63EDD9u, 0xC946B837u, 0x79D60427u, 0x638CF0D8u, 0xD31C4CC8u,
    0xA02D6BCBu, 0x10BDD7DBu, 0x0AE72324u, 0xBA779F34u, 0x3E52CADAu, 0x8EC276CAu,
    0x94988235u, 0x24083E25u, 0x397D6619u, 0x89EDDA09u, 0x93B72EF6u, 0x232792E6u,
    0xA702C708u, 0x17927B18u, 0x0DC88FE7u, 0xBD5833F7u, 0xCE6914F4u, 0x7EF9A8E4u,
    0x64A35C1Bu, 0xD433E00Bu, 0x5016B5E5u, 0xE08609F5u, 0xFADCFD0Au, 0x4A4C411Au,
    0x1CBEB30Cu, 0xAC2E0F1Cu, 0xB674FBE3u, 0x06E447F3u, 0x82C1121Du, 0x3251AE0Du,
    0x280B5AF2u, 0x989BE6E2u, 0xEBAAC1E1u, 0x5B3A7DF1u, 0x4160890Eu, 0xF1F0351Eu,
    0x75D560F0u, 0xC545DCE0u, 0xDF1F281Fu, 0x6F8F940Fu,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelSetLocal: bump allocator, reset per frame; never frees individual allocations.
class ChannelSetLocal {
public:
    explicit ChannelSetLocal(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelSetLocal() { std::free(base_); }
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

// TicketTable: reflected CRC table for polynomial 0xF6FD1BAD.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0xF37CFD29u, 0x0B03CD09u, 0xF87F3020u, 0x16079A12u, 0xE57B673Bu,
    0x1D04571Bu, 0xEE78AA32u, 0x2C0F3424u, 0xDF73C90Du, 0x270CF92Du, 0xD4700404u,
    0x3A08AE36u, 0xC974531Fu, 0x310B633Fu, 0xC2779E16u, 0x581E6848u, 0xAB629561u,
    0x531DA541u, 0xA0615868u, 0x4E19F25Au, 0xBD650F73u, 0x451A3F53u, 0xB666C27Au,
    0x74115C6Cu, 0x876DA145u, 0x7F129165u, 0x8C6E6C4Cu, 0x6216C67Eu, 0x916A3B57u,
    0x69150B77u, 0x9A69F65Eu, 0xB03CD090u, 0x43402DB9u, 0xBB3F1D99u, 0x4843E0B0u,
    0xA63B4A82u, 0x5547B7ABu, 0xAD38878Bu, 0x5E447AA2u, 0x9C33E4B4u, 0x6F4F199Du,
    0x973029BDu, 0x644CD494u, 0x8A347EA6u, 0x7948838Fu, 0x8137B3AFu, 0x724B4E86u,
    0xE822B8D8u, 0x1B5E45F1u, 0xE32175D1u, 0x105D88F8u, 0xFE2522CAu, 0x0D59DFE3u,
    0xF526EFC3u, 0x065A12EAu, 0xC42D8CFCu, 0x375171D5u, 0xCF2E41F5u, 0x3C52BCDCu,
    0xD22A16EEu, 0x2156EBC7u, 0xD929DBE7u, 0x2A5526CEu, 0x8D83967Bu, 0x7EFF6B52u,
    0x86805B72u, 0x75FCA65Bu, 0x9B840C69u, 0x68F8F140u, 0x9087C160u, 0x63FB3C49u,
    0xA18CA25Fu, 0x52F05F76u, 0xAA8F6F56u, 0x59F3927Fu, 0xB78B384Du, 0x44F7C564u,
    0xBC88F544u, 0x4FF4086Du, 0xD59DFE33u, 0x26E1031Au, 0xDE9E333Au, 0x2DE2CE13u,
    0xC39A6421u, 0x30E69908u, 0xC899A928u, 0x3BE55401u, 0xF992CA17u, 0x0AEE373Eu,
    0xF291071Eu, 0x01EDFA37u, 0xEF955005u, 0x1CE9AD2Cu, 0xE4969D0Cu, 0x17EA6025u,
    0x3DBF46EBu, 0xCEC3BBC2u, 0x36BC8BE2u, 0xC5C076CBu, 0x2BB8DCF9u, 0xD8C421D0u,
    0x20BB11F0u, 0xD3C7ECD9u, 0x11B072CFu, 0xE2CC8FE6u, 0x1AB3BFC6u, 0xE9CF42EFu,
    0x07B7E8DDu, 0xF4CB15F4u, 0x0CB425D4u, 0xFFC8D8FDu, 0x65A12EA3u, 0x96DDD38Au,
    0x6EA2E3AAu, 0x9DDE1E83u, 0x73A6B4B1u, 0x80DA4998u, 0x78A579B8u, 0x8BD98491u,
    0x49AE1A87u, 0xBAD2E7AEu, 0x42ADD78Eu, 0xB1D12AA7u, 0x5FA98095u, 0xACD57DBCu,
    0x54AA4D9Cu, 0xA7D6B0B5u, 0xF6FD1BADu, 0x0581E684u, 0xFDFED6A4u, 0x0E822B8Du,
    0xE0FA81BFu, 0x13867C96u, 0xEBF94CB6u, 0x1885B19Fu, 0xDAF22F89u, 0x298ED2A0u,
    0xD1F1E280u, 0x228D1FA9u, 0xCCF5B59Bu, 0x3F8948B2u, 0xC7F67892u, 0x348A85BBu,
    0xAEE373E5u, 0x5D9F8ECCu, 0xA5E0BEECu, 0x569C43C5u, 0xB8E4E9F7u, 0x4B9814DEu,
    0xB3E724FEu, 0x409BD9D7u, 0x82EC47C1u, 0x7190BAE8u, 0x89EF8AC8u, 0x7A9377E1u,
    0x94EBDDD3u, 0x679720FAu, 0x9FE810DAu, 0x6C94EDF3u, 0x46C1CB3Du, 0xB5BD3614u,
    0x4DC20634u, 0xBEBEFB1Du, 0x50C6512Fu, 0xA3BAAC06u, 0x5BC59C26u, 0xA8B9610Fu,
    0x6ACEFF19u, 0x99B20230u, 0x61CD3210u, 0x92B1CF39u, 0x7CC9650Bu, 0x8FB59822u,
    0x77CAA802u, 0x84B6552Bu, 0x1EDFA375u, 0xEDA35E5Cu, 0x15DC6E7Cu, 0xE6A09355u,
    0x08D83967u, 0xFBA4C44Eu, 0x03DBF46Eu, 0xF0A70947u, 0x32D09751u, 0xC1AC6A78u,
    0x39D35A58u, 0xCAAFA771u, 0x24D70D43u, 0xD7ABF06Au, 0x2FD4C04Au, 0xDCA83D63u,
    0x7B7E8DD6u, 0x880270FFu, 0x707D40DFu, 0x8301BDF6u, 0x6D7917C4u, 0x9E05EAEDu,
    0x667ADACDu, 0x950627E4u, 0x5771B9F2u, 0xA40D44DBu, 0x5C7274FBu, 0xAF0E89D2u,
    0x417623E0u, 0xB20ADEC9u, 0x4A75EEE9u, 0xB90913C0u, 0x2360E59Eu, 0xD01C18B7u,
    0x28632897u, 0xDB1FD5BEu, 0x35677F8Cu, 0xC61B82A5u, 0x3E64B285u, 0xCD184FACu,
    0x0F6FD1BAu, 0xFC132C93u, 0x046C1CB3u, 0xF710E19Au, 0x19684BA8u, 0xEA14B681u,
    0x126B86A1u, 0xE1177B88u, 0xCB425D46u, 0x383EA06Fu, 0xC041904Fu, 0x333D6D66u,
    0xDD45C754u, 0x2E393A7Du, 0xD6460A5Du, 0x253AF774u, 0xE74D6962u, 0x1431944Bu,
    0xEC4EA46Bu, 0x1F325942u, 0xF14AF370u, 0x02360E59u, 0xFA493E79u, 0x0935C350u,
    0x935C350Eu, 0x6020C827u, 0x985FF807u, 0x6B23052Eu, 0x855BAF1Cu, 0x76275235u,
    0x8E586215u, 0x7D249F3Cu, 0xBF53012Au, 0x4C2FFC03u, 0xB450CC23u, 0x472C310Au,
    0xA9549B38u, 0x5A286611u, 0xA2575631u, 0x512BAB18u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketGrid: bump allocator, reset per frame; never frees individual allocations.
class TicketGrid {
public:
    explicit TicketGrid(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketGrid() { std::free(base_); }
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

// ChunkStoreLite: bump allocator, reset per frame; never frees individual allocations.
class ChunkStoreLite {
public:
    explicit ChunkStoreLite(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkStoreLite() { std::free(base_); }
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

enum class CursorKind : uint16_t {
    Faded = 0,
    Dirty = 4,
    Dynamic = 2,
    Looping = 3,
    Duplicate = 5,
    Pending = 10,
    Late = 6,
    Culled = 14,
    Stalled = 8,
    Predicted = 9,
    Staged = 20,
    Unique = 44,
    None = 48,
    Resident = 13,
    Sleeping = 15,
    Kinematic = 16,
    Sensor = 17,
    Interpolated = 18,
    Queued = 72,
    Ready = 19,
    Trigger = 21,
    Muted = 22,
    Reliable = 45,
    Ordered = 23,
    Shared = 49,
    Occluded = 50,
    Resolved = 104,
    Clean = 27,
    Streaming = 28,
    OneShot = 29,
    Static = 30,
    Lost = 62,
    Draining = 32,
    Sequenced = 66,
    Evicted = 136,
    Idle = 140
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Faded: return "Faded";
        case CursorKind::Dirty: return "Dirty";
        case CursorKind::Dynamic: return "Dynamic";
        case CursorKind::Looping: return "Looping";
        case CursorKind::Duplicate: return "Duplicate";
        case CursorKind::Pending: return "Pending";
        case CursorKind::Late: return "Late";
        case CursorKind::Culled: return "Culled";
        case CursorKind::Stalled: return "Stalled";
        case CursorKind::Predicted: return "Predicted";
        case CursorKind::Staged: return "Staged";
        case CursorKind::Unique: return "Unique";
        case CursorKind::None: return "None";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Sleeping: return "Sleeping";
        case CursorKind::Kinematic: return "Kinematic";
        case CursorKind::Sensor: return "Sensor";
        case CursorKind::Interpolated: return "Interpolated";
        case CursorKind::Queued: return "Queued";
        case CursorKind::Ready: return "Ready";
        case CursorKind::Trigger: return "Trigger";
        case CursorKind::Muted: return "Muted";
        case CursorKind::Reliable: return "Reliable";
        case CursorKind::Ordered: return "Ordered";
        case CursorKind::Shared: return "Shared";
        case CursorKind::Occluded: return "Occluded";
        case CursorKind::Resolved: return "Resolved";
        case CursorKind::Clean: return "Clean";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::OneShot: return "OneShot";
        case CursorKind::Static: return "Static";
        case CursorKind::Lost: return "Lost";
        case CursorKind::Draining: return "Draining";
        case CursorKind::Sequenced: return "Sequenced";
        case CursorKind::Evicted: return "Evicted";
        case CursorKind::Idle: return "Idle";
    }
    return "?";
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xCB2B00E6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x146A7E1Bu; k = (k << 17) | (k >> 15); k *= 0x37F6102Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF534B253u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x146A7E1Bu; t = (t << 17) | (t >> 15); t *= 0x37F6102Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
