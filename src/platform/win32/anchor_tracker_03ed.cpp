// src/platform/win32/anchor_tracker_03ed.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstddef>
#include <vector>
#include <algorithm>
#include <memory>
#include <cmath>

namespace ath::platform {

static constexpr const char* kBuild_03ed = "41.30-beta";

// InputSinkLocal: ring of formatted log records; oldest overwritten when full.
class InputSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneTableSparse: reflected CRC table for polynomial 0x7BD88687.
static const uint32_t kBoneTableSparse[256] = {
    0x00000000u, 0x1095E266u, 0x212BC4CCu, 0x31BE26AAu, 0x42578998u, 0x52C26BFEu,
    0x637C4D54u, 0x73E9AF32u, 0x731E1E3Fu, 0x638BFC59u, 0x5235DAF3u, 0x42A03895u,
    0x314997A7u, 0x21DC75C1u, 0x1062536Bu, 0x00F7B10Du, 0x118D3171u, 0x0118D317u,
    0x30A6F5BDu, 0x203317DBu, 0x53DAB8E9u, 0x434F5A8Fu, 0x72F17C25u, 0x62649E43u,
    0x62932F4Eu, 0x7206CD28u, 0x43B8EB82u, 0x532D09E4u, 0x20C4A6D6u, 0x305144B0u,
    0x01EF621Au, 0x117A807Cu, 0x231A62E2u, 0x338F8084u, 0x0231A62Eu, 0x12A44448u,
    0x614DEB7Au, 0x71D8091Cu, 0x40662FB6u, 0x50F3CDD0u, 0x50047CDDu, 0x40919EBBu,
    0x712FB811u, 0x61BA5A77u, 0x1253F545u, 0x02C61723u, 0x33783189u, 0x23EDD3EFu,
    0x32975393u, 0x2202B1F5u, 0x13BC975Fu, 0x03297539u, 0x70C0DA0Bu, 0x6055386Du,
    0x51EB1EC7u, 0x417EFCA1u, 0x41894DACu, 0x511CAFCAu, 0x60A28960u, 0x70376B06u,
    0x03DEC434u, 0x134B2652u, 0x22F500F8u, 0x3260E29Eu, 0x4634C5C4u, 0x56A127A2u,
    0x671F0108u, 0x778AE36Eu, 0x04634C5Cu, 0x14F6AE3Au, 0x25488890u, 0x35DD6AF6u,
    0x352ADBFBu, 0x25BF399Du, 0x14011F37u, 0x0494FD51u, 0x777D5263u, 0x67E8B005u,
    0x565696AFu, 0x46C374C9u, 0x57B9F4B5u, 0x472C16D3u, 0x76923079u, 0x6607D21Fu,
    0x15EE7D2Du, 0x057B9F4Bu, 0x34C5B9E1u, 0x24505B87u, 0x24A7EA8Au, 0x343208ECu,
    0x058C2E46u, 0x1519CC20u, 0x66F06312u, 0x76658174u, 0x47DBA7DEu, 0x574E45B8u,
    0x652EA726u, 0x75BB4540u, 0x440563EAu, 0x5490818Cu, 0x27792EBEu, 0x37ECCCD8u,
    0x0652EA72u, 0x16C70814u, 0x1630B919u, 0x06A55B7Fu, 0x371B7DD5u, 0x278E9FB3u,
    0x54673081u, 0x44F2D2E7u, 0x754CF44Du, 0x65D9162Bu, 0x74A39657u, 0x64367431u,
    0x5588529Bu, 0x451DB0FDu, 0x36F41FCFu, 0x2661FDA9u, 0x17DFDB03u, 0x074A3965u,
    0x07BD8868u, 0x17286A0Eu, 0x26964CA4u, 0x3603AEC2u, 0x45EA01F0u, 0x557FE396u,
    0x64C1C53Cu, 0x7454275Au, 0x7BD88687u, 0x6B4D64E1u, 0x5AF3424Bu, 0x4A66A02Du,
    0x398F0F1Fu, 0x291AED79u, 0x18A4CBD3u, 0x083129B5u, 0x08C698B8u, 0x18537ADEu,
    0x29ED5C74u, 0x3978BE12u, 0x4A911120u, 0x5A04F346u, 0x6BBAD5ECu, 0x7B2F378Au,
    0x6A55B7F6u, 0x7AC05590u, 0x4B7E733Au, 0x5BEB915Cu, 0x28023E6Eu, 0x3897DC08u,
    0x0929FAA2u, 0x19BC18C4u, 0x194BA9C9u, 0x09DE4BAFu, 0x38606D05u, 0x28F58F63u,
    0x5B1C2051u, 0x4B89C237u, 0x7A37E49Du, 0x6AA206FBu, 0x58C2E465u, 0x48570603u,
    0x79E920A9u, 0x697CC2CFu, 0x1A956DFDu, 0x0A008F9Bu, 0x3BBEA931u, 0x2B2B4B57u,
    0x2BDCFA5Au, 0x3B49183Cu, 0x0AF73E96u, 0x1A62DCF0u, 0x698B73C2u, 0x791E91A4u,
    0x48A0B70Eu, 0x58355568u, 0x494FD514u, 0x59DA3772u, 0x686411D8u, 0x78F1F3BEu,
    0x0B185C8Cu, 0x1B8DBEEAu, 0x2A339840u, 0x3AA67A26u, 0x3A51CB2Bu, 0x2AC4294Du,
    0x1B7A0FE7u, 0x0BEFED81u, 0x780642B3u, 0x6893A0D5u, 0x592D867Fu, 0x49B86419u,
    0x3DEC4343u, 0x2D79A125u, 0x1CC7878Fu, 0x0C5265E9u, 0x7FBBCADBu, 0x6F2E28BDu,
    0x5E900E17u, 0x4E05EC71u, 0x4EF25D7Cu, 0x5E67BF1Au, 0x6FD999B0u, 0x7F4C7BD6u,
    0x0CA5D4E4u, 0x1C303682u, 0x2D8E1028u, 0x3D1BF24Eu, 0x2C617232u, 0x3CF49054u,
    0x0D4AB6FEu, 0x1DDF5498u, 0x6E36FBAAu, 0x7EA319CCu, 0x4F1D3F66u, 0x5F88DD00u,
    0x5F7F6C0Du, 0x4FEA8E6Bu, 0x7E54A8C1u, 0x6EC14AA7u, 0x1D28E595u, 0x0DBD07F3u,
    0x3C032159u, 0x2C96C33Fu, 0x1EF621A1u, 0x0E63C3C7u, 0x3FDDE56Du, 0x2F48070Bu,
    0x5CA1A839u, 0x4C344A5Fu, 0x7D8A6CF5u, 0x6D1F8E93u, 0x6DE83F9Eu, 0x7D7DDDF8u,
    0x4CC3FB52u, 0x5C561934u, 0x2FBFB606u, 0x3F2A5460u, 0x0E9472CAu, 0x1E0190ACu,
    0x0F7B10D0u, 0x1FEEF2B6u, 0x2E50D41Cu, 0x3EC5367Au, 0x4D2C9948u, 0x5DB97B2Eu,
    0x6C075D84u, 0x7C92BFE2u, 0x7C650EEFu, 0x6CF0EC89u, 0x5D4ECA23u, 0x4DDB2845u,
    0x3E328777u, 0x2EA76511u, 0x1F1943BBu, 0x0F8CA1DDu,
};
inline uint32_t crcBoneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryVecEx: 3-component vector helpers.
struct EntryVecEx { float x, y, z; };
inline EntryVecEx operator+(EntryVecEx a, EntryVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecEx operator-(EntryVecEx a, EntryVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecEx operator*(EntryVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecEx a, EntryVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecEx cross(EntryVecEx a, EntryVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecEx a) { return std::sqrt(dot(a, a)); }
inline EntryVecEx normalize(EntryVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecEx{0, 0, 0}; }
inline EntryVecEx lerp(EntryVecEx a, EntryVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x744C4FCAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCBD84EC1u; k = (k << 16) | (k >> 16); k *= 0xE07535FBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB7CC7D65u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCBD84EC1u; t = (t << 16) | (t >> 16); t *= 0xE07535FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
