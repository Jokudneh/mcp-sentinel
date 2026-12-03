// include/ath/core/entry_queue_0404.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cmath>
#include <memory>
#include <string>
#include <thread>
#include <cstdlib>
#include <cstdint>
#include <functional>
#include "ath/render/bone_codec_0a89.h"
#include "ath/core/packet_reader_0ca2.h"

namespace ath::core {

static constexpr const char* kBuild_0404 = "41.30-beta";

// RegionRegistryStable: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class RegionRegistryStable {
public:
    explicit RegionRegistryStable(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1741426154760205657ull) >> 37) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// SlotSampler: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SlotSampler {
public:
    explicit SlotSampler(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1841121086641632701ull) >> 27) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// ReplicaArenaLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ReplicaArenaLinear {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochTable: reflected CRC table for polynomial 0x9FDA3313.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x715DACB4u, 0xE2BB5968u, 0x93E6F5DCu, 0xFAC2D4F7u, 0x8B9F7843u,
    0x18798D9Fu, 0x6924212Bu, 0xCA31CFC9u, 0xBB6C637Du, 0x288A96A1u, 0x59D73A15u,
    0x30F31B3Eu, 0x41AEB78Au, 0xD2484256u, 0xA315EEE2u, 0xABD7F9B5u, 0xDA8A5501u,
    0x496CA0DDu, 0x38310C69u, 0x51152D42u, 0x204881F6u, 0xB3AE742Au, 0xC2F3D89Eu,
    0x61E6367Cu, 0x10BB9AC8u, 0x835D6F14u, 0xF200C3A0u, 0x9B24E28Bu, 0xEA794E3Fu,
    0x799FBBE3u, 0x08C21757u, 0x681B954Du, 0x194639F9u, 0x8AA0CC25u, 0xFBFD6091u,
    0x92D941BAu, 0xE384ED0Eu, 0x706218D2u, 0x013FB466u, 0xA22A5A84u, 0xD377F630u,
    0x409103ECu, 0x31CCAF58u, 0x58E88E73u, 0x29B522C7u, 0xBA53D71Bu, 0xCB0E7BAFu,
    0xC3CC6CF8u, 0xB291C04Cu, 0x21773590u, 0x502A9924u, 0x390EB80Fu, 0x485314BBu,
    0xDBB5E167u, 0xAAE84DD3u, 0x09FDA331u, 0x78A00F85u, 0xEB46FA59u, 0x9A1B56EDu,
    0xF33F77C6u, 0x8262DB72u, 0x11842EAEu, 0x60D9821Au, 0xD0372A9Au, 0xA16A862Eu,
    0x328C73F2u, 0x43D1DF46u, 0x2AF5FE6Du, 0x5BA852D9u, 0xC84EA705u, 0xB9130BB1u,
    0x1A06E553u, 0x6B5B49E7u, 0xF8BDBC3Bu, 0x89E0108Fu, 0xE0C431A4u, 0x91999D10u,
    0x027F68CCu, 0x7322C478u, 0x7BE0D32Fu, 0x0ABD7F9Bu, 0x995B8A47u, 0xE80626F3u,
    0x812207D8u, 0xF07FAB6Cu, 0x63995EB0u, 0x12C4F204u, 0xB1D11CE6u, 0xC08CB052u,
    0x536A458Eu, 0x2237E93Au, 0x4B13C811u, 0x3A4E64A5u, 0xA9A89179u, 0xD8F53DCDu,
    0xB82CBFD7u, 0xC9711363u, 0x5A97E6BFu, 0x2BCA4A0Bu, 0x42EE6B20u, 0x33B3C794u,
    0xA0553248u, 0xD1089EFCu, 0x721D701Eu, 0x0340DCAAu, 0x90A62976u, 0xE1FB85C2u,
    0x88DFA4E9u, 0xF982085Du, 0x6A64FD81u, 0x1B395135u, 0x13FB4662u, 0x62A6EAD6u,
    0xF1401F0Au, 0x801DB3BEu, 0xE9399295u, 0x98643E21u, 0x0B82CBFDu, 0x7ADF6749u,
    0xD9CA89ABu, 0xA897251Fu, 0x3B71D0C3u, 0x4A2C7C77u, 0x23085D5Cu, 0x5255F1E8u,
    0xC1B30434u, 0xB0EEA880u, 0x9FDA3313u, 0xEE879FA7u, 0x7D616A7Bu, 0x0C3CC6CFu,
    0x6518E7E4u, 0x14454B50u, 0x87A3BE8Cu, 0xF6FE1238u, 0x55EBFCDAu, 0x24B6506Eu,
    0xB750A5B2u, 0xC60D0906u, 0xAF29282Du, 0xDE748499u, 0x4D927145u, 0x3CCFDDF1u,
    0x340DCAA6u, 0x45506612u, 0xD6B693CEu, 0xA7EB3F7Au, 0xCECF1E51u, 0xBF92B2E5u,
    0x2C744739u, 0x5D29EB8Du, 0xFE3C056Fu, 0x8F61A9DBu, 0x1C875C07u, 0x6DDAF0B3u,
    0x04FED198u, 0x75A37D2Cu, 0xE64588F0u, 0x97182444u, 0xF7C1A65Eu, 0x869C0AEAu,
    0x157AFF36u, 0x64275382u, 0x0D0372A9u, 0x7C5EDE1Du, 0xEFB82BC1u, 0x9EE58775u,
    0x3DF06997u, 0x4CADC523u, 0xDF4B30FFu, 0xAE169C4Bu, 0xC732BD60u, 0xB66F11D4u,
    0x2589E408u, 0x54D448BCu, 0x5C165FEBu, 0x2D4BF35Fu, 0xBEAD0683u, 0xCFF0AA37u,
    0xA6D48B1Cu, 0xD78927A8u, 0x446FD274u, 0x35327EC0u, 0x96279022u, 0xE77A3C96u,
    0x749CC94Au, 0x05C165FEu, 0x6CE544D5u, 0x1DB8E861u, 0x8E5E1DBDu, 0xFF03B109u,
    0x4FED1989u, 0x3EB0B53Du, 0xAD5640E1u, 0xDC0BEC55u, 0xB52FCD7Eu, 0xC47261CAu,
    0x57949416u, 0x26C938A2u, 0x85DCD640u, 0xF4817AF4u, 0x67678F28u, 0x163A239Cu,
    0x7F1E02B7u, 0x0E43AE03u, 0x9DA55BDFu, 0xECF8F76Bu, 0xE43AE03Cu, 0x95674C88u,
    0x0681B954u, 0x77DC15E0u, 0x1EF834CBu, 0x6FA5987Fu, 0xFC436DA3u, 0x8D1EC117u,
    0x2E0B2FF5u, 0x5F568341u, 0xCCB0769Du, 0xBDEDDA29u, 0xD4C9FB02u, 0xA59457B6u,
    0x3672A26Au, 0x472F0EDEu, 0x27F68CC4u, 0x56AB2070u, 0xC54DD5ACu, 0xB4107918u,
    0xDD345833u, 0xAC69F487u, 0x3F8F015Bu, 0x4ED2ADEFu, 0xEDC7430Du, 0x9C9AEFB9u,
    0x0F7C1A65u, 0x7E21B6D1u, 0x170597FAu, 0x66583B4Eu, 0xF5BECE92u, 0x84E36226u,
    0x8C217571u, 0xFD7CD9C5u, 0x6E9A2C19u, 0x1FC780ADu, 0x76E3A186u, 0x07BE0D32u,
    0x9458F8EEu, 0xE505545Au, 0x4610BAB8u, 0x374D160Cu, 0xA4ABE3D0u, 0xD5F64F64u,
    0xBCD26E4Fu, 0xCD8FC2FBu, 0x5E693727u, 0x2F349B93u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandHeap: bump allocator, reset per frame; never frees individual allocations.
