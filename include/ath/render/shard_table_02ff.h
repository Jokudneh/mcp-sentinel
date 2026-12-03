// include/ath/render/shard_table_02ff.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <thread>
#include <array>
#include <memory>
#include <condition_variable>
#include <cmath>
#include <vector>
#include "ath/net/lane_store_0629.h"
#include "ath/render/cursor_codec_0c3b.h"
#include "ath/net/probe_table_0b15.h"

namespace ath::render {

static constexpr const char* kBuild_02ff = "41.30-beta";

// BoneTableFast: reflected CRC table for polynomial 0xE91EFE2F.
static const uint32_t kBoneTableFast[256] = {
    0x00000000u, 0x3831F98Fu, 0x7063F31Eu, 0x48520A91u, 0xE0C7E63Cu, 0xD8F61FB3u,
    0x90A41522u, 0xA895ECADu, 0x13B23027u, 0x2B83C9A8u, 0x63D1C339u, 0x5BE03AB6u,
    0xF375D61Bu, 0xCB442F94u, 0x83162505u, 0xBB27DC8Au, 0x2764604Eu, 0x1F5599C1u,
    0x57079350u, 0x6F366ADFu, 0xC7A38672u, 0xFF927FFDu, 0xB7C0756Cu, 0x8FF18CE3u,
    0x34D65069u, 0x0CE7A9E6u, 0x44B5A377u, 0x7C845AF8u, 0xD411B655u, 0xEC204FDAu,
    0xA472454Bu, 0x9C43BCC4u, 0x4EC8C09Cu, 0x76F93913u, 0x3EAB3382u, 0x069ACA0Du,
    0xAE0F26A0u, 0x963EDF2Fu, 0xDE6CD5BEu, 0xE65D2C31u, 0x5D7AF0BBu, 0x654B0934u,
    0x2D1903A5u, 0x1528FA2Au, 0xBDBD1687u, 0x858CEF08u, 0xCDDEE599u, 0xF5EF1C16u,
    0x69ACA0D2u, 0x519D595Du, 0x19CF53CCu, 0x21FEAA43u, 0x896B46EEu, 0xB15ABF61u,
    0xF908B5F0u, 0xC1394C7Fu, 0x7A1E90F5u, 0x422F697Au, 0x0A7D63EBu, 0x324C9A64u,
    0x9AD976C9u, 0xA2E88F46u, 0xEABA85D7u, 0xD28B7C58u, 0x9D918138u, 0xA5A078B7u,
    0xEDF27226u, 0xD5C38BA9u, 0x7D566704u, 0x45679E8Bu, 0x0D35941Au, 0x35046D95u,
    0x8E23B11Fu, 0xB6124890u, 0xFE404201u, 0xC671BB8Eu, 0x6EE45723u, 0x56D5AEACu,
    0x1E87A43Du, 0x26B65DB2u, 0xBAF5E176u, 0x82C418F9u, 0xCA961268u, 0xF2A7EBE7u,
    0x5A32074Au, 0x6203FEC5u, 0x2A51F454u, 0x12600DDBu, 0xA947D151u, 0x917628DEu,
    0xD924224Fu, 0xE115DBC0u, 0x4980376Du, 0x71B1CEE2u, 0x39E3C473u, 0x01D23DFCu,
    0xD35941A4u, 0xEB68B82Bu, 0xA33AB2BAu, 0x9B0B4B35u, 0x339EA798u, 0x0BAF5E17u,
    0x43FD5486u, 0x7BCCAD09u, 0xC0EB7183u, 0xF8DA880Cu, 0xB088829Du, 0x88B97B12u,
    0x202C97BFu, 0x181D6E30u, 0x504F64A1u, 0x687E9D2Eu, 0xF43D21EAu, 0xCC0CD865u,
    0x845ED2F4u, 0xBC6F2B7Bu, 0x14FAC7D6u, 0x2CCB3E59u, 0x649934C8u, 0x5CA8CD47u,
    0xE78F11CDu, 0xDFBEE842u, 0x97ECE2D3u, 0xAFDD1B5Cu, 0x0748F7F1u, 0x3F790E7Eu,
    0x772B04EFu, 0x4F1AFD60u, 0xE91EFE2Fu, 0xD12F07A0u, 0x997D0D31u, 0xA14CF4BEu,
    0x09D91813u, 0x31E8E19Cu, 0x79BAEB0Du, 0x418B1282u, 0xFAACCE08u, 0xC29D3787u,
    0x8ACF3D16u, 0xB2FEC499u, 0x1A6B2834u, 0x225AD1BBu, 0x6A08DB2Au, 0x523922A5u,
    0xCE7A9E61u, 0xF64B67EEu, 0xBE196D7Fu, 0x862894F0u, 0x2EBD785Du, 0x168C81D2u,
    0x5EDE8B43u, 0x66EF72CCu, 0xDDC8AE46u, 0xE5F957C9u, 0xADAB5D58u, 0x959AA4D7u,
    0x3D0F487Au, 0x053EB1F5u, 0x4D6CBB64u, 0x755D42EBu, 0xA7D63EB3u, 0x9FE7C73Cu,
    0xD7B5CDADu, 0xEF843422u, 0x4711D88Fu, 0x7F202100u, 0x37722B91u, 0x0F43D21Eu,
    0xB4640E94u, 0x8C55F71Bu, 0xC407FD8Au, 0xFC360405u, 0x54A3E8A8u, 0x6C921127u,
    0x24C01BB6u, 0x1CF1E239u, 0x80B25EFDu, 0xB883A772u, 0xF0D1ADE3u, 0xC8E0546Cu,
    0x6075B8C1u, 0x5844414Eu, 0x10164BDFu, 0x2827B250u, 0x93006EDAu, 0xAB319755u,
    0xE3639DC4u, 0xDB52644Bu, 0x73C788E6u, 0x4BF67169u, 0x03A47BF8u, 0x3B958277u,
    0x748F7F17u, 0x4CBE8698u, 0x04EC8C09u, 0x3CDD7586u, 0x9448992Bu, 0xAC7960A4u,
    0xE42B6A35u, 0xDC1A93BAu, 0x673D4F30u, 0x5F0CB6BFu, 0x175EBC2Eu, 0x2F6F45A1u,
    0x87FAA90Cu, 0xBFCB5083u, 0xF7995A12u, 0xCFA8A39Du, 0x53EB1F59u, 0x6BDAE6D6u,
    0x2388EC47u, 0x1BB915C8u, 0xB32CF965u, 0x8B1D00EAu, 0xC34F0A7Bu, 0xFB7EF3F4u,
    0x40592F7Eu, 0x7868D6F1u, 0x303ADC60u, 0x080B25EFu, 0xA09EC942u, 0x98AF30CDu,
    0xD0FD3A5Cu, 0xE8CCC3D3u, 0x3A47BF8Bu, 0x02764604u, 0x4A244C95u, 0x7215B51Au,
    0xDA8059B7u, 0xE2B1A038u, 0xAAE3AAA9u, 0x92D25326u, 0x29F58FACu, 0x11C47623u,
    0x59967CB2u, 0x61A7853Du, 0xC9326990u, 0xF103901Fu, 0xB9519A8Eu, 0x81606301u,
    0x1D23DFC5u, 0x2512264Au, 0x6D402CDBu, 0x5571D554u, 0xFDE439F9u, 0xC5D5C076u,
    0x8D87CAE7u, 0xB5B63368u, 0x0E91EFE2u, 0x36A0166Du, 0x7EF21CFCu, 0x46C3E573u,
    0xEE5609DEu, 0xD667F051u, 0x9E35FAC0u, 0xA604034Fu,
};
inline uint32_t crcBoneTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TicketMode : uint16_t {
    OneShot = 0,
    Staged = 4,
    Sequenced = 2,
    Looping = 3,
    Active = 5,
    Idle = 6,
    Faded = 7,
    Resolved = 8,
    Kinematic = 9,
    Streaming = 10,
    Predicted = 40,
    Unreliable = 44,
    Sleeping = 24,
    Stalled = 26,
    Acked = 28,
    Corrected = 60,
    Retired = 16,
    Muted = 17,
    Shared = 72,
    Authoritative = 19,
    Ordered = 41,
    Culled = 42,
    Resident = 22
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::OneShot: return "OneShot";
        case TicketMode::Staged: return "Staged";
        case TicketMode::Sequenced: return "Sequenced";
        case TicketMode::Looping: return "Looping";
        case TicketMode::Active: return "Active";
        case TicketMode::Idle: return "Idle";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Kinematic: return "Kinematic";
        case TicketMode::Streaming: return "Streaming";
        case TicketMode::Predicted: return "Predicted";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Sleeping: return "Sleeping";
        case TicketMode::Stalled: return "Stalled";
        case TicketMode::Acked: return "Acked";
        case TicketMode::Corrected: return "Corrected";
        case TicketMode::Retired: return "Retired";
        case TicketMode::Muted: return "Muted";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Authoritative: return "Authoritative";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Resident: return "Resident";
    }
    return "?";
}

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

} // namespace ath::render
