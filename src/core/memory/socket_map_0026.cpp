// src/core/memory/socket_map_0026.cpp
// ath engine 41.30-beta -- core/memory
#include <cstring>
#include <cstdlib>
#include <cstddef>
#include <utility>
#include <condition_variable>
#include <vector>
#include <memory>
#include <thread>
#include <cmath>
#include "ath/render/layer_table_0259.h"
#include "ath/ui/anchor_queue_0019.h"
#include "ath/core/socket_map_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_0026 = "41.30-beta";

// PixelTableOrdered: reflected CRC table for polynomial 0x7FE94977.
static const uint32_t kPixelTableOrdered[256] = {
    0x00000000u, 0x3109FA22u, 0x6213F444u, 0x531A0E66u, 0x3BF57A67u, 0x0AFC8045u,
    0x59E68E23u, 0x68EF7401u, 0x77EAF4CEu, 0x46E30EECu, 0x15F9008Au, 0x24F0FAA8u,
    0x4C1F8EA9u, 0x7D16748Bu, 0x2E0C7AEDu, 0x1F0580CFu, 0x10077B73u, 0x210E8151u,
    0x72148F37u, 0x431D7515u, 0x2BF20114u, 0x1AFBFB36u, 0x49E1F550u, 0x78E80F72u,
    0x67ED8FBDu, 0x56E4759Fu, 0x05FE7BF9u, 0x34F781DBu, 0x5C18F5DAu, 0x6D110FF8u,
    0x3E0B019Eu, 0x0F02FBBCu, 0x200EF6E6u, 0x11070CC4u, 0x421D02A2u, 0x7314F880u,
    0x1BFB8C81u, 0x2AF276A3u, 0x79E878C5u, 0x48E182E7u, 0x57E40228u, 0x66EDF80Au,
    0x35F7F66Cu, 0x04FE0C4Eu, 0x6C11784Fu, 0x5D18826Du, 0x0E028C0Bu, 0x3F0B7629u,
    0x30098D95u, 0x010077B7u, 0x521A79D1u, 0x631383F3u, 0x0BFCF7F2u, 0x3AF50DD0u,
    0x69EF03B6u, 0x58E6F994u, 0x47E3795Bu, 0x76EA8379u, 0x25F08D1Fu, 0x14F9773Du,
    0x7C16033Cu, 0x4D1FF91Eu, 0x1E05F778u, 0x2F0C0D5Au, 0x401DEDCCu, 0x711417EEu,
    0x220E1988u, 0x1307E3AAu, 0x7BE897ABu, 0x4AE16D89u, 0x19FB63EFu, 0x28F299CDu,
    0x37F71902u, 0x06FEE320u, 0x55E4ED46u, 0x64ED1764u, 0x0C026365u, 0x3D0B9947u,
    0x6E119721u, 0x5F186D03u, 0x501A96BFu, 0x61136C9Du, 0x320962FBu, 0x030098D9u,
    0x6BEFECD8u, 0x5AE616FAu, 0x09FC189Cu, 0x38F5E2BEu, 0x27F06271u, 0x16F99853u,
    0x45E39635u, 0x74EA6C17u, 0x1C051816u, 0x2D0CE234u, 0x7E16EC52u, 0x4F1F1670u,
    0x60131B2Au, 0x511AE108u, 0x0200EF6Eu, 0x3309154Cu, 0x5BE6614Du, 0x6AEF9B6Fu,
    0x39F59509u, 0x08FC6F2Bu, 0x17F9EFE4u, 0x26F015C6u, 0x75EA1BA0u, 0x44E3E182u,
    0x2C0C9583u, 0x1D056FA1u, 0x4E1F61C7u, 0x7F169BE5u, 0x70146059u, 0x411D9A7Bu,
    0x1207941Du, 0x230E6E3Fu, 0x4BE11A3Eu, 0x7AE8E01Cu, 0x29F2EE7Au, 0x18FB1458u,
    0x07FE9497u, 0x36F76EB5u, 0x65ED60D3u, 0x54E49AF1u, 0x3C0BEEF0u, 0x0D0214D2u,
    0x5E181AB4u, 0x6F11E096u, 0x7FE94977u, 0x4EE0B355u, 0x1DFABD33u, 0x2CF34711u,
    0x441C3310u, 0x7515C932u, 0x260FC754u, 0x17063D76u, 0x0803BDB9u, 0x390A479Bu,
    0x6A1049FDu, 0x5B19B3DFu, 0x33F6C7DEu, 0x02FF3DFCu, 0x51E5339Au, 0x60ECC9B8u,
    0x6FEE3204u, 0x5EE7C826u, 0x0DFDC640u, 0x3CF43C62u, 0x541B4863u, 0x6512B241u,
    0x3608BC27u, 0x07014605u, 0x1804C6CAu, 0x290D3CE8u, 0x7A17328Eu, 0x4B1EC8ACu,
    0x23F1BCADu, 0x12F8468Fu, 0x41E248E9u, 0x70EBB2CBu, 0x5FE7BF91u, 0x6EEE45B3u,
    0x3DF44BD5u, 0x0CFDB1F7u, 0x6412C5F6u, 0x551B3FD4u, 0x060131B2u, 0x3708CB90u,
    0x280D4B5Fu, 0x1904B17Du, 0x4A1EBF1Bu, 0x7B174539u, 0x13F83138u, 0x22F1CB1Au,
    0x71EBC57Cu, 0x40E23F5Eu, 0x4FE0C4E2u, 0x7EE93EC0u, 0x2DF330A6u, 0x1CFACA84u,
    0x7415BE85u, 0x451C44A7u, 0x16064AC1u, 0x270FB0E3u, 0x380A302Cu, 0x0903CA0Eu,
    0x5A19C468u, 0x6B103E4Au, 0x03FF4A4Bu, 0x32F6B069u, 0x61ECBE0Fu, 0x50E5442Du,
    0x3FF4A4BBu, 0x0EFD5E99u, 0x5DE750FFu, 0x6CEEAADDu, 0x0401DEDCu, 0x350824FEu,
    0x66122A98u, 0x571BD0BAu, 0x481E5075u, 0x7917AA57u, 0x2A0DA431u, 0x1B045E13u,
    0x73EB2A12u, 0x42E2D030u, 0x11F8DE56u, 0x20F12474u, 0x2FF3DFC8u, 0x1EFA25EAu,
    0x4DE02B8Cu, 0x7CE9D1AEu, 0x1406A5AFu, 0x250F5F8Du, 0x761551EBu, 0x471CABC9u,
    0x58192B06u, 0x6910D124u, 0x3A0ADF42u, 0x0B032560u, 0x63EC5161u, 0x52E5AB43u,
    0x01FFA525u, 0x30F65F07u, 0x1FFA525Du, 0x2EF3A87Fu, 0x7DE9A619u, 0x4CE05C3Bu,
    0x240F283Au, 0x1506D218u, 0x461CDC7Eu, 0x7715265Cu, 0x6810A693u, 0x59195CB1u,
    0x0A0352D7u, 0x3B0AA8F5u, 0x53E5DCF4u, 0x62EC26D6u, 0x31F628B0u, 0x00FFD292u,
    0x0FFD292Eu, 0x3EF4D30Cu, 0x6DEEDD6Au, 0x5CE72748u, 0x34085349u, 0x0501A96Bu,
    0x561BA70Du, 0x67125D2Fu, 0x7817DDE0u, 0x491E27C2u, 0x1A0429A4u, 0x2B0DD386u,
    0x43E2A787u, 0x72EB5DA5u, 0x21F153C3u, 0x10F8A9E1u,
};
inline uint32_t crcPixelTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleMixer: fixed-size block pool with an intrusive free list.
class HandleMixer {
public:
    explicit HandleMixer(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleMixer() { for (void* c : chunks_) std::free(c); }
    HandleMixer(const HandleMixer&) = delete;
    HandleMixer& operator=(const HandleMixer&) = delete;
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

// ChunkRingShared: bump allocator, reset per frame; never frees individual allocations.
class ChunkRingShared {
public:
    explicit ChunkRingShared(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkRingShared() { std::free(base_); }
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

} // namespace ath::core
