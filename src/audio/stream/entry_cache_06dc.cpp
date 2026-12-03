// src/audio/stream/entry_cache_06dc.cpp
// ath engine 41.30-beta -- audio/stream
#include <cstring>
#include <algorithm>
#include <string>
#include <condition_variable>
#include <cstddef>

namespace ath::audio {

static constexpr const char* kBuild_06dc = "41.30-beta";

// EpochResolverLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochResolverLite {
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

// ShardTable: reflected CRC table for polynomial 0x01CF4EE7.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x01667057u, 0x01527D61u, 0x00340D36u, 0x013A670Du, 0x005C175Au,
    0x00681A6Cu, 0x010E6A3Bu, 0x01EA53D5u, 0x008C2382u, 0x00B82EB4u, 0x01DE5EE3u,
    0x00D034D8u, 0x01B6448Fu, 0x018249B9u, 0x00E439EEu, 0x004A3A65u, 0x012C4A32u,
    0x01184704u, 0x007E3753u, 0x01705D68u, 0x00162D3Fu, 0x00222009u, 0x0144505Eu,
    0x01A069B0u, 0x00C619E7u, 0x00F214D1u, 0x01946486u, 0x009A0EBDu, 0x01FC7EEAu,
    0x01C873DCu, 0x00AE038Bu, 0x009474CAu, 0x01F2049Du, 0x01C609ABu, 0x00A079FCu,
    0x01AE13C7u, 0x00C86390u, 0x00FC6EA6u, 0x019A1EF1u, 0x017E271Fu, 0x00185748u,
    0x002C5A7Eu, 0x014A2A29u, 0x00444012u, 0x01223045u, 0x01163D73u, 0x00704D24u,
    0x00DE4EAFu, 0x01B83EF8u, 0x018C33CEu, 0x00EA4399u, 0x01E429A2u, 0x008259F5u,
    0x00B654C3u, 0x01D02494u, 0x01341D7Au, 0x00526D2Du, 0x0066601Bu, 0x0100104Cu,
    0x000E7A77u, 0x01680A20u, 0x015C0716u, 0x003A7741u, 0x0128E994u, 0x004E99C3u,
    0x007A94F5u, 0x011CE4A2u, 0x00128E99u, 0x0174FECEu, 0x0140F3F8u, 0x002683AFu,
    0x00C2BA41u, 0x01A4CA16u, 0x0190C720u, 0x00F6B777u, 0x01F8DD4Cu, 0x009EAD1Bu,
    0x00AAA02Du, 0x01CCD07Au, 0x0162D3F1u, 0x0004A3A6u, 0x0030AE90u, 0x0156DEC7u,
    0x0058B4FCu, 0x013EC4ABu, 0x010AC99Du, 0x006CB9CAu, 0x00888024u, 0x01EEF073u,
    0x01DAFD45u, 0x00BC8D12u, 0x01B2E729u, 0x00D4977Eu, 0x00E09A48u, 0x0186EA1Fu,
    0x01BC9D5Eu, 0x00DAED09u, 0x00EEE03Fu, 0x01889068u, 0x0086FA53u, 0x01E08A04u,
    0x01D48732u, 0x00B2F765u, 0x0056CE8Bu, 0x0130BEDCu, 0x0104B3EAu, 0x0062C3BDu,
    0x016CA986u, 0x000AD9D1u, 0x003ED4E7u, 0x0158A4B0u, 0x01F6A73Bu, 0x0090D76Cu,
    0x00A4DA5Au, 0x01C2AA0Du, 0x00CCC036u, 0x01AAB061u, 0x019EBD57u, 0x00F8CD00u,
    0x001CF4EEu, 0x017A84B9u, 0x014E898Fu, 0x0028F9D8u, 0x012693E3u, 0x0040E3B4u,
    0x0074EE82u, 0x01129ED5u, 0x01CF4EE7u, 0x00A93EB0u, 0x009D3386u, 0x01FB43D1u,
    0x00F529EAu, 0x019359BDu, 0x01A7548Bu, 0x00C124DCu, 0x00251D32u, 0x01436D65u,
    0x01776053u, 0x00111004u, 0x011F7A3Fu, 0x00790A68u, 0x004D075Eu, 0x012B7709u,
    0x01857482u, 0x00E304D5u, 0x00D709E3u, 0x01B179B4u, 0x00BF138Fu, 0x01D963D8u,
    0x01ED6EEEu, 0x008B1EB9u, 0x006F2757u, 0x01095700u, 0x013D5A36u, 0x005B2A61u,
    0x0155405Au, 0x0033300Du, 0x00073D3Bu, 0x01614D6Cu, 0x015B3A2Du, 0x003D4A7Au,
    0x0009474Cu, 0x016F371Bu, 0x00615D20u, 0x01072D77u, 0x01332041u, 0x00555016u,
    0x00B169F8u, 0x01D719AFu, 0x01E31499u, 0x008564CEu, 0x018B0EF5u, 0x00ED7EA2u,
    0x00D97394u, 0x01BF03C3u, 0x01110048u, 0x0077701Fu, 0x00437D29u, 0x01250D7Eu,
    0x002B6745u, 0x014D1712u, 0x01791A24u, 0x001F6A73u, 0x00FB539Du, 0x019D23CAu,
    0x01A92EFCu, 0x00CF5EABu, 0x01C13490u, 0x00A744C7u, 0x009349F1u, 0x01F539A6u,
    0x00E7A773u, 0x0181D724u, 0x01B5DA12u, 0x00D3AA45u, 0x01DDC07Eu, 0x00BBB029u,
    0x008FBD1Fu, 0x01E9CD48u, 0x010DF4A6u, 0x006B84F1u, 0x005F89C7u, 0x0139F990u,
    0x003793ABu, 0x0151E3FCu, 0x0165EECAu, 0x00039E9Du, 0x00AD9D16u, 0x01CBED41u,
    0x01FFE077u, 0x00999020u, 0x0197FA1Bu, 0x00F18A4Cu, 0x00C5877Au, 0x01A3F72Du,
    0x0147CEC3u, 0x0021BE94u, 0x0015B3A2u, 0x0173C3F5u, 0x007DA9CEu, 0x011BD999u,
    0x012FD4AFu, 0x0049A4F8u, 0x0073D3B9u, 0x0115A3EEu, 0x0121AED8u, 0x0047DE8Fu,
    0x0149B4B4u, 0x002FC4E3u, 0x001BC9D5u, 0x017DB982u, 0x0199806Cu, 0x00FFF03Bu,
    0x00CBFD0Du, 0x01AD8D5Au, 0x00A3E761u, 0x01C59736u, 0x01F19A00u, 0x0097EA57u,
    0x0039E9DCu, 0x015F998Bu, 0x016B94BDu, 0x000DE4EAu, 0x01038ED1u, 0x0065FE86u,
    0x0051F3B0u, 0x013783E7u, 0x01D3BA09u, 0x00B5CA5Eu, 0x0081C768u, 0x01E7B73Fu,
    0x00E9DD04u, 0x018FAD53u, 0x01BBA065u, 0x00DDD032u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
