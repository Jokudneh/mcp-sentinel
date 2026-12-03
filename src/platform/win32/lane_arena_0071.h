// src/platform/win32/lane_arena_0071.h
// ath engine 41.30-beta -- platform/win32
#pragma once
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <utility>
#include <memory>
#include <mutex>

namespace ath::platform {

static constexpr const char* kBuild_0071 = "41.30-beta";

// IslandMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingFast {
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
    ~IslandMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SpanMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class SpanMapping {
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
    ~SpanMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BoneTableFast: reflected CRC table for polynomial 0x8F47266D.
static const uint32_t kBoneTableFast[256] = {
    0x00000000u, 0x0759ABE6u, 0x0EB357CCu, 0x09EAFC2Au, 0x1D66AF98u, 0x1A3F047Eu,
    0x13D5F854u, 0x148C53B2u, 0x3ACD5F30u, 0x3D94F4D6u, 0x347E08FCu, 0x3327A31Au,
    0x27ABF0A8u, 0x20F25B4Eu, 0x2918A764u, 0x2E410C82u, 0x759ABE60u, 0x72C31586u,
    0x7B29E9ACu, 0x7C70424Au, 0x68FC11F8u, 0x6FA5BA1Eu, 0x664F4634u, 0x6116EDD2u,
    0x4F57E150u, 0x480E4AB6u, 0x41E4B69Cu, 0x46BD1D7Au, 0x52314EC8u, 0x5568E52Eu,
    0x5C821904u, 0x5BDBB2E2u, 0xEB357CC0u, 0xEC6CD726u, 0xE5862B0Cu, 0xE2DF80EAu,
    0xF653D358u, 0xF10A78BEu, 0xF8E08494u, 0xFFB92F72u, 0xD1F823F0u, 0xD6A18816u,
    0xDF4B743Cu, 0xD812DFDAu, 0xCC9E8C68u, 0xCBC7278Eu, 0xC22DDBA4u, 0xC5747042u,
    0x9EAFC2A0u, 0x99F66946u, 0x901C956Cu, 0x97453E8Au, 0x83C96D38u, 0x8490C6DEu,
    0x8D7A3AF4u, 0x8A239112u, 0xA4629D90u, 0xA33B3676u, 0xAAD1CA5Cu, 0xAD8861BAu,
    0xB9043208u, 0xBE5D99EEu, 0xB7B765C4u, 0xB0EECE22u, 0xC8E4B55Bu, 0xCFBD1EBDu,
    0xC657E297u, 0xC10E4971u, 0xD5821AC3u, 0xD2DBB125u, 0xDB314D0Fu, 0xDC68E6E9u,
    0xF229EA6Bu, 0xF570418Du, 0xFC9ABDA7u, 0xFBC31641u, 0xEF4F45F3u, 0xE816EE15u,
    0xE1FC123Fu, 0xE6A5B9D9u, 0xBD7E0B3Bu, 0xBA27A0DDu, 0xB3CD5CF7u, 0xB494F711u,
    0xA018A4A3u, 0xA7410F45u, 0xAEABF36Fu, 0xA9F25889u, 0x87B3540Bu, 0x80EAFFEDu,
    0x890003C7u, 0x8E59A821u, 0x9AD5FB93u, 0x9D8C5075u, 0x9466AC5Fu, 0x933F07B9u,
    0x23D1C99Bu, 0x2488627Du, 0x2D629E57u, 0x2A3B35B1u, 0x3EB76603u, 0x39EECDE5u,
    0x300431CFu, 0x375D9A29u, 0x191C96ABu, 0x1E453D4Du, 0x17AFC167u, 0x10F66A81u,
    0x047A3933u, 0x032392D5u, 0x0AC96EFFu, 0x0D90C519u, 0x564B77FBu, 0x5112DC1Du,
    0x58F82037u, 0x5FA18BD1u, 0x4B2DD863u, 0x4C747385u, 0x459E8FAFu, 0x42C72449u,
    0x6C8628CBu, 0x6BDF832Du, 0x62357F07u, 0x656CD4E1u, 0x71E08753u, 0x76B92CB5u,
    0x7F53D09Fu, 0x780A7B79u, 0x8F47266Du, 0x881E8D8Bu, 0x81F471A1u, 0x86ADDA47u,
    0x922189F5u, 0x95782213u, 0x9C92DE39u, 0x9BCB75DFu, 0xB58A795Du, 0xB2D3D2BBu,
    0xBB392E91u, 0xBC608577u, 0xA8ECD6C5u, 0xAFB57D23u, 0xA65F8109u, 0xA1062AEFu,
    0xFADD980Du, 0xFD8433EBu, 0xF46ECFC1u, 0xF3376427u, 0xE7BB3795u, 0xE0E29C73u,
    0xE9086059u, 0xEE51CBBFu, 0xC010C73Du, 0xC7496CDBu, 0xCEA390F1u, 0xC9FA3B17u,
    0xDD7668A5u, 0xDA2FC343u, 0xD3C53F69u, 0xD49C948Fu, 0x64725AADu, 0x632BF14Bu,
    0x6AC10D61u, 0x6D98A687u, 0x7914F535u, 0x7E4D5ED3u, 0x77A7A2F9u, 0x70FE091Fu,
    0x5EBF059Du, 0x59E6AE7Bu, 0x500C5251u, 0x5755F9B7u, 0x43D9AA05u, 0x448001E3u,
    0x4D6AFDC9u, 0x4A33562Fu, 0x11E8E4CDu, 0x16B14F2Bu, 0x1F5BB301u, 0x180218E7u,
    0x0C8E4B55u, 0x0BD7E0B3u, 0x023D1C99u, 0x0564B77Fu, 0x2B25BBFDu, 0x2C7C101Bu,
    0x2596EC31u, 0x22CF47D7u, 0x36431465u, 0x311ABF83u, 0x38F043A9u, 0x3FA9E84Fu,
    0x47A39336u, 0x40FA38D0u, 0x4910C4FAu, 0x4E496F1Cu, 0x5AC53CAEu, 0x5D9C9748u,
    0x54766B62u, 0x532FC084u, 0x7D6ECC06u, 0x7A3767E0u, 0x73DD9BCAu, 0x7484302Cu,
    0x6008639Eu, 0x6751C878u, 0x6EBB3452u, 0x69E29FB4u, 0x32392D56u, 0x356086B0u,
    0x3C8A7A9Au, 0x3BD3D17Cu, 0x2F5F82CEu, 0x28062928u, 0x21ECD502u, 0x26B57EE4u,
    0x08F47266u, 0x0FADD980u, 0x064725AAu, 0x011E8E4Cu, 0x1592DDFEu, 0x12CB7618u,
    0x1B218A32u, 0x1C7821D4u, 0xAC96EFF6u, 0xABCF4410u, 0xA225B83Au, 0xA57C13DCu,
    0xB1F0406Eu, 0xB6A9EB88u, 0xBF4317A2u, 0xB81ABC44u, 0x965BB0C6u, 0x91021B20u,
    0x98E8E70Au, 0x9FB14CECu, 0x8B3D1F5Eu, 0x8C64B4B8u, 0x858E4892u, 0x82D7E374u,
    0xD90C5196u, 0xDE55FA70u, 0xD7BF065Au, 0xD0E6ADBCu, 0xC46AFE0Eu, 0xC33355E8u,
    0xCAD9A9C2u, 0xCD800224u, 0xE3C10EA6u, 0xE498A540u, 0xED72596Au, 0xEA2BF28Cu,
    0xFEA7A13Eu, 0xF9FE0AD8u, 0xF014F6F2u, 0xF74D5D14u,
};
inline uint32_t crcBoneTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
