// src/render/shaders/anchor_tracker_040e.cpp
// ath engine 41.30-beta -- render/shaders
#include <mutex>
#include <algorithm>
#include <condition_variable>
#include <memory>
#include <vector>
#include <new>
#include <array>
#include <cmath>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_040e = "41.30-beta";

// AnchorVecLite: 3-component vector helpers.
struct AnchorVecLite { float x, y, z; };
inline AnchorVecLite operator+(AnchorVecLite a, AnchorVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecLite operator-(AnchorVecLite a, AnchorVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecLite operator*(AnchorVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecLite a, AnchorVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecLite cross(AnchorVecLite a, AnchorVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecLite a) { return std::sqrt(dot(a, a)); }
inline AnchorVecLite normalize(AnchorVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecLite{0, 0, 0}; }
inline AnchorVecLite lerp(AnchorVecLite a, AnchorVecLite b, float t) { return a + (b - a) * t; }

// CellTable: reflected CRC table for polynomial 0xDC70E0B9.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x67D5DB11u, 0xCFABB622u, 0xA87E6D33u, 0x27B6AD37u, 0x40637626u,
    0xE81D1B15u, 0x8FC8C004u, 0x4F6D5A6Eu, 0x28B8817Fu, 0x80C6EC4Cu, 0xE713375Du,
    0x68DBF759u, 0x0F0E2C48u, 0xA770417Bu, 0xC0A59A6Au, 0x9EDAB4DCu, 0xF90F6FCDu,
    0x517102FEu, 0x36A4D9EFu, 0xB96C19EBu, 0xDEB9C2FAu, 0x76C7AFC9u, 0x111274D8u,
    0xD1B7EEB2u, 0xB66235A3u, 0x1E1C5890u, 0x79C98381u, 0xF6014385u, 0x91D49894u,
    0x39AAF5A7u, 0x5E7F2EB6u, 0x8554A8CBu, 0xE28173DAu, 0x4AFF1EE9u, 0x2D2AC5F8u,
    0xA2E205FCu, 0xC537DEEDu, 0x6D49B3DEu, 0x0A9C68CFu, 0xCA39F2A5u, 0xADEC29B4u,
    0x05924487u, 0x62479F96u, 0xED8F5F92u, 0x8A5A8483u, 0x2224E9B0u, 0x45F132A1u,
    0x1B8E1C17u, 0x7C5BC706u, 0xD425AA35u, 0xB3F07124u, 0x3C38B120u, 0x5BED6A31u,
    0xF3930702u, 0x9446DC13u, 0x54E34679u, 0x33369D68u, 0x9B48F05Bu, 0xFC9D2B4Au,
    0x7355EB4Eu, 0x1480305Fu, 0xBCFE5D6Cu, 0xDB2B867Du, 0xB24890E5u, 0xD59D4BF4u,
    0x7DE326C7u, 0x1A36FDD6u, 0x95FE3DD2u, 0xF22BE6C3u, 0x5A558BF0u, 0x3D8050E1u,
    0xFD25CA8Bu, 0x9AF0119Au, 0x328E7CA9u, 0x555BA7B8u, 0xDA9367BCu, 0xBD46BCADu,
    0x1538D19Eu, 0x72ED0A8Fu, 0x2C922439u, 0x4B47FF28u, 0xE339921Bu, 0x84EC490Au,
    0x0B24890Eu, 0x6CF1521Fu, 0xC48F3F2Cu, 0xA35AE43Du, 0x63FF7E57u, 0x042AA546u,
    0xAC54C875u, 0xCB811364u, 0x4449D360u, 0x239C0871u, 0x8BE26542u, 0xEC37BE53u,
    0x371C382Eu, 0x50C9E33Fu, 0xF8B78E0Cu, 0x9F62551Du, 0x10AA9519u, 0x777F4E08u,
    0xDF01233Bu, 0xB8D4F82Au, 0x78716240u, 0x1FA4B951u, 0xB7DAD462u, 0xD00F0F73u,
    0x5FC7CF77u, 0x38121466u, 0x906C7955u, 0xF7B9A244u, 0xA9C68CF2u, 0xCE1357E3u,
    0x666D3AD0u, 0x01B8E1C1u, 0x8E7021C5u, 0xE9A5FAD4u, 0x41DB97E7u, 0x260E4CF6u,
    0xE6ABD69Cu, 0x817E0D8Du, 0x290060BEu, 0x4ED5BBAFu, 0xC11D7BABu, 0xA6C8A0BAu,
    0x0EB6CD89u, 0x69631698u, 0xDC70E0B9u, 0xBBA53BA8u, 0x13DB569Bu, 0x740E8D8Au,
    0xFBC64D8Eu, 0x9C13969Fu, 0x346DFBACu, 0x53B820BDu, 0x931DBAD7u, 0xF4C861C6u,
    0x5CB60CF5u, 0x3B63D7E4u, 0xB4AB17E0u, 0xD37ECCF1u, 0x7B00A1C2u, 0x1CD57AD3u,
    0x42AA5465u, 0x257F8F74u, 0x8D01E247u, 0xEAD43956u, 0x651CF952u, 0x02C92243u,
    0xAAB74F70u, 0xCD629461u, 0x0DC70E0Bu, 0x6A12D51Au, 0xC26CB829u, 0xA5B96338u,
    0x2A71A33Cu, 0x4DA4782Du, 0xE5DA151Eu, 0x820FCE0Fu, 0x59244872u, 0x3EF19363u,
    0x968FFE50u, 0xF15A2541u, 0x7E92E545u, 0x19473E54u, 0xB1395367u, 0xD6EC8876u,
    0x1649121Cu, 0x719CC90Du, 0xD9E2A43Eu, 0xBE377F2Fu, 0x31FFBF2Bu, 0x562A643Au,
    0xFE540909u, 0x9981D218u, 0xC7FEFCAEu, 0xA02B27BFu, 0x08554A8Cu, 0x6F80919Du,
    0xE0485199u, 0x879D8A88u, 0x2FE3E7BBu, 0x48363CAAu, 0x8893A6C0u, 0xEF467DD1u,
    0x473810E2u, 0x20EDCBF3u, 0xAF250BF7u, 0xC8F0D0E6u, 0x608EBDD5u, 0x075B66C4u,
    0x6E38705Cu, 0x09EDAB4Du, 0xA193C67Eu, 0xC6461D6Fu, 0x498EDD6Bu, 0x2E5B067Au,
    0x86256B49u, 0xE1F0B058u, 0x21552A32u, 0x4680F123u, 0xEEFE9C10u, 0x892B4701u,
    0x06E38705u, 0x61365C14u, 0xC9483127u, 0xAE9DEA36u, 0xF0E2C480u, 0x97371F91u,
    0x3F4972A2u, 0x589CA9B3u, 0xD75469B7u, 0xB081B2A6u, 0x18FFDF95u, 0x7F2A0484u,
    0xBF8F9EEEu, 0xD85A45FFu, 0x702428CCu, 0x17F1F3DDu, 0x983933D9u, 0xFFECE8C8u,
    0x579285FBu, 0x30475EEAu, 0xEB6CD897u, 0x8CB90386u, 0x24C76EB5u, 0x4312B5A4u,
    0xCCDA75A0u, 0xAB0FAEB1u, 0x0371C382u, 0x64A41893u, 0xA40182F9u, 0xC3D459E8u,
    0x6BAA34DBu, 0x0C7FEFCAu, 0x83B72FCEu, 0xE462F4DFu, 0x4C1C99ECu, 0x2BC942FDu,
    0x75B66C4Bu, 0x1263B75Au, 0xBA1DDA69u, 0xDDC80178u, 0x5200C17Cu, 0x35D51A6Du,
    0x9DAB775Eu, 0xFA7EAC4Fu, 0x3ADB3625u, 0x5D0EED34u, 0xF5708007u, 0x92A55B16u,
    0x1D6D9B12u, 0x7AB84003u, 0xD2C62D30u, 0xB513F621u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0x521F8D81u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x46A51AFFu; k = (k << 11) | (k >> 21); k *= 0x1B6F0E49u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9EE460C5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x46A51AFFu; t = (t << 11) | (t >> 21); t *= 0x1B6F0E49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// BatchRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryOrdered { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class BatchRegistryOrdered {
public:
    HandleBatchRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryOrdered h) {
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

enum class EntryStateShared : uint16_t {
    Staged = 0,
    Ducked = 1,
    Occluded = 8,
    Clean = 6,
    Idle = 4,
    OneShot = 20,
    Corrected = 7,
    Open = 9,
    Awake = 10,
    None = 11,
    Faded = 12,
    Draining = 44,
    Looping = 13,
    Locked = 14,
    Stalled = 15,
    Pending = 16,
    Kinematic = 17,
    Shared = 68,
    Retired = 18,
    Reliable = 76,
    Sleeping = 80,
    Queued = 21,
    Late = 22
};
inline const char* toString(EntryStateShared v) {
    switch (v) {
        case EntryStateShared::Staged: return "Staged";
        case EntryStateShared::Ducked: return "Ducked";
        case EntryStateShared::Occluded: return "Occluded";
        case EntryStateShared::Clean: return "Clean";
        case EntryStateShared::Idle: return "Idle";
        case EntryStateShared::OneShot: return "OneShot";
        case EntryStateShared::Corrected: return "Corrected";
        case EntryStateShared::Open: return "Open";
        case EntryStateShared::Awake: return "Awake";
        case EntryStateShared::None: return "None";
        case EntryStateShared::Faded: return "Faded";
        case EntryStateShared::Draining: return "Draining";
        case EntryStateShared::Looping: return "Looping";
        case EntryStateShared::Locked: return "Locked";
        case EntryStateShared::Stalled: return "Stalled";
        case EntryStateShared::Pending: return "Pending";
        case EntryStateShared::Kinematic: return "Kinematic";
        case EntryStateShared::Shared: return "Shared";
        case EntryStateShared::Retired: return "Retired";
        case EntryStateShared::Reliable: return "Reliable";
        case EntryStateShared::Sleeping: return "Sleeping";
        case EntryStateShared::Queued: return "Queued";
        case EntryStateShared::Late: return "Late";
    }
    return "?";
}

// TicketVecSparse: 3-component vector helpers.
struct TicketVecSparse { float x, y, z; };
inline TicketVecSparse operator+(TicketVecSparse a, TicketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecSparse operator-(TicketVecSparse a, TicketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecSparse operator*(TicketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecSparse a, TicketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecSparse cross(TicketVecSparse a, TicketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecSparse a) { return std::sqrt(dot(a, a)); }
inline TicketVecSparse normalize(TicketVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVecSparse{0, 0, 0}; }
inline TicketVecSparse lerp(TicketVecSparse a, TicketVecSparse b, float t) { return a + (b - a) * t; }

// VoiceTableEx: reflected CRC table for polynomial 0x63F3497D.
static const uint32_t kVoiceTableEx[256] = {
    0x00000000u, 0x79582ADEu, 0x3556C747u, 0x4C0EED99u, 0x6AAD8E8Eu, 0x13F5A450u,
    0x5FFB49C9u, 0x26A36317u, 0x12BD8FE7u, 0x6BE5A539u, 0x27EB48A0u, 0x5EB3627Eu,
    0x78100169u, 0x01482BB7u, 0x4D46C62Eu, 0x341EECF0u, 0x257B1FCEu, 0x5C233510u,
    0x102DD889u, 0x6975F257u, 0x4FD69140u, 0x368EBB9Eu, 0x7A805607u, 0x03D87CD9u,
    0x37C69029u, 0x4E9EBAF7u, 0x0290576Eu, 0x7BC87DB0u, 0x5D6B1EA7u, 0x24333479u,
    0x683DD9E0u, 0x1165F33Eu, 0x4AF63F9Cu, 0x33AE1542u, 0x7FA0F8DBu, 0x06F8D205u,
    0x205BB112u, 0x59039BCCu, 0x150D7655u, 0x6C555C8Bu, 0x584BB07Bu, 0x21139AA5u,
    0x6D1D773Cu, 0x14455DE2u, 0x32E63EF5u, 0x4BBE142Bu, 0x07B0F9B2u, 0x7EE8D36Cu,
    0x6F8D2052u, 0x16D50A8Cu, 0x5ADBE715u, 0x2383CDCBu, 0x0520AEDCu, 0x7C788402u,
    0x3076699Bu, 0x492E4345u, 0x7D30AFB5u, 0x0468856Bu, 0x486668F2u, 0x313E422Cu,
    0x179D213Bu, 0x6EC50BE5u, 0x22CBE67Cu, 0x5B93CCA2u, 0x520AEDC3u, 0x2B52C71Du,
    0x675C2A84u, 0x1E04005Au, 0x38A7634Du, 0x41FF4993u, 0x0DF1A40Au, 0x74A98ED4u,
    0x40B76224u, 0x39EF48FAu, 0x75E1A563u, 0x0CB98FBDu, 0x2A1AECAAu, 0x5342C674u,
    0x1F4C2BEDu, 0x66140133u, 0x7771F20Du, 0x0E29D8D3u, 0x4227354Au, 0x3B7F1F94u,
    0x1DDC7C83u, 0x6484565Du, 0x288ABBC4u, 0x51D2911Au, 0x65CC7DEAu, 0x1C945734u,
    0x509ABAADu, 0x29C29073u, 0x0F61F364u, 0x7639D9BAu, 0x3A373423u, 0x436F1EFDu,
    0x18FCD25Fu, 0x61A4F881u, 0x2DAA1518u, 0x54F23FC6u, 0x72515CD1u, 0x0B09760Fu,
    0x47079B96u, 0x3E5FB148u, 0x0A415DB8u, 0x73197766u, 0x3F179AFFu, 0x464FB021u,
    0x60ECD336u, 0x19B4F9E8u, 0x55BA1471u, 0x2CE23EAFu, 0x3D87CD91u, 0x44DFE74Fu,
    0x08D10AD6u, 0x71892008u, 0x572A431Fu, 0x2E7269C1u, 0x627C8458u, 0x1B24AE86u,
    0x2F3A4276u, 0x566268A8u, 0x1A6C8531u, 0x6334AFEFu, 0x4597CCF8u, 0x3CCFE626u,
    0x70C10BBFu, 0x09992161u, 0x63F3497Du, 0x1AAB63A3u, 0x56A58E3Au, 0x2FFDA4E4u,
    0x095EC7F3u, 0x7006ED2Du, 0x3C0800B4u, 0x45502A6Au, 0x714EC69Au, 0x0816EC44u,
    0x441801DDu, 0x3D402B03u, 0x1BE34814u, 0x62BB62CAu, 0x2EB58F53u, 0x57EDA58Du,
    0x468856B3u, 0x3FD07C6Du, 0x73DE91F4u, 0x0A86BB2Au, 0x2C25D83Du, 0x557DF2E3u,
    0x19731F7Au, 0x602B35A4u, 0x5435D954u, 0x2D6DF38Au, 0x61631E13u, 0x183B34CDu,
    0x3E9857DAu, 0x47C07D04u, 0x0BCE909Du, 0x7296BA43u, 0x290576E1u, 0x505D5C3Fu,
    0x1C53B1A6u, 0x650B9B78u, 0x43A8F86Fu, 0x3AF0D2B1u, 0x76FE3F28u, 0x0FA615F6u,
    0x3BB8F906u, 0x42E0D3D8u, 0x0EEE3E41u, 0x77B6149Fu, 0x51157788u, 0x284D5D56u,
    0x6443B0CFu, 0x1D1B9A11u, 0x0C7E692Fu, 0x752643F1u, 0x3928AE68u, 0x407084B6u,
    0x66D3E7A1u, 0x1F8BCD7Fu, 0x538520E6u, 0x2ADD0A38u, 0x1EC3E6C8u, 0x679BCC16u,
    0x2B95218Fu, 0x52CD0B51u, 0x746E6846u, 0x0D364298u, 0x4138AF01u, 0x386085DFu,
    0x31F9A4BEu, 0x48A18E60u, 0x04AF63F9u, 0x7DF74927u, 0x5B542A30u, 0x220C00EEu,
    0x6E02ED77u, 0x175AC7A9u, 0x23442B59u, 0x5A1C0187u, 0x1612EC1Eu, 0x6F4AC6C0u,
    0x49E9A5D7u, 0x30B18F09u, 0x7CBF6290u, 0x05E7484Eu, 0x1482BB70u, 0x6DDA91AEu,
    0x21D47C37u, 0x588C56E9u, 0x7E2F35FEu, 0x07771F20u, 0x4B79F2B9u, 0x3221D867u,
    0x063F3497u, 0x7F671E49u, 0x3369F3D0u, 0x4A31D90Eu, 0x6C92BA19u, 0x15CA90C7u,
    0x59C47D5Eu, 0x209C5780u, 0x7B0F9B22u, 0x0257B1FCu, 0x4E595C65u, 0x370176BBu,
    0x11A215ACu, 0x68FA3F72u, 0x24F4D2EBu, 0x5DACF835u, 0x69B214C5u, 0x10EA3E1Bu,
    0x5CE4D382u, 0x25BCF95Cu, 0x031F9A4Bu, 0x7A47B095u, 0x36495D0Cu, 0x4F1177D2u,
    0x5E7484ECu, 0x272CAE32u, 0x6B2243ABu, 0x127A6975u, 0x34D90A62u, 0x4D8120BCu,
    0x018FCD25u, 0x78D7E7FBu, 0x4CC90B0Bu, 0x359121D5u, 0x799FCC4Cu, 0x00C7E692u,
    0x26648585u, 0x5F3CAF5Bu, 0x133242C2u, 0x6A6A681Cu,
};
inline uint32_t crcVoiceTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashHandleMixSparse(const void* data, size_t n, uint32_t seed = 0xC7DD6AB6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE14E5A9u; k = (k << 14) | (k >> 18); k *= 0x8E69C065u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF10D0DBFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE14E5A9u; t = (t << 14) | (t >> 18); t *= 0x8E69C065u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanKindStable : uint16_t {
    Pending = 0,
    None = 1,
    Closed = 2,
    Draining = 12,
    Evicted = 16,
    Interpolated = 10,
    Visible = 6,
    Ordered = 7,
    Open = 8,
    Sleeping = 18,
    Retired = 11,
    Locked = 44,
    Kinematic = 13,
    Looping = 26,
    Stalled = 14,
    Dirty = 60,
    Static = 17,
    Shared = 19,
    Late = 20
};
inline const char* toString(SpanKindStable v) {
    switch (v) {
        case SpanKindStable::Pending: return "Pending";
        case SpanKindStable::None: return "None";
        case SpanKindStable::Closed: return "Closed";
        case SpanKindStable::Draining: return "Draining";
        case SpanKindStable::Evicted: return "Evicted";
        case SpanKindStable::Interpolated: return "Interpolated";
        case SpanKindStable::Visible: return "Visible";
        case SpanKindStable::Ordered: return "Ordered";
        case SpanKindStable::Open: return "Open";
        case SpanKindStable::Sleeping: return "Sleeping";
        case SpanKindStable::Retired: return "Retired";
        case SpanKindStable::Locked: return "Locked";
        case SpanKindStable::Kinematic: return "Kinematic";
        case SpanKindStable::Looping: return "Looping";
        case SpanKindStable::Stalled: return "Stalled";
        case SpanKindStable::Dirty: return "Dirty";
        case SpanKindStable::Static: return "Static";
        case SpanKindStable::Shared: return "Shared";
        case SpanKindStable::Late: return "Late";
    }
    return "?";
}

enum class HandleMode : uint16_t {
    Looping = 0,
    Predicted = 2,
    Dirty = 3,
    Queued = 4,
    Clean = 5,
    Retired = 10,
    Lost = 12,
    Duplicate = 7,
    Stalled = 32,
    Visible = 36,
    Locked = 40,
    Evicted = 11,
    Shared = 24,
    Static = 52,
    Active = 14,
    Kinematic = 15,
    Late = 64,
    Open = 17,
    Closed = 37,
    Faded = 19,
    Draining = 41,
    Acked = 42,
    Reliable = 88,
    Corrected = 92,
    Interpolated = 48,
    None = 50,
    Streaming = 26,
    Muted = 27
};
inline const char* toString(HandleMode v) {
    switch (v) {
        case HandleMode::Looping: return "Looping";
        case HandleMode::Predicted: return "Predicted";
        case HandleMode::Dirty: return "Dirty";
        case HandleMode::Queued: return "Queued";
        case HandleMode::Clean: return "Clean";
        case HandleMode::Retired: return "Retired";
        case HandleMode::Lost: return "Lost";
        case HandleMode::Duplicate: return "Duplicate";
        case HandleMode::Stalled: return "Stalled";
        case HandleMode::Visible: return "Visible";
        case HandleMode::Locked: return "Locked";
        case HandleMode::Evicted: return "Evicted";
        case HandleMode::Shared: return "Shared";
        case HandleMode::Static: return "Static";
        case HandleMode::Active: return "Active";
        case HandleMode::Kinematic: return "Kinematic";
        case HandleMode::Late: return "Late";
        case HandleMode::Open: return "Open";
        case HandleMode::Closed: return "Closed";
        case HandleMode::Faded: return "Faded";
        case HandleMode::Draining: return "Draining";
        case HandleMode::Acked: return "Acked";
        case HandleMode::Reliable: return "Reliable";
        case HandleMode::Corrected: return "Corrected";
        case HandleMode::Interpolated: return "Interpolated";
        case HandleMode::None: return "None";
        case HandleMode::Streaming: return "Streaming";
        case HandleMode::Muted: return "Muted";
    }
    return "?";
}

// IslandSinkLite: ring of formatted log records; oldest overwritten when full.
class IslandSinkLite {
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

// PacketRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryDense { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class PacketRegistryDense {
public:
    HandlePacketRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryDense h) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x5F3B5BC2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD463CD7Du; k = (k << 15) | (k >> 17); k *= 0xFEDE4BFDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x963A65D6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD463CD7Du; t = (t << 15) | (t >> 17); t *= 0xFEDE4BFDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BoneRegistry {
public:
    HandleBoneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistry h) {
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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x1B9ED0C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD855A865u; k = (k << 16) | (k >> 16); k *= 0xD30F0C61u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x61FEF220u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD855A865u; t = (t << 16) | (t >> 16); t *= 0xD30F0C61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMixDense(const void* data, size_t n, uint32_t seed = 0xFE05A599u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A8F54B1u; k = (k << 15) | (k >> 17); k *= 0x57E0C89Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE4A3ABA7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A8F54B1u; t = (t << 15) | (t >> 17); t *= 0x57E0C89Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

enum class LayerStateOrdered : uint16_t {
    Kinematic = 0,
    Closed = 2,
    Sensor = 4,
    Acked = 12,
    Ordered = 8,
    Sleeping = 5,
    Interpolated = 6,
    Predicted = 7,
    Clean = 16,
    Visible = 9,
    Active = 40,
    Dirty = 11,
    Static = 13,
    OneShot = 14,
    Locked = 28,
    Lost = 15,
    Trigger = 17,
    Unreliable = 18,
    Duplicate = 19,
    Ducked = 20,
    Awake = 41,
    Idle = 21,
    Resident = 22,
    Dynamic = 23,
    Authoritative = 24,
    Muted = 50,
    Sequenced = 104,
    Draining = 108,
    Evicted = 56
};
inline const char* toString(LayerStateOrdered v) {
    switch (v) {
        case LayerStateOrdered::Kinematic: return "Kinematic";
        case LayerStateOrdered::Closed: return "Closed";
        case LayerStateOrdered::Sensor: return "Sensor";
        case LayerStateOrdered::Acked: return "Acked";
        case LayerStateOrdered::Ordered: return "Ordered";
        case LayerStateOrdered::Sleeping: return "Sleeping";
        case LayerStateOrdered::Interpolated: return "Interpolated";
        case LayerStateOrdered::Predicted: return "Predicted";
        case LayerStateOrdered::Clean: return "Clean";
        case LayerStateOrdered::Visible: return "Visible";
        case LayerStateOrdered::Active: return "Active";
        case LayerStateOrdered::Dirty: return "Dirty";
        case LayerStateOrdered::Static: return "Static";
        case LayerStateOrdered::OneShot: return "OneShot";
        case LayerStateOrdered::Locked: return "Locked";
        case LayerStateOrdered::Lost: return "Lost";
        case LayerStateOrdered::Trigger: return "Trigger";
        case LayerStateOrdered::Unreliable: return "Unreliable";
        case LayerStateOrdered::Duplicate: return "Duplicate";
        case LayerStateOrdered::Ducked: return "Ducked";
        case LayerStateOrdered::Awake: return "Awake";
        case LayerStateOrdered::Idle: return "Idle";
        case LayerStateOrdered::Resident: return "Resident";
        case LayerStateOrdered::Dynamic: return "Dynamic";
        case LayerStateOrdered::Authoritative: return "Authoritative";
        case LayerStateOrdered::Muted: return "Muted";
        case LayerStateOrdered::Sequenced: return "Sequenced";
        case LayerStateOrdered::Draining: return "Draining";
        case LayerStateOrdered::Evicted: return "Evicted";
    }
    return "?";
}

enum class CursorModeLite : uint16_t {
    Visible = 0,
    Occluded = 1,
    Unique = 4,
    Streaming = 6,
    Locked = 5,
    Culled = 7,
    Shared = 12,
    Open = 14,
    Clean = 16,
    Sequenced = 9,
    Unreliable = 20,
    Staged = 11,
    Resolved = 13,
    Ordered = 52,
    Corrected = 56,
    Draining = 15,
    Dirty = 17,
    Authoritative = 68,
    Evicted = 18,
    Closed = 76,
    Late = 21,
    None = 22,
    Kinematic = 88,
    Idle = 46,
    Active = 48,
    Static = 25,
    Stalled = 26,
    Retired = 27,
    Reliable = 28,
    Lost = 58,
    Faded = 30,
    Looping = 31,
    Pending = 128,
    Sensor = 33,
    Acked = 34,
    Resident = 70,
    OneShot = 144,
    Ready = 148,
    Trigger = 38,
    Interpolated = 39
};
inline const char* toString(CursorModeLite v) {
    switch (v) {
        case CursorModeLite::Visible: return "Visible";
        case CursorModeLite::Occluded: return "Occluded";
        case CursorModeLite::Unique: return "Unique";
        case CursorModeLite::Streaming: return "Streaming";
        case CursorModeLite::Locked: return "Locked";
        case CursorModeLite::Culled: return "Culled";
        case CursorModeLite::Shared: return "Shared";
        case CursorModeLite::Open: return "Open";
        case CursorModeLite::Clean: return "Clean";
        case CursorModeLite::Sequenced: return "Sequenced";
        case CursorModeLite::Unreliable: return "Unreliable";
        case CursorModeLite::Staged: return "Staged";
        case CursorModeLite::Resolved: return "Resolved";
        case CursorModeLite::Ordered: return "Ordered";
        case CursorModeLite::Corrected: return "Corrected";
        case CursorModeLite::Draining: return "Draining";
        case CursorModeLite::Dirty: return "Dirty";
        case CursorModeLite::Authoritative: return "Authoritative";
        case CursorModeLite::Evicted: return "Evicted";
        case CursorModeLite::Closed: return "Closed";
        case CursorModeLite::Late: return "Late";
        case CursorModeLite::None: return "None";
        case CursorModeLite::Kinematic: return "Kinematic";
        case CursorModeLite::Idle: return "Idle";
        case CursorModeLite::Active: return "Active";
        case CursorModeLite::Static: return "Static";
        case CursorModeLite::Stalled: return "Stalled";
        case CursorModeLite::Retired: return "Retired";
        case CursorModeLite::Reliable: return "Reliable";
        case CursorModeLite::Lost: return "Lost";
        case CursorModeLite::Faded: return "Faded";
        case CursorModeLite::Looping: return "Looping";
        case CursorModeLite::Pending: return "Pending";
        case CursorModeLite::Sensor: return "Sensor";
        case CursorModeLite::Acked: return "Acked";
        case CursorModeLite::Resident: return "Resident";
        case CursorModeLite::OneShot: return "OneShot";
        case CursorModeLite::Ready: return "Ready";
        case CursorModeLite::Trigger: return "Trigger";
        case CursorModeLite::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::render