class IslandHeap {
public:
    explicit IslandHeap(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~IslandHeap() { std::free(base_); }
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

inline uint32_t hashBatchMixLocal(const void* data, size_t n, uint32_t seed = 0x3FAEC767u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF41D718Bu; k = (k << 12) | (k >> 20); k *= 0xED9DCB83u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF84F713Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF41D718Bu; t = (t << 12) | (t >> 20); t *= 0xED9DCB83u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerHeap: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class LayerHeap {
public:
    explicit LayerHeap(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5651091547028120841ull) >> 23) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// NodeCodec: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class NodeCodec {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTableOrdered: reflected CRC table for polynomial 0xB6434801.
static const uint32_t kAnchorTableOrdered[256] = {
    0x00000000u, 0xDB59F271u, 0xDA3574E1u, 0x016C8690u, 0xD8EC79C1u, 0x03B58BB0u,
    0x02D90D20u, 0xD980FF51u, 0xDD5E6381u, 0x060791F0u, 0x076B1760u, 0xDC32E511u,
    0x05B21A40u, 0xDEEBE831u, 0xDF876EA1u, 0x04DE9CD0u, 0xD63A5701u, 0x0D63A570u,
    0x0C0F23E0u, 0xD756D191u, 0x0ED62EC0u, 0xD58FDCB1u, 0xD4E35A21u, 0x0FBAA850u,
    0x0B643480u, 0xD03DC6F1u, 0xD1514061u, 0x0A08B210u, 0xD3884D41u, 0x08D1BF30u,
    0x09BD39A0u, 0xD2E4CBD1u, 0xC0F23E01u, 0x1BABCC70u, 0x1AC74AE0u, 0xC19EB891u,
    0x181E47C0u, 0xC347B5B1u, 0xC22B3321u, 0x1972C150u, 0x1DAC5D80u, 0xC6F5AFF1u,
    0xC7992961u, 0x1CC0DB10u, 0xC5402441u, 0x1E19D630u, 0x1F7550A0u, 0xC42CA2D1u,
    0x16C86900u, 0xCD919B71u, 0xCCFD1DE1u, 0x17A4EF90u, 0xCE2410C1u, 0x157DE2B0u,
    0x14116420u, 0xCF489651u, 0xCB960A81u, 0x10CFF8F0u, 0x11A37E60u, 0xCAFA8C11u,
    0x137A7340u, 0xC8238131u, 0xC94F07A1u, 0x1216F5D0u, 0xED62EC01u, 0x363B1E70u,
    0x375798E0u, 0xEC0E6A91u, 0x358E95C0u, 0xEED767B1u, 0xEFBBE121u, 0x34E21350u,
    0x303C8F80u, 0xEB657DF1u, 0xEA09FB61u, 0x31500910u, 0xE8D0F641u, 0x33890430u,
    0x32E582A0u, 0xE9BC70D1u, 0x3B58BB00u, 0xE0014971u, 0xE16DCFE1u, 0x3A343D90u,
    0xE3B4C2C1u, 0x38ED30B0u, 0x3981B620u, 0xE2D84451u, 0xE606D881u, 0x3D5F2AF0u,
    0x3C33AC60u, 0xE76A5E11u, 0x3EEAA140u, 0xE5B35331u, 0xE4DFD5A1u, 0x3F8627D0u,
    0x2D90D200u, 0xF6C92071u, 0xF7A5A6E1u, 0x2CFC5490u, 0xF57CABC1u, 0x2E2559B0u,
    0x2F49DF20u, 0xF4102D51u, 0xF0CEB181u, 0x2B9743F0u, 0x2AFBC560u, 0xF1A23711u,
    0x2822C840u, 0xF37B3A31u, 0xF217BCA1u, 0x294E4ED0u, 0xFBAA8501u, 0x20F37770u,
    0x219FF1E0u, 0xFAC60391u, 0x2346FCC0u, 0xF81F0EB1u, 0xF9738821u, 0x222A7A50u,
    0x26F4E680u, 0xFDAD14F1u, 0xFCC19261u, 0x27986010u, 0xFE189F41u, 0x25416D30u,
    0x242DEBA0u, 0xFF7419D1u, 0xB6434801u, 0x6D1ABA70u, 0x6C763CE0u, 0xB72FCE91u,
    0x6EAF31C0u, 0xB5F6C3B1u, 0xB49A4521u, 0x6FC3B750u, 0x6B1D2B80u, 0xB044D9F1u,
    0xB1285F61u, 0x6A71AD10u, 0xB3F15241u, 0x68A8A030u, 0x69C426A0u, 0xB29DD4D1u,
    0x60791F00u, 0xBB20ED71u, 0xBA4C6BE1u, 0x61159990u, 0xB89566C1u, 0x63CC94B0u,
    0x62A01220u, 0xB9F9E051u, 0xBD277C81u, 0x667E8EF0u, 0x67120860u, 0xBC4BFA11u,
    0x65CB0540u, 0xBE92F731u, 0xBFFE71A1u, 0x64A783D0u, 0x76B17600u, 0xADE88471u,
    0xAC8402E1u, 0x77DDF090u, 0xAE5D0FC1u, 0x7504FDB0u, 0x74687B20u, 0xAF318951u,
    0xABEF1581u, 0x70B6E7F0u, 0x71DA6160u, 0xAA839311u, 0x73036C40u, 0xA85A9E31u,
    0xA93618A1u, 0x726FEAD0u, 0xA08B2101u, 0x7BD2D370u, 0x7ABE55E0u, 0xA1E7A791u,
    0x786758C0u, 0xA33EAAB1u, 0xA2522C21u, 0x790BDE50u, 0x7DD54280u, 0xA68CB0F1u,
    0xA7E03661u, 0x7CB9C410u, 0xA5393B41u, 0x7E60C930u, 0x7F0C4FA0u, 0xA455BDD1u,
    0x5B21A400u, 0x80785671u, 0x8114D0E1u, 0x5A4D2290u, 0x83CDDDC1u, 0x58942FB0u,
    0x59F8A920u, 0x82A15B51u, 0x867FC781u, 0x5D2635F0u, 0x5C4AB360u, 0x87134111u,
    0x5E93BE40u, 0x85CA4C31u, 0x84A6CAA1u, 0x5FFF38D0u, 0x8D1BF301u, 0x56420170u,
    0x572E87E0u, 0x8C777591u, 0x55F78AC0u, 0x8EAE78B1u, 0x8FC2FE21u, 0x549B0C50u,
    0x50459080u, 0x8B1C62F1u, 0x8A70E461u, 0x51291610u, 0x88A9E941u, 0x53F01B30u,
    0x529C9DA0u, 0x89C56FD1u, 0x9BD39A01u, 0x408A6870u, 0x41E6EEE0u, 0x9ABF1C91u,
    0x433FE3C0u, 0x986611B1u, 0x990A9721u, 0x42536550u, 0x468DF980u, 0x9DD40BF1u,
    0x9CB88D61u, 0x47E17F10u, 0x9E618041u, 0x45387230u, 0x4454F4A0u, 0x9F0D06D1u,
    0x4DE9CD00u, 0x96B03F71u, 0x97DCB9E1u, 0x4C854B90u, 0x9505B4C1u, 0x4E5C46B0u,
    0x4F30C020u, 0x94693251u, 0x90B7AE81u, 0x4BEE5CF0u, 0x4A82DA60u, 0x91DB2811u,
    0x485BD740u, 0x93022531u, 0x926EA3A1u, 0x493751D0u,
};
inline uint32_t crcAnchorTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
