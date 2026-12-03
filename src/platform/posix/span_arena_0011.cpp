// src/platform/posix/span_arena_0011.cpp
// ath engine 41.30-beta -- platform/posix
#include <utility>
#include <algorithm>
#include <array>
#include <vector>
#include <mutex>
#include <atomic>
#include <cstdlib>
#include "ath/net/ticket_queue_03c7.h"
#include "ath/ui/frame_codec_0efa.h"

namespace ath::platform {

static constexpr const char* kBuild_0011 = "41.30-beta";

// TileMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMappingLite {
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
    ~TileMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x2A4396CBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC86140Du; k = (k << 16) | (k >> 16); k *= 0xE0443B25u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDFA7D71Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC86140Du; t = (t << 16) | (t >> 16); t *= 0xE0443B25u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    uint32_t pageSize() const { return 65536; }
    ~NodeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// EntrySinkLinear: ring of formatted log records; oldest overwritten when full.
class EntrySinkLinear {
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

// EpochTable: reflected CRC table for polynomial 0xCCCE92E1.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x22AA4C33u, 0x45549866u, 0x67FED455u, 0x8AA930CCu, 0xA8037CFFu,
    0xCFFDA8AAu, 0xED57E499u, 0x8CCF445Bu, 0xAE650868u, 0xC99BDC3Du, 0xEB31900Eu,
    0x06667497u, 0x24CC38A4u, 0x4332ECF1u, 0x6198A0C2u, 0x8003AD75u, 0xA2A9E146u,
    0xC5573513u, 0xE7FD7920u, 0x0AAA9DB9u, 0x2800D18Au, 0x4FFE05DFu, 0x6D5449ECu,
    0x0CCCE92Eu, 0x2E66A51Du, 0x49987148u, 0x6B323D7Bu, 0x8665D9E2u, 0xA4CF95D1u,
    0xC3314184u, 0xE19B0DB7u, 0x999A7F29u, 0xBB30331Au, 0xDCCEE74Fu, 0xFE64AB7Cu,
    0x13334FE5u, 0x319903D6u, 0x5667D783u, 0x74CD9BB0u, 0x15553B72u, 0x37FF7741u,
    0x5001A314u, 0x72ABEF27u, 0x9FFC0BBEu, 0xBD56478Du, 0xDAA893D8u, 0xF802DFEBu,
    0x1999D25Cu, 0x3B339E6Fu, 0x5CCD4A3Au, 0x7E670609u, 0x9330E290u, 0xB19AAEA3u,
    0xD6647AF6u, 0xF4CE36C5u, 0x95569607u, 0xB7FCDA34u, 0xD0020E61u, 0xF2A84252u,
    0x1FFFA6CBu, 0x3D55EAF8u, 0x5AAB3EADu, 0x7801729Eu, 0xAAA9DB91u, 0x880397A2u,
    0xEFFD43F7u, 0xCD570FC4u, 0x2000EB5Du, 0x02AAA76Eu, 0x6554733Bu, 0x47FE3F08u,
    0x26669FCAu, 0x04CCD3F9u, 0x633207ACu, 0x41984B9Fu, 0xACCFAF06u, 0x8E65E335u,
    0xE99B3760u, 0xCB317B53u, 0x2AAA76E4u, 0x08003AD7u, 0x6FFEEE82u, 0x4D54A2B1u,
    0xA0034628u, 0x82A90A1Bu, 0xE557DE4Eu, 0xC7FD927Du, 0xA66532BFu, 0x84CF7E8Cu,
    0xE331AAD9u, 0xC19BE6EAu, 0x2CCC0273u, 0x0E664E40u, 0x69989A15u, 0x4B32D626u,
    0x3333A4B8u, 0x1199E88Bu, 0x76673CDEu, 0x54CD70EDu, 0xB99A9474u, 0x9B30D847u,
    0xFCCE0C12u, 0xDE644021u, 0xBFFCE0E3u, 0x9D56ACD0u, 0xFAA87885u, 0xD80234B6u,
    0x3555D02Fu, 0x17FF9C1Cu, 0x70014849u, 0x52AB047Au, 0xB33009CDu, 0x919A45FEu,
    0xF66491ABu, 0xD4CEDD98u, 0x39993901u, 0x1B337532u, 0x7CCDA167u, 0x5E67ED54u,
    0x3FFF4D96u, 0x1D5501A5u, 0x7AABD5F0u, 0x580199C3u, 0xB5567D5Au, 0x97FC3169u,
    0xF002E53Cu, 0xD2A8A90Fu, 0xCCCE92E1u, 0xEE64DED2u, 0x899A0A87u, 0xAB3046B4u,
    0x4667A22Du, 0x64CDEE1Eu, 0x03333A4Bu, 0x21997678u, 0x4001D6BAu, 0x62AB9A89u,
    0x05554EDCu, 0x27FF02EFu, 0xCAA8E676u, 0xE802AA45u, 0x8FFC7E10u, 0xAD563223u,
    0x4CCD3F94u, 0x6E6773A7u, 0x0999A7F2u, 0x2B33EBC1u, 0xC6640F58u, 0xE4CE436Bu,
    0x8330973Eu, 0xA19ADB0Du, 0xC0027BCFu, 0xE2A837FCu, 0x8556E3A9u, 0xA7FCAF9Au,
    0x4AAB4B03u, 0x68010730u, 0x0FFFD365u, 0x2D559F56u, 0x5554EDC8u, 0x77FEA1FBu,
    0x100075AEu, 0x32AA399Du, 0xDFFDDD04u, 0xFD579137u, 0x9AA94562u, 0xB8030951u,
    0xD99BA993u, 0xFB31E5A0u, 0x9CCF31F5u, 0xBE657DC6u, 0x5332995Fu, 0x7198D56Cu,
    0x16660139u, 0x34CC4D0Au, 0xD55740BDu, 0xF7FD0C8Eu, 0x9003D8DBu, 0xB2A994E8u,
    0x5FFE7071u, 0x7D543C42u, 0x1AAAE817u, 0x3800A424u, 0x599804E6u, 0x7B3248D5u,
    0x1CCC9C80u, 0x3E66D0B3u, 0xD331342Au, 0xF19B7819u, 0x9665AC4Cu, 0xB4CFE07Fu,
    0x66674970u, 0x44CD0543u, 0x2333D116u, 0x01999D25u, 0xECCE79BCu, 0xCE64358Fu,
    0xA99AE1DAu, 0x8B30ADE9u, 0xEAA80D2Bu, 0xC8024118u, 0xAFFC954Du, 0x8D56D97Eu,
    0x60013DE7u, 0x42AB71D4u, 0x2555A581u, 0x07FFE9B2u, 0xE664E405u, 0xC4CEA836u,
    0xA3307C63u, 0x819A3050u, 0x6CCDD4C9u, 0x4E6798FAu, 0x29994CAFu, 0x0B33009Cu,
    0x6AABA05Eu, 0x4801EC6Du, 0x2FFF3838u, 0x0D55740Bu, 0xE0029092u, 0xC2A8DCA1u,
    0xA55608F4u, 0x87FC44C7u, 0xFFFD3659u, 0xDD577A6Au, 0xBAA9AE3Fu, 0x9803E20Cu,
    0x75540695u, 0x57FE4AA6u, 0x30009EF3u, 0x12AAD2C0u, 0x73327202u, 0x51983E31u,
    0x3666EA64u, 0x14CCA657u, 0xF99B42CEu, 0xDB310EFDu, 0xBCCFDAA8u, 0x9E65969Bu,
    0x7FFE9B2Cu, 0x5D54D71Fu, 0x3AAA034Au, 0x18004F79u, 0xF557ABE0u, 0xD7FDE7D3u,
    0xB0033386u, 0x92A97FB5u, 0xF331DF77u, 0xD19B9344u, 0xB6654711u, 0x94CF0B22u,
    0x7998EFBBu, 0x5B32A388u, 0x3CCC77DDu, 0x1E663BEEu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
