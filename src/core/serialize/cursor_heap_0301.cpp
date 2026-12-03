// src/core/serialize/cursor_heap_0301.cpp
// ath engine 41.30-beta -- core/serialize
#include <cmath>
#include <new>
#include <mutex>
#include <cstdlib>
#include <cstddef>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <utility>
#include "ath/net/epoch_stream_0b87.h"

namespace ath::core {

static constexpr const char* kBuild_0301 = "41.30-beta";

// SocketVecFast: 3-component vector helpers.
struct SocketVecFast { float x, y, z; };
inline SocketVecFast operator+(SocketVecFast a, SocketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecFast operator-(SocketVecFast a, SocketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecFast operator*(SocketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecFast a, SocketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecFast cross(SocketVecFast a, SocketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecFast a) { return std::sqrt(dot(a, a)); }
inline SocketVecFast normalize(SocketVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecFast{0, 0, 0}; }
inline SocketVecFast lerp(SocketVecFast a, SocketVecFast b, float t) { return a + (b - a) * t; }

// EntryTableSparse: reflected CRC table for polynomial 0xDFE618ED.
static const uint32_t kEntryTableSparse[256] = {
    0x00000000u, 0x043F6495u, 0x087EC92Au, 0x0C41ADBFu, 0x10FD9254u, 0x14C2F6C1u,
    0x18835B7Eu, 0x1CBC3FEBu, 0x21FB24A8u, 0x25C4403Du, 0x2985ED82u, 0x2DBA8917u,
    0x3106B6FCu, 0x3539D269u, 0x39787FD6u, 0x3D471B43u, 0x43F64950u, 0x47C92DC5u,
    0x4B88807Au, 0x4FB7E4EFu, 0x530BDB04u, 0x5734BF91u, 0x5B75122Eu, 0x5F4A76BBu,
    0x620D6DF8u, 0x6632096Du, 0x6A73A4D2u, 0x6E4CC047u, 0x72F0FFACu, 0x76CF9B39u,
    0x7A8E3686u, 0x7EB15213u, 0x87EC92A0u, 0x83D3F635u, 0x8F925B8Au, 0x8BAD3F1Fu,
    0x971100F4u, 0x932E6461u, 0x9F6FC9DEu, 0x9B50AD4Bu, 0xA617B608u, 0xA228D29Du,
    0xAE697F22u, 0xAA561BB7u, 0xB6EA245Cu, 0xB2D540C9u, 0xBE94ED76u, 0xBAAB89E3u,
    0xC41ADBF0u, 0xC025BF65u, 0xCC6412DAu, 0xC85B764Fu, 0xD4E749A4u, 0xD0D82D31u,
    0xDC99808Eu, 0xD8A6E41Bu, 0xE5E1FF58u, 0xE1DE9BCDu, 0xED9F3672u, 0xE9A052E7u,
    0xF51C6D0Cu, 0xF1230999u, 0xFD62A426u, 0xF95DC0B3u, 0xB015149Bu, 0xB42A700Eu,
    0xB86BDDB1u, 0xBC54B924u, 0xA0E886CFu, 0xA4D7E25Au, 0xA8964FE5u, 0xACA92B70u,
    0x91EE3033u, 0x95D154A6u, 0x9990F919u, 0x9DAF9D8Cu, 0x8113A267u, 0x852CC6F2u,
    0x896D6B4Du, 0x8D520FD8u, 0xF3E35DCBu, 0xF7DC395Eu, 0xFB9D94E1u, 0xFFA2F074u,
    0xE31ECF9Fu, 0xE721AB0Au, 0xEB6006B5u, 0xEF5F6220u, 0xD2187963u, 0xD6271DF6u,
    0xDA66B049u, 0xDE59D4DCu, 0xC2E5EB37u, 0xC6DA8FA2u, 0xCA9B221Du, 0xCEA44688u,
    0x37F9863Bu, 0x33C6E2AEu, 0x3F874F11u, 0x3BB82B84u, 0x2704146Fu, 0x233B70FAu,
    0x2F7ADD45u, 0x2B45B9D0u, 0x1602A293u, 0x123DC606u, 0x1E7C6BB9u, 0x1A430F2Cu,
    0x06FF30C7u, 0x02C05452u, 0x0E81F9EDu, 0x0ABE9D78u, 0x740FCF6Bu, 0x7030ABFEu,
    0x7C710641u, 0x784E62D4u, 0x64F25D3Fu, 0x60CD39AAu, 0x6C8C9415u, 0x68B3F080u,
    0x55F4EBC3u, 0x51CB8F56u, 0x5D8A22E9u, 0x59B5467Cu, 0x45097997u, 0x41361D02u,
    0x4D77B0BDu, 0x4948D428u, 0xDFE618EDu, 0xDBD97C78u, 0xD798D1C7u, 0xD3A7B552u,
    0xCF1B8AB9u, 0xCB24EE2Cu, 0xC7654393u, 0xC35A2706u, 0xFE1D3C45u, 0xFA2258D0u,
    0xF663F56Fu, 0xF25C91FAu, 0xEEE0AE11u, 0xEADFCA84u, 0xE69E673Bu, 0xE2A103AEu,
    0x9C1051BDu, 0x982F3528u, 0x946E9897u, 0x9051FC02u, 0x8CEDC3E9u, 0x88D2A77Cu,
    0x84930AC3u, 0x80AC6E56u, 0xBDEB7515u, 0xB9D41180u, 0xB595BC3Fu, 0xB1AAD8AAu,
    0xAD16E741u, 0xA92983D4u, 0xA5682E6Bu, 0xA1574AFEu, 0x580A8A4Du, 0x5C35EED8u,
    0x50744367u, 0x544B27F2u, 0x48F71819u, 0x4CC87C8Cu, 0x4089D133u, 0x44B6B5A6u,
    0x79F1AEE5u, 0x7DCECA70u, 0x718F67CFu, 0x75B0035Au, 0x690C3CB1u, 0x6D335824u,
    0x6172F59Bu, 0x654D910Eu, 0x1BFCC31Du, 0x1FC3A788u, 0x13820A37u, 0x17BD6EA2u,
    0x0B015149u, 0x0F3E35DCu, 0x037F9863u, 0x0740FCF6u, 0x3A07E7B5u, 0x3E388320u,
    0x32792E9Fu, 0x36464A0Au, 0x2AFA75E1u, 0x2EC51174u, 0x2284BCCBu, 0x26BBD85Eu,
    0x6FF30C76u, 0x6BCC68E3u, 0x678DC55Cu, 0x63B2A1C9u, 0x7F0E9E22u, 0x7B31FAB7u,
    0x77705708u, 0x734F339Du, 0x4E0828DEu, 0x4A374C4Bu, 0x4676E1F4u, 0x42498561u,
    0x5EF5BA8Au, 0x5ACADE1Fu, 0x568B73A0u, 0x52B41735u, 0x2C054526u, 0x283A21B3u,
    0x247B8C0Cu, 0x2044E899u, 0x3CF8D772u, 0x38C7B3E7u, 0x34861E58u, 0x30B97ACDu,
    0x0DFE618Eu, 0x09C1051Bu, 0x0580A8A4u, 0x01BFCC31u, 0x1D03F3DAu, 0x193C974Fu,
    0x157D3AF0u, 0x11425E65u, 0xE81F9ED6u, 0xEC20FA43u, 0xE06157FCu, 0xE45E3369u,
    0xF8E20C82u, 0xFCDD6817u, 0xF09CC5A8u, 0xF4A3A13Du, 0xC9E4BA7Eu, 0xCDDBDEEBu,
    0xC19A7354u, 0xC5A517C1u, 0xD919282Au, 0xDD264CBFu, 0xD167E100u, 0xD5588595u,
    0xABE9D786u, 0xAFD6B313u, 0xA3971EACu, 0xA7A87A39u, 0xBB1445D2u, 0xBF2B2147u,
    0xB36A8CF8u, 0xB755E86Du, 0x8A12F32Eu, 0x8E2D97BBu, 0x826C3A04u, 0x86535E91u,
    0x9AEF617Au, 0x9ED005EFu, 0x9291A850u, 0x96AECCC5u,
};
inline uint32_t crcEntryTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
