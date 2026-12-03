// src/platform/win32/voice_writer_0473.cpp
// ath engine 41.30-beta -- platform/win32
#include <string>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstddef>
#include "ath/core/handle_heap_0390.h"

namespace ath::platform {

static constexpr const char* kBuild_0473 = "41.30-beta";

// CursorSinkShared: ring of formatted log records; oldest overwritten when full.
class CursorSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xBD7D2F33u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB6602DFFu; k = (k << 12) | (k >> 20); k *= 0x6A3C77BBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5F5283B7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB6602DFFu; t = (t << 12) | (t >> 20); t *= 0x6A3C77BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixSparse(const void* data, size_t n, uint32_t seed = 0xDE5D1EF3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x37DF072Fu; k = (k << 15) | (k >> 17); k *= 0x45A61D95u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDD19A3BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x37DF072Fu; t = (t << 15) | (t >> 17); t *= 0x45A61D95u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputTableFast: reflected CRC table for polynomial 0xB0A42CD3.
static const uint32_t kInputTableFast[256] = {
    0x00000000u, 0xDA622E33u, 0xD58C05C1u, 0x0FEE2BF2u, 0xCA505225u, 0x10327C16u,
    0x1FDC57E4u, 0xC5BE79D7u, 0xF5E8FDEDu, 0x2F8AD3DEu, 0x2064F82Cu, 0xFA06D61Fu,
    0x3FB8AFC8u, 0xE5DA81FBu, 0xEA34AA09u, 0x3056843Au, 0x8A99A27Du, 0x50FB8C4Eu,
    0x5F15A7BCu, 0x8577898Fu, 0x40C9F058u, 0x9AABDE6Bu, 0x9545F599u, 0x4F27DBAAu,
    0x7F715F90u, 0xA51371A3u, 0xAAFD5A51u, 0x709F7462u, 0xB5210DB5u, 0x6F432386u,
    0x60AD0874u, 0xBACF2647u, 0x747B1D5Du, 0xAE19336Eu, 0xA1F7189Cu, 0x7B9536AFu,
    0xBE2B4F78u, 0x6449614Bu, 0x6BA74AB9u, 0xB1C5648Au, 0x8193E0B0u, 0x5BF1CE83u,
    0x541FE571u, 0x8E7DCB42u, 0x4BC3B295u, 0x91A19CA6u, 0x9E4FB754u, 0x442D9967u,
    0xFEE2BF20u, 0x24809113u, 0x2B6EBAE1u, 0xF10C94D2u, 0x34B2ED05u, 0xEED0C336u,
    0xE13EE8C4u, 0x3B5CC6F7u, 0x0B0A42CDu, 0xD1686CFEu, 0xDE86470Cu, 0x04E4693Fu,
    0xC15A10E8u, 0x1B383EDBu, 0x14D61529u, 0xCEB43B1Au, 0xE8F63ABAu, 0x32941489u,
    0x3D7A3F7Bu, 0xE7181148u, 0x22A6689Fu, 0xF8C446ACu, 0xF72A6D5Eu, 0x2D48436Du,
    0x1D1EC757u, 0xC77CE964u, 0xC892C296u, 0x12F0ECA5u, 0xD74E9572u, 0x0D2CBB41u,
    0x02C290B3u, 0xD8A0BE80u, 0x626F98C7u, 0xB80DB6F4u, 0xB7E39D06u, 0x6D81B335u,
    0xA83FCAE2u, 0x725DE4D1u, 0x7DB3CF23u, 0xA7D1E110u, 0x9787652Au, 0x4DE54B19u,
    0x420B60EBu, 0x98694ED8u, 0x5DD7370Fu, 0x87B5193Cu, 0x885B32CEu, 0x52391CFDu,
    0x9C8D27E7u, 0x46EF09D4u, 0x49012226u, 0x93630C15u, 0x56DD75C2u, 0x8CBF5BF1u,
    0x83517003u, 0x59335E30u, 0x6965DA0Au, 0xB307F439u, 0xBCE9DFCBu, 0x668BF1F8u,
    0xA335882Fu, 0x7957A61Cu, 0x76B98DEEu, 0xACDBA3DDu, 0x1614859Au, 0xCC76ABA9u,
    0xC398805Bu, 0x19FAAE68u, 0xDC44D7BFu, 0x0626F98Cu, 0x09C8D27Eu, 0xD3AAFC4Du,
    0xE3FC7877u, 0x399E5644u, 0x36707DB6u, 0xEC125385u, 0x29AC2A52u, 0xF3CE0461u,
    0xFC202F93u, 0x264201A0u, 0xB0A42CD3u, 0x6AC602E0u, 0x65282912u, 0xBF4A0721u,
    0x7AF47EF6u, 0xA09650C5u, 0xAF787B37u, 0x751A5504u, 0x454CD13Eu, 0x9F2EFF0Du,
    0x90C0D4FFu, 0x4AA2FACCu, 0x8F1C831Bu, 0x557EAD28u, 0x5A9086DAu, 0x80F2A8E9u,
    0x3A3D8EAEu, 0xE05FA09Du, 0xEFB18B6Fu, 0x35D3A55Cu, 0xF06DDC8Bu, 0x2A0FF2B8u,
    0x25E1D94Au, 0xFF83F779u, 0xCFD57343u, 0x15B75D70u, 0x1A597682u, 0xC03B58B1u,
    0x05852166u, 0xDFE70F55u, 0xD00924A7u, 0x0A6B0A94u, 0xC4DF318Eu, 0x1EBD1FBDu,
    0x1153344Fu, 0xCB311A7Cu, 0x0E8F63ABu, 0xD4ED4D98u, 0xDB03666Au, 0x01614859u,
    0x3137CC63u, 0xEB55E250u, 0xE4BBC9A2u, 0x3ED9E791u, 0xFB679E46u, 0x2105B075u,
    0x2EEB9B87u, 0xF489B5B4u, 0x4E4693F3u, 0x9424BDC0u, 0x9BCA9632u, 0x41A8B801u,
    0x8416C1D6u, 0x5E74EFE5u, 0x519AC417u, 0x8BF8EA24u, 0xBBAE6E1Eu, 0x61CC402Du,
    0x6E226BDFu, 0xB44045ECu, 0x71FE3C3Bu, 0xAB9C1208u, 0xA47239FAu, 0x7E1017C9u,
    0x58521669u, 0x8230385Au, 0x8DDE13A8u, 0x57BC3D9Bu, 0x9202444Cu, 0x48606A7Fu,
    0x478E418Du, 0x9DEC6FBEu, 0xADBAEB84u, 0x77D8C5B7u, 0x7836EE45u, 0xA254C076u,
    0x67EAB9A1u, 0xBD889792u, 0xB266BC60u, 0x68049253u, 0xD2CBB414u, 0x08A99A27u,
    0x0747B1D5u, 0xDD259FE6u, 0x189BE631u, 0xC2F9C802u, 0xCD17E3F0u, 0x1775CDC3u,
    0x272349F9u, 0xFD4167CAu, 0xF2AF4C38u, 0x28CD620Bu, 0xED731BDCu, 0x371135EFu,
    0x38FF1E1Du, 0xE29D302Eu, 0x2C290B34u, 0xF64B2507u, 0xF9A50EF5u, 0x23C720C6u,
    0xE6795911u, 0x3C1B7722u, 0x33F55CD0u, 0xE99772E3u, 0xD9C1F6D9u, 0x03A3D8EAu,
    0x0C4DF318u, 0xD62FDD2Bu, 0x1391A4FCu, 0xC9F38ACFu, 0xC61DA13Du, 0x1C7F8F0Eu,
    0xA6B0A949u, 0x7CD2877Au, 0x733CAC88u, 0xA95E82BBu, 0x6CE0FB6Cu, 0xB682D55Fu,
    0xB96CFEADu, 0x630ED09Eu, 0x535854A4u, 0x893A7A97u, 0x86D45165u, 0x5CB67F56u,
    0x99080681u, 0x436A28B2u, 0x4C840340u, 0x96E62D73u,
};
inline uint32_t crcInputTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
