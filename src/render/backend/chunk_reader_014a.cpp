// src/render/backend/chunk_reader_014a.cpp
// ath engine 41.30-beta -- render/backend
#include <algorithm>
#include <utility>
#include <cstddef>
#include <atomic>
#include <cstdlib>
#include <mutex>
#include <cstdint>
#include <cstring>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_014a = "41.30-beta";

// BucketTable: reflected CRC table for polynomial 0x0E1FD0CD.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x075B5602u, 0x0EB6AC04u, 0x09EDFA06u, 0x0152F993u, 0x0609AF91u,
    0x0FE45597u, 0x08BF0395u, 0x02A5F326u, 0x05FEA524u, 0x0C135F22u, 0x0B480920u,
    0x03F70AB5u, 0x04AC5CB7u, 0x0D41A6B1u, 0x0A1AF0B3u, 0x054BE64Cu, 0x0210B04Eu,
    0x0BFD4A48u, 0x0CA61C4Au, 0x04191FDFu, 0x034249DDu, 0x0AAFB3DBu, 0x0DF4E5D9u,
    0x07EE156Au, 0x00B54368u, 0x0958B96Eu, 0x0E03EF6Cu, 0x06BCECF9u, 0x01E7BAFBu,
    0x080A40FDu, 0x0F5116FFu, 0x0A97CC98u, 0x0DCC9A9Au, 0x0421609Cu, 0x037A369Eu,
    0x0BC5350Bu, 0x0C9E6309u, 0x0573990Fu, 0x0228CF0Du, 0x08323FBEu, 0x0F6969BCu,
    0x068493BAu, 0x01DFC5B8u, 0x0960C62Du, 0x0E3B902Fu, 0x07D66A29u, 0x008D3C2Bu,
    0x0FDC2AD4u, 0x08877CD6u, 0x016A86D0u, 0x0631D0D2u, 0x0E8ED347u, 0x09D58545u,
    0x00387F43u, 0x07632941u, 0x0D79D9F2u, 0x0A228FF0u, 0x03CF75F6u, 0x049423F4u,
    0x0C2B2061u, 0x0B707663u, 0x029D8C65u, 0x05C6DA67u, 0x091038ABu, 0x0E4B6EA9u,
    0x07A694AFu, 0x00FDC2ADu, 0x0842C138u, 0x0F19973Au, 0x06F46D3Cu, 0x01AF3B3Eu,
    0x0BB5CB8Du, 0x0CEE9D8Fu, 0x05036789u, 0x0258318Bu, 0x0AE7321Eu, 0x0DBC641Cu,
    0x04519E1Au, 0x030AC818u, 0x0C5BDEE7u, 0x0B0088E5u, 0x02ED72E3u, 0x05B624E1u,
    0x0D092774u, 0x0A527176u, 0x03BF8B70u, 0x04E4DD72u, 0x0EFE2DC1u, 0x09A57BC3u,
    0x004881C5u, 0x0713D7C7u, 0x0FACD452u, 0x08F78250u, 0x011A7856u, 0x06412E54u,
    0x0387F433u, 0x04DCA231u, 0x0D315837u, 0x0A6A0E35u, 0x02D50DA0u, 0x058E5BA2u,
    0x0C63A1A4u, 0x0B38F7A6u, 0x01220715u, 0x06795117u, 0x0F94AB11u, 0x08CFFD13u,
    0x0070FE86u, 0x072BA884u, 0x0EC65282u, 0x099D0480u, 0x06CC127Fu, 0x0197447Du,
    0x087ABE7Bu, 0x0F21E879u, 0x079EEBECu, 0x00C5BDEEu, 0x092847E8u, 0x0E7311EAu,
    0x0469E159u, 0x0332B75Bu, 0x0ADF4D5Du, 0x0D841B5Fu, 0x053B18CAu, 0x02604EC8u,
    0x0B8DB4CEu, 0x0CD6E2CCu, 0x0E1FD0CDu, 0x094486CFu, 0x00A97CC9u, 0x07F22ACBu,
    0x0F4D295Eu, 0x08167F5Cu, 0x01FB855Au, 0x06A0D358u, 0x0CBA23EBu, 0x0BE175E9u,
    0x020C8FEFu, 0x0557D9EDu, 0x0DE8DA78u, 0x0AB38C7Au, 0x035E767Cu, 0x0405207Eu,
    0x0B543681u, 0x0C0F6083u, 0x05E29A85u, 0x02B9CC87u, 0x0A06CF12u, 0x0D5D9910u,
    0x04B06316u, 0x03EB3514u, 0x09F1C5A7u, 0x0EAA93A5u, 0x074769A3u, 0x001C3FA1u,
    0x08A33C34u, 0x0FF86A36u, 0x06159030u, 0x014EC632u, 0x04881C55u, 0x03D34A57u,
    0x0A3EB051u, 0x0D65E653u, 0x05DAE5C6u, 0x0281B3C4u, 0x0B6C49C2u, 0x0C371FC0u,
    0x062DEF73u, 0x0176B971u, 0x089B4377u, 0x0FC01575u, 0x077F16E0u, 0x002440E2u,
    0x09C9BAE4u, 0x0E92ECE6u, 0x01C3FA19u, 0x0698AC1Bu, 0x0F75561Du, 0x082E001Fu,
    0x0091038Au, 0x07CA5588u, 0x0E27AF8Eu, 0x097CF98Cu, 0x0366093Fu, 0x043D5F3Du,
    0x0DD0A53Bu, 0x0A8BF339u, 0x0234F0ACu, 0x056FA6AEu, 0x0C825CA8u, 0x0BD90AAAu,
    0x070FE866u, 0x0054BE64u, 0x09B94462u, 0x0EE21260u, 0x065D11F5u, 0x010647F7u,
    0x08EBBDF1u, 0x0FB0EBF3u, 0x05AA1B40u, 0x02F14D42u, 0x0B1CB744u, 0x0C47E146u,
    0x04F8E2D3u, 0x03A3B4D1u, 0x0A4E4ED7u, 0x0D1518D5u, 0x02440E2Au, 0x051F5828u,
    0x0CF2A22Eu, 0x0BA9F42Cu, 0x0316F7B9u, 0x044DA1BBu, 0x0DA05BBDu, 0x0AFB0DBFu,
    0x00E1FD0Cu, 0x07BAAB0Eu, 0x0E575108u, 0x090C070Au, 0x01B3049Fu, 0x06E8529Du,
    0x0F05A89Bu, 0x085EFE99u, 0x0D9824FEu, 0x0AC372FCu, 0x032E88FAu, 0x0475DEF8u,
    0x0CCADD6Du, 0x0B918B6Fu, 0x027C7169u, 0x0527276Bu, 0x0F3DD7D8u, 0x086681DAu,
    0x018B7BDCu, 0x06D02DDEu, 0x0E6F2E4Bu, 0x09347849u, 0x00D9824Fu, 0x0782D44Du,
    0x08D3C2B2u, 0x0F8894B0u, 0x06656EB6u, 0x013E38B4u, 0x09813B21u, 0x0EDA6D23u,
    0x07379725u, 0x006CC127u, 0x0A763194u, 0x0D2D6796u, 0x04C09D90u, 0x039BCB92u,
    0x0B24C807u, 0x0C7F9E05u, 0x05926403u, 0x02C93201u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EntryModePacked : uint16_t {
    Resident = 0,
    Shared = 1,
    Authoritative = 2,
    Dynamic = 6,
    Retired = 4,
    Muted = 5,
    Clean = 7,
    Locked = 8,
    Occluded = 16,
    Stalled = 9,
    Interpolated = 20,
    Dirty = 11,
    Streaming = 24,
    Idle = 52,
    Awake = 14,
    Corrected = 15,
    Evicted = 17,
    Reliable = 18,
    Resolved = 36,
    Acked = 19,
    Late = 21,
    Sleeping = 42,
    None = 22,
    Faded = 23,
    Kinematic = 96,
    Culled = 25,
    OneShot = 26,
    Sensor = 108,
    Ducked = 28,
    Visible = 29
};
inline const char* toString(EntryModePacked v) {
    switch (v) {
        case EntryModePacked::Resident: return "Resident";
        case EntryModePacked::Shared: return "Shared";
        case EntryModePacked::Authoritative: return "Authoritative";
        case EntryModePacked::Dynamic: return "Dynamic";
        case EntryModePacked::Retired: return "Retired";
        case EntryModePacked::Muted: return "Muted";
        case EntryModePacked::Clean: return "Clean";
        case EntryModePacked::Locked: return "Locked";
        case EntryModePacked::Occluded: return "Occluded";
        case EntryModePacked::Stalled: return "Stalled";
        case EntryModePacked::Interpolated: return "Interpolated";
        case EntryModePacked::Dirty: return "Dirty";
        case EntryModePacked::Streaming: return "Streaming";
        case EntryModePacked::Idle: return "Idle";
        case EntryModePacked::Awake: return "Awake";
        case EntryModePacked::Corrected: return "Corrected";
        case EntryModePacked::Evicted: return "Evicted";
        case EntryModePacked::Reliable: return "Reliable";
        case EntryModePacked::Resolved: return "Resolved";
        case EntryModePacked::Acked: return "Acked";
        case EntryModePacked::Late: return "Late";
        case EntryModePacked::Sleeping: return "Sleeping";
        case EntryModePacked::None: return "None";
        case EntryModePacked::Faded: return "Faded";
        case EntryModePacked::Kinematic: return "Kinematic";
        case EntryModePacked::Culled: return "Culled";
        case EntryModePacked::OneShot: return "OneShot";
        case EntryModePacked::Sensor: return "Sensor";
        case EntryModePacked::Ducked: return "Ducked";
        case EntryModePacked::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::render
