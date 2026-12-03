// include/ath/core/ticket_scheduler_059f.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <array>
#include <mutex>
#include <cmath>
#include <new>
#include <memory>
#include <atomic>
#include <utility>
#include <functional>
#include <cstddef>
#include <thread>

namespace ath::core {

static constexpr const char* kBuild_059f = "41.30-beta";

// ReplicaStoreShared: vector with 32 inline slots before it touches the heap.
template <typename T>
class ReplicaStoreShared {
public:
    ReplicaStoreShared() : data_(inline_()), size_(0), cap_(32) {}
    ~ReplicaStoreShared() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[32 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// EntryTable: reflected CRC table for polynomial 0x2E45C1A9.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x3185BF85u, 0x3F80FC59u, 0x0E0543DCu, 0x238A7BE1u, 0x120FC464u,
    0x1C0A87B8u, 0x2D8F383Du, 0x1B9F7491u, 0x2A1ACB14u, 0x241F88C8u, 0x159A374Du,
    0x38150F70u, 0x0990B0F5u, 0x0795F329u, 0x36104CACu, 0x373EE922u, 0x06BB56A7u,
    0x08BE157Bu, 0x393BAAFEu, 0x14B492C3u, 0x25312D46u, 0x2B346E9Au, 0x1AB1D11Fu,
    0x2CA19DB3u, 0x1D242236u, 0x132161EAu, 0x22A4DE6Fu, 0x0F2BE652u, 0x3EAE59D7u,
    0x30AB1A0Bu, 0x012EA58Eu, 0x32F65117u, 0x0373EE92u, 0x0D76AD4Eu, 0x3CF312CBu,
    0x117C2AF6u, 0x20F99573u, 0x2EFCD6AFu, 0x1F79692Au, 0x29692586u, 0x18EC9A03u,
    0x16E9D9DFu, 0x276C665Au, 0x0AE35E67u, 0x3B66E1E2u, 0x3563A23Eu, 0x04E61DBBu,
    0x05C8B835u, 0x344D07B0u, 0x3A48446Cu, 0x0BCDFBE9u, 0x2642C3D4u, 0x17C77C51u,
    0x19C23F8Du, 0x28478008u, 0x1E57CCA4u, 0x2FD27321u, 0x21D730FDu, 0x10528F78u,
    0x3DDDB745u, 0x0C5808C0u, 0x025D4B1Cu, 0x33D8F499u, 0x3967217Du, 0x08E29EF8u,
    0x06E7DD24u, 0x376262A1u, 0x1AED5A9Cu, 0x2B68E519u, 0x256DA6C5u, 0x14E81940u,
    0x22F855ECu, 0x137DEA69u, 0x1D78A9B5u, 0x2CFD1630u, 0x01722E0Du, 0x30F79188u,
    0x3EF2D254u, 0x0F776DD1u, 0x0E59C85Fu, 0x3FDC77DAu, 0x31D93406u, 0x005C8B83u,
    0x2DD3B3BEu, 0x1C560C3Bu, 0x12534FE7u, 0x23D6F062u, 0x15C6BCCEu, 0x2443034Bu,
    0x2A464097u, 0x1BC3FF12u, 0x364CC72Fu, 0x07C978AAu, 0x09CC3B76u, 0x384984F3u,
    0x0B91706Au, 0x3A14CFEFu, 0x34118C33u, 0x059433B6u, 0x281B0B8Bu, 0x199EB40Eu,
    0x179BF7D2u, 0x261E4857u, 0x100E04FBu, 0x218BBB7Eu, 0x2F8EF8A2u, 0x1E0B4727u,
    0x33847F1Au, 0x0201C09Fu, 0x0C048343u, 0x3D813CC6u, 0x3CAF9948u, 0x0D2A26CDu,
    0x032F6511u, 0x32AADA94u, 0x1F25E2A9u, 0x2EA05D2Cu, 0x20A51EF0u, 0x1120A175u,
    0x2730EDD9u, 0x16B5525Cu, 0x18B01180u, 0x2935AE05u, 0x04BA9638u, 0x353F29BDu,
    0x3B3A6A61u, 0x0ABFD5E4u, 0x2E45C1A9u, 0x1FC07E2Cu, 0x11C53DF0u, 0x20408275u,
    0x0DCFBA48u, 0x3C4A05CDu, 0x324F4611u, 0x03CAF994u, 0x35DAB538u, 0x045F0ABDu,
    0x0A5A4961u, 0x3BDFF6E4u, 0x1650CED9u, 0x27D5715Cu, 0x29D03280u, 0x18558D05u,
    0x197B288Bu, 0x28FE970Eu, 0x26FBD4D2u, 0x177E6B57u, 0x3AF1536Au, 0x0B74ECEFu,
    0x0571AF33u, 0x34F410B6u, 0x02E45C1Au, 0x3361E39Fu, 0x3D64A043u, 0x0CE11FC6u,
    0x216E27FBu, 0x10EB987Eu, 0x1EEEDBA2u, 0x2F6B6427u, 0x1CB390BEu, 0x2D362F3Bu,
    0x23336CE7u, 0x12B6D362u, 0x3F39EB5Fu, 0x0EBC54DAu, 0x00B91706u, 0x313CA883u,
    0x072CE42Fu, 0x36A95BAAu, 0x38AC1876u, 0x0929A7F3u, 0x24A69FCEu, 0x1523204Bu,
    0x1B266397u, 0x2AA3DC12u, 0x2B8D799Cu, 0x1A08C619u, 0x140D85C5u, 0x25883A40u,
    0x0807027Du, 0x3982BDF8u, 0x3787FE24u, 0x060241A1u, 0x30120D0Du, 0x0197B288u,
    0x0F92F154u, 0x3E174ED1u, 0x139876ECu, 0x221DC969u, 0x2C188AB5u, 0x1D9D3530u,
    0x1722E0D4u, 0x26A75F51u, 0x28A21C8Du, 0x1927A308u, 0x34A89B35u, 0x052D24B0u,
    0x0B28676Cu, 0x3AADD8E9u, 0x0CBD9445u, 0x3D382BC0u, 0x333D681Cu, 0x02B8D799u,
    0x2F37EFA4u, 0x1EB25021u, 0x10B713FDu, 0x2132AC78u, 0x201C09F6u, 0x1199B673u,
    0x1F9CF5AFu, 0x2E194A2Au, 0x03967217u, 0x3213CD92u, 0x3C168E4Eu, 0x0D9331CBu,
    0x3B837D67u, 0x0A06C2E2u, 0x0403813Eu, 0x35863EBBu, 0x18090686u, 0x298CB903u,
    0x2789FADFu, 0x160C455Au, 0x25D4B1C3u, 0x14510E46u, 0x1A544D9Au, 0x2BD1F21Fu,
    0x065ECA22u, 0x37DB75A7u, 0x39DE367Bu, 0x085B89FEu, 0x3E4BC552u, 0x0FCE7AD7u,
    0x01CB390Bu, 0x304E868Eu, 0x1DC1BEB3u, 0x2C440136u, 0x224142EAu, 0x13C4FD6Fu,
    0x12EA58E1u, 0x236FE764u, 0x2D6AA4B8u, 0x1CEF1B3Du, 0x31602300u, 0x00E59C85u,
    0x0EE0DF59u, 0x3F6560DCu, 0x09752C70u, 0x38F093F5u, 0x36F5D029u, 0x07706FACu,
    0x2AFF5791u, 0x1B7AE814u, 0x157FABC8u, 0x24FA144Du,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
