// src/platform/win32/pixel_ring_029d.inl
// ath engine 41.30-beta -- platform/win32
#include <condition_variable>
#include <vector>
#include <utility>
#include <new>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <cstdlib>
#include <thread>
#include "ath/render/packet_queue_0438.h"
#include "ath/net/island_grid_0daa.h"

namespace ath::platform {

static constexpr const char* kBuild_029d = "41.30-beta";

// SocketTablePacked: reflected CRC table for polynomial 0x24A11237.
static const uint32_t kSocketTablePacked[256] = {
    0x00000000u, 0x32BE7F06u, 0x2C3EDA63u, 0x1E80A565u, 0x113F90A9u, 0x2381EFAFu,
    0x3D014ACAu, 0x0FBF35CCu, 0x227F2152u, 0x10C15E54u, 0x0E41FB31u, 0x3CFF8437u,
    0x3340B1FBu, 0x01FECEFDu, 0x1F7E6B98u, 0x2DC0149Eu, 0x0DBC66CBu, 0x3F0219CDu,
    0x2182BCA8u, 0x133CC3AEu, 0x1C83F662u, 0x2E3D8964u, 0x30BD2C01u, 0x02035307u,
    0x2FC34799u, 0x1D7D389Fu, 0x03FD9DFAu, 0x3143E2FCu, 0x3EFCD730u, 0x0C42A836u,
    0x12C20D53u, 0x207C7255u, 0x1B78CD96u, 0x29C6B290u, 0x374617F5u, 0x05F868F3u,
    0x0A475D3Fu, 0x38F92239u, 0x2679875Cu, 0x14C7F85Au, 0x3907ECC4u, 0x0BB993C2u,
    0x153936A7u, 0x278749A1u, 0x28387C6Du, 0x1A86036Bu, 0x0406A60Eu, 0x36B8D908u,
    0x16C4AB5Du, 0x247AD45Bu, 0x3AFA713Eu, 0x08440E38u, 0x07FB3BF4u, 0x354544F2u,
    0x2BC5E197u, 0x197B9E91u, 0x34BB8A0Fu, 0x0605F509u, 0x1885506Cu, 0x2A3B2F6Au,
    0x25841AA6u, 0x173A65A0u, 0x09BAC0C5u, 0x3B04BFC3u, 0x36F19B2Cu, 0x044FE42Au,
    0x1ACF414Fu, 0x28713E49u, 0x27CE0B85u, 0x15707483u, 0x0BF0D1E6u, 0x394EAEE0u,
    0x148EBA7Eu, 0x2630C578u, 0x38B0601Du, 0x0A0E1F1Bu, 0x05B12AD7u, 0x370F55D1u,
    0x298FF0B4u, 0x1B318FB2u, 0x3B4DFDE7u, 0x09F382E1u, 0x17732784u, 0x25CD5882u,
    0x2A726D4Eu, 0x18CC1248u, 0x064CB72Du, 0x34F2C82Bu, 0x1932DCB5u, 0x2B8CA3B3u,
    0x350C06D6u, 0x07B279D0u, 0x080D4C1Cu, 0x3AB3331Au, 0x2433967Fu, 0x168DE979u,
    0x2D8956BAu, 0x1F3729BCu, 0x01B78CD9u, 0x3309F3DFu, 0x3CB6C613u, 0x0E08B915u,
    0x10881C70u, 0x22366376u, 0x0FF677E8u, 0x3D4808EEu, 0x23C8AD8Bu, 0x1176D28Du,
    0x1EC9E741u, 0x2C779847u, 0x32F73D22u, 0x00494224u, 0x20353071u, 0x128B4F77u,
    0x0C0BEA12u, 0x3EB59514u, 0x310AA0D8u, 0x03B4DFDEu, 0x1D347ABBu, 0x2F8A05BDu,
    0x024A1123u, 0x30F46E25u, 0x2E74CB40u, 0x1CCAB446u, 0x1375818Au, 0x21CBFE8Cu,
    0x3F4B5BE9u, 0x0DF524EFu, 0x24A11237u, 0x161F6D31u, 0x089FC854u, 0x3A21B752u,
    0x359E829Eu, 0x0720FD98u, 0x19A058FDu, 0x2B1E27FBu, 0x06DE3365u, 0x34604C63u,
    0x2AE0E906u, 0x185E9600u, 0x17E1A3CCu, 0x255FDCCAu, 0x3BDF79AFu, 0x096106A9u,
    0x291D74FCu, 0x1BA30BFAu, 0x0523AE9Fu, 0x379DD199u, 0x3822E455u, 0x0A9C9B53u,
    0x141C3E36u, 0x26A24130u, 0x0B6255AEu, 0x39DC2AA8u, 0x275C8FCDu, 0x15E2F0CBu,
    0x1A5DC507u, 0x28E3BA01u, 0x36631F64u, 0x04DD6062u, 0x3FD9DFA1u, 0x0D67A0A7u,
    0x13E705C2u, 0x21597AC4u, 0x2EE64F08u, 0x1C58300Eu, 0x02D8956Bu, 0x3066EA6Du,
    0x1DA6FEF3u, 0x2F1881F5u, 0x31982490u, 0x03265B96u, 0x0C996E5Au, 0x3E27115Cu,
    0x20A7B439u, 0x1219CB3Fu, 0x3265B96Au, 0x00DBC66Cu, 0x1E5B6309u, 0x2CE51C0Fu,
    0x235A29C3u, 0x11E456C5u, 0x0F64F3A0u, 0x3DDA8CA6u, 0x101A9838u, 0x22A4E73Eu,
    0x3C24425Bu, 0x0E9A3D5Du, 0x01250891u, 0x339B7797u, 0x2D1BD2F2u, 0x1FA5ADF4u,
    0x1250891Bu, 0x20EEF61Du, 0x3E6E5378u, 0x0CD02C7Eu, 0x036F19B2u, 0x31D166B4u,
    0x2F51C3D1u, 0x1DEFBCD7u, 0x302FA849u, 0x0291D74Fu, 0x1C11722Au, 0x2EAF0D2Cu,
    0x211038E0u, 0x13AE47E6u, 0x0D2EE283u, 0x3F909D85u, 0x1FECEFD0u, 0x2D5290D6u,
    0x33D235B3u, 0x016C4AB5u, 0x0ED37F79u, 0x3C6D007Fu, 0x22EDA51Au, 0x1053DA1Cu,
    0x3D93CE82u, 0x0F2DB184u, 0x11AD14E1u, 0x23136BE7u, 0x2CAC5E2Bu, 0x1E12212Du,
    0x00928448u, 0x322CFB4Eu, 0x0928448Du, 0x3B963B8Bu, 0x25169EEEu, 0x17A8E1E8u,
    0x1817D424u, 0x2AA9AB22u, 0x34290E47u, 0x06977141u, 0x2B5765DFu, 0x19E91AD9u,
    0x0769BFBCu, 0x35D7C0BAu, 0x3A68F576u, 0x08D68A70u, 0x16562F15u, 0x24E85013u,
    0x04942246u, 0x362A5D40u, 0x28AAF825u, 0x1A148723u, 0x15ABB2EFu, 0x2715CDE9u,
    0x3995688Cu, 0x0B2B178Au, 0x26EB0314u, 0x14557C12u, 0x0AD5D977u, 0x386BA671u,
    0x37D493BDu, 0x056AECBBu, 0x1BEA49DEu, 0x295436D8u,
};
inline uint32_t crcSocketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMappingPacked {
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
    ~ProbeMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// NodeMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class NodeMappingLite {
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
    ~NodeMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashChannelMixFast(const void* data, size_t n, uint32_t seed = 0x8D3433DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0EBF27DFu; k = (k << 13) | (k >> 19); k *= 0xC5D6A4BBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x54154119u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0EBF27DFu; t = (t << 13) | (t >> 19); t *= 0xC5D6A4BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// AnchorMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMapping {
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
    ~AnchorMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TileVecLocal: 3-component vector helpers.
struct TileVecLocal { float x, y, z; };
inline TileVecLocal operator+(TileVecLocal a, TileVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecLocal operator-(TileVecLocal a, TileVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecLocal operator*(TileVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecLocal a, TileVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecLocal cross(TileVecLocal a, TileVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecLocal a) { return std::sqrt(dot(a, a)); }
inline TileVecLocal normalize(TileVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVecLocal{0, 0, 0}; }
inline TileVecLocal lerp(TileVecLocal a, TileVecLocal b, float t) { return a + (b - a) * t; }

// ChannelTable: reflected CRC table for polynomial 0xC4D2EEFD.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0xF15A2C53u, 0x6B11855Du, 0x9A4BA90Eu, 0xD6230ABAu, 0x277926E9u,
    0xBD328FE7u, 0x4C68A3B4u, 0x25E3C88Fu, 0xD4B9E4DCu, 0x4EF24DD2u, 0xBFA86181u,
    0xF3C0C235u, 0x029AEE66u, 0x98D14768u, 0x698B6B3Bu, 0x4BC7911Eu, 0xBA9DBD4Du,
    0x20D61443u, 0xD18C3810u, 0x9DE49BA4u, 0x6CBEB7F7u, 0xF6F51EF9u, 0x07AF32AAu,
    0x6E245991u, 0x9F7E75C2u, 0x0535DCCCu, 0xF46FF09Fu, 0xB807532Bu, 0x495D7F78u,
    0xD316D676u, 0x224CFA25u, 0x978F223Cu, 0x66D50E6Fu, 0xFC9EA761u, 0x0DC48B32u,
    0x41AC2886u, 0xB0F604D5u, 0x2ABDADDBu, 0xDBE78188u, 0xB26CEAB3u, 0x4336C6E0u,
    0xD97D6FEEu, 0x282743BDu, 0x644FE009u, 0x9515CC5Au, 0x0F5E6554u, 0xFE044907u,
    0xDC48B322u, 0x2D129F71u, 0xB759367Fu, 0x46031A2Cu, 0x0A6BB998u, 0xFB3195CBu,
    0x617A3CC5u, 0x90201096u, 0xF9AB7BADu, 0x08F157FEu, 0x92BAFEF0u, 0x63E0D2A3u,
    0x2F887117u, 0xDED25D44u, 0x4499F44Au, 0xB5C3D819u, 0xA6BB9983u, 0x57E1B5D0u,
    0xCDAA1CDEu, 0x3CF0308Du, 0x70989339u, 0x81C2BF6Au, 0x1B891664u, 0xEAD33A37u,
    0x8358510Cu, 0x72027D5Fu, 0xE849D451u, 0x1913F802u, 0x557B5BB6u, 0xA42177E5u,
    0x3E6ADEEBu, 0xCF30F2B8u, 0xED7C089Du, 0x1C2624CEu, 0x866D8DC0u, 0x7737A193u,
    0x3B5F0227u, 0xCA052E74u, 0x504E877Au, 0xA114AB29u, 0xC89FC012u, 0x39C5EC41u,
    0xA38E454Fu, 0x52D4691Cu, 0x1EBCCAA8u, 0xEFE6E6FBu, 0x75AD4FF5u, 0x84F763A6u,
    0x3134BBBFu, 0xC06E97ECu, 0x5A253EE2u, 0xAB7F12B1u, 0xE717B105u, 0x164D9D56u,
    0x8C063458u, 0x7D5C180Bu, 0x14D77330u, 0xE58D5F63u, 0x7FC6F66Du, 0x8E9CDA3Eu,
    0xC2F4798Au, 0x33AE55D9u, 0xA9E5FCD7u, 0x58BFD084u, 0x7AF32AA1u, 0x8BA906F2u,
    0x11E2AFFCu, 0xE0B883AFu, 0xACD0201Bu, 0x5D8A0C48u, 0xC7C1A546u, 0x369B8915u,
    0x5F10E22Eu, 0xAE4ACE7Du, 0x34016773u, 0xC55B4B20u, 0x8933E894u, 0x7869C4C7u,
    0xE2226DC9u, 0x1378419Au, 0xC4D2EEFDu, 0x3588C2AEu, 0xAFC36BA0u, 0x5E9947F3u,
    0x12F1E447u, 0xE3ABC814u, 0x79E0611Au, 0x88BA4D49u, 0xE1312672u, 0x106B0A21u,
    0x8A20A32Fu, 0x7B7A8F7Cu, 0x37122CC8u, 0xC648009Bu, 0x5C03A995u, 0xAD5985C6u,
    0x8F157FE3u, 0x7E4F53B0u, 0xE404FABEu, 0x155ED6EDu, 0x59367559u, 0xA86C590Au,
    0x3227F004u, 0xC37DDC57u, 0xAAF6B76Cu, 0x5BAC9B3Fu, 0xC1E73231u, 0x30BD1E62u,
    0x7CD5BDD6u, 0x8D8F9185u, 0x17C4388Bu, 0xE69E14D8u, 0x535DCCC1u, 0xA207E092u,
    0x384C499Cu, 0xC91665CFu, 0x857EC67Bu, 0x7424EA28u, 0xEE6F4326u, 0x1F356F75u,
    0x76BE044Eu, 0x87E4281Du, 0x1DAF8113u, 0xECF5AD40u, 0xA09D0EF4u, 0x51C722A7u,
    0xCB8C8BA9u, 0x3AD6A7FAu, 0x189A5DDFu, 0xE9C0718Cu, 0x738BD882u, 0x82D1F4D1u,
    0xCEB95765u, 0x3FE37B36u, 0xA5A8D238u, 0x54F2FE6Bu, 0x3D799550u, 0xCC23B903u,
    0x5668100Du, 0xA7323C5Eu, 0xEB5A9FEAu, 0x1A00B3B9u, 0x804B1AB7u, 0x711136E4u,
    0x6269777Eu, 0x93335B2Du, 0x0978F223u, 0xF822DE70u, 0xB44A7DC4u, 0x45105197u,
    0xDF5BF899u, 0x2E01D4CAu, 0x478ABFF1u, 0xB6D093A2u, 0x2C9B3AACu, 0xDDC116FFu,
    0x91A9B54Bu, 0x60F39918u, 0xFAB83016u, 0x0BE21C45u, 0x29AEE660u, 0xD8F4CA33u,
    0x42BF633Du, 0xB3E54F6Eu, 0xFF8DECDAu, 0x0ED7C089u, 0x949C6987u, 0x65C645D4u,
    0x0C4D2EEFu, 0xFD1702BCu, 0x675CABB2u, 0x960687E1u, 0xDA6E2455u, 0x2B340806u,
    0xB17FA108u, 0x40258D5Bu, 0xF5E65542u, 0x04BC7911u, 0x9EF7D01Fu, 0x6FADFC4Cu,
    0x23C55FF8u, 0xD29F73ABu, 0x48D4DAA5u, 0xB98EF6F6u, 0xD0059DCDu, 0x215FB19Eu,
    0xBB141890u, 0x4A4E34C3u, 0x06269777u, 0xF77CBB24u, 0x6D37122Au, 0x9C6D3E79u,
    0xBE21C45Cu, 0x4F7BE80Fu, 0xD5304101u, 0x246A6D52u, 0x6802CEE6u, 0x9958E2B5u,
    0x03134BBBu, 0xF24967E8u, 0x9BC20CD3u, 0x6A982080u, 0xF0D3898Eu, 0x0189A5DDu,
    0x4DE10669u, 0xBCBB2A3Au, 0x26F08334u, 0xD7AAAF67u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class FenceMapping {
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
    ~FenceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x2B1ADE95u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0C8EAC3Du; k = (k << 15) | (k >> 17); k *= 0x0B5B47E1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x10F56158u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0C8EAC3Du; t = (t << 15) | (t >> 17); t *= 0x0B5B47E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x22653E19u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3D2F2BF5u; k = (k << 12) | (k >> 20); k *= 0xA9EC19C1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1460DA4Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3D2F2BF5u; t = (t << 12) | (t >> 20); t *= 0xA9EC19C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// CursorVecMt: 3-component vector helpers.
struct CursorVecMt { float x, y, z; };
inline CursorVecMt operator+(CursorVecMt a, CursorVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecMt operator-(CursorVecMt a, CursorVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecMt operator*(CursorVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecMt a, CursorVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecMt cross(CursorVecMt a, CursorVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecMt a) { return std::sqrt(dot(a, a)); }
inline CursorVecMt normalize(CursorVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecMt{0, 0, 0}; }
inline CursorVecMt lerp(CursorVecMt a, CursorVecMt b, float t) { return a + (b - a) * t; }

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMappingStable {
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
    ~AnchorMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
