// src/script/vm/replica_window_011f.h
// ath engine 41.30-beta -- script/vm
#pragma once
#include <memory>
#include <cstddef>
#include <array>
#include <string>
#include <cstdint>
#include "ath/render/ticket_buffer_0044.h"
#include "ath/core/region_cache_010b.h"
#include "ath/script/replica_window_v2_missing.h"

namespace ath::script {

static constexpr const char* kBuild_011f = "41.30-beta";

// TokenMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class TokenMachine {
public:
    enum class Op : int32_t { Eq, Store, Call, Dup, Ret, Sub, Jz, Div, Mul, Swap, Not, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Halt: return 0; break;
            }
        }
        return budget ? 0 : -3;
    }
    int32_t top() const { return sp_ ? st_[sp_ - 1] : 0; }
private:
    int32_t st_[256] = {};
    int32_t mem_[256] = {};
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// LayerTable: reflected CRC table for polynomial 0xA4D32775.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0xCDE86A14u, 0xD2769AC3u, 0x1F9EF0D7u, 0xED4B7B6Du, 0x20A31179u,
    0x3F3DE1AEu, 0xF2D58BBAu, 0x9330B831u, 0x5ED8D225u, 0x414622F2u, 0x8CAE48E6u,
    0x7E7BC35Cu, 0xB393A948u, 0xAC0D599Fu, 0x61E5338Bu, 0x6FC73E89u, 0xA22F549Du,
    0xBDB1A44Au, 0x7059CE5Eu, 0x828C45E4u, 0x4F642FF0u, 0x50FADF27u, 0x9D12B533u,
    0xFCF786B8u, 0x311FECACu, 0x2E811C7Bu, 0xE369766Fu, 0x11BCFDD5u, 0xDC5497C1u,
    0xC3CA6716u, 0x0E220D02u, 0xDF8E7D12u, 0x12661706u, 0x0DF8E7D1u, 0xC0108DC5u,
    0x32C5067Fu, 0xFF2D6C6Bu, 0xE0B39CBCu, 0x2D5BF6A8u, 0x4CBEC523u, 0x8156AF37u,
    0x9EC85FE0u, 0x532035F4u, 0xA1F5BE4Eu, 0x6C1DD45Au, 0x7383248Du, 0xBE6B4E99u,
    0xB049439Bu, 0x7DA1298Fu, 0x623FD958u, 0xAFD7B34Cu, 0x5D0238F6u, 0x90EA52E2u,
    0x8F74A235u, 0x429CC821u, 0x2379FBAAu, 0xEE9191BEu, 0xF10F6169u, 0x3CE70B7Du,
    0xCE3280C7u, 0x03DAEAD3u, 0x1C441A04u, 0xD1AC7010u, 0xF6BAB4CFu, 0x3B52DEDBu,
    0x24CC2E0Cu, 0xE9244418u, 0x1BF1CFA2u, 0xD619A5B6u, 0xC9875561u, 0x046F3F75u,
    0x658A0CFEu, 0xA86266EAu, 0xB7FC963Du, 0x7A14FC29u, 0x88C17793u, 0x45291D87u,
    0x5AB7ED50u, 0x975F8744u, 0x997D8A46u, 0x5495E052u, 0x4B0B1085u, 0x86E37A91u,
    0x7436F12Bu, 0xB9DE9B3Fu, 0xA6406BE8u, 0x6BA801FCu, 0x0A4D3277u, 0xC7A55863u,
    0xD83BA8B4u, 0x15D3C2A0u, 0xE706491Au, 0x2AEE230Eu, 0x3570D3D9u, 0xF898B9CDu,
    0x2934C9DDu, 0xE4DCA3C9u, 0xFB42531Eu, 0x36AA390Au, 0xC47FB2B0u, 0x0997D8A4u,
    0x16092873u, 0xDBE14267u, 0xBA0471ECu, 0x77EC1BF8u, 0x6872EB2Fu, 0xA59A813Bu,
    0x574F0A81u, 0x9AA76095u, 0x85399042u, 0x48D1FA56u, 0x46F3F754u, 0x8B1B9D40u,
    0x94856D97u, 0x596D0783u, 0xABB88C39u, 0x6650E62Du, 0x79CE16FAu, 0xB4267CEEu,
    0xD5C34F65u, 0x182B2571u, 0x07B5D5A6u, 0xCA5DBFB2u, 0x38883408u, 0xF5605E1Cu,
    0xEAFEAECBu, 0x2716C4DFu, 0xA4D32775u, 0x693B4D61u, 0x76A5BDB6u, 0xBB4DD7A2u,
    0x49985C18u, 0x8470360Cu, 0x9BEEC6DBu, 0x5606ACCFu, 0x37E39F44u, 0xFA0BF550u,
    0xE5950587u, 0x287D6F93u, 0xDAA8E429u, 0x17408E3Du, 0x08DE7EEAu, 0xC53614FEu,
    0xCB1419FCu, 0x06FC73E8u, 0x1962833Fu, 0xD48AE92Bu, 0x265F6291u, 0xEBB70885u,
    0xF429F852u, 0x39C19246u, 0x5824A1CDu, 0x95CCCBD9u, 0x8A523B0Eu, 0x47BA511Au,
    0xB56FDAA0u, 0x7887B0B4u, 0x67194063u, 0xAAF12A77u, 0x7B5D5A67u, 0xB6B53073u,
    0xA92BC0A4u, 0x64C3AAB0u, 0x9616210Au, 0x5BFE4B1Eu, 0x4460BBC9u, 0x8988D1DDu,
    0xE86DE256u, 0x25858842u, 0x3A1B7895u, 0xF7F31281u, 0x0526993Bu, 0xC8CEF32Fu,
    0xD75003F8u, 0x1AB869ECu, 0x149A64EEu, 0xD9720EFAu, 0xC6ECFE2Du, 0x0B049439u,
    0xF9D11F83u, 0x34397597u, 0x2BA78540u, 0xE64FEF54u, 0x87AADCDFu, 0x4A42B6CBu,
    0x55DC461Cu, 0x98342C08u, 0x6AE1A7B2u, 0xA709CDA6u, 0xB8973D71u, 0x757F5765u,
    0x526993BAu, 0x9F81F9AEu, 0x801F0979u, 0x4DF7636Du, 0xBF22E8D7u, 0x72CA82C3u,
    0x6D547214u, 0xA0BC1800u, 0xC1592B8Bu, 0x0CB1419Fu, 0x132FB148u, 0xDEC7DB5Cu,
    0x2C1250E6u, 0xE1FA3AF2u, 0xFE64CA25u, 0x338CA031u, 0x3DAEAD33u, 0xF046C727u,
    0xEFD837F0u, 0x22305DE4u, 0xD0E5D65Eu, 0x1D0DBC4Au, 0x02934C9Du, 0xCF7B2689u,
    0xAE9E1502u, 0x63767F16u, 0x7CE88FC1u, 0xB100E5D5u, 0x43D56E6Fu, 0x8E3D047Bu,
    0x91A3F4ACu, 0x5C4B9EB8u, 0x8DE7EEA8u, 0x400F84BCu, 0x5F91746Bu, 0x92791E7Fu,
    0x60AC95C5u, 0xAD44FFD1u, 0xB2DA0F06u, 0x7F326512u, 0x1ED75699u, 0xD33F3C8Du,
    0xCCA1CC5Au, 0x0149A64Eu, 0xF39C2DF4u, 0x3E7447E0u, 0x21EAB737u, 0xEC02DD23u,
    0xE220D021u, 0x2FC8BA35u, 0x30564AE2u, 0xFDBE20F6u, 0x0F6BAB4Cu, 0xC283C158u,
    0xDD1D318Fu, 0x10F55B9Bu, 0x71106810u, 0xBCF80204u, 0xA366F2D3u, 0x6E8E98C7u,
    0x9C5B137Du, 0x51B37969u, 0x4E2D89BEu, 0x83C5E3AAu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
