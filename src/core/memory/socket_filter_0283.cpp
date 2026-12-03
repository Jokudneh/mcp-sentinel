// src/core/memory/socket_filter_0283.cpp
// ath engine 41.30-beta -- core/memory
#include <mutex>
#include <atomic>
#include <new>
#include <condition_variable>
#include <memory>
#include <algorithm>

namespace ath::core {

static constexpr const char* kBuild_0283 = "41.30-beta";

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0x21F5B3D9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x076427F7u; k = (k << 13) | (k >> 19); k *= 0x151345B5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF5B05EE1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x076427F7u; t = (t << 13) | (t >> 19); t *= 0x151345B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionReaderMt: fixed-size block pool with an intrusive free list.
class RegionReaderMt {
public:
    explicit RegionReaderMt(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionReaderMt() { for (void* c : chunks_) std::free(c); }
    RegionReaderMt(const RegionReaderMt&) = delete;
    RegionReaderMt& operator=(const RegionReaderMt&) = delete;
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x9D508EB9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDCDE40EBu; k = (k << 11) | (k >> 21); k *= 0xA137D3D5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD1E4624Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDCDE40EBu; t = (t << 11) | (t >> 21); t *= 0xA137D3D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xD59D0760u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x31A7CF13u; k = (k << 16) | (k >> 16); k *= 0xC91DBCE3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1387812Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x31A7CF13u; t = (t << 16) | (t >> 16); t *= 0xC91DBCE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardTableSparse: reflected CRC table for polynomial 0x6F121B55.
static const uint32_t kShardTableSparse[256] = {
    0x00000000u, 0x7B2E226Bu, 0x2878727Du, 0x53565016u, 0x50F0E4FAu, 0x2BDEC691u,
    0x78889687u, 0x03A6B4ECu, 0x7FC5FF5Fu, 0x04EBDD34u, 0x57BD8D22u, 0x2C93AF49u,
    0x2F351BA5u, 0x541B39CEu, 0x074D69D8u, 0x7C634BB3u, 0x21AFC815u, 0x5A81EA7Eu,
    0x09D7BA68u, 0x72F99803u, 0x715F2CEFu, 0x0A710E84u, 0x59275E92u, 0x22097CF9u,
    0x5E6A374Au, 0x25441521u, 0x76124537u, 0x0D3C675Cu, 0x0E9AD3B0u, 0x75B4F1DBu,
    0x26E2A1CDu, 0x5DCC83A6u, 0x435F902Au, 0x3871B241u, 0x6B27E257u, 0x1009C03Cu,
    0x13AF74D0u, 0x688156BBu, 0x3BD706ADu, 0x40F924C6u, 0x3C9A6F75u, 0x47B44D1Eu,
    0x14E21D08u, 0x6FCC3F63u, 0x6C6A8B8Fu, 0x1744A9E4u, 0x4412F9F2u, 0x3F3CDB99u,
    0x62F0583Fu, 0x19DE7A54u, 0x4A882A42u, 0x31A60829u, 0x3200BCC5u, 0x492E9EAEu,
    0x1A78CEB8u, 0x6156ECD3u, 0x1D35A760u, 0x661B850Bu, 0x354DD51Du, 0x4E63F776u,
    0x4DC5439Au, 0x36EB61F1u, 0x65BD31E7u, 0x1E93138Cu, 0x589B16FFu, 0x23B53494u,
    0x70E36482u, 0x0BCD46E9u, 0x086BF205u, 0x7345D06Eu, 0x20138078u, 0x5B3DA213u,
    0x275EE9A0u, 0x5C70CBCBu, 0x0F269BDDu, 0x7408B9B6u, 0x77AE0D5Au, 0x0C802F31u,
    0x5FD67F27u, 0x24F85D4Cu, 0x7934DEEAu, 0x021AFC81u, 0x514CAC97u, 0x2A628EFCu,
    0x29C43A10u, 0x52EA187Bu, 0x01BC486Du, 0x7A926A06u, 0x06F121B5u, 0x7DDF03DEu,
    0x2E8953C8u, 0x55A771A3u, 0x5601C54Fu, 0x2D2FE724u, 0x7E79B732u, 0x05579559u,
    0x1BC486D5u, 0x60EAA4BEu, 0x33BCF4A8u, 0x4892D6C3u, 0x4B34622Fu, 0x301A4044u,
    0x634C1052u, 0x18623239u, 0x6401798Au, 0x1F2F5BE1u, 0x4C790BF7u, 0x3757299Cu,
    0x34F19D70u, 0x4FDFBF1Bu, 0x1C89EF0Du, 0x67A7CD66u, 0x3A6B4EC0u, 0x41456CABu,
    0x12133CBDu, 0x693D1ED6u, 0x6A9BAA3Au, 0x11B58851u, 0x42E3D847u, 0x39CDFA2Cu,
    0x45AEB19Fu, 0x3E8093F4u, 0x6DD6C3E2u, 0x16F8E189u, 0x155E5565u, 0x6E70770Eu,
    0x3D262718u, 0x46080573u, 0x6F121B55u, 0x143C393Eu, 0x476A6928u, 0x3C444B43u,
    0x3FE2FFAFu, 0x44CCDDC4u, 0x179A8DD2u, 0x6CB4AFB9u, 0x10D7E40Au, 0x6BF9C661u,
    0x38AF9677u, 0x4381B41Cu, 0x402700F0u, 0x3B09229Bu, 0x685F728Du, 0x137150E6u,
    0x4EBDD340u, 0x3593F12Bu, 0x66C5A13Du, 0x1DEB8356u, 0x1E4D37BAu, 0x656315D1u,
    0x363545C7u, 0x4D1B67ACu, 0x31782C1Fu, 0x4A560E74u, 0x19005E62u, 0x622E7C09u,
    0x6188C8E5u, 0x1AA6EA8Eu, 0x49F0BA98u, 0x32DE98F3u, 0x2C4D8B7Fu, 0x5763A914u,
    0x0435F902u, 0x7F1BDB69u, 0x7CBD6F85u, 0x07934DEEu, 0x54C51DF8u, 0x2FEB3F93u,
    0x53887420u, 0x28A6564Bu, 0x7BF0065Du, 0x00DE2436u, 0x037890DAu, 0x7856B2B1u,
    0x2B00E2A7u, 0x502EC0CCu, 0x0DE2436Au, 0x76CC6101u, 0x259A3117u, 0x5EB4137Cu,
    0x5D12A790u, 0x263C85FBu, 0x756AD5EDu, 0x0E44F786u, 0x7227BC35u, 0x09099E5Eu,
    0x5A5FCE48u, 0x2171EC23u, 0x22D758CFu, 0x59F97AA4u, 0x0AAF2AB2u, 0x718108D9u,
    0x37890DAAu, 0x4CA72FC1u, 0x1FF17FD7u, 0x64DF5DBCu, 0x6779E950u, 0x1C57CB3Bu,
    0x4F019B2Du, 0x342FB946u, 0x484CF2F5u, 0x3362D09Eu, 0x60348088u, 0x1B1AA2E3u,
    0x18BC160Fu, 0x63923464u, 0x30C46472u, 0x4BEA4619u, 0x1626C5BFu, 0x6D08E7D4u,
    0x3E5EB7C2u, 0x457095A9u, 0x46D62145u, 0x3DF8032Eu, 0x6EAE5338u, 0x15807153u,
    0x69E33AE0u, 0x12CD188Bu, 0x419B489Du, 0x3AB56AF6u, 0x3913DE1Au, 0x423DFC71u,
    0x116BAC67u, 0x6A458E0Cu, 0x74D69D80u, 0x0FF8BFEBu, 0x5CAEEFFDu, 0x2780CD96u,
    0x2426797Au, 0x5F085B11u, 0x0C5E0B07u, 0x7770296Cu, 0x0B1362DFu, 0x703D40B4u,
    0x236B10A2u, 0x584532C9u, 0x5BE38625u, 0x20CDA44Eu, 0x739BF458u, 0x08B5D633u,
    0x55795595u, 0x2E5777FEu, 0x7D0127E8u, 0x062F0583u, 0x0589B16Fu, 0x7EA79304u,
    0x2DF1C312u, 0x56DFE179u, 0x2ABCAACAu, 0x519288A1u, 0x02C4D8B7u, 0x79EAFADCu,
    0x7A4C4E30u, 0x01626C5Bu, 0x52343C4Du, 0x291A1E26u,
};
inline uint32_t crcShardTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
