// src/platform/posix/voice_planner_058e.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <cstddef>
#include <mutex>
#include <new>
#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <cmath>
#include <memory>
#include "ath/audio/entry_heap_03af.h"

namespace ath::platform {

static constexpr const char* kBuild_058e = "41.30-beta";

inline uint32_t hashSlotMixStable(const void* data, size_t n, uint32_t seed = 0x4FFF5580u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x008FB60Bu; k = (k << 12) | (k >> 20); k *= 0x7888CF8Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF72299E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x008FB60Bu; t = (t << 12) | (t >> 20); t *= 0x7888CF8Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMixOrdered(const void* data, size_t n, uint32_t seed = 0x84C387DCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x28BF274Fu; k = (k << 15) | (k >> 17); k *= 0x059320E5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA9A91E43u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x28BF274Fu; t = (t << 15) | (t >> 17); t *= 0x059320E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketSinkFast: ring of formatted log records; oldest overwritten when full.
class TicketSinkFast {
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

inline uint32_t hashTileMixMt(const void* data, size_t n, uint32_t seed = 0x63CDE47Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB8CEA243u; k = (k << 12) | (k >> 20); k *= 0x50A72707u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x411E665Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB8CEA243u; t = (t << 12) | (t >> 20); t *= 0x50A72707u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMapping {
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
    ~TicketMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashPixelMixSparse(const void* data, size_t n, uint32_t seed = 0x3DE39229u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD0CCF4EBu; k = (k << 14) | (k >> 18); k *= 0xFFD43651u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4FEA9190u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD0CCF4EBu; t = (t << 14) | (t >> 18); t *= 0xFFD43651u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceTable: reflected CRC table for polynomial 0x567DB475.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x615555C6u, 0x6E51C367u, 0x0F0496A1u, 0x7058EE25u, 0x110DBBE3u,
    0x1E092D42u, 0x7F5C7884u, 0x4C4AB4A1u, 0x2D1FE167u, 0x221B77C6u, 0x434E2200u,
    0x3C125A84u, 0x5D470F42u, 0x524399E3u, 0x3316CC25u, 0x346E01A9u, 0x553B546Fu,
    0x5A3FC2CEu, 0x3B6A9708u, 0x4436EF8Cu, 0x2563BA4Au, 0x2A672CEBu, 0x4B32792Du,
    0x7824B508u, 0x1971E0CEu, 0x1675766Fu, 0x772023A9u, 0x087C5B2Du, 0x69290EEBu,
    0x662D984Au, 0x0778CD8Cu, 0x68DC0352u, 0x09895694u, 0x068DC035u, 0x67D895F3u,
    0x1884ED77u, 0x79D1B8B1u, 0x76D52E10u, 0x17807BD6u, 0x2496B7F3u, 0x45C3E235u,
    0x4AC77494u, 0x2B922152u, 0x54CE59D6u, 0x359B0C10u, 0x3A9F9AB1u, 0x5BCACF77u,
    0x5CB202FBu, 0x3DE7573Du, 0x32E3C19Cu, 0x53B6945Au, 0x2CEAECDEu, 0x4DBFB918u,
    0x42BB2FB9u, 0x23EE7A7Fu, 0x10F8B65Au, 0x71ADE39Cu, 0x7EA9753Du, 0x1FFC20FBu,
    0x60A0587Fu, 0x01F50DB9u, 0x0EF19B18u, 0x6FA4CEDEu, 0x7D436E4Fu, 0x1C163B89u,
    0x1312AD28u, 0x7247F8EEu, 0x0D1B806Au, 0x6C4ED5ACu, 0x634A430Du, 0x021F16CBu,
    0x3109DAEEu, 0x505C8F28u, 0x5F581989u, 0x3E0D4C4Fu, 0x415134CBu, 0x2004610Du,
    0x2F00F7ACu, 0x4E55A26Au, 0x492D6FE6u, 0x28783A20u, 0x277CAC81u, 0x4629F947u,
    0x397581C3u, 0x5820D405u, 0x572442A4u, 0x36711762u, 0x0567DB47u, 0x64328E81u,
    0x6B361820u, 0x0A634DE6u, 0x753F3562u, 0x146A60A4u, 0x1B6EF605u, 0x7A3BA3C3u,
    0x159F6D1Du, 0x74CA38DBu, 0x7BCEAE7Au, 0x1A9BFBBCu, 0x65C78338u, 0x0492D6FEu,
    0x0B96405Fu, 0x6AC31599u, 0x59D5D9BCu, 0x38808C7Au, 0x37841ADBu, 0x56D14F1Du,
    0x298D3799u, 0x48D8625Fu, 0x47DCF4FEu, 0x2689A138u, 0x21F16CB4u, 0x40A43972u,
    0x4FA0AFD3u, 0x2EF5FA15u, 0x51A98291u, 0x30FCD757u, 0x3FF841F6u, 0x5EAD1430u,
    0x6DBBD815u, 0x0CEE8DD3u, 0x03EA1B72u, 0x62BF4EB4u, 0x1DE33630u, 0x7CB663F6u,
    0x73B2F557u, 0x12E7A091u, 0x567DB475u, 0x3728E1B3u, 0x382C7712u, 0x597922D4u,
    0x26255A50u, 0x47700F96u, 0x48749937u, 0x2921CCF1u, 0x1A3700D4u, 0x7B625512u,
    0x7466C3B3u, 0x15339675u, 0x6A6FEEF1u, 0x0B3ABB37u, 0x043E2D96u, 0x656B7850u,
    0x6213B5DCu, 0x0346E01Au, 0x0C4276BBu, 0x6D17237Du, 0x124B5BF9u, 0x731E0E3Fu,
    0x7C1A989Eu, 0x1D4FCD58u, 0x2E59017Du, 0x4F0C54BBu, 0x4008C21Au, 0x215D97DCu,
    0x5E01EF58u, 0x3F54BA9Eu, 0x30502C3Fu, 0x510579F9u, 0x3EA1B727u, 0x5FF4E2E1u,
    0x50F07440u, 0x31A52186u, 0x4EF95902u, 0x2FAC0CC4u, 0x20A89A65u, 0x41FDCFA3u,
    0x72EB0386u, 0x13BE5640u, 0x1CBAC0E1u, 0x7DEF9527u, 0x02B3EDA3u, 0x63E6B865u,
    0x6CE22EC4u, 0x0DB77B02u, 0x0ACFB68Eu, 0x6B9AE348u, 0x649E75E9u, 0x05CB202Fu,
    0x7A9758ABu, 0x1BC20D6Du, 0x14C69BCCu, 0x7593CE0Au, 0x4685022Fu, 0x27D057E9u,
    0x28D4C148u, 0x4981948Eu, 0x36DDEC0Au, 0x5788B9CCu, 0x588C2F6Du, 0x39D97AABu,
    0x2B3EDA3Au, 0x4A6B8FFCu, 0x456F195Du, 0x243A4C9Bu, 0x5B66341Fu, 0x3A3361D9u,
    0x3537F778u, 0x5462A2BEu, 0x67746E9Bu, 0x06213B5Du, 0x0925ADFCu, 0x6870F83Au,
    0x172C80BEu, 0x7679D578u, 0x797D43D9u, 0x1828161Fu, 0x1F50DB93u, 0x7E058E55u,
    0x710118F4u, 0x10544D32u, 0x6F0835B6u, 0x0E5D6070u, 0x0159F6D1u, 0x600CA317u,
    0x531A6F32u, 0x324F3AF4u, 0x3D4BAC55u, 0x5C1EF993u, 0x23428117u, 0x4217D4D1u,
    0x4D134270u, 0x2C4617B6u, 0x43E2D968u, 0x22B78CAEu, 0x2DB31A0Fu, 0x4CE64FC9u,
    0x33BA374Du, 0x52EF628Bu, 0x5DEBF42Au, 0x3CBEA1ECu, 0x0FA86DC9u, 0x6EFD380Fu,
    0x61F9AEAEu, 0x00ACFB68u, 0x7FF083ECu, 0x1EA5D62Au, 0x11A1408Bu, 0x70F4154Du,
    0x778CD8C1u, 0x16D98D07u, 0x19DD1BA6u, 0x78884E60u, 0x07D436E4u, 0x66816322u,
    0x6985F583u, 0x08D0A045u, 0x3BC66C60u, 0x5A9339A6u, 0x5597AF07u, 0x34C2FAC1u,
    0x4B9E8245u, 0x2ACBD783u, 0x25CF4122u, 0x449A14E4u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
