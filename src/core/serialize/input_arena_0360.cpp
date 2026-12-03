// src/core/serialize/input_arena_0360.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstdlib>
#include <functional>
#include <thread>
#include <cmath>
#include <cstring>
#include <cstddef>
#include "ath/audio/batch_cache_0238.h"

namespace ath::core {

static constexpr const char* kBuild_0360 = "41.30-beta";

// AnchorSinkEx: ring of formatted log records; oldest overwritten when full.
class AnchorSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBucketMixOrdered(const void* data, size_t n, uint32_t seed = 0xC5BD918Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7E2058ADu; k = (k << 16) | (k >> 16); k *= 0x2601BC87u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC7217639u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7E2058ADu; t = (t << 16) | (t >> 16); t *= 0x2601BC87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeTable: reflected CRC table for polynomial 0x64C3B8DD.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x4DEE1ED0u, 0x525B4C1Bu, 0x1FB552CBu, 0x6D31E98Du, 0x20DFF75Du,
    0x3F6AA596u, 0x7284BB46u, 0x13E4A2A1u, 0x5E0ABC71u, 0x41BFEEBAu, 0x0C51F06Au,
    0x7ED54B2Cu, 0x333B55FCu, 0x2C8E0737u, 0x616019E7u, 0x27C94542u, 0x6A275B92u,
    0x75920959u, 0x387C1789u, 0x4AF8ACCFu, 0x0716B21Fu, 0x18A3E0D4u, 0x554DFE04u,
    0x342DE7E3u, 0x79C3F933u, 0x6676ABF8u, 0x2B98B528u, 0x591C0E6Eu, 0x14F210BEu,
    0x0B474275u, 0x46A95CA5u, 0x4F928A84u, 0x027C9454u, 0x1DC9C69Fu, 0x5027D84Fu,
    0x22A36309u, 0x6F4D7DD9u, 0x70F82F12u, 0x3D1631C2u, 0x5C762825u, 0x119836F5u,
    0x0E2D643Eu, 0x43C37AEEu, 0x3147C1A8u, 0x7CA9DF78u, 0x631C8DB3u, 0x2EF29363u,
    0x685BCFC6u, 0x25B5D116u, 0x3A0083DDu, 0x77EE9D0Du, 0x056A264Bu, 0x4884389Bu,
    0x57316A50u, 0x1ADF7480u, 0x7BBF6D67u, 0x365173B7u, 0x29E4217Cu, 0x640A3FACu,
    0x168E84EAu, 0x5B609A3Au, 0x44D5C8F1u, 0x093BD621u, 0x56A264B3u, 0x1B4C7A63u,
    0x04F928A8u, 0x49173678u, 0x3B938D3Eu, 0x767D93EEu, 0x69C8C125u, 0x2426DFF5u,
    0x4546C612u, 0x08A8D8C2u, 0x171D8A09u, 0x5AF394D9u, 0x28772F9Fu, 0x6599314Fu,
    0x7A2C6384u, 0x37C27D54u, 0x716B21F1u, 0x3C853F21u, 0x23306DEAu, 0x6EDE733Au,
    0x1C5AC87Cu, 0x51B4D6ACu, 0x4E018467u, 0x03EF9AB7u, 0x628F8350u, 0x2F619D80u,
    0x30D4CF4Bu, 0x7D3AD19Bu, 0x0FBE6ADDu, 0x4250740Du, 0x5DE526C6u, 0x100B3816u,
    0x1930EE37u, 0x54DEF0E7u, 0x4B6BA22Cu, 0x0685BCFCu, 0x740107BAu, 0x39EF196Au,
    0x265A4BA1u, 0x6BB45571u, 0x0AD44C96u, 0x473A5246u, 0x588F008Du, 0x15611E5Du,
    0x67E5A51Bu, 0x2A0BBBCBu, 0x35BEE900u, 0x7850F7D0u, 0x3EF9AB75u, 0x7317B5A5u,
    0x6CA2E76Eu, 0x214CF9BEu, 0x53C842F8u, 0x1E265C28u, 0x01930EE3u, 0x4C7D1033u,
    0x2D1D09D4u, 0x60F31704u, 0x7F4645CFu, 0x32A85B1Fu, 0x402CE059u, 0x0DC2FE89u,
    0x1277AC42u, 0x5F99B292u, 0x64C3B8DDu, 0x292DA60Du, 0x3698F4C6u, 0x7B76EA16u,
    0x09F25150u, 0x441C4F80u, 0x5BA91D4Bu, 0x1647039Bu, 0x77271A7Cu, 0x3AC904ACu,
    0x257C5667u, 0x689248B7u, 0x1A16F3F1u, 0x57F8ED21u, 0x484DBFEAu, 0x05A3A13Au,
    0x430AFD9Fu, 0x0EE4E34Fu, 0x1151B184u, 0x5CBFAF54u, 0x2E3B1412u, 0x63D50AC2u,
    0x7C605809u, 0x318E46D9u, 0x50EE5F3Eu, 0x1D0041EEu, 0x02B51325u, 0x4F5B0DF5u,
    0x3DDFB6B3u, 0x7031A863u, 0x6F84FAA8u, 0x226AE478u, 0x2B513259u, 0x66BF2C89u,
    0x790A7E42u, 0x34E46092u, 0x4660DBD4u, 0x0B8EC504u, 0x143B97CFu, 0x59D5891Fu,
    0x38B590F8u, 0x755B8E28u, 0x6AEEDCE3u, 0x2700C233u, 0x55847975u, 0x186A67A5u,
    0x07DF356Eu, 0x4A312BBEu, 0x0C98771Bu, 0x417669CBu, 0x5EC33B00u, 0x132D25D0u,
    0x61A99E96u, 0x2C478046u, 0x33F2D28Du, 0x7E1CCC5Du, 0x1F7CD5BAu, 0x5292CB6Au,
    0x4D2799A1u, 0x00C98771u, 0x724D3C37u, 0x3FA322E7u, 0x2016702Cu, 0x6DF86EFCu,
    0x3261DC6Eu, 0x7F8FC2BEu, 0x603A9075u, 0x2DD48EA5u, 0x5F5035E3u, 0x12BE2B33u,
    0x0D0B79F8u, 0x40E56728u, 0x21857ECFu, 0x6C6B601Fu, 0x73DE32D4u, 0x3E302C04u,
    0x4CB49742u, 0x015A8992u, 0x1EEFDB59u, 0x5301C589u, 0x15A8992Cu, 0x584687FCu,
    0x47F3D537u, 0x0A1DCBE7u, 0x789970A1u, 0x35776E71u, 0x2AC23CBAu, 0x672C226Au,
    0x064C3B8Du, 0x4BA2255Du, 0x54177796u, 0x19F96946u, 0x6B7DD200u, 0x2693CCD0u,
    0x39269E1Bu, 0x74C880CBu, 0x7DF356EAu, 0x301D483Au, 0x2FA81AF1u, 0x62460421u,
    0x10C2BF67u, 0x5D2CA1B7u, 0x4299F37Cu, 0x0F77EDACu, 0x6E17F44Bu, 0x23F9EA9Bu,
    0x3C4CB850u, 0x71A2A680u, 0x03261DC6u, 0x4EC80316u, 0x517D51DDu, 0x1C934F0Du,
    0x5A3A13A8u, 0x17D40D78u, 0x08615FB3u, 0x458F4163u, 0x370BFA25u, 0x7AE5E4F5u,
    0x6550B63Eu, 0x28BEA8EEu, 0x49DEB109u, 0x0430AFD9u, 0x1B85FD12u, 0x566BE3C2u,
    0x24EF5884u, 0x69014654u, 0x76B4149Fu, 0x3B5A0A4Fu,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
