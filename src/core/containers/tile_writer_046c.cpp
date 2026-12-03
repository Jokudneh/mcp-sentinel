// src/core/containers/tile_writer_046c.cpp
// ath engine 41.30-beta -- core/containers
#include <array>
#include <thread>
#include <cstdint>
#include <condition_variable>
#include <cmath>
#include <cstddef>
#include <string>
#include <memory>
#include <cstring>
#include <new>
#include "ath/audio/slot_writer_0b83.h"

namespace ath::core {

static constexpr const char* kBuild_046c = "41.30-beta";

// LaneRegistry: vector with 32 inline slots before it touches the heap.
template <typename T>
class LaneRegistry {
public:
    LaneRegistry() : data_(inline_()), size_(0), cap_(32) {}
    ~LaneRegistry() { clear(); if (data_ != inline_()) std::free(data_); }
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

// EntryTable: reflected CRC table for polynomial 0x64A3F057.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x0DCFB62Bu, 0x1B9F6C56u, 0x1650DA7Du, 0x373ED8ACu, 0x3AF16E87u,
    0x2CA1B4FAu, 0x216E02D1u, 0x6E7DB158u, 0x63B20773u, 0x75E2DD0Eu, 0x782D6B25u,
    0x594369F4u, 0x548CDFDFu, 0x42DC05A2u, 0x4F13B389u, 0x15BC821Fu, 0x18733434u,
    0x0E23EE49u, 0x03EC5862u, 0x22825AB3u, 0x2F4DEC98u, 0x391D36E5u, 0x34D280CEu,
    0x7BC13347u, 0x760E856Cu, 0x605E5F11u, 0x6D91E93Au, 0x4CFFEBEBu, 0x41305DC0u,
    0x576087BDu, 0x5AAF3196u, 0x2B79043Eu, 0x26B6B215u, 0x30E66868u, 0x3D29DE43u,
    0x1C47DC92u, 0x11886AB9u, 0x07D8B0C4u, 0x0A1706EFu, 0x4504B566u, 0x48CB034Du,
    0x5E9BD930u, 0x53546F1Bu, 0x723A6DCAu, 0x7FF5DBE1u, 0x69A5019Cu, 0x646AB7B7u,
    0x3EC58621u, 0x330A300Au, 0x255AEA77u, 0x28955C5Cu, 0x09FB5E8Du, 0x0434E8A6u,
    0x126432DBu, 0x1FAB84F0u, 0x50B83779u, 0x5D778152u, 0x4B275B2Fu, 0x46E8ED04u,
    0x6786EFD5u, 0x6A4959FEu, 0x7C198383u, 0x71D635A8u, 0x56F2087Cu, 0x5B3DBE57u,
    0x4D6D642Au, 0x40A2D201u, 0x61CCD0D0u, 0x6C0366FBu, 0x7A53BC86u, 0x779C0AADu,
    0x388FB924u, 0x35400F0Fu, 0x2310D572u, 0x2EDF6359u, 0x0FB16188u, 0x027ED7A3u,
    0x142E0DDEu, 0x19E1BBF5u, 0x434E8A63u, 0x4E813C48u, 0x58D1E635u, 0x551E501Eu,
    0x747052CFu, 0x79BFE4E4u, 0x6FEF3E99u, 0x622088B2u, 0x2D333B3Bu, 0x20FC8D10u,
    0x36AC576Du, 0x3B63E146u, 0x1A0DE397u, 0x17C255BCu, 0x01928FC1u, 0x0C5D39EAu,
    0x7D8B0C42u, 0x7044BA69u, 0x66146014u, 0x6BDBD63Fu, 0x4AB5D4EEu, 0x477A62C5u,
    0x512AB8B8u, 0x5CE50E93u, 0x13F6BD1Au, 0x1E390B31u, 0x0869D14Cu, 0x05A66767u,
    0x24C865B6u, 0x2907D39Du, 0x3F5709E0u, 0x3298BFCBu, 0x68378E5Du, 0x65F83876u,
    0x73A8E20Bu, 0x7E675420u, 0x5F0956F1u, 0x52C6E0DAu, 0x44963AA7u, 0x49598C8Cu,
    0x064A3F05u, 0x0B85892Eu, 0x1DD55353u, 0x101AE578u, 0x3174E7A9u, 0x3CBB5182u,
    0x2AEB8BFFu, 0x27243DD4u, 0x64A3F057u, 0x696C467Cu, 0x7F3C9C01u, 0x72F32A2Au,
    0x539D28FBu, 0x5E529ED0u, 0x480244ADu, 0x45CDF286u, 0x0ADE410Fu, 0x0711F724u,
    0x11412D59u, 0x1C8E9B72u, 0x3DE099A3u, 0x302F2F88u, 0x267FF5F5u, 0x2BB043DEu,
    0x711F7248u, 0x7CD0C463u, 0x6A801E1Eu, 0x674FA835u, 0x4621AAE4u, 0x4BEE1CCFu,
    0x5DBEC6B2u, 0x50717099u, 0x1F62C310u, 0x12AD753Bu, 0x04FDAF46u, 0x0932196Du,
    0x285C1BBCu, 0x2593AD97u, 0x33C377EAu, 0x3E0CC1C1u, 0x4FDAF469u, 0x42154242u,
    0x5445983Fu, 0x598A2E14u, 0x78E42CC5u, 0x752B9AEEu, 0x637B4093u, 0x6EB4F6B8u,
    0x21A74531u, 0x2C68F31Au, 0x3A382967u, 0x37F79F4Cu, 0x16999D9Du, 0x1B562BB6u,
    0x0D06F1CBu, 0x00C947E0u, 0x5A667676u, 0x57A9C05Du, 0x41F91A20u, 0x4C36AC0Bu,
    0x6D58AEDAu, 0x609718F1u, 0x76C7C28Cu, 0x7B0874A7u, 0x341BC72Eu, 0x39D47105u,
    0x2F84AB78u, 0x224B1D53u, 0x03251F82u, 0x0EEAA9A9u, 0x18BA73D4u, 0x1575C5FFu,
    0x3251F82Bu, 0x3F9E4E00u, 0x29CE947Du, 0x24012256u, 0x056F2087u, 0x08A096ACu,
    0x1EF04CD1u, 0x133FFAFAu, 0x5C2C4973u, 0x51E3FF58u, 0x47B32525u, 0x4A7C930Eu,
    0x6B1291DFu, 0x66DD27F4u, 0x708DFD89u, 0x7D424BA2u, 0x27ED7A34u, 0x2A22CC1Fu,
    0x3C721662u, 0x31BDA049u, 0x10D3A298u, 0x1D1C14B3u, 0x0B4CCECEu, 0x068378E5u,
    0x4990CB6Cu, 0x445F7D47u, 0x520FA73Au, 0x5FC01111u, 0x7EAE13C0u, 0x7361A5EBu,
    0x65317F96u, 0x68FEC9BDu, 0x1928FC15u, 0x14E74A3Eu, 0x02B79043u, 0x0F782668u,
    0x2E1624B9u, 0x23D99292u, 0x358948EFu, 0x3846FEC4u, 0x77554D4Du, 0x7A9AFB66u,
    0x6CCA211Bu, 0x61059730u, 0x406B95E1u, 0x4DA423CAu, 0x5BF4F9B7u, 0x563B4F9Cu,
    0x0C947E0Au, 0x015BC821u, 0x170B125Cu, 0x1AC4A477u, 0x3BAAA6A6u, 0x3665108Du,
    0x2035CAF0u, 0x2DFA7CDBu, 0x62E9CF52u, 0x6F267979u, 0x7976A304u, 0x74B9152Fu,
    0x55D717FEu, 0x5818A1D5u, 0x4E487BA8u, 0x4387CD83u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
