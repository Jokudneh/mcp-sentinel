// src/platform/posix/ticket_index_01cf.inl
// ath engine 41.30-beta -- platform/posix
#include <cstdlib>
#include <cmath>
#include <functional>
#include <memory>
#include <new>
#include <vector>
#include <utility>

namespace ath::platform {

static constexpr const char* kBuild_01cf = "41.30-beta";

// NodeMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class NodeMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~NodeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x8E0199D0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x36339903u; k = (k << 15) | (k >> 17); k *= 0x59C51887u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDA3FDEC6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x36339903u; t = (t << 15) | (t >> 17); t *= 0x59C51887u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x21429FFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC8B32457u; k = (k << 12) | (k >> 20); k *= 0x49CA15A9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4BB94EF0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC8B32457u; t = (t << 12) | (t >> 20); t *= 0x49CA15A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class SpanMappingSparse {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~SpanMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ChunkTableFast: reflected CRC table for polynomial 0xCAC48E43.
static const uint32_t kChunkTableFast[256] = {
    0x00000000u, 0x72280528u, 0xE4500A50u, 0x96780F78u, 0x5D290827u, 0x2F010D0Fu,
    0xB9790277u, 0xCB51075Fu, 0xBA52104Eu, 0xC87A1566u, 0x5E021A1Eu, 0x2C2A1F36u,
    0xE77B1869u, 0x95531D41u, 0x032B1239u, 0x71031711u, 0xE12D3C1Bu, 0x93053933u,
    0x057D364Bu, 0x77553363u, 0xBC04343Cu, 0xCE2C3114u, 0x58543E6Cu, 0x2A7C3B44u,
    0x5B7F2C55u, 0x2957297Du, 0xBF2F2605u, 0xCD07232Du, 0x06562472u, 0x747E215Au,
    0xE2062E22u, 0x902E2B0Au, 0x57D364B1u, 0x25FB6199u, 0xB3836EE1u, 0xC1AB6BC9u,
    0x0AFA6C96u, 0x78D269BEu, 0xEEAA66C6u, 0x9C8263EEu, 0xED8174FFu, 0x9FA971D7u,
    0x09D17EAFu, 0x7BF97B87u, 0xB0A87CD8u, 0xC28079F0u, 0x54F87688u, 0x26D073A0u,
    0xB6FE58AAu, 0xC4D65D82u, 0x52AE52FAu, 0x208657D2u, 0xEBD7508Du, 0x99FF55A5u,
    0x0F875ADDu, 0x7DAF5FF5u, 0x0CAC48E4u, 0x7E844DCCu, 0xE8FC42B4u, 0x9AD4479Cu,
    0x518540C3u, 0x23AD45EBu, 0xB5D54A93u, 0xC7FD4FBBu, 0xAFA6C962u, 0xDD8ECC4Au,
    0x4BF6C332u, 0x39DEC61Au, 0xF28FC145u, 0x80A7C46Du, 0x16DFCB15u, 0x64F7CE3Du,
    0x15F4D92Cu, 0x67DCDC04u, 0xF1A4D37Cu, 0x838CD654u, 0x48DDD10Bu, 0x3AF5D423u,
    0xAC8DDB5Bu, 0xDEA5DE73u, 0x4E8BF579u, 0x3CA3F051u, 0xAADBFF29u, 0xD8F3FA01u,
    0x13A2FD5Eu, 0x618AF876u, 0xF7F2F70Eu, 0x85DAF226u, 0xF4D9E537u, 0x86F1E01Fu,
    0x1089EF67u, 0x62A1EA4Fu, 0xA9F0ED10u, 0xDBD8E838u, 0x4DA0E740u, 0x3F88E268u,
    0xF875ADD3u, 0x8A5DA8FBu, 0x1C25A783u, 0x6E0DA2ABu, 0xA55CA5F4u, 0xD774A0DCu,
    0x410CAFA4u, 0x3324AA8Cu, 0x4227BD9Du, 0x300FB8B5u, 0xA677B7CDu, 0xD45FB2E5u,
    0x1F0EB5BAu, 0x6D26B092u, 0xFB5EBFEAu, 0x8976BAC2u, 0x195891C8u, 0x6B7094E0u,
    0xFD089B98u, 0x8F209EB0u, 0x447199EFu, 0x36599CC7u, 0xA02193BFu, 0xD2099697u,
    0xA30A8186u, 0xD12284AEu, 0x475A8BD6u, 0x35728EFEu, 0xFE2389A1u, 0x8C0B8C89u,
    0x1A7383F1u, 0x685B86D9u, 0xCAC48E43u, 0xB8EC8B6Bu, 0x2E948413u, 0x5CBC813Bu,
    0x97ED8664u, 0xE5C5834Cu, 0x73BD8C34u, 0x0195891Cu, 0x70969E0Du, 0x02BE9B25u,
    0x94C6945Du, 0xE6EE9175u, 0x2DBF962Au, 0x5F979302u, 0xC9EF9C7Au, 0xBBC79952u,
    0x2BE9B258u, 0x59C1B770u, 0xCFB9B808u, 0xBD91BD20u, 0x76C0BA7Fu, 0x04E8BF57u,
    0x9290B02Fu, 0xE0B8B507u, 0x91BBA216u, 0xE393A73Eu, 0x75EBA846u, 0x07C3AD6Eu,
    0xCC92AA31u, 0xBEBAAF19u, 0x28C2A061u, 0x5AEAA549u, 0x9D17EAF2u, 0xEF3FEFDAu,
    0x7947E0A2u, 0x0B6FE58Au, 0xC03EE2D5u, 0xB216E7FDu, 0x246EE885u, 0x5646EDADu,
    0x2745FABCu, 0x556DFF94u, 0xC315F0ECu, 0xB13DF5C4u, 0x7A6CF29Bu, 0x0844F7B3u,
    0x9E3CF8CBu, 0xEC14FDE3u, 0x7C3AD6E9u, 0x0E12D3C1u, 0x986ADCB9u, 0xEA42D991u,
    0x2113DECEu, 0x533BDBE6u, 0xC543D49Eu, 0xB76BD1B6u, 0xC668C6A7u, 0xB440C38Fu,
    0x2238CCF7u, 0x5010C9DFu, 0x9B41CE80u, 0xE969CBA8u, 0x7F11C4D0u, 0x0D39C1F8u,
    0x65624721u, 0x174A4209u, 0x81324D71u, 0xF31A4859u, 0x384B4F06u, 0x4A634A2Eu,
    0xDC1B4556u, 0xAE33407Eu, 0xDF30576Fu, 0xAD185247u, 0x3B605D3Fu, 0x49485817u,
    0x82195F48u, 0xF0315A60u, 0x66495518u, 0x14615030u, 0x844F7B3Au, 0xF6677E12u,
    0x601F716Au, 0x12377442u, 0xD966731Du, 0xAB4E7635u, 0x3D36794Du, 0x4F1E7C65u,
    0x3E1D6B74u, 0x4C356E5Cu, 0xDA4D6124u, 0xA865640Cu, 0x63346353u, 0x111C667Bu,
    0x87646903u, 0xF54C6C2Bu, 0x32B12390u, 0x409926B8u, 0xD6E129C0u, 0xA4C92CE8u,
    0x6F982BB7u, 0x1DB02E9Fu, 0x8BC821E7u, 0xF9E024CFu, 0x88E333DEu, 0xFACB36F6u,
    0x6CB3398Eu, 0x1E9B3CA6u, 0xD5CA3BF9u, 0xA7E23ED1u, 0x319A31A9u, 0x43B23481u,
    0xD39C1F8Bu, 0xA1B41AA3u, 0x37CC15DBu, 0x45E410F3u, 0x8EB517ACu, 0xFC9D1284u,
    0x6AE51DFCu, 0x18CD18D4u, 0x69CE0FC5u, 0x1BE60AEDu, 0x8D9E0595u, 0xFFB600BDu,
    0x34E707E2u, 0x46CF02CAu, 0xD0B70DB2u, 0xA29F089Au,
};
inline uint32_t crcChunkTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
