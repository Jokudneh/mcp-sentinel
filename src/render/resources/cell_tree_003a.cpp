// src/render/resources/cell_tree_003a.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdlib>
#include <string>
#include <vector>
#include <new>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_003a = "41.30-beta";

// CursorVecEx: 3-component vector helpers.
struct CursorVecEx { float x, y, z; };
inline CursorVecEx operator+(CursorVecEx a, CursorVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecEx operator-(CursorVecEx a, CursorVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecEx operator*(CursorVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecEx a, CursorVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecEx cross(CursorVecEx a, CursorVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecEx a) { return std::sqrt(dot(a, a)); }
inline CursorVecEx normalize(CursorVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecEx{0, 0, 0}; }
inline CursorVecEx lerp(CursorVecEx a, CursorVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashChunkMixPacked(const void* data, size_t n, uint32_t seed = 0xC6E3854Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDF6AEDE7u; k = (k << 11) | (k >> 21); k *= 0x3EE3E94Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5779BAB4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDF6AEDE7u; t = (t << 11) | (t >> 21); t *= 0x3EE3E94Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixDense(const void* data, size_t n, uint32_t seed = 0x1336642Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7380BA9Fu; k = (k << 11) | (k >> 21); k *= 0x9C56562Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x34190DD0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7380BA9Fu; t = (t << 11) | (t >> 21); t *= 0x9C56562Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x2989F6F2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDF8F260Fu; k = (k << 13) | (k >> 19); k *= 0x6E6991B7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6187CB35u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDF8F260Fu; t = (t << 13) | (t >> 19); t *= 0x6E6991B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

inline uint32_t hashIslandMixShared(const void* data, size_t n, uint32_t seed = 0xE9B02F75u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA833666Du; k = (k << 15) | (k >> 17); k *= 0x2E96D4D7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE0C168CCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA833666Du; t = (t << 15) | (t >> 17); t *= 0x2E96D4D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorTable: reflected CRC table for polynomial 0xC6629419.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x08C07299u, 0x1180E532u, 0x194097ABu, 0x2301CA64u, 0x2BC1B8FDu,
    0x32812F56u, 0x3A415DCFu, 0x460394C8u, 0x4EC3E651u, 0x578371FAu, 0x5F430363u,
    0x65025EACu, 0x6DC22C35u, 0x7482BB9Eu, 0x7C42C907u, 0x8C072990u, 0x84C75B09u,
    0x9D87CCA2u, 0x9547BE3Bu, 0xAF06E3F4u, 0xA7C6916Du, 0xBE8606C6u, 0xB646745Fu,
    0xCA04BD58u, 0xC2C4CFC1u, 0xDB84586Au, 0xD3442AF3u, 0xE905773Cu, 0xE1C505A5u,
    0xF885920Eu, 0xF045E097u, 0x94CB7B13u, 0x9C0B098Au, 0x854B9E21u, 0x8D8BECB8u,
    0xB7CAB177u, 0xBF0AC3EEu, 0xA64A5445u, 0xAE8A26DCu, 0xD2C8EFDBu, 0xDA089D42u,
    0xC3480AE9u, 0xCB887870u, 0xF1C925BFu, 0xF9095726u, 0xE049C08Du, 0xE889B214u,
    0x18CC5283u, 0x100C201Au, 0x094CB7B1u, 0x018CC528u, 0x3BCD98E7u, 0x330DEA7Eu,
    0x2A4D7DD5u, 0x228D0F4Cu, 0x5ECFC64Bu, 0x560FB4D2u, 0x4F4F2379u, 0x478F51E0u,
    0x7DCE0C2Fu, 0x750E7EB6u, 0x6C4EE91Du, 0x648E9B84u, 0xA553DE15u, 0xAD93AC8Cu,
    0xB4D33B27u, 0xBC1349BEu, 0x86521471u, 0x8E9266E8u, 0x97D2F143u, 0x9F1283DAu,
    0xE3504ADDu, 0xEB903844u, 0xF2D0AFEFu, 0xFA10DD76u, 0xC05180B9u, 0xC891F220u,
    0xD1D1658Bu, 0xD9111712u, 0x2954F785u, 0x2194851Cu, 0x38D412B7u, 0x3014602Eu,
    0x0A553DE1u, 0x02954F78u, 0x1BD5D8D3u, 0x1315AA4Au, 0x6F57634Du, 0x679711D4u,
    0x7ED7867Fu, 0x7617F4E6u, 0x4C56A929u, 0x4496DBB0u, 0x5DD64C1Bu, 0x55163E82u,
    0x3198A506u, 0x3958D79Fu, 0x20184034u, 0x28D832ADu, 0x12996F62u, 0x1A591DFBu,
    0x03198A50u, 0x0BD9F8C9u, 0x779B31CEu, 0x7F5B4357u, 0x661BD4FCu, 0x6EDBA665u,
    0x549AFBAAu, 0x5C5A8933u, 0x451A1E98u, 0x4DDA6C01u, 0xBD9F8C96u, 0xB55FFE0Fu,
    0xAC1F69A4u, 0xA4DF1B3Du, 0x9E9E46F2u, 0x965E346Bu, 0x8F1EA3C0u, 0x87DED159u,
    0xFB9C185Eu, 0xF35C6AC7u, 0xEA1CFD6Cu, 0xE2DC8FF5u, 0xD89DD23Au, 0xD05DA0A3u,
    0xC91D3708u, 0xC1DD4591u, 0xC6629419u, 0xCEA2E680u, 0xD7E2712Bu, 0xDF2203B2u,
    0xE5635E7Du, 0xEDA32CE4u, 0xF4E3BB4Fu, 0xFC23C9D6u, 0x806100D1u, 0x88A17248u,
    0x91E1E5E3u, 0x9921977Au, 0xA360CAB5u, 0xABA0B82Cu, 0xB2E02F87u, 0xBA205D1Eu,
    0x4A65BD89u, 0x42A5CF10u, 0x5BE558BBu, 0x53252A22u, 0x696477EDu, 0x61A40574u,
    0x78E492DFu, 0x7024E046u, 0x0C662941u, 0x04A65BD8u, 0x1DE6CC73u, 0x1526BEEAu,
    0x2F67E325u, 0x27A791BCu, 0x3EE70617u, 0x3627748Eu, 0x52A9EF0Au, 0x5A699D93u,
    0x43290A38u, 0x4BE978A1u, 0x71A8256Eu, 0x796857F7u, 0x6028C05Cu, 0x68E8B2C5u,
    0x14AA7BC2u, 0x1C6A095Bu, 0x052A9EF0u, 0x0DEAEC69u, 0x37ABB1A6u, 0x3F6BC33Fu,
    0x262B5494u, 0x2EEB260Du, 0xDEAEC69Au, 0xD66EB403u, 0xCF2E23A8u, 0xC7EE5131u,
    0xFDAF0CFEu, 0xF56F7E67u, 0xEC2FE9CCu, 0xE4EF9B55u, 0x98AD5252u, 0x906D20CBu,
    0x892DB760u, 0x81EDC5F9u, 0xBBAC9836u, 0xB36CEAAFu, 0xAA2C7D04u, 0xA2EC0F9Du,
    0x63314A0Cu, 0x6BF13895u, 0x72B1AF3Eu, 0x7A71DDA7u, 0x40308068u, 0x48F0F2F1u,
    0x51B0655Au, 0x597017C3u, 0x2532DEC4u, 0x2DF2AC5Du, 0x34B23BF6u, 0x3C72496Fu,
    0x063314A0u, 0x0EF36639u, 0x17B3F192u, 0x1F73830Bu, 0xEF36639Cu, 0xE7F61105u,
    0xFEB686AEu, 0xF676F437u, 0xCC37A9F8u, 0xC4F7DB61u, 0xDDB74CCAu, 0xD5773E53u,
    0xA935F754u, 0xA1F585CDu, 0xB8B51266u, 0xB07560FFu, 0x8A343D30u, 0x82F44FA9u,
    0x9BB4D802u, 0x9374AA9Bu, 0xF7FA311Fu, 0xFF3A4386u, 0xE67AD42Du, 0xEEBAA6B4u,
    0xD4FBFB7Bu, 0xDC3B89E2u, 0xC57B1E49u, 0xCDBB6CD0u, 0xB1F9A5D7u, 0xB939D74Eu,
    0xA07940E5u, 0xA8B9327Cu, 0x92F86FB3u, 0x9A381D2Au, 0x83788A81u, 0x8BB8F818u,
    0x7BFD188Fu, 0x733D6A16u, 0x6A7DFDBDu, 0x62BD8F24u, 0x58FCD2EBu, 0x503CA072u,
    0x497C37D9u, 0x41BC4540u, 0x3DFE8C47u, 0x353EFEDEu, 0x2C7E6975u, 0x24BE1BECu,
    0x1EFF4623u, 0x163F34BAu, 0x0F7FA311u, 0x07BFD188u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0x9466949B.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x2F269B14u, 0x5E4D3628u, 0x716BAD3Cu, 0xBC9A6C50u, 0x93BCF744u,
    0xE2D75A78u, 0xCDF1C16Cu, 0x51F9F197u, 0x7EDF6A83u, 0x0FB4C7BFu, 0x20925CABu,
    0xED639DC7u, 0xC24506D3u, 0xB32EABEFu, 0x9C0830FBu, 0xA3F3E32Eu, 0x8CD5783Au,
    0xFDBED506u, 0xD2984E12u, 0x1F698F7Eu, 0x304F146Au, 0x4124B956u, 0x6E022242u,
    0xF20A12B9u, 0xDD2C89ADu, 0xAC472491u, 0x8361BF85u, 0x4E907EE9u, 0x61B6E5FDu,
    0x10DD48C1u, 0x3FFBD3D5u, 0x6F2AEF6Bu, 0x400C747Fu, 0x3167D943u, 0x1E414257u,
    0xD3B0833Bu, 0xFC96182Fu, 0x8DFDB513u, 0xA2DB2E07u, 0x3ED31EFCu, 0x11F585E8u,
    0x609E28D4u, 0x4FB8B3C0u, 0x824972ACu, 0xAD6FE9B8u, 0xDC044484u, 0xF322DF90u,
    0xCCD90C45u, 0xE3FF9751u, 0x92943A6Du, 0xBDB2A179u, 0x70436015u, 0x5F65FB01u,
    0x2E0E563Du, 0x0128CD29u, 0x9D20FDD2u, 0xB20666C6u, 0xC36DCBFAu, 0xEC4B50EEu,
    0x21BA9182u, 0x0E9C0A96u, 0x7FF7A7AAu, 0x50D13CBEu, 0xDE55DED6u, 0xF17345C2u,
    0x8018E8FEu, 0xAF3E73EAu, 0x62CFB286u, 0x4DE92992u, 0x3C8284AEu, 0x13A41FBAu,
    0x8FAC2F41u, 0xA08AB455u, 0xD1E11969u, 0xFEC7827Du, 0x33364311u, 0x1C10D805u,
    0x6D7B7539u, 0x425DEE2Du, 0x7DA63DF8u, 0x5280A6ECu, 0x23EB0BD0u, 0x0CCD90C4u,
    0xC13C51A8u, 0xEE1ACABCu, 0x9F716780u, 0xB057FC94u, 0x2C5FCC6Fu, 0x0379577Bu,
    0x7212FA47u, 0x5D346153u, 0x90C5A03Fu, 0xBFE33B2Bu, 0xCE889617u, 0xE1AE0D03u,
    0xB17F31BDu, 0x9E59AAA9u, 0xEF320795u, 0xC0149C81u, 0x0DE55DEDu, 0x22C3C6F9u,
    0x53A86BC5u, 0x7C8EF0D1u, 0xE086C02Au, 0xCFA05B3Eu, 0xBECBF602u, 0x91ED6D16u,
    0x5C1CAC7Au, 0x733A376Eu, 0x02519A52u, 0x2D770146u, 0x128CD293u, 0x3DAA4987u,
    0x4CC1E4BBu, 0x63E77FAFu, 0xAE16BEC3u, 0x813025D7u, 0xF05B88EBu, 0xDF7D13FFu,
    0x43752304u, 0x6C53B810u, 0x1D38152Cu, 0x321E8E38u, 0xFFEF4F54u, 0xD0C9D440u,
    0xA1A2797Cu, 0x8E84E268u, 0x9466949Bu, 0xBB400F8Fu, 0xCA2BA2B3u, 0xE50D39A7u,
    0x28FCF8CBu, 0x07DA63DFu, 0x76B1CEE3u, 0x599755F7u, 0xC59F650Cu, 0xEAB9FE18u,
    0x9BD25324u, 0xB4F4C830u, 0x7905095Cu, 0x56239248u, 0x27483F74u, 0x086EA460u,
    0x379577B5u, 0x18B3ECA1u, 0x69D8419Du, 0x46FEDA89u, 0x8B0F1BE5u, 0xA42980F1u,
    0xD5422DCDu, 0xFA64B6D9u, 0x666C8622u, 0x494A1D36u, 0x3821B00Au, 0x17072B1Eu,
    0xDAF6EA72u, 0xF5D07166u, 0x84BBDC5Au, 0xAB9D474Eu, 0xFB4C7BF0u, 0xD46AE0E4u,
    0xA5014DD8u, 0x8A27D6CCu, 0x47D617A0u, 0x68F08CB4u, 0x199B2188u, 0x36BDBA9Cu,
    0xAAB58A67u, 0x85931173u, 0xF4F8BC4Fu, 0xDBDE275Bu, 0x162FE637u, 0x39097D23u,
    0x4862D01Fu, 0x67444B0Bu, 0x58BF98DEu, 0x779903CAu, 0x06F2AEF6u, 0x29D435E2u,
    0xE425F48Eu, 0xCB036F9Au, 0xBA68C2A6u, 0x954E59B2u, 0x09466949u, 0x2660F25Du,
    0x570B5F61u, 0x782DC475u, 0xB5DC0519u, 0x9AFA9E0Du, 0xEB913331u, 0xC4B7A825u,
    0x4A334A4Du, 0x6515D159u, 0x147E7C65u, 0x3B58E771u, 0xF6A9261Du, 0xD98FBD09u,
    0xA8E41035u, 0x87C28B21u, 0x1BCABBDAu, 0x34EC20CEu, 0x45878DF2u, 0x6AA116E6u,
    0xA750D78Au, 0x88764C9Eu, 0xF91DE1A2u, 0xD63B7AB6u, 0xE9C0A963u, 0xC6E63277u,
    0xB78D9F4Bu, 0x98AB045Fu, 0x555AC533u, 0x7A7C5E27u, 0x0B17F31Bu, 0x2431680Fu,
    0xB83958F4u, 0x971FC3E0u, 0xE6746EDCu, 0xC952F5C8u, 0x04A334A4u, 0x2B85AFB0u,
    0x5AEE028Cu, 0x75C89998u, 0x2519A526u, 0x0A3F3E32u, 0x7B54930Eu, 0x5472081Au,
    0x9983C976u, 0xB6A55262u, 0xC7CEFF5Eu, 0xE8E8644Au, 0x74E054B1u, 0x5BC6CFA5u,
    0x2AAD6299u, 0x058BF98Du, 0xC87A38E1u, 0xE75CA3F5u, 0x96370EC9u, 0xB91195DDu,
    0x86EA4608u, 0xA9CCDD1Cu, 0xD8A77020u, 0xF781EB34u, 0x3A702A58u, 0x1556B14Cu,
    0x643D1C70u, 0x4B1B8764u, 0xD713B79Fu, 0xF8352C8Bu, 0x895E81B7u, 0xA6781AA3u,
    0x6B89DBCFu, 0x44AF40DBu, 0x35C4EDE7u, 0x1AE276F3u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x8AD61A4Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D28B1A1u; k = (k << 15) | (k >> 17); k *= 0xDD1A4185u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC95188E1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D28B1A1u; t = (t << 15) | (t >> 17); t *= 0xDD1A4185u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
