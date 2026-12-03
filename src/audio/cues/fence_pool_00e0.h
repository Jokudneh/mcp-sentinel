// src/audio/cues/fence_pool_00e0.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <thread>
#include <vector>
#include <utility>
#include <cmath>
#include <cstring>

namespace ath::audio {

static constexpr const char* kBuild_00e0 = "41.30-beta";

// PixelTable: reflected CRC table for polynomial 0x80BEAAFB.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0xEBC63869u, 0xD6F12525u, 0x3D371D4Cu, 0xAC9F1FBDu, 0x475927D4u,
    0x7A6E3A98u, 0x91A802F1u, 0x58436A8Du, 0xB38552E4u, 0x8EB24FA8u, 0x657477C1u,
    0xF4DC7530u, 0x1F1A4D59u, 0x222D5015u, 0xC9EB687Cu, 0xB086D51Au, 0x5B40ED73u,
    0x6677F03Fu, 0x8DB1C856u, 0x1C19CAA7u, 0xF7DFF2CEu, 0xCAE8EF82u, 0x212ED7EBu,
    0xE8C5BF97u, 0x030387FEu, 0x3E349AB2u, 0xD5F2A2DBu, 0x445AA02Au, 0xAF9C9843u,
    0x92AB850Fu, 0x796DBD66u, 0x6070FFC3u, 0x8BB6C7AAu, 0xB681DAE6u, 0x5D47E28Fu,
    0xCCEFE07Eu, 0x2729D817u, 0x1A1EC55Bu, 0xF1D8FD32u, 0x3833954Eu, 0xD3F5AD27u,
    0xEEC2B06Bu, 0x05048802u, 0x94AC8AF3u, 0x7F6AB29Au, 0x425DAFD6u, 0xA99B97BFu,
    0xD0F62AD9u, 0x3B3012B0u, 0x06070FFCu, 0xEDC13795u, 0x7C693564u, 0x97AF0D0Du,
    0xAA981041u, 0x415E2828u, 0x88B54054u, 0x6373783Du, 0x5E446571u, 0xB5825D18u,
    0x242A5FE9u, 0xCFEC6780u, 0xF2DB7ACCu, 0x191D42A5u, 0xC0E1FF86u, 0x2B27C7EFu,
    0x1610DAA3u, 0xFDD6E2CAu, 0x6C7EE03Bu, 0x87B8D852u, 0xBA8FC51Eu, 0x5149FD77u,
    0x98A2950Bu, 0x7364AD62u, 0x4E53B02Eu, 0xA5958847u, 0x343D8AB6u, 0xDFFBB2DFu,
    0xE2CCAF93u, 0x090A97FAu, 0x70672A9Cu, 0x9BA112F5u, 0xA6960FB9u, 0x4D5037D0u,
    0xDCF83521u, 0x373E0D48u, 0x0A091004u, 0xE1CF286Du, 0x28244011u, 0xC3E27878u,
    0xFED56534u, 0x15135D5Du, 0x84BB5FACu, 0x6F7D67C5u, 0x524A7A89u, 0xB98C42E0u,
    0xA0910045u, 0x4B57382Cu, 0x76602560u, 0x9DA61D09u, 0x0C0E1FF8u, 0xE7C82791u,
    0xDAFF3ADDu, 0x313902B4u, 0xF8D26AC8u, 0x131452A1u, 0x2E234FEDu, 0xC5E57784u,
    0x544D7575u, 0xBF8B4D1Cu, 0x82BC5050u, 0x697A6839u, 0x1017D55Fu, 0xFBD1ED36u,
    0xC6E6F07Au, 0x2D20C813u, 0xBC88CAE2u, 0x574EF28Bu, 0x6A79EFC7u, 0x81BFD7AEu,
    0x4854BFD2u, 0xA39287BBu, 0x9EA59AF7u, 0x7563A29Eu, 0xE4CBA06Fu, 0x0F0D9806u,
    0x323A854Au, 0xD9FCBD23u, 0x80BEAAFBu, 0x6B789292u, 0x564F8FDEu, 0xBD89B7B7u,
    0x2C21B546u, 0xC7E78D2Fu, 0xFAD09063u, 0x1116A80Au, 0xD8FDC076u, 0x333BF81Fu,
    0x0E0CE553u, 0xE5CADD3Au, 0x7462DFCBu, 0x9FA4E7A2u, 0xA293FAEEu, 0x4955C287u,
    0x30387FE1u, 0xDBFE4788u, 0xE6C95AC4u, 0x0D0F62ADu, 0x9CA7605Cu, 0x77615835u,
    0x4A564579u, 0xA1907D10u, 0x687B156Cu, 0x83BD2D05u, 0xBE8A3049u, 0x554C0820u,
    0xC4E40AD1u, 0x2F2232B8u, 0x12152FF4u, 0xF9D3179Du, 0xE0CE5538u, 0x0B086D51u,
    0x363F701Du, 0xDDF94874u, 0x4C514A85u, 0xA79772ECu, 0x9AA06FA0u, 0x716657C9u,
    0xB88D3FB5u, 0x534B07DCu, 0x6E7C1A90u, 0x85BA22F9u, 0x14122008u, 0xFFD41861u,
    0xC2E3052Du, 0x29253D44u, 0x50488022u, 0xBB8EB84Bu, 0x86B9A507u, 0x6D7F9D6Eu,
    0xFCD79F9Fu, 0x1711A7F6u, 0x2A26BABAu, 0xC1E082D3u, 0x080BEAAFu, 0xE3CDD2C6u,
    0xDEFACF8Au, 0x353CF7E3u, 0xA494F512u, 0x4F52CD7Bu, 0x7265D037u, 0x99A3E85Eu,
    0x405F557Du, 0xAB996D14u, 0x96AE7058u, 0x7D684831u, 0xECC04AC0u, 0x070672A9u,
    0x3A316FE5u, 0xD1F7578Cu, 0x181C3FF0u, 0xF3DA0799u, 0xCEED1AD5u, 0x252B22BCu,
    0xB483204Du, 0x5F451824u, 0x62720568u, 0x89B43D01u, 0xF0D98067u, 0x1B1FB80Eu,
    0x2628A542u, 0xCDEE9D2Bu, 0x5C469FDAu, 0xB780A7B3u, 0x8AB7BAFFu, 0x61718296u,
    0xA89AEAEAu, 0x435CD283u, 0x7E6BCFCFu, 0x95ADF7A6u, 0x0405F557u, 0xEFC3CD3Eu,
    0xD2F4D072u, 0x3932E81Bu, 0x202FAABEu, 0xCBE992D7u, 0xF6DE8F9Bu, 0x1D18B7F2u,
    0x8CB0B503u, 0x67768D6Au, 0x5A419026u, 0xB187A84Fu, 0x786CC033u, 0x93AAF85Au,
    0xAE9DE516u, 0x455BDD7Fu, 0xD4F3DF8Eu, 0x3F35E7E7u, 0x0202FAABu, 0xE9C4C2C2u,
    0x90A97FA4u, 0x7B6F47CDu, 0x46585A81u, 0xAD9E62E8u, 0x3C366019u, 0xD7F05870u,
    0xEAC7453Cu, 0x01017D55u, 0xC8EA1529u, 0x232C2D40u, 0x1E1B300Cu, 0xF5DD0865u,
    0x64750A94u, 0x8FB332FDu, 0xB2842FB1u, 0x594217D8u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphCursorLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class GlyphCursorLinear {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class CellState : uint16_t {
    Predicted = 0,
    Authoritative = 4,
    Active = 2,
    Pending = 12,
    Kinematic = 5,
    Occluded = 10,
    Faded = 24,
    Visible = 14,
    Sequenced = 32,
    Unique = 18,
    Retired = 40,
    Staged = 11,
    Sleeping = 13,
    Looping = 26,
    Idle = 56,
    Shared = 60,
    Resident = 16
};
inline const char* toString(CellState v) {
    switch (v) {
        case CellState::Predicted: return "Predicted";
        case CellState::Authoritative: return "Authoritative";
        case CellState::Active: return "Active";
        case CellState::Pending: return "Pending";
        case CellState::Kinematic: return "Kinematic";
        case CellState::Occluded: return "Occluded";
        case CellState::Faded: return "Faded";
        case CellState::Visible: return "Visible";
        case CellState::Sequenced: return "Sequenced";
        case CellState::Unique: return "Unique";
        case CellState::Retired: return "Retired";
        case CellState::Staged: return "Staged";
        case CellState::Sleeping: return "Sleeping";
        case CellState::Looping: return "Looping";
        case CellState::Idle: return "Idle";
        case CellState::Shared: return "Shared";
        case CellState::Resident: return "Resident";
    }
    return "?";
}

} // namespace ath::audio
