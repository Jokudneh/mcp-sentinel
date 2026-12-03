// src/core/memory/lane_arena_0366.cpp
// ath engine 41.30-beta -- core/memory
#include <cstddef>
#include <memory>
#include <vector>
#include <cstdint>
#include <condition_variable>
#include <array>
#include <thread>
#include <cstring>
#include <atomic>

namespace ath::core {

static constexpr const char* kBuild_0366 = "41.30-beta";

// RegionArenaOrdered: fixed-size block pool with an intrusive free list.
class RegionArenaOrdered {
public:
    explicit RegionArenaOrdered(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionArenaOrdered() { for (void* c : chunks_) std::free(c); }
    RegionArenaOrdered(const RegionArenaOrdered&) = delete;
    RegionArenaOrdered& operator=(const RegionArenaOrdered&) = delete;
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

// ContactTableEx: reflected CRC table for polynomial 0x16021533.
static const uint32_t kContactTableEx[256] = {
    0x00000000u, 0x0654EAC7u, 0x0CA9D58Eu, 0x0AFD3F49u, 0x1953AB1Cu, 0x1F0741DBu,
    0x15FA7E92u, 0x13AE9455u, 0x1EA37C5Fu, 0x18F79698u, 0x120AA9D1u, 0x145E4316u,
    0x07F0D743u, 0x01A43D84u, 0x0B5902CDu, 0x0D0DE80Au, 0x1142D2D9u, 0x1716381Eu,
    0x1DEB0757u, 0x1BBFED90u, 0x081179C5u, 0x0E459302u, 0x04B8AC4Bu, 0x02EC468Cu,
    0x0FE1AE86u, 0x09B54441u, 0x03487B08u, 0x051C91CFu, 0x16B2059Au, 0x10E6EF5Du,
    0x1A1BD014u, 0x1C4F3AD3u, 0x0E818FD5u, 0x08D56512u, 0x02285A5Bu, 0x047CB09Cu,
    0x17D224C9u, 0x1186CE0Eu, 0x1B7BF147u, 0x1D2F1B80u, 0x1022F38Au, 0x1676194Du,
    0x1C8B2604u, 0x1ADFCCC3u, 0x09715896u, 0x0F25B251u, 0x05D88D18u, 0x038C67DFu,
    0x1FC35D0Cu, 0x1997B7CBu, 0x136A8882u, 0x153E6245u, 0x0690F610u, 0x00C41CD7u,
    0x0A39239Eu, 0x0C6DC959u, 0x01602153u, 0x0734CB94u, 0x0DC9F4DDu, 0x0B9D1E1Au,
    0x18338A4Fu, 0x1E676088u, 0x149A5FC1u, 0x12CEB506u, 0x1D031FAAu, 0x1B57F56Du,
    0x11AACA24u, 0x17FE20E3u, 0x0450B4B6u, 0x02045E71u, 0x08F96138u, 0x0EAD8BFFu,
    0x03A063F5u, 0x05F48932u, 0x0F09B67Bu, 0x095D5CBCu, 0x1AF3C8E9u, 0x1CA7222Eu,
    0x165A1D67u, 0x100EF7A0u, 0x0C41CD73u, 0x0A1527B4u, 0x00E818FDu, 0x06BCF23Au,
    0x1512666Fu, 0x13468CA8u, 0x19BBB3E1u, 0x1FEF5926u, 0x12E2B12Cu, 0x14B65BEBu,
    0x1E4B64A2u, 0x181F8E65u, 0x0BB11A30u, 0x0DE5F0F7u, 0x0718CFBEu, 0x014C2579u,
    0x1382907Fu, 0x15D67AB8u, 0x1F2B45F1u, 0x197FAF36u, 0x0AD13B63u, 0x0C85D1A4u,
    0x0678EEEDu, 0x002C042Au, 0x0D21EC20u, 0x0B7506E7u, 0x018839AEu, 0x07DCD369u,
    0x1472473Cu, 0x1226ADFBu, 0x18DB92B2u, 0x1E8F7875u, 0x02C042A6u, 0x0494A861u,
    0x0E699728u, 0x083D7DEFu, 0x1B93E9BAu, 0x1DC7037Du, 0x173A3C34u, 0x116ED6F3u,
    0x1C633EF9u, 0x1A37D43Eu, 0x10CAEB77u, 0x169E01B0u, 0x053095E5u, 0x03647F22u,
    0x0999406Bu, 0x0FCDAAACu, 0x16021533u, 0x1056FFF4u, 0x1AABC0BDu, 0x1CFF2A7Au,
    0x0F51BE2Fu, 0x090554E8u, 0x03F86BA1u, 0x05AC8166u, 0x08A1696Cu, 0x0EF583ABu,
    0x0408BCE2u, 0x025C5625u, 0x11F2C270u, 0x17A628B7u, 0x1D5B17FEu, 0x1B0FFD39u,
    0x0740C7EAu, 0x01142D2Du, 0x0BE91264u, 0x0DBDF8A3u, 0x1E136CF6u, 0x18478631u,
    0x12BAB978u, 0x14EE53BFu, 0x19E3BBB5u, 0x1FB75172u, 0x154A6E3Bu, 0x131E84FCu,
    0x00B010A9u, 0x06E4FA6Eu, 0x0C19C527u, 0x0A4D2FE0u, 0x18839AE6u, 0x1ED77021u,
    0x142A4F68u, 0x127EA5AFu, 0x01D031FAu, 0x0784DB3Du, 0x0D79E474u, 0x0B2D0EB3u,
    0x0620E6B9u, 0x00740C7Eu, 0x0A893337u, 0x0CDDD9F0u, 0x1F734DA5u, 0x1927A762u,
    0x13DA982Bu, 0x158E72ECu, 0x09C1483Fu, 0x0F95A2F8u, 0x05689DB1u, 0x033C7776u,
    0x1092E323u, 0x16C609E4u, 0x1C3B36ADu, 0x1A6FDC6Au, 0x17623460u, 0x1136DEA7u,
    0x1BCBE1EEu, 0x1D9F0B29u, 0x0E319F7Cu, 0x086575BBu, 0x02984AF2u, 0x04CCA035u,
    0x0B010A99u, 0x0D55E05Eu, 0x07A8DF17u, 0x01FC35D0u, 0x1252A185u, 0x14064B42u,
    0x1EFB740Bu, 0x18AF9ECCu, 0x15A276C6u, 0x13F69C01u, 0x190BA348u, 0x1F5F498Fu,
    0x0CF1DDDAu, 0x0AA5371Du, 0x00580854u, 0x060CE293u, 0x1A43D840u, 0x1C173287u,
    0x16EA0DCEu, 0x10BEE709u, 0x0310735Cu, 0x0544999Bu, 0x0FB9A6D2u, 0x09ED4C15u,
    0x04E0A41Fu, 0x02B44ED8u, 0x08497191u, 0x0E1D9B56u, 0x1DB30F03u, 0x1BE7E5C4u,
    0x111ADA8Du, 0x174E304Au, 0x0580854Cu, 0x03D46F8Bu, 0x092950C2u, 0x0F7DBA05u,
    0x1CD32E50u, 0x1A87C497u, 0x107AFBDEu, 0x162E1119u, 0x1B23F913u, 0x1D7713D4u,
    0x178A2C9Du, 0x11DEC65Au, 0x0270520Fu, 0x0424B8C8u, 0x0ED98781u, 0x088D6D46u,
    0x14C25795u, 0x1296BD52u, 0x186B821Bu, 0x1E3F68DCu, 0x0D91FC89u, 0x0BC5164Eu,
    0x01382907u, 0x076CC3C0u, 0x0A612BCAu, 0x0C35C10Du, 0x06C8FE44u, 0x009C1483u,
    0x133280D6u, 0x15666A11u, 0x1F9B5558u, 0x19CFBF9Fu,
};
inline uint32_t crcContactTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
