// src/platform/posix/island_planner_0367.inl
// ath engine 41.30-beta -- platform/posix
#include <vector>
#include <cmath>
#include <cstring>
#include <array>
#include <functional>
#include <condition_variable>
#include <string>
#include <atomic>
#include "ath/net/entry_pool_074f.h"
#include "ath/ui/socket_filter_030e.h"

namespace ath::platform {

static constexpr const char* kBuild_0367 = "41.30-beta";

// IslandTableLite: reflected CRC table for polynomial 0x64872E79.
static const uint32_t kIslandTableLite[256] = {
    0x00000000u, 0x52F3E034u, 0x6CE99C9Bu, 0x3E1A7CAFu, 0x10DD65C5u, 0x422E85F1u,
    0x7C34F95Eu, 0x2EC7196Au, 0x21BACB8Au, 0x73492BBEu, 0x4D535711u, 0x1FA0B725u,
    0x3167AE4Fu, 0x63944E7Bu, 0x5D8E32D4u, 0x0F7DD2E0u, 0x43759714u, 0x11867720u,
    0x2F9C0B8Fu, 0x7D6FEBBBu, 0x53A8F2D1u, 0x015B12E5u, 0x3F416E4Au, 0x6DB28E7Eu,
    0x62CF5C9Eu, 0x303CBCAAu, 0x0E26C005u, 0x5CD52031u, 0x7212395Bu, 0x20E1D96Fu,
    0x1EFBA5C0u, 0x4C0845F4u, 0x4FE572DBu, 0x1D1692EFu, 0x230CEE40u, 0x71FF0E74u,
    0x5F38171Eu, 0x0DCBF72Au, 0x33D18B85u, 0x61226BB1u, 0x6E5FB951u, 0x3CAC5965u,
    0x02B625CAu, 0x5045C5FEu, 0x7E82DC94u, 0x2C713CA0u, 0x126B400Fu, 0x4098A03Bu,
    0x0C90E5CFu, 0x5E6305FBu, 0x60797954u, 0x328A9960u, 0x1C4D800Au, 0x4EBE603Eu,
    0x70A41C91u, 0x2257FCA5u, 0x2D2A2E45u, 0x7FD9CE71u, 0x41C3B2DEu, 0x133052EAu,
    0x3DF74B80u, 0x6F04ABB4u, 0x511ED71Bu, 0x03ED372Fu, 0x56C4B945u, 0x04375971u,
    0x3A2D25DEu, 0x68DEC5EAu, 0x4619DC80u, 0x14EA3CB4u, 0x2AF0401Bu, 0x7803A02Fu,
    0x777E72CFu, 0x258D92FBu, 0x1B97EE54u, 0x49640E60u, 0x67A3170Au, 0x3550F73Eu,
    0x0B4A8B91u, 0x59B96BA5u, 0x15B12E51u, 0x4742CE65u, 0x7958B2CAu, 0x2BAB52FEu,
    0x056C4B94u, 0x579FABA0u, 0x6985D70Fu, 0x3B76373Bu, 0x340BE5DBu, 0x66F805EFu,
    0x58E27940u, 0x0A119974u, 0x24D6801Eu, 0x7625602Au, 0x483F1C85u, 0x1ACCFCB1u,
    0x1921CB9Eu, 0x4BD22BAAu, 0x75C85705u, 0x273BB731u, 0x09FCAE5Bu, 0x5B0F4E6Fu,
    0x651532C0u, 0x37E6D2F4u, 0x389B0014u, 0x6A68E020u, 0x54729C8Fu, 0x06817CBBu,
    0x284665D1u, 0x7AB585E5u, 0x44AFF94Au, 0x165C197Eu, 0x5A545C8Au, 0x08A7BCBEu,
    0x36BDC011u, 0x644E2025u, 0x4A89394Fu, 0x187AD97Bu, 0x2660A5D4u, 0x749345E0u,
    0x7BEE9700u, 0x291D7734u, 0x17070B9Bu, 0x45F4EBAFu, 0x6B33F2C5u, 0x39C012F1u,
    0x07DA6E5Eu, 0x55298E6Au, 0x64872E79u, 0x3674CE4Du, 0x086EB2E2u, 0x5A9D52D6u,
    0x745A4BBCu, 0x26A9AB88u, 0x18B3D727u, 0x4A403713u, 0x453DE5F3u, 0x17CE05C7u,
    0x29D47968u, 0x7B27995Cu, 0x55E08036u, 0x07136002u, 0x39091CADu, 0x6BFAFC99u,
    0x27F2B96Du, 0x75015959u, 0x4B1B25F6u, 0x19E8C5C2u, 0x372FDCA8u, 0x65DC3C9Cu,
    0x5BC64033u, 0x0935A007u, 0x064872E7u, 0x54BB92D3u, 0x6AA1EE7Cu, 0x38520E48u,
    0x16951722u, 0x4466F716u, 0x7A7C8BB9u, 0x288F6B8Du, 0x2B625CA2u, 0x7991BC96u,
    0x478BC039u, 0x1578200Du, 0x3BBF3967u, 0x694CD953u, 0x5756A5FCu, 0x05A545C8u,
    0x0AD89728u, 0x582B771Cu, 0x66310BB3u, 0x34C2EB87u, 0x1A05F2EDu, 0x48F612D9u,
    0x76EC6E76u, 0x241F8E42u, 0x6817CBB6u, 0x3AE42B82u, 0x04FE572Du, 0x560DB719u,
    0x78CAAE73u, 0x2A394E47u, 0x142332E8u, 0x46D0D2DCu, 0x49AD003Cu, 0x1B5EE008u,
    0x25449CA7u, 0x77B77C93u, 0x597065F9u, 0x0B8385CDu, 0x3599F962u, 0x676A1956u,
    0x3243973Cu, 0x60B07708u, 0x5EAA0BA7u, 0x0C59EB93u, 0x229EF2F9u, 0x706D12CDu,
    0x4E776E62u, 0x1C848E56u, 0x13F95CB6u, 0x410ABC82u, 0x7F10C02Du, 0x2DE32019u,
    0x03243973u, 0x51D7D947u, 0x6FCDA5E8u, 0x3D3E45DCu, 0x71360028u, 0x23C5E01Cu,
    0x1DDF9CB3u, 0x4F2C7C87u, 0x61EB65EDu, 0x331885D9u, 0x0D02F976u, 0x5FF11942u,
    0x508CCBA2u, 0x027F2B96u, 0x3C655739u, 0x6E96B70Du, 0x4051AE67u, 0x12A24E53u,
    0x2CB832FCu, 0x7E4BD2C8u, 0x7DA6E5E7u, 0x2F5505D3u, 0x114F797Cu, 0x43BC9948u,
    0x6D7B8022u, 0x3F886016u, 0x01921CB9u, 0x5361FC8Du, 0x5C1C2E6Du, 0x0EEFCE59u,
    0x30F5B2F6u, 0x620652C2u, 0x4CC14BA8u, 0x1E32AB9Cu, 0x2028D733u, 0x72DB3707u,
    0x3ED372F3u, 0x6C2092C7u, 0x523AEE68u, 0x00C90E5Cu, 0x2E0E1736u, 0x7CFDF702u,
    0x42E78BADu, 0x10146B99u, 0x1F69B979u, 0x4D9A594Du, 0x738025E2u, 0x2173C5D6u,
    0x0FB4DCBCu, 0x5D473C88u, 0x635D4027u, 0x31AEA013u,
};
inline uint32_t crcIslandTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x746A85A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF8427AC3u; k = (k << 11) | (k >> 21); k *= 0xD637FCBFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x70067B97u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF8427AC3u; t = (t << 11) | (t >> 21); t *= 0xD637FCBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMapping {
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
    ~CellMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputSinkEx: ring of formatted log records; oldest overwritten when full.
class InputSinkEx {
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

// AnchorSinkSparse: ring of formatted log records; oldest overwritten when full.
class AnchorSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class BatchMapping {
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
    ~BatchMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SocketSinkShared: ring of formatted log records; oldest overwritten when full.
class SocketSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMapping {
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
    ~LayerMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMapping {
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
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSinkLocal: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLocal {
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

// FrameMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class FrameMapping {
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
    ~FrameMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TileMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMapping {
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
    ~TileMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ProbeMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMappingLite {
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
    ~ProbeMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTicketMixStable(const void* data, size_t n, uint32_t seed = 0x3189A5B8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD95C0409u; k = (k << 16) | (k >> 16); k *= 0x35EF411Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1807A670u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD95C0409u; t = (t << 16) | (t >> 16); t *= 0x35EF411Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMappingDense {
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
    ~TileMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class InputMappingPacked {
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
    ~InputMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x0A18133Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x157C5657u; k = (k << 16) | (k >> 16); k *= 0x1C823EE7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB33BA808u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x157C5657u; t = (t << 16) | (t >> 16); t *= 0x1C823EE7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketTableDense: reflected CRC table for polynomial 0x375E5EBF.
static const uint32_t kTicketTableDense[256] = {
    0x00000000u, 0x37ED9B78u, 0x01678B8Fu, 0x368A10F7u, 0x02CF171Eu, 0x35228C66u,
    0x03A89C91u, 0x344507E9u, 0x059E2E3Cu, 0x3273B544u, 0x04F9A5B3u, 0x33143ECBu,
    0x07513922u, 0x30BCA25Au, 0x0636B2ADu, 0x31DB29D5u, 0x0B3C5C78u, 0x3CD1C700u,
    0x0A5BD7F7u, 0x3DB64C8Fu, 0x09F34B66u, 0x3E1ED01Eu, 0x0894C0E9u, 0x3F795B91u,
    0x0EA27244u, 0x394FE93Cu, 0x0FC5F9CBu, 0x382862B3u, 0x0C6D655Au, 0x3B80FE22u,
    0x0D0AEED5u, 0x3AE775ADu, 0x1678B8F0u, 0x21952388u, 0x171F337Fu, 0x20F2A807u,
    0x14B7AFEEu, 0x235A3496u, 0x15D02461u, 0x223DBF19u, 0x13E696CCu, 0x240B0DB4u,
    0x12811D43u, 0x256C863Bu, 0x112981D2u, 0x26C41AAAu, 0x104E0A5Du, 0x27A39125u,
    0x1D44E488u, 0x2AA97FF0u, 0x1C236F07u, 0x2BCEF47Fu, 0x1F8BF396u, 0x286668EEu,
    0x1EEC7819u, 0x2901E361u, 0x18DACAB4u, 0x2F3751CCu, 0x19BD413Bu, 0x2E50DA43u,
    0x1A15DDAAu, 0x2DF846D2u, 0x1B725625u, 0x2C9FCD5Du, 0x2CF171E0u, 0x1B1CEA98u,
    0x2D96FA6Fu, 0x1A7B6117u, 0x2E3E66FEu, 0x19D3FD86u, 0x2F59ED71u, 0x18B47609u,
    0x296F5FDCu, 0x1E82C4A4u, 0x2808D453u, 0x1FE54F2Bu, 0x2BA048C2u, 0x1C4DD3BAu,
    0x2AC7C34Du, 0x1D2A5835u, 0x27CD2D98u, 0x1020B6E0u, 0x26AAA617u, 0x11473D6Fu,
    0x25023A86u, 0x12EFA1FEu, 0x2465B109u, 0x13882A71u, 0x225303A4u, 0x15BE98DCu,
    0x2334882Bu, 0x14D91353u, 0x209C14BAu, 0x17718FC2u, 0x21FB9F35u, 0x1616044Du,
    0x3A89C910u, 0x0D645268u, 0x3BEE429Fu, 0x0C03D9E7u, 0x3846DE0Eu, 0x0FAB4576u,
    0x39215581u, 0x0ECCCEF9u, 0x3F17E72Cu, 0x08FA7C54u, 0x3E706CA3u, 0x099DF7DBu,
    0x3DD8F032u, 0x0A356B4Au, 0x3CBF7BBDu, 0x0B52E0C5u, 0x31B59568u, 0x06580E10u,
    0x30D21EE7u, 0x073F859Fu, 0x337A8276u, 0x0497190Eu, 0x321D09F9u, 0x05F09281u,
    0x342BBB54u, 0x03C6202Cu, 0x354C30DBu, 0x02A1ABA3u, 0x36E4AC4Au, 0x01093732u,
    0x378327C5u, 0x006EBCBDu, 0x375E5EBFu, 0x00B3C5C7u, 0x3639D530u, 0x01D44E48u,
    0x359149A1u, 0x027CD2D9u, 0x34F6C22Eu, 0x031B5956u, 0x32C07083u, 0x052DEBFBu,
    0x33A7FB0Cu, 0x044A6074u, 0x300F679Du, 0x07E2FCE5u, 0x3168EC12u, 0x0685776Au,
    0x3C6202C7u, 0x0B8F99BFu, 0x3D058948u, 0x0AE81230u, 0x3EAD15D9u, 0x09408EA1u,
    0x3FCA9E56u, 0x0827052Eu, 0x39FC2CFBu, 0x0E11B783u, 0x389BA774u, 0x0F763C0Cu,
    0x3B333BE5u, 0x0CDEA09Du, 0x3A54B06Au, 0x0DB92B12u, 0x2126E64Fu, 0x16CB7D37u,
    0x20416DC0u, 0x17ACF6B8u, 0x23E9F151u, 0x14046A29u, 0x228E7ADEu, 0x1563E1A6u,
    0x24B8C873u, 0x1355530Bu, 0x25DF43FCu, 0x1232D884u, 0x2677DF6Du, 0x119A4415u,
    0x271054E2u, 0x10FDCF9Au, 0x2A1ABA37u, 0x1DF7214Fu, 0x2B7D31B8u, 0x1C90AAC0u,
    0x28D5AD29u, 0x1F383651u, 0x29B226A6u, 0x1E5FBDDEu, 0x2F84940Bu, 0x18690F73u,
    0x2EE31F84u, 0x190E84FCu, 0x2D4B8315u, 0x1AA6186Du, 0x2C2C089Au, 0x1BC193E2u,
    0x1BAF2F5Fu, 0x2C42B427u, 0x1AC8A4D0u, 0x2D253FA8u, 0x19603841u, 0x2E8DA339u,
    0x1807B3CEu, 0x2FEA28B6u, 0x1E310163u, 0x29DC9A1Bu, 0x1F568AECu, 0x28BB1194u,
    0x1CFE167Du, 0x2B138D05u, 0x1D999DF2u, 0x2A74068Au, 0x10937327u, 0x277EE85Fu,
    0x11F4F8A8u, 0x261963D0u, 0x125C6439u, 0x25B1FF41u, 0x133BEFB6u, 0x24D674CEu,
    0x150D5D1Bu, 0x22E0C663u, 0x146AD694u, 0x23874DECu, 0x17C24A05u, 0x202FD17Du,
    0x16A5C18Au, 0x21485AF2u, 0x0DD797AFu, 0x3A3A0CD7u, 0x0CB01C20u, 0x3B5D8758u,
    0x0F1880B1u, 0x38F51BC9u, 0x0E7F0B3Eu, 0x39929046u, 0x0849B993u, 0x3FA422EBu,
    0x092E321Cu, 0x3EC3A964u, 0x0A86AE8Du, 0x3D6B35F5u, 0x0BE12502u, 0x3C0CBE7Au,
    0x06EBCBD7u, 0x310650AFu, 0x078C4058u, 0x3061DB20u, 0x0424DCC9u, 0x33C947B1u,
    0x05435746u, 0x32AECC3Eu, 0x0375E5EBu, 0x34987E93u, 0x02126E64u, 0x35FFF51Cu,
    0x01BAF2F5u, 0x3657698Du, 0x00DD797Au, 0x3730E202u,
};
inline uint32_t crcTicketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
