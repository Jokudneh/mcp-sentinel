// src/script/vm/pixel_codec_02ec.cpp
// ath engine 41.30-beta -- script/vm
#include <atomic>
#include <new>
#include <memory>
#include <algorithm>
#include <cstddef>
#include "ath/audio/cell_pool_02dd.h"
#include "ath/net/bone_planner_02cd.h"

namespace ath::script {

static constexpr const char* kBuild_02ec = "41.30-beta";

// EntryMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class EntryMachine {
public:
    enum class Op : int32_t { Eq, Jmp, Load, Push, Call, Jz, Sub, Not, Ret, Pop, Div, Add, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Halt: return 0; break;
            }
        }
        return budget ? 0 : -3;
    }
    int32_t top() const { return sp_ ? st_[sp_ - 1] : 0; }
private:
    int32_t st_[256] = {};
    int32_t mem_[256] = {};
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// EpochTable: reflected CRC table for polynomial 0x35B5DC19.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x024B4FE9u, 0x04969FD2u, 0x06DDD03Bu, 0x092D3FA4u, 0x0B66704Du,
    0x0DBBA076u, 0x0FF0EF9Fu, 0x125A7F48u, 0x101130A1u, 0x16CCE09Au, 0x1487AF73u,
    0x1B7740ECu, 0x193C0F05u, 0x1FE1DF3Eu, 0x1DAA90D7u, 0x24B4FE90u, 0x26FFB179u,
    0x20226142u, 0x22692EABu, 0x2D99C134u, 0x2FD28EDDu, 0x290F5EE6u, 0x2B44110Fu,
    0x36EE81D8u, 0x34A5CE31u, 0x32781E0Au, 0x303351E3u, 0x3FC3BE7Cu, 0x3D88F195u,
    0x3B5521AEu, 0x391E6E47u, 0x22024513u, 0x20490AFAu, 0x2694DAC1u, 0x24DF9528u,
    0x2B2F7AB7u, 0x2964355Eu, 0x2FB9E565u, 0x2DF2AA8Cu, 0x30583A5Bu, 0x321375B2u,
    0x34CEA589u, 0x3685EA60u, 0x397505FFu, 0x3B3E4A16u, 0x3DE39A2Du, 0x3FA8D5C4u,
    0x06B6BB83u, 0x04FDF46Au, 0x02202451u, 0x006B6BB8u, 0x0F9B8427u, 0x0DD0CBCEu,
    0x0B0D1BF5u, 0x0946541Cu, 0x14ECC4CBu, 0x16A78B22u, 0x107A5B19u, 0x123114F0u,
    0x1DC1FB6Fu, 0x1F8AB486u, 0x195764BDu, 0x1B1C2B54u, 0x2F6F3215u, 0x2D247DFCu,
    0x2BF9ADC7u, 0x29B2E22Eu, 0x26420DB1u, 0x24094258u, 0x22D49263u, 0x209FDD8Au,
    0x3D354D5Du, 0x3F7E02B4u, 0x39A3D28Fu, 0x3BE89D66u, 0x341872F9u, 0x36533D10u,
    0x308EED2Bu, 0x32C5A2C2u, 0x0BDBCC85u, 0x0990836Cu, 0x0F4D5357u, 0x0D061CBEu,
    0x02F6F321u, 0x00BDBCC8u, 0x06606CF3u, 0x042B231Au, 0x1981B3CDu, 0x1BCAFC24u,
    0x1D172C1Fu, 0x1F5C63F6u, 0x10AC8C69u, 0x12E7C380u, 0x143A13BBu, 0x16715C52u,
    0x0D6D7706u, 0x0F2638EFu, 0x09FBE8D4u, 0x0BB0A73Du, 0x044048A2u, 0x060B074Bu,
    0x00D6D770u, 0x029D9899u, 0x1F37084Eu, 0x1D7C47A7u, 0x1BA1979Cu, 0x19EAD875u,
    0x161A37EAu, 0x14517803u, 0x128CA838u, 0x10C7E7D1u, 0x29D98996u, 0x2B92C67Fu,
    0x2D4F1644u, 0x2F0459ADu, 0x20F4B632u, 0x22BFF9DBu, 0x246229E0u, 0x26296609u,
    0x3B83F6DEu, 0x39C8B937u, 0x3F15690Cu, 0x3D5E26E5u, 0x32AEC97Au, 0x30E58693u,
    0x363856A8u, 0x34731941u, 0x35B5DC19u, 0x37FE93F0u, 0x312343CBu, 0x33680C22u,
    0x3C98E3BDu, 0x3ED3AC54u, 0x380E7C6Fu, 0x3A453386u, 0x27EFA351u, 0x25A4ECB8u,
    0x23793C83u, 0x2132736Au, 0x2EC29CF5u, 0x2C89D31Cu, 0x2A540327u, 0x281F4CCEu,
    0x11012289u, 0x134A6D60u, 0x1597BD5Bu, 0x17DCF2B2u, 0x182C1D2Du, 0x1A6752C4u,
    0x1CBA82FFu, 0x1EF1CD16u, 0x035B5DC1u, 0x01101228u, 0x07CDC213u, 0x05868DFAu,
    0x0A766265u, 0x083D2D8Cu, 0x0EE0FDB7u, 0x0CABB25Eu, 0x17B7990Au, 0x15FCD6E3u,
    0x132106D8u, 0x116A4931u, 0x1E9AA6AEu, 0x1CD1E947u, 0x1A0C397Cu, 0x18477695u,
    0x05EDE642u, 0x07A6A9ABu, 0x017B7990u, 0x03303679u, 0x0CC0D9E6u, 0x0E8B960Fu,
    0x08564634u, 0x0A1D09DDu, 0x3303679Au, 0x31482873u, 0x3795F848u, 0x35DEB7A1u,
    0x3A2E583Eu, 0x386517D7u, 0x3EB8C7ECu, 0x3CF38805u, 0x215918D2u, 0x2312573Bu,
    0x25CF8700u, 0x2784C8E9u, 0x28742776u, 0x2A3F689Fu, 0x2CE2B8A4u, 0x2EA9F74Du,
    0x1ADAEE0Cu, 0x1891A1E5u, 0x1E4C71DEu, 0x1C073E37u, 0x13F7D1A8u, 0x11BC9E41u,
    0x17614E7Au, 0x152A0193u, 0x08809144u, 0x0ACBDEADu, 0x0C160E96u, 0x0E5D417Fu,
    0x01ADAEE0u, 0x03E6E109u, 0x053B3132u, 0x07707EDBu, 0x3E6E109Cu, 0x3C255F75u,
    0x3AF88F4Eu, 0x38B3C0A7u, 0x37432F38u, 0x350860D1u, 0x33D5B0EAu, 0x319EFF03u,
    0x2C346FD4u, 0x2E7F203Du, 0x28A2F006u, 0x2AE9BFEFu, 0x25195070u, 0x27521F99u,
    0x218FCFA2u, 0x23C4804Bu, 0x38D8AB1Fu, 0x3A93E4F6u, 0x3C4E34CDu, 0x3E057B24u,
    0x31F594BBu, 0x33BEDB52u, 0x35630B69u, 0x37284480u, 0x2A82D457u, 0x28C99BBEu,
    0x2E144B85u, 0x2C5F046Cu, 0x23AFEBF3u, 0x21E4A41Au, 0x27397421u, 0x25723BC8u,
    0x1C6C558Fu, 0x1E271A66u, 0x18FACA5Du, 0x1AB185B4u, 0x15416A2Bu, 0x170A25C2u,
    0x11D7F5F9u, 0x139CBA10u, 0x0E362AC7u, 0x0C7D652Eu, 0x0AA0B515u, 0x08EBFAFCu,
    0x071B1563u, 0x05505A8Au, 0x038D8AB1u, 0x01C6C558u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
