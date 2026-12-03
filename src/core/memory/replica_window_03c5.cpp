// src/core/memory/replica_window_03c5.cpp
// ath engine 41.30-beta -- core/memory
#include <cmath>
#include <cstddef>
#include <array>
#include <memory>
#include <cstring>
#include <thread>
#include <string>
#include <mutex>
#include <cstdint>
#include <new>
#include "ath/render/region_arena_0319.h"
#include "ath/audio/span_stream_0a9d.h"
#include "ath/ui/lane_window_0bd2.h"

namespace ath::core {

static constexpr const char* kBuild_03c5 = "41.30-beta";

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x31D2FDA8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCCB1C3A7u; k = (k << 11) | (k >> 21); k *= 0xCAA14221u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x83C0B916u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCCB1C3A7u; t = (t << 11) | (t >> 21); t *= 0xCAA14221u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameCache: fixed-size block pool with an intrusive free list.
class FrameCache {
public:
    explicit FrameCache(size_t blockSize = 48, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~FrameCache() { for (void* c : chunks_) std::free(c); }
    FrameCache(const FrameCache&) = delete;
    FrameCache& operator=(const FrameCache&) = delete;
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

// IslandTableFast: reflected CRC table for polynomial 0x03D4A455.
static const uint32_t kIslandTableFast[256] = {
    0x00000000u, 0x034D4731u, 0x0133C6C9u, 0x027E81F8u, 0x02678D92u, 0x012ACAA3u,
    0x03544B5Bu, 0x00190C6Au, 0x0366538Fu, 0x002B14BEu, 0x02559546u, 0x0118D277u,
    0x0101DE1Du, 0x024C992Cu, 0x003218D4u, 0x037F5FE5u, 0x0165EFB5u, 0x0228A884u,
    0x0056297Cu, 0x031B6E4Du, 0x03026227u, 0x004F2516u, 0x0231A4EEu, 0x017CE3DFu,
    0x0203BC3Au, 0x014EFB0Bu, 0x03307AF3u, 0x007D3DC2u, 0x006431A8u, 0x03297699u,
    0x0157F761u, 0x021AB050u, 0x02CBDF6Au, 0x0186985Bu, 0x03F819A3u, 0x00B55E92u,
    0x00AC52F8u, 0x03E115C9u, 0x019F9431u, 0x02D2D300u, 0x01AD8CE5u, 0x02E0CBD4u,
    0x009E4A2Cu, 0x03D30D1Du, 0x03CA0177u, 0x00874646u, 0x02F9C7BEu, 0x01B4808Fu,
    0x03AE30DFu, 0x00E377EEu, 0x029DF616u, 0x01D0B127u, 0x01C9BD4Du, 0x0284FA7Cu,
    0x00FA7B84u, 0x03B73CB5u, 0x00C86350u, 0x03852461u, 0x01FBA599u, 0x02B6E2A8u,
    0x02AFEEC2u, 0x01E2A9F3u, 0x039C280Bu, 0x00D16F3Au, 0x023EF67Fu, 0x0173B14Eu,
    0x030D30B6u, 0x00407787u, 0x00597BEDu, 0x03143CDCu, 0x016ABD24u, 0x0227FA15u,
    0x0158A5F0u, 0x0215E2C1u, 0x006B6339u, 0x03262408u, 0x033F2862u, 0x00726F53u,
    0x020CEEABu, 0x0141A99Au, 0x035B19CAu, 0x00165EFBu, 0x0268DF03u, 0x01259832u,
    0x013C9458u, 0x0271D369u, 0x000F5291u, 0x034215A0u, 0x003D4A45u, 0x03700D74u,
    0x010E8C8Cu, 0x0243CBBDu, 0x025AC7D7u, 0x011780E6u, 0x0369011Eu, 0x0024462Fu,
    0x00F52915u, 0x03B86E24u, 0x01C6EFDCu, 0x028BA8EDu, 0x0292A487u, 0x01DFE3B6u,
    0x03A1624Eu, 0x00EC257Fu, 0x03937A9Au, 0x00DE3DABu, 0x02A0BC53u, 0x01EDFB62u,
    0x01F4F708u, 0x02B9B039u, 0x00C731C1u, 0x038A76F0u, 0x0190C6A0u, 0x02DD8191u,
    0x00A30069u, 0x03EE4758u, 0x03F74B32u, 0x00BA0C03u, 0x02C48DFBu, 0x0189CACAu,
    0x02F6952Fu, 0x01BBD21Eu, 0x03C553E6u, 0x008814D7u, 0x009118BDu, 0x03DC5F8Cu,
    0x01A2DE74u, 0x02EF9945u, 0x03D4A455u, 0x0099E364u, 0x02E7629Cu, 0x01AA25ADu,
    0x01B329C7u, 0x02FE6EF6u, 0x0080EF0Eu, 0x03CDA83Fu, 0x00B2F7DAu, 0x03FFB0EBu,
    0x01813113u, 0x02CC7622u, 0x02D57A48u, 0x01983D79u, 0x03E6BC81u, 0x00ABFBB0u,
    0x02B14BE0u, 0x01FC0CD1u, 0x03828D29u, 0x00CFCA18u, 0x00D6C672u, 0x039B8143u,
    0x01E500BBu, 0x02A8478Au, 0x01D7186Fu, 0x029A5F5Eu, 0x00E4DEA6u, 0x03A99997u,
    0x03B095FDu, 0x00FDD2CCu, 0x02835334u, 0x01CE1405u, 0x011F7B3Fu, 0x02523C0Eu,
    0x002CBDF6u, 0x0361FAC7u, 0x0378F6ADu, 0x0035B19Cu, 0x024B3064u, 0x01067755u,
    0x027928B0u, 0x01346F81u, 0x034AEE79u, 0x0007A948u, 0x001EA522u, 0x0353E213u,
    0x012D63EBu, 0x026024DAu, 0x007A948Au, 0x0337D3BBu, 0x01495243u, 0x02041572u,
    0x021D1918u, 0x01505E29u, 0x032EDFD1u, 0x006398E0u, 0x031CC705u, 0x00518034u,
    0x022F01CCu, 0x016246FDu, 0x017B4A97u, 0x02360DA6u, 0x00488C5Eu, 0x0305CB6Fu,
    0x01EA522Au, 0x02A7151Bu, 0x00D994E3u, 0x0394D3D2u, 0x038DDFB8u, 0x00C09889u,
    0x02BE1971u, 0x01F35E40u, 0x028C01A5u, 0x01C14694u, 0x03BFC76Cu, 0x00F2805Du,
    0x00EB8C37u, 0x03A6CB06u, 0x01D84AFEu, 0x02950DCFu, 0x008FBD9Fu, 0x03C2FAAEu,
    0x01BC7B56u, 0x02F13C67u, 0x02E8300Du, 0x01A5773Cu, 0x03DBF6C4u, 0x0096B1F5u,
    0x03E9EE10u, 0x00A4A921u, 0x02DA28D9u, 0x01976FE8u, 0x018E6382u, 0x02C324B3u,
    0x00BDA54Bu, 0x03F0E27Au, 0x03218D40u, 0x006CCA71u, 0x02124B89u, 0x015F0CB8u,
    0x014600D2u, 0x020B47E3u, 0x0075C61Bu, 0x0338812Au, 0x0047DECFu, 0x030A99FEu,
    0x01741806u, 0x02395F37u, 0x0220535Du, 0x016D146Cu, 0x03139594u, 0x005ED2A5u,
    0x024462F5u, 0x010925C4u, 0x0377A43Cu, 0x003AE30Du, 0x0023EF67u, 0x036EA856u,
    0x011029AEu, 0x025D6E9Fu, 0x0122317Au, 0x026F764Bu, 0x0011F7B3u, 0x035CB082u,
    0x0345BCE8u, 0x0008FBD9u, 0x02767A21u, 0x013B3D10u,
};
inline uint32_t crcIslandTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
