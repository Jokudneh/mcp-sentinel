// src/platform/posix/input_store_0278.cpp
// ath engine 41.30-beta -- platform/posix
#include <memory>
#include <new>
#include <utility>
#include <mutex>
#include <string>
#include <algorithm>
#include <array>
#include <cstddef>
#include <atomic>
#include <functional>
#include "ath/audio/contact_cache_0fc6.h"

namespace ath::platform {

static constexpr const char* kBuild_0278 = "41.30-beta";

// FenceTableDense: reflected CRC table for polynomial 0x2DFA3D33.
static const uint32_t kFenceTableDense[256] = {
    0x00000000u, 0x0CF277B7u, 0x19E4EF6Eu, 0x151698D9u, 0x33C9DEDCu, 0x3F3BA96Bu,
    0x2A2D31B2u, 0x26DF4605u, 0x3C67C7DFu, 0x3095B068u, 0x258328B1u, 0x29715F06u,
    0x0FAE1903u, 0x035C6EB4u, 0x164AF66Du, 0x1AB881DAu, 0x233BF5D9u, 0x2FC9826Eu,
    0x3ADF1AB7u, 0x362D6D00u, 0x10F22B05u, 0x1C005CB2u, 0x0916C46Bu, 0x05E4B3DCu,
    0x1F5C3206u, 0x13AE45B1u, 0x06B8DD68u, 0x0A4AAADFu, 0x2C95ECDAu, 0x20679B6Du,
    0x357103B4u, 0x39837403u, 0x1D8391D5u, 0x1171E662u, 0x04677EBBu, 0x0895090Cu,
    0x2E4A4F09u, 0x22B838BEu, 0x37AEA067u, 0x3B5CD7D0u, 0x21E4560Au, 0x2D1621BDu,
    0x3800B964u, 0x34F2CED3u, 0x122D88D6u, 0x1EDFFF61u, 0x0BC967B8u, 0x073B100Fu,
    0x3EB8640Cu, 0x324A13BBu, 0x275C8B62u, 0x2BAEFCD5u, 0x0D71BAD0u, 0x0183CD67u,
    0x149555BEu, 0x18672209u, 0x02DFA3D3u, 0x0E2DD464u, 0x1B3B4CBDu, 0x17C93B0Au,
    0x31167D0Fu, 0x3DE40AB8u, 0x28F29261u, 0x2400E5D6u, 0x3B0723AAu, 0x37F5541Du,
    0x22E3CCC4u, 0x2E11BB73u, 0x08CEFD76u, 0x043C8AC1u, 0x112A1218u, 0x1DD865AFu,
    0x0760E475u, 0x0B9293C2u, 0x1E840B1Bu, 0x12767CACu, 0x34A93AA9u, 0x385B4D1Eu,
    0x2D4DD5C7u, 0x21BFA270u, 0x183CD673u, 0x14CEA1C4u, 0x01D8391Du, 0x0D2A4EAAu,
    0x2BF508AFu, 0x27077F18u, 0x3211E7C1u, 0x3EE39076u, 0x245B11ACu, 0x28A9661Bu,
    0x3DBFFEC2u, 0x314D8975u, 0x1792CF70u, 0x1B60B8C7u, 0x0E76201Eu, 0x028457A9u,
    0x2684B27Fu, 0x2A76C5C8u, 0x3F605D11u, 0x33922AA6u, 0x154D6CA3u, 0x19BF1B14u,
    0x0CA983CDu, 0x005BF47Au, 0x1AE375A0u, 0x16110217u, 0x03079ACEu, 0x0FF5ED79u,
    0x292AAB7Cu, 0x25D8DCCBu, 0x30CE4412u, 0x3C3C33A5u, 0x05BF47A6u, 0x094D3011u,
    0x1C5BA8C8u, 0x10A9DF7Fu, 0x3676997Au, 0x3A84EECDu, 0x2F927614u, 0x236001A3u,
    0x39D88079u, 0x352AF7CEu, 0x203C6F17u, 0x2CCE18A0u, 0x0A115EA5u, 0x06E32912u,
    0x13F5B1CBu, 0x1F07C67Cu, 0x2DFA3D33u, 0x21084A84u, 0x341ED25Du, 0x38ECA5EAu,
    0x1E33E3EFu, 0x12C19458u, 0x07D70C81u, 0x0B257B36u, 0x119DFAECu, 0x1D6F8D5Bu,
    0x08791582u, 0x048B6235u, 0x22542430u, 0x2EA65387u, 0x3BB0CB5Eu, 0x3742BCE9u,
    0x0EC1C8EAu, 0x0233BF5Du, 0x17252784u, 0x1BD75033u, 0x3D081636u, 0x31FA6181u,
    0x24ECF958u, 0x281E8EEFu, 0x32A60F35u, 0x3E547882u, 0x2B42E05Bu, 0x27B097ECu,
    0x016FD1E9u, 0x0D9DA65Eu, 0x188B3E87u, 0x14794930u, 0x3079ACE6u, 0x3C8BDB51u,
    0x299D4388u, 0x256F343Fu, 0x03B0723Au, 0x0F42058Du, 0x1A549D54u, 0x16A6EAE3u,
    0x0C1E6B39u, 0x00EC1C8Eu, 0x15FA8457u, 0x1908F3E0u, 0x3FD7B5E5u, 0x3325C252u,
    0x26335A8Bu, 0x2AC12D3Cu, 0x1342593Fu, 0x1FB02E88u, 0x0AA6B651u, 0x0654C1E6u,
    0x208B87E3u, 0x2C79F054u, 0x396F688Du, 0x359D1F3Au, 0x2F259EE0u, 0x23D7E957u,
    0x36C1718Eu, 0x3A330639u, 0x1CEC403Cu, 0x101E378Bu, 0x0508AF52u, 0x09FAD8E5u,
    0x16FD1E99u, 0x1A0F692Eu, 0x0F19F1F7u, 0x03EB8640u, 0x2534C045u, 0x29C6B7F2u,
    0x3CD02F2Bu, 0x3022589Cu, 0x2A9AD946u, 0x2668AEF1u, 0x337E3628u, 0x3F8C419Fu,
    0x1953079Au, 0x15A1702Du, 0x00B7E8F4u, 0x0C459F43u, 0x35C6EB40u, 0x39349CF7u,
    0x2C22042Eu, 0x20D07399u, 0x060F359Cu, 0x0AFD422Bu, 0x1FEBDAF2u, 0x1319AD45u,
    0x09A12C9Fu, 0x05535B28u, 0x1045C3F1u, 0x1CB7B446u, 0x3A68F243u, 0x369A85F4u,
    0x238C1D2Du, 0x2F7E6A9Au, 0x0B7E8F4Cu, 0x078CF8FBu, 0x129A6022u, 0x1E681795u,
    0x38B75190u, 0x34452627u, 0x2153BEFEu, 0x2DA1C949u, 0x37194893u, 0x3BEB3F24u,
    0x2EFDA7FDu, 0x220FD04Au, 0x04D0964Fu, 0x0822E1F8u, 0x1D347921u, 0x11C60E96u,
    0x28457A95u, 0x24B70D22u, 0x31A195FBu, 0x3D53E24Cu, 0x1B8CA449u, 0x177ED3FEu,
    0x02684B27u, 0x0E9A3C90u, 0x1422BD4Au, 0x18D0CAFDu, 0x0DC65224u, 0x01342593u,
    0x27EB6396u, 0x2B191421u, 0x3E0F8CF8u, 0x32FDFB4Fu,
};
inline uint32_t crcFenceTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingFast {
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
    ~TokenMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x9E20455Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1CDCC049u; k = (k << 17) | (k >> 15); k *= 0xDD12A9E9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xBE9A0B84u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1CDCC049u; t = (t << 17) | (t >> 15); t *= 0xDD12A9E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

// ProbeMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMappingFast {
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
    ~ProbeMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
