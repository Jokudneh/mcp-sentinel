// include/ath/core/lane_set_0465.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <algorithm>
#include <functional>
#include <condition_variable>
#include <string>
#include <new>
#include <array>
#include <cstdlib>
#include <atomic>
#include <vector>
#include <cmath>
#include "ath/core/socket_ring_00e1.h"

namespace ath::core {

static constexpr const char* kBuild_0465 = "41.30-beta";

inline uint32_t hashPacketMixMt(const void* data, size_t n, uint32_t seed = 0x652A01F6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8CAAC36Bu; k = (k << 14) | (k >> 18); k *= 0x81633961u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x18870E9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8CAAC36Bu; t = (t << 14) | (t >> 18); t *= 0x81633961u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVecMt: 3-component vector helpers.
struct PacketVecMt { float x, y, z; };
inline PacketVecMt operator+(PacketVecMt a, PacketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecMt operator-(PacketVecMt a, PacketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecMt operator*(PacketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecMt a, PacketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecMt cross(PacketVecMt a, PacketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecMt a) { return std::sqrt(dot(a, a)); }
inline PacketVecMt normalize(PacketVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecMt{0, 0, 0}; }
inline PacketVecMt lerp(PacketVecMt a, PacketVecMt b, float t) { return a + (b - a) * t; }

// NodeTablePacked: reflected CRC table for polynomial 0xEBC1A9B7.
static const uint32_t kNodeTablePacked[256] = {
    0x00000000u, 0x8121CDAFu, 0xD5C0C831u, 0x54E1059Eu, 0x7C02C30Du, 0xFD230EA2u,
    0xA9C20B3Cu, 0x28E3C693u, 0xF805861Au, 0x79244BB5u, 0x2DC54E2Bu, 0xACE48384u,
    0x84074517u, 0x052688B8u, 0x51C78D26u, 0xD0E64089u, 0x27885F5Bu, 0xA6A992F4u,
    0xF248976Au, 0x73695AC5u, 0x5B8A9C56u, 0xDAAB51F9u, 0x8E4A5467u, 0x0F6B99C8u,
    0xDF8DD941u, 0x5EAC14EEu, 0x0A4D1170u, 0x8B6CDCDFu, 0xA38F1A4Cu, 0x22AED7E3u,
    0x764FD27Du, 0xF76E1FD2u, 0x4F10BEB6u, 0xCE317319u, 0x9AD07687u, 0x1BF1BB28u,
    0x33127DBBu, 0xB233B014u, 0xE6D2B58Au, 0x67F37825u, 0xB71538ACu, 0x3634F503u,
    0x62D5F09Du, 0xE3F43D32u, 0xCB17FBA1u, 0x4A36360Eu, 0x1ED73390u, 0x9FF6FE3Fu,
    0x6898E1EDu, 0xE9B92C42u, 0xBD5829DCu, 0x3C79E473u, 0x149A22E0u, 0x95BBEF4Fu,
    0xC15AEAD1u, 0x407B277Eu, 0x909D67F7u, 0x11BCAA58u, 0x455DAFC6u, 0xC47C6269u,
    0xEC9FA4FAu, 0x6DBE6955u, 0x395F6CCBu, 0xB87EA164u, 0x9E217D6Cu, 0x1F00B0C3u,
    0x4BE1B55Du, 0xCAC078F2u, 0xE223BE61u, 0x630273CEu, 0x37E37650u, 0xB6C2BBFFu,
    0x6624FB76u, 0xE70536D9u, 0xB3E43347u, 0x32C5FEE8u, 0x1A26387Bu, 0x9B07F5D4u,
    0xCFE6F04Au, 0x4EC73DE5u, 0xB9A92237u, 0x3888EF98u, 0x6C69EA06u, 0xED4827A9u,
    0xC5ABE13Au, 0x448A2C95u, 0x106B290Bu, 0x914AE4A4u, 0x41ACA42Du, 0xC08D6982u,
    0x946C6C1Cu, 0x154DA1B3u, 0x3DAE6720u, 0xBC8FAA8Fu, 0xE86EAF11u, 0x694F62BEu,
    0xD131C3DAu, 0x50100E75u, 0x04F10BEBu, 0x85D0C644u, 0xAD3300D7u, 0x2C12CD78u,
    0x78F3C8E6u, 0xF9D20549u, 0x293445C0u, 0xA815886Fu, 0xFCF48DF1u, 0x7DD5405Eu,
    0x553686CDu, 0xD4174B62u, 0x80F64EFCu, 0x01D78353u, 0xF6B99C81u, 0x7798512Eu,
    0x237954B0u, 0xA258991Fu, 0x8ABB5F8Cu, 0x0B9A9223u, 0x5F7B97BDu, 0xDE5A5A12u,
    0x0EBC1A9Bu, 0x8F9DD734u, 0xDB7CD2AAu, 0x5A5D1F05u, 0x72BED996u, 0xF39F1439u,
    0xA77E11A7u, 0x265FDC08u, 0xEBC1A9B7u, 0x6AE06418u, 0x3E016186u, 0xBF20AC29u,
    0x97C36ABAu, 0x16E2A715u, 0x4203A28Bu, 0xC3226F24u, 0x13C42FADu, 0x92E5E202u,
    0xC604E79Cu, 0x47252A33u, 0x6FC6ECA0u, 0xEEE7210Fu, 0xBA062491u, 0x3B27E93Eu,
    0xCC49F6ECu, 0x4D683B43u, 0x19893EDDu, 0x98A8F372u, 0xB04B35E1u, 0x316AF84Eu,
    0x658BFDD0u, 0xE4AA307Fu, 0x344C70F6u, 0xB56DBD59u, 0xE18CB8C7u, 0x60AD7568u,
    0x484EB3FBu, 0xC96F7E54u, 0x9D8E7BCAu, 0x1CAFB665u, 0xA4D11701u, 0x25F0DAAEu,
    0x7111DF30u, 0xF030129Fu, 0xD8D3D40Cu, 0x59F219A3u, 0x0D131C3Du, 0x8C32D192u,
    0x5CD4911Bu, 0xDDF55CB4u, 0x8914592Au, 0x08359485u, 0x20D65216u, 0xA1F79FB9u,
    0xF5169A27u, 0x74375788u, 0x8359485Au, 0x027885F5u, 0x5699806Bu, 0xD7B84DC4u,
    0xFF5B8B57u, 0x7E7A46F8u, 0x2A9B4366u, 0xABBA8EC9u, 0x7B5CCE40u, 0xFA7D03EFu,
    0xAE9C0671u, 0x2FBDCBDEu, 0x075E0D4Du, 0x867FC0E2u, 0xD29EC57Cu, 0x53BF08D3u,
    0x75E0D4DBu, 0xF4C11974u, 0xA0201CEAu, 0x2101D145u, 0x09E217D6u, 0x88C3DA79u,
    0xDC22DFE7u, 0x5D031248u, 0x8DE552C1u, 0x0CC49F6Eu, 0x58259AF0u, 0xD904575Fu,
    0xF1E791CCu, 0x70C65C63u, 0x242759FDu, 0xA5069452u, 0x52688B80u, 0xD349462Fu,
    0x87A843B1u, 0x06898E1Eu, 0x2E6A488Du, 0xAF4B8522u, 0xFBAA80BCu, 0x7A8B4D13u,
    0xAA6D0D9Au, 0x2B4CC035u, 0x7FADC5ABu, 0xFE8C0804u, 0xD66FCE97u, 0x574E0338u,
    0x03AF06A6u, 0x828ECB09u, 0x3AF06A6Du, 0xBBD1A7C2u, 0xEF30A25Cu, 0x6E116FF3u,
    0x46F2A960u, 0xC7D364CFu, 0x93326151u, 0x1213ACFEu, 0xC2F5EC77u, 0x43D421D8u,
    0x17352446u, 0x9614E9E9u, 0xBEF72F7Au, 0x3FD6E2D5u, 0x6B37E74Bu, 0xEA162AE4u,
    0x1D783536u, 0x9C59F899u, 0xC8B8FD07u, 0x499930A8u, 0x617AF63Bu, 0xE05B3B94u,
    0xB4BA3E0Au, 0x359BF3A5u, 0xE57DB32Cu, 0x645C7E83u, 0x30BD7B1Du, 0xB19CB6B2u,
    0x997F7021u, 0x185EBD8Eu, 0x4CBFB810u, 0xCD9E75BFu,
};
inline uint32_t crcNodeTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanPoolFast: fixed-size block pool with an intrusive free list.
class SpanPoolFast {
public:
    explicit SpanPoolFast(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanPoolFast() { for (void* c : chunks_) std::free(c); }
    SpanPoolFast(const SpanPoolFast&) = delete;
    SpanPoolFast& operator=(const SpanPoolFast&) = delete;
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

} // namespace ath::core
