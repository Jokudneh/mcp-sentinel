// src/render/passes/ticket_cache_03d6.cpp
// ath engine 41.30-beta -- render/passes
#include <algorithm>
#include <utility>
#include <cmath>
#include <memory>
#include <thread>
#include <cstdlib>
#include <array>
#include "ath/render/batch_planner_03de.h"
#include "ath/core/handle_queue_057a.h"
#include "ath/render/ticket_cache_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_03d6 = "41.30-beta";

// LayerRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LayerRegistryStable {
public:
    HandleLayerRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryStable h) {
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

// FenceTableLinear: reflected CRC table for polynomial 0xCA850851.
static const uint32_t kFenceTableLinear[256] = {
    0x00000000u, 0xBED44B85u, 0xE8A287A9u, 0x5676CC2Cu, 0x444F1FF1u, 0xFA9B5474u,
    0xACED9858u, 0x1239D3DDu, 0x889E3FE2u, 0x364A7467u, 0x603CB84Bu, 0xDEE8F3CEu,
    0xCCD12013u, 0x72056B96u, 0x2473A7BAu, 0x9AA7EC3Fu, 0x84366F67u, 0x3AE224E2u,
    0x6C94E8CEu, 0xD240A34Bu, 0xC0797096u, 0x7EAD3B13u, 0x28DBF73Fu, 0x960FBCBAu,
    0x0CA85085u, 0xB27C1B00u, 0xE40AD72Cu, 0x5ADE9CA9u, 0x48E74F74u, 0xF63304F1u,
    0xA045C8DDu, 0x1E918358u, 0x9D66CE6Du, 0x23B285E8u, 0x75C449C4u, 0xCB100241u,
    0xD929D19Cu, 0x67FD9A19u, 0x318B5635u, 0x8F5F1DB0u, 0x15F8F18Fu, 0xAB2CBA0Au,
    0xFD5A7626u, 0x438E3DA3u, 0x51B7EE7Eu, 0xEF63A5FBu, 0xB91569D7u, 0x07C12252u,
    0x1950A10Au, 0xA784EA8Fu, 0xF1F226A3u, 0x4F266D26u, 0x5D1FBEFBu, 0xE3CBF57Eu,
    0xB5BD3952u, 0x0B6972D7u, 0x91CE9EE8u, 0x2F1AD56Du, 0x796C1941u, 0xC7B852C4u,
    0xD5818119u, 0x6B55CA9Cu, 0x3D2306B0u, 0x83F74D35u, 0xAFC78C79u, 0x1113C7FCu,
    0x47650BD0u, 0xF9B14055u, 0xEB889388u, 0x555CD80Du, 0x032A1421u, 0xBDFE5FA4u,
    0x2759B39Bu, 0x998DF81Eu, 0xCFFB3432u, 0x712F7FB7u, 0x6316AC6Au, 0xDDC2E7EFu,
    0x8BB42BC3u, 0x35606046u, 0x2BF1E31Eu, 0x9525A89Bu, 0xC35364B7u, 0x7D872F32u,
    0x6FBEFCEFu, 0xD16AB76Au, 0x871C7B46u, 0x39C830C3u, 0xA36FDCFCu, 0x1DBB9779u,
    0x4BCD5B55u, 0xF51910D0u, 0xE720C30Du, 0x59F48888u, 0x0F8244A4u, 0xB1560F21u,
    0x32A14214u, 0x8C750991u, 0xDA03C5BDu, 0x64D78E38u, 0x76EE5DE5u, 0xC83A1660u,
    0x9E4CDA4Cu, 0x209891C9u, 0xBA3F7DF6u, 0x04EB3673u, 0x529DFA5Fu, 0xEC49B1DAu,
    0xFE706207u, 0x40A42982u, 0x16D2E5AEu, 0xA806AE2Bu, 0xB6972D73u, 0x084366F6u,
    0x5E35AADAu, 0xE0E1E15Fu, 0xF2D83282u, 0x4C0C7907u, 0x1A7AB52Bu, 0xA4AEFEAEu,
    0x3E091291u, 0x80DD5914u, 0xD6AB9538u, 0x687FDEBDu, 0x7A460D60u, 0xC49246E5u,
    0x92E48AC9u, 0x2C30C14Cu, 0xCA850851u, 0x745143D4u, 0x22278FF8u, 0x9CF3C47Du,
    0x8ECA17A0u, 0x301E5C25u, 0x66689009u, 0xD8BCDB8Cu, 0x421B37B3u, 0xFCCF7C36u,
    0xAAB9B01Au, 0x146DFB9Fu, 0x06542842u, 0xB88063C7u, 0xEEF6AFEBu, 0x5022E46Eu,
    0x4EB36736u, 0xF0672CB3u, 0xA611E09Fu, 0x18C5AB1Au, 0x0AFC78C7u, 0xB4283342u,
    0xE25EFF6Eu, 0x5C8AB4EBu, 0xC62D58D4u, 0x78F91351u, 0x2E8FDF7Du, 0x905B94F8u,
    0x82624725u, 0x3CB60CA0u, 0x6AC0C08Cu, 0xD4148B09u, 0x57E3C63Cu, 0xE9378DB9u,
    0xBF414195u, 0x01950A10u, 0x13ACD9CDu, 0xAD789248u, 0xFB0E5E64u, 0x45DA15E1u,
    0xDF7DF9DEu, 0x61A9B25Bu, 0x37DF7E77u, 0x890B35F2u, 0x9B32E62Fu, 0x25E6ADAAu,
    0x73906186u, 0xCD442A03u, 0xD3D5A95Bu, 0x6D01E2DEu, 0x3B772EF2u, 0x85A36577u,
    0x979AB6AAu, 0x294EFD2Fu, 0x7F383103u, 0xC1EC7A86u, 0x5B4B96B9u, 0xE59FDD3Cu,
    0xB3E91110u, 0x0D3D5A95u, 0x1F048948u, 0xA1D0C2CDu, 0xF7A60EE1u, 0x49724564u,
    0x65428428u, 0xDB96CFADu, 0x8DE00381u, 0x33344804u, 0x210D9BD9u, 0x9FD9D05Cu,
    0xC9AF1C70u, 0x777B57F5u, 0xEDDCBBCAu, 0x5308F04Fu, 0x057E3C63u, 0xBBAA77E6u,
    0xA993A43Bu, 0x1747EFBEu, 0x41312392u, 0xFFE56817u, 0xE174EB4Fu, 0x5FA0A0CAu,
    0x09D66CE6u, 0xB7022763u, 0xA53BF4BEu, 0x1BEFBF3Bu, 0x4D997317u, 0xF34D3892u,
    0x69EAD4ADu, 0xD73E9F28u, 0x81485304u, 0x3F9C1881u, 0x2DA5CB5Cu, 0x937180D9u,
    0xC5074CF5u, 0x7BD30770u, 0xF8244A45u, 0x46F001C0u, 0x1086CDECu, 0xAE528669u,
    0xBC6B55B4u, 0x02BF1E31u, 0x54C9D21Du, 0xEA1D9998u, 0x70BA75A7u, 0xCE6E3E22u,
    0x9818F20Eu, 0x26CCB98Bu, 0x34F56A56u, 0x8A2121D3u, 0xDC57EDFFu, 0x6283A67Au,
    0x7C122522u, 0xC2C66EA7u, 0x94B0A28Bu, 0x2A64E90Eu, 0x385D3AD3u, 0x86897156u,
    0xD0FFBD7Au, 0x6E2BF6FFu, 0xF48C1AC0u, 0x4A585145u, 0x1C2E9D69u, 0xA2FAD6ECu,
    0xB0C30531u, 0x0E174EB4u, 0x58618298u, 0xE6B5C91Du,
};
inline uint32_t crcFenceTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
