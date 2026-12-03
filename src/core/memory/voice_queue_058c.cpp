// src/core/memory/voice_queue_058c.cpp
// ath engine 41.30-beta -- core/memory
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>
#include <cstddef>
#include <memory>
#include <cmath>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include "ath/core/fence_table_03c6.h"
#include "ath/core/voice_queue_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_058c = "41.30-beta";

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x4042DC97u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC97DF5B3u; k = (k << 16) | (k >> 16); k *= 0xEA87CD95u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x03BF7BC3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC97DF5B3u; t = (t << 16) | (t >> 16); t *= 0xEA87CD95u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceIndexMt: fixed-size block pool with an intrusive free list.
class FenceIndexMt {
public:
    explicit FenceIndexMt(size_t blockSize = 64, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~FenceIndexMt() { for (void* c : chunks_) std::free(c); }
    FenceIndexMt(const FenceIndexMt&) = delete;
    FenceIndexMt& operator=(const FenceIndexMt&) = delete;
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

// BucketTablePacked: reflected CRC table for polynomial 0x334B8D7B.
static const uint32_t kBucketTablePacked[256] = {
    0x00000000u, 0x25A3A960u, 0x2DD04837u, 0x0873E157u, 0x3D378A99u, 0x189423F9u,
    0x10E7C2AEu, 0x35446BCEu, 0x1CF80FC5u, 0x395BA6A5u, 0x312847F2u, 0x148BEE92u,
    0x21CF855Cu, 0x046C2C3Cu, 0x0C1FCD6Bu, 0x29BC640Bu, 0x39F01F8Au, 0x1C53B6EAu,
    0x142057BDu, 0x3183FEDDu, 0x04C79513u, 0x21643C73u, 0x2917DD24u, 0x0CB47444u,
    0x2508104Fu, 0x00ABB92Fu, 0x08D85878u, 0x2D7BF118u, 0x183F9AD6u, 0x3D9C33B6u,
    0x35EFD2E1u, 0x104C7B81u, 0x157725E3u, 0x30D48C83u, 0x38A76DD4u, 0x1D04C4B4u,
    0x2840AF7Au, 0x0DE3061Au, 0x0590E74Du, 0x20334E2Du, 0x098F2A26u, 0x2C2C8346u,
    0x245F6211u, 0x01FCCB71u, 0x34B8A0BFu, 0x111B09DFu, 0x1968E888u, 0x3CCB41E8u,
    0x2C873A69u, 0x09249309u, 0x0157725Eu, 0x24F4DB3Eu, 0x11B0B0F0u, 0x34131990u,
    0x3C60F8C7u, 0x19C351A7u, 0x307F35ACu, 0x15DC9CCCu, 0x1DAF7D9Bu, 0x380CD4FBu,
    0x0D48BF35u, 0x28EB1655u, 0x2098F702u, 0x053B5E62u, 0x2AEE4BC6u, 0x0F4DE2A6u,
    0x073E03F1u, 0x229DAA91u, 0x17D9C15Fu, 0x327A683Fu, 0x3A098968u, 0x1FAA2008u,
    0x36164403u, 0x13B5ED63u, 0x1BC60C34u, 0x3E65A554u, 0x0B21CE9Au, 0x2E8267FAu,
    0x26F186ADu, 0x03522FCDu, 0x131E544Cu, 0x36BDFD2Cu, 0x3ECE1C7Bu, 0x1B6DB51Bu,
    0x2E29DED5u, 0x0B8A77B5u, 0x03F996E2u, 0x265A3F82u, 0x0FE65B89u, 0x2A45F2E9u,
    0x223613BEu, 0x0795BADEu, 0x32D1D110u, 0x17727870u, 0x1F019927u, 0x3AA23047u,
    0x3F996E25u, 0x1A3AC745u, 0x12492612u, 0x37EA8F72u, 0x02AEE4BCu, 0x270D4DDCu,
    0x2F7EAC8Bu, 0x0ADD05EBu, 0x236161E0u, 0x06C2C880u, 0x0EB129D7u, 0x2B1280B7u,
    0x1E56EB79u, 0x3BF54219u, 0x3386A34Eu, 0x16250A2Eu, 0x066971AFu, 0x23CAD8CFu,
    0x2BB93998u, 0x0E1A90F8u, 0x3B5EFB36u, 0x1EFD5256u, 0x168EB301u, 0x332D1A61u,
    0x1A917E6Au, 0x3F32D70Au, 0x3741365Du, 0x12E29F3Du, 0x27A6F4F3u, 0x02055D93u,
    0x0A76BCC4u, 0x2FD515A4u, 0x334B8D7Bu, 0x16E8241Bu, 0x1E9BC54Cu, 0x3B386C2Cu,
    0x0E7C07E2u, 0x2BDFAE82u, 0x23AC4FD5u, 0x060FE6B5u, 0x2FB382BEu, 0x0A102BDEu,
    0x0263CA89u, 0x27C063E9u, 0x12840827u, 0x3727A147u, 0x3F544010u, 0x1AF7E970u,
    0x0ABB92F1u, 0x2F183B91u, 0x276BDAC6u, 0x02C873A6u, 0x378C1868u, 0x122FB108u,
    0x1A5C505Fu, 0x3FFFF93Fu, 0x16439D34u, 0x33E03454u, 0x3B93D503u, 0x1E307C63u,
    0x2B7417ADu, 0x0ED7BECDu, 0x06A45F9Au, 0x2307F6FAu, 0x263CA898u, 0x039F01F8u,
    0x0BECE0AFu, 0x2E4F49CFu, 0x1B0B2201u, 0x3EA88B61u, 0x36DB6A36u, 0x1378C356u,
    0x3AC4A75Du, 0x1F670E3Du, 0x1714EF6Au, 0x32B7460Au, 0x07F32DC4u, 0x225084A4u,
    0x2A2365F3u, 0x0F80CC93u, 0x1FCCB712u, 0x3A6F1E72u, 0x321CFF25u, 0x17BF5645u,
    0x22FB3D8Bu, 0x075894EBu, 0x0F2B75BCu, 0x2A88DCDCu, 0x0334B8D7u, 0x269711B7u,
    0x2EE4F0E0u, 0x0B475980u, 0x3E03324Eu, 0x1BA09B2Eu, 0x13D37A79u, 0x3670D319u,
    0x19A5C6BDu, 0x3C066FDDu, 0x34758E8Au, 0x11D627EAu, 0x24924C24u, 0x0131E544u,
    0x09420413u, 0x2CE1AD73u, 0x055DC978u, 0x20FE6018u, 0x288D814Fu, 0x0D2E282Fu,
    0x386A43E1u, 0x1DC9EA81u, 0x15BA0BD6u, 0x3019A2B6u, 0x2055D937u, 0x05F67057u,
    0x0D859100u, 0x28263860u, 0x1D6253AEu, 0x38C1FACEu, 0x30B21B99u, 0x1511B2F9u,
    0x3CADD6F2u, 0x190E7F92u, 0x117D9EC5u, 0x34DE37A5u, 0x019A5C6Bu, 0x2439F50Bu,
    0x2C4A145Cu, 0x09E9BD3Cu, 0x0CD2E35Eu, 0x29714A3Eu, 0x2102AB69u, 0x04A10209u,
    0x31E569C7u, 0x1446C0A7u, 0x1C3521F0u, 0x39968890u, 0x102AEC9Bu, 0x358945FBu,
    0x3DFAA4ACu, 0x18590DCCu, 0x2D1D6602u, 0x08BECF62u, 0x00CD2E35u, 0x256E8755u,
    0x3522FCD4u, 0x108155B4u, 0x18F2B4E3u, 0x3D511D83u, 0x0815764Du, 0x2DB6DF2Du,
    0x25C53E7Au, 0x0066971Au, 0x29DAF311u, 0x0C795A71u, 0x040ABB26u, 0x21A91246u,
    0x14ED7988u, 0x314ED0E8u, 0x393D31BFu, 0x1C9E98DFu,
};
inline uint32_t crcBucketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
