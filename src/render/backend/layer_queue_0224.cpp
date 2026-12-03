// src/render/backend/layer_queue_0224.cpp
// ath engine 41.30-beta -- render/backend
#include <vector>
#include <cstring>
#include <cstddef>
#include <cstdint>
#include <new>
#include <atomic>
#include <algorithm>
#include <mutex>
#include <string>
#include <thread>
#include "ath/audio/token_heap_0320.h"
#include "ath/core/bone_stream_0130.h"

namespace ath::render {

static constexpr const char* kBuild_0224 = "41.30-beta";

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMixLite(const void* data, size_t n, uint32_t seed = 0x84EC9FB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7FAECD81u; k = (k << 11) | (k >> 21); k *= 0xE661DFCFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xFAD8D9FEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7FAECD81u; t = (t << 11) | (t >> 21); t *= 0xE661DFCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistrySparse { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class TicketRegistrySparse {
public:
    HandleTicketRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistrySparse h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// SpanTable: reflected CRC table for polynomial 0x1C791B63.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x0201A481u, 0x04034902u, 0x0602ED83u, 0x08069204u, 0x0A073685u,
    0x0C05DB06u, 0x0E047F87u, 0x100D2408u, 0x120C8089u, 0x140E6D0Au, 0x160FC98Bu,
    0x180BB60Cu, 0x1A0A128Du, 0x1C08FF0Eu, 0x1E095B8Fu, 0x18E87ED7u, 0x1AE9DA56u,
    0x1CEB37D5u, 0x1EEA9354u, 0x10EEECD3u, 0x12EF4852u, 0x14EDA5D1u, 0x16EC0150u,
    0x08E55ADFu, 0x0AE4FE5Eu, 0x0CE613DDu, 0x0EE7B75Cu, 0x00E3C8DBu, 0x02E26C5Au,
    0x04E081D9u, 0x06E12558u, 0x0922CB69u, 0x0B236FE8u, 0x0D21826Bu, 0x0F2026EAu,
    0x0124596Du, 0x0325FDECu, 0x0527106Fu, 0x0726B4EEu, 0x192FEF61u, 0x1B2E4BE0u,
    0x1D2CA663u, 0x1F2D02E2u, 0x11297D65u, 0x1328D9E4u, 0x152A3467u, 0x172B90E6u,
    0x11CAB5BEu, 0x13CB113Fu, 0x15C9FCBCu, 0x17C8583Du, 0x19CC27BAu, 0x1BCD833Bu,
    0x1DCF6EB8u, 0x1FCECA39u, 0x01C791B6u, 0x03C63537u, 0x05C4D8B4u, 0x07C57C35u,
    0x09C103B2u, 0x0BC0A733u, 0x0DC24AB0u, 0x0FC3EE31u, 0x124596D2u, 0x10443253u,
    0x1646DFD0u, 0x14477B51u, 0x1A4304D6u, 0x1842A057u, 0x1E404DD4u, 0x1C41E955u,
    0x0248B2DAu, 0x0049165Bu, 0x064BFBD8u, 0x044A5F59u, 0x0A4E20DEu, 0x084F845Fu,
    0x0E4D69DCu, 0x0C4CCD5Du, 0x0AADE805u, 0x08AC4C84u, 0x0EAEA107u, 0x0CAF0586u,
    0x02AB7A01u, 0x00AADE80u, 0x06A83303u, 0x04A99782u, 0x1AA0CC0Du, 0x18A1688Cu,
    0x1EA3850Fu, 0x1CA2218Eu, 0x12A65E09u, 0x10A7FA88u, 0x16A5170Bu, 0x14A4B38Au,
    0x1B675DBBu, 0x1966F93Au, 0x1F6414B9u, 0x1D65B038u, 0x1361CFBFu, 0x11606B3Eu,
    0x176286BDu, 0x1563223Cu, 0x0B6A79B3u, 0x096BDD32u, 0x0F6930B1u, 0x0D689430u,
    0x036CEBB7u, 0x016D4F36u, 0x076FA2B5u, 0x056E0634u, 0x038F236Cu, 0x018E87EDu,
    0x078C6A6Eu, 0x058DCEEFu, 0x0B89B168u, 0x098815E9u, 0x0F8AF86Au, 0x0D8B5CEBu,
    0x13820764u, 0x1183A3E5u, 0x17814E66u, 0x1580EAE7u, 0x1B849560u, 0x198531E1u,
    0x1F87DC62u, 0x1D8678E3u, 0x1C791B63u, 0x1E78BFE2u, 0x187A5261u, 0x1A7BF6E0u,
    0x147F8967u, 0x167E2DE6u, 0x107CC065u, 0x127D64E4u, 0x0C743F6Bu, 0x0E759BEAu,
    0x08777669u, 0x0A76D2E8u, 0x0472AD6Fu, 0x067309EEu, 0x0071E46Du, 0x027040ECu,
    0x049165B4u, 0x0690C135u, 0x00922CB6u, 0x02938837u, 0x0C97F7B0u, 0x0E965331u,
    0x0894BEB2u, 0x0A951A33u, 0x149C41BCu, 0x169DE53Du, 0x109F08BEu, 0x129EAC3Fu,
    0x1C9AD3B8u, 0x1E9B7739u, 0x18999ABAu, 0x1A983E3Bu, 0x155BD00Au, 0x175A748Bu,
    0x11589908u, 0x13593D89u, 0x1D5D420Eu, 0x1F5CE68Fu, 0x195E0B0Cu, 0x1B5FAF8Du,
    0x0556F402u, 0x07575083u, 0x0155BD00u, 0x03541981u, 0x0D506606u, 0x0F51C287u,
    0x09532F04u, 0x0B528B85u, 0x0DB3AEDDu, 0x0FB20A5Cu, 0x09B0E7DFu, 0x0BB1435Eu,
    0x05B53CD9u, 0x07B49858u, 0x01B675DBu, 0x03B7D15Au, 0x1DBE8AD5u, 0x1FBF2E54u,
    0x19BDC3D7u, 0x1BBC6756u, 0x15B818D1u, 0x17B9BC50u, 0x11BB51D3u, 0x13BAF552u,
    0x0E3C8DB1u, 0x0C3D2930u, 0x0A3FC4B3u, 0x083E6032u, 0x063A1FB5u, 0x043BBB34u,
    0x023956B7u, 0x0038F236u, 0x1E31A9B9u, 0x1C300D38u, 0x1A32E0BBu, 0x1833443Au,
    0x16373BBDu, 0x14369F3Cu, 0x123472BFu, 0x1035D63Eu, 0x16D4F366u, 0x14D557E7u,
    0x12D7BA64u, 0x10D61EE5u, 0x1ED26162u, 0x1CD3C5E3u, 0x1AD12860u, 0x18D08CE1u,
    0x06D9D76Eu, 0x04D873EFu, 0x02DA9E6Cu, 0x00DB3AEDu, 0x0EDF456Au, 0x0CDEE1EBu,
    0x0ADC0C68u, 0x08DDA8E9u, 0x071E46D8u, 0x051FE259u, 0x031D0FDAu, 0x011CAB5Bu,
    0x0F18D4DCu, 0x0D19705Du, 0x0B1B9DDEu, 0x091A395Fu, 0x171362D0u, 0x1512C651u,
    0x13102BD2u, 0x11118F53u, 0x1F15F0D4u, 0x1D145455u, 0x1B16B9D6u, 0x19171D57u,
    0x1FF6380Fu, 0x1DF79C8Eu, 0x1BF5710Du, 0x19F4D58Cu, 0x17F0AA0Bu, 0x15F10E8Au,
    0x13F3E309u, 0x11F24788u, 0x0FFB1C07u, 0x0DFAB886u, 0x0BF85505u, 0x09F9F184u,
    0x07FD8E03u, 0x05FC2A82u, 0x03FEC701u, 0x01FF6380u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
