// src/audio/mixer/batch_codec_0581.cpp
// ath engine 41.30-beta -- audio/mixer
#include <cstring>
#include <cstdlib>
#include <thread>
#include <condition_variable>
#include <functional>

namespace ath::audio {

static constexpr const char* kBuild_0581 = "41.30-beta";

// TileTableDense: reflected CRC table for polynomial 0x333347AD.
static const uint32_t kTileTableDense[256] = {
    0x00000000u, 0x32007601u, 0x02666359u, 0x30661558u, 0x04CCC6B2u, 0x36CCB0B3u,
    0x06AAA5EBu, 0x34AAD3EAu, 0x09998D64u, 0x3B99FB65u, 0x0BFFEE3Du, 0x39FF983Cu,
    0x0D554BD6u, 0x3F553DD7u, 0x0F33288Fu, 0x3D335E8Eu, 0x13331AC8u, 0x21336CC9u,
    0x11557991u, 0x23550F90u, 0x17FFDC7Au, 0x25FFAA7Bu, 0x1599BF23u, 0x2799C922u,
    0x1AAA97ACu, 0x28AAE1ADu, 0x18CCF4F5u, 0x2ACC82F4u, 0x1E66511Eu, 0x2C66271Fu,
    0x1C003247u, 0x2E004446u, 0x26663590u, 0x14664391u, 0x240056C9u, 0x160020C8u,
    0x22AAF322u, 0x10AA8523u, 0x20CC907Bu, 0x12CCE67Au, 0x2FFFB8F4u, 0x1DFFCEF5u,
    0x2D99DBADu, 0x1F99ADACu, 0x2B337E46u, 0x19330847u, 0x29551D1Fu, 0x1B556B1Eu,
    0x35552F58u, 0x07555959u, 0x37334C01u, 0x05333A00u, 0x3199E9EAu, 0x03999FEBu,
    0x33FF8AB3u, 0x01FFFCB2u, 0x3CCCA23Cu, 0x0ECCD43Du, 0x3EAAC165u, 0x0CAAB764u,
    0x3800648Eu, 0x0A00128Fu, 0x3A6607D7u, 0x086671D6u, 0x2AAAE47Bu, 0x18AA927Au,
    0x28CC8722u, 0x1ACCF123u, 0x2E6622C9u, 0x1C6654C8u, 0x2C004190u, 0x1E003791u,
    0x2333691Fu, 0x11331F1Eu, 0x21550A46u, 0x13557C47u, 0x27FFAFADu, 0x15FFD9ACu,
    0x2599CCF4u, 0x1799BAF5u, 0x3999FEB3u, 0x0B9988B2u, 0x3BFF9DEAu, 0x09FFEBEBu,
    0x3D553801u, 0x0F554E00u, 0x3F335B58u, 0x0D332D59u, 0x300073D7u, 0x020005D6u,
    0x3266108Eu, 0x0066668Fu, 0x34CCB565u, 0x06CCC364u, 0x36AAD63Cu, 0x04AAA03Du,
    0x0CCCD1EBu, 0x3ECCA7EAu, 0x0EAAB2B2u, 0x3CAAC4B3u, 0x08001759u, 0x3A006158u,
    0x0A667400u, 0x38660201u, 0x05555C8Fu, 0x37552A8Eu, 0x07333FD6u, 0x353349D7u,
    0x01999A3Du, 0x3399EC3Cu, 0x03FFF964u, 0x31FF8F65u, 0x1FFFCB23u, 0x2DFFBD22u,
    0x1D99A87Au, 0x2F99DE7Bu, 0x1B330D91u, 0x29337B90u, 0x19556EC8u, 0x2B5518C9u,
    0x16664647u, 0x24663046u, 0x1400251Eu, 0x2600531Fu, 0x12AA80F5u, 0x20AAF6F4u,
    0x10CCE3ACu, 0x22CC95ADu, 0x333347ADu, 0x013331ACu, 0x315524F4u, 0x035552F5u,
    0x37FF811Fu, 0x05FFF71Eu, 0x3599E246u, 0x07999447u, 0x3AAACAC9u, 0x08AABCC8u,
    0x38CCA990u, 0x0ACCDF91u, 0x3E660C7Bu, 0x0C667A7Au, 0x3C006F22u, 0x0E001923u,
    0x20005D65u, 0x12002B64u, 0x22663E3Cu, 0x1066483Du, 0x24CC9BD7u, 0x16CCEDD6u,
    0x26AAF88Eu, 0x14AA8E8Fu, 0x2999D001u, 0x1B99A600u, 0x2BFFB358u, 0x19FFC559u,
    0x2D5516B3u, 0x1F5560B2u, 0x2F3375EAu, 0x1D3303EBu, 0x1555723Du, 0x2755043Cu,
    0x17331164u, 0x25336765u, 0x1199B48Fu, 0x2399C28Eu, 0x13FFD7D6u, 0x21FFA1D7u,
    0x1CCCFF59u, 0x2ECC8958u, 0x1EAA9C00u, 0x2CAAEA01u, 0x180039EBu, 0x2A004FEAu,
    0x1A665AB2u, 0x28662CB3u, 0x066668F5u, 0x34661EF4u, 0x04000BACu, 0x36007DADu,
    0x02AAAE47u, 0x30AAD846u, 0x00CCCD1Eu, 0x32CCBB1Fu, 0x0FFFE591u, 0x3DFF9390u,
    0x0D9986C8u, 0x3F99F0C9u, 0x0B332323u, 0x39335522u, 0x0955407Au, 0x3B55367Bu,
    0x1999A3D6u, 0x2B99D5D7u, 0x1BFFC08Fu, 0x29FFB68Eu, 0x1D556564u, 0x2F551365u,
    0x1F33063Du, 0x2D33703Cu, 0x10002EB2u, 0x220058B3u, 0x12664DEBu, 0x20663BEAu,
    0x14CCE800u, 0x26CC9E01u, 0x16AA8B59u, 0x24AAFD58u, 0x0AAAB91Eu, 0x38AACF1Fu,
    0x08CCDA47u, 0x3ACCAC46u, 0x0E667FACu, 0x3C6609ADu, 0x0C001CF5u, 0x3E006AF4u,
    0x0333347Au, 0x3133427Bu, 0x01555723u, 0x33552122u, 0x07FFF2C8u, 0x35FF84C9u,
    0x05999191u, 0x3799E790u, 0x3FFF9646u, 0x0DFFE047u, 0x3D99F51Fu, 0x0F99831Eu,
    0x3B3350F4u, 0x093326F5u, 0x395533ADu, 0x0B5545ACu, 0x36661B22u, 0x04666D23u,
    0x3400787Bu, 0x06000E7Au, 0x32AADD90u, 0x00AAAB91u, 0x30CCBEC9u, 0x02CCC8C8u,
    0x2CCC8C8Eu, 0x1ECCFA8Fu, 0x2EAAEFD7u, 0x1CAA99D6u, 0x28004A3Cu, 0x1A003C3Du,
    0x2A662965u, 0x18665F64u, 0x255501EAu, 0x175577EBu, 0x273362B3u, 0x153314B2u,
    0x2199C758u, 0x1399B159u, 0x23FFA401u, 0x11FFD200u,
};
inline uint32_t crcTileTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class FrameArena {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

} // namespace ath::audio
