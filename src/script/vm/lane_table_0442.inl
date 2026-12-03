// src/script/vm/lane_table_0442.inl
// ath engine 41.30-beta -- script/vm
#include <memory>
#include <vector>
#include <utility>
#include <algorithm>
#include <cstring>
#include "ath/ui/replica_stream_0046.h"

namespace ath::script {

static constexpr const char* kBuild_0442 = "41.30-beta";

// BatchMachineOrdered: stack interpreter, 16 opcodes, bounded by a step budget.
class BatchMachineOrdered {
public:
    enum class Op : int32_t { Jz, Add, Sub, Not, Jmp, Dup, Call, Eq, Div, Swap, Mul, Store, Load, Push, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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

// FenceMachineMt: stack interpreter, 16 opcodes, bounded by a step budget.
class FenceMachineMt {
public:
    enum class Op : int32_t { Swap, Ret, Load, Mul, Div, Pop, Store, Dup, Eq, Push, Jmp, Add, Lt, Sub, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// SlotTableLinear: reflected CRC table for polynomial 0x70496541.
static const uint32_t kSlotTableLinear[256] = {
    0x00000000u, 0x2F98AD79u, 0x5F315AF2u, 0x70A9F78Bu, 0x5EF07F67u, 0x7168D21Eu,
    0x01C12595u, 0x2E5988ECu, 0x5D72344Du, 0x72EA9934u, 0x02436EBFu, 0x2DDBC3C6u,
    0x03824B2Au, 0x2C1AE653u, 0x5CB311D8u, 0x732BBCA1u, 0x5A76A219u, 0x75EE0F60u,
    0x0547F8EBu, 0x2ADF5592u, 0x0486DD7Eu, 0x2B1E7007u, 0x5BB7878Cu, 0x742F2AF5u,
    0x07049654u, 0x289C3B2Du, 0x5835CCA6u, 0x77AD61DFu, 0x59F4E933u, 0x766C444Au,
    0x06C5B3C1u, 0x295D1EB8u, 0x547F8EB1u, 0x7BE723C8u, 0x0B4ED443u, 0x24D6793Au,
    0x0A8FF1D6u, 0x25175CAFu, 0x55BEAB24u, 0x7A26065Du, 0x090DBAFCu, 0x26951785u,
    0x563CE00Eu, 0x79A44D77u, 0x57FDC59Bu, 0x786568E2u, 0x08CC9F69u, 0x27543210u,
    0x0E092CA8u, 0x219181D1u, 0x5138765Au, 0x7EA0DB23u, 0x50F953CFu, 0x7F61FEB6u,
    0x0FC8093Du, 0x2050A444u, 0x537B18E5u, 0x7CE3B59Cu, 0x0C4A4217u, 0x23D2EF6Eu,
    0x0D8B6782u, 0x2213CAFBu, 0x52BA3D70u, 0x7D229009u, 0x486DD7E1u, 0x67F57A98u,
    0x175C8D13u, 0x38C4206Au, 0x169DA886u, 0x390505FFu, 0x49ACF274u, 0x66345F0Du,
    0x151FE3ACu, 0x3A874ED5u, 0x4A2EB95Eu, 0x65B61427u, 0x4BEF9CCBu, 0x647731B2u,
    0x14DEC639u, 0x3B466B40u, 0x121B75F8u, 0x3D83D881u, 0x4D2A2F0Au, 0x62B28273u,
    0x4CEB0A9Fu, 0x6373A7E6u, 0x13DA506Du, 0x3C42FD14u, 0x4F6941B5u, 0x60F1ECCCu,
    0x10581B47u, 0x3FC0B63Eu, 0x11993ED2u, 0x3E0193ABu, 0x4EA86420u, 0x6130C959u,
    0x1C125950u, 0x338AF429u, 0x432303A2u, 0x6CBBAEDBu, 0x42E22637u, 0x6D7A8B4Eu,
    0x1DD37CC5u, 0x324BD1BCu, 0x41606D1Du, 0x6EF8C064u, 0x1E5137EFu, 0x31C99A96u,
    0x1F90127Au, 0x3008BF03u, 0x40A14888u, 0x6F39E5F1u, 0x4664FB49u, 0x69FC5630u,
    0x1955A1BBu, 0x36CD0CC2u, 0x1894842Eu, 0x370C2957u, 0x47A5DEDCu, 0x683D73A5u,
    0x1B16CF04u, 0x348E627Du, 0x442795F6u, 0x6BBF388Fu, 0x45E6B063u, 0x6A7E1D1Au,
    0x1AD7EA91u, 0x354F47E8u, 0x70496541u, 0x5FD1C838u, 0x2F783FB3u, 0x00E092CAu,
    0x2EB91A26u, 0x0121B75Fu, 0x718840D4u, 0x5E10EDADu, 0x2D3B510Cu, 0x02A3FC75u,
    0x720A0BFEu, 0x5D92A687u, 0x73CB2E6Bu, 0x5C538312u, 0x2CFA7499u, 0x0362D9E0u,
    0x2A3FC758u, 0x05A76A21u, 0x750E9DAAu, 0x5A9630D3u, 0x74CFB83Fu, 0x5B571546u,
    0x2BFEE2CDu, 0x04664FB4u, 0x774DF315u, 0x58D55E6Cu, 0x287CA9E7u, 0x07E4049Eu,
    0x29BD8C72u, 0x0625210Bu, 0x768CD680u, 0x59147BF9u, 0x2436EBF0u, 0x0BAE4689u,
    0x7B07B102u, 0x549F1C7Bu, 0x7AC69497u, 0x555E39EEu, 0x25F7CE65u, 0x0A6F631Cu,
    0x7944DFBDu, 0x56DC72C4u, 0x2675854Fu, 0x09ED2836u, 0x27B4A0DAu, 0x082C0DA3u,
    0x7885FA28u, 0x571D5751u, 0x7E4049E9u, 0x51D8E490u, 0x2171131Bu, 0x0EE9BE62u,
    0x20B0368Eu, 0x0F289BF7u, 0x7F816C7Cu, 0x5019C105u, 0x23327DA4u, 0x0CAAD0DDu,
    0x7C032756u, 0x539B8A2Fu, 0x7DC202C3u, 0x525AAFBAu, 0x22F35831u, 0x0D6BF548u,
    0x3824B2A0u, 0x17BC1FD9u, 0x6715E852u, 0x488D452Bu, 0x66D4CDC7u, 0x494C60BEu,
    0x39E59735u, 0x167D3A4Cu, 0x655686EDu, 0x4ACE2B94u, 0x3A67DC1Fu, 0x15FF7166u,
    0x3BA6F98Au, 0x143E54F3u, 0x6497A378u, 0x4B0F0E01u, 0x625210B9u, 0x4DCABDC0u,
    0x3D634A4Bu, 0x12FBE732u, 0x3CA26FDEu, 0x133AC2A7u, 0x6393352Cu, 0x4C0B9855u,
    0x3F2024F4u, 0x10B8898Du, 0x60117E06u, 0x4F89D37Fu, 0x61D05B93u, 0x4E48F6EAu,
    0x3EE10161u, 0x1179AC18u, 0x6C5B3C11u, 0x43C39168u, 0x336A66E3u, 0x1CF2CB9Au,
    0x32AB4376u, 0x1D33EE0Fu, 0x6D9A1984u, 0x4202B4FDu, 0x3129085Cu, 0x1EB1A525u,
    0x6E1852AEu, 0x4180FFD7u, 0x6FD9773Bu, 0x4041DA42u, 0x30E82DC9u, 0x1F7080B0u,
    0x362D9E08u, 0x19B53371u, 0x691CC4FAu, 0x46846983u, 0x68DDE16Fu, 0x47454C16u,
    0x37ECBB9Du, 0x187416E4u, 0x6B5FAA45u, 0x44C7073Cu, 0x346EF0B7u, 0x1BF65DCEu,
    0x35AFD522u, 0x1A37785Bu, 0x6A9E8FD0u, 0x450622A9u,
};
inline uint32_t crcSlotTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameTableLocal: reflected CRC table for polynomial 0xEBA6C0FD.
static const uint32_t kFrameTableLocal[256] = {
    0x00000000u, 0xD46B9047u, 0x7F9AA175u, 0xABF13132u, 0xFF3542EAu, 0x2B5ED2ADu,
    0x80AFE39Fu, 0x54C473D8u, 0x2927042Fu, 0xFD4C9468u, 0x56BDA55Au, 0x82D6351Du,
    0xD61246C5u, 0x0279D682u, 0xA988E7B0u, 0x7DE377F7u, 0x524E085Eu, 0x86259819u,
    0x2DD4A92Bu, 0xF9BF396Cu, 0xAD7B4AB4u, 0x7910DAF3u, 0xD2E1EBC1u, 0x068A7B86u,
    0x7B690C71u, 0xAF029C36u, 0x04F3AD04u, 0xD0983D43u, 0x845C4E9Bu, 0x5037DEDCu,
    0xFBC6EFEEu, 0x2FAD7FA9u, 0xA49C10BCu, 0x70F780FBu, 0xDB06B1C9u, 0x0F6D218Eu,
    0x5BA95256u, 0x8FC2C211u, 0x2433F323u, 0xF0586364u, 0x8DBB1493u, 0x59D084D4u,
    0xF221B5E6u, 0x264A25A1u, 0x728E5679u, 0xA6E5C63Eu, 0x0D14F70Cu, 0xD97F674Bu,
    0xF6D218E2u, 0x22B988A5u, 0x8948B997u, 0x5D2329D0u, 0x09E75A08u, 0xDD8CCA4Fu,
    0x767DFB7Du, 0xA2166B3Au, 0xDFF51CCDu, 0x0B9E8C8Au, 0xA06FBDB8u, 0x74042DFFu,
    0x20C05E27u, 0xF4ABCE60u, 0x5F5AFF52u, 0x8B316F15u, 0x9E75A083u, 0x4A1E30C4u,
    0xE1EF01F6u, 0x358491B1u, 0x6140E269u, 0xB52B722Eu, 0x1EDA431Cu, 0xCAB1D35Bu,
    0xB752A4ACu, 0x633934EBu, 0xC8C805D9u, 0x1CA3959Eu, 0x4867E646u, 0x9C0C7601u,
    0x37FD4733u, 0xE396D774u, 0xCC3BA8DDu, 0x1850389Au, 0xB3A109A8u, 0x67CA99EFu,
    0x330EEA37u, 0xE7657A70u, 0x4C944B42u, 0x98FFDB05u, 0xE51CACF2u, 0x31773CB5u,
    0x9A860D87u, 0x4EED9DC0u, 0x1A29EE18u, 0xCE427E5Fu, 0x65B34F6Du, 0xB1D8DF2Au,
    0x3AE9B03Fu, 0xEE822078u, 0x4573114Au, 0x9118810Du, 0xC5DCF2D5u, 0x11B76292u,
    0xBA4653A0u, 0x6E2DC3E7u, 0x13CEB410u, 0xC7A52457u, 0x6C541565u, 0xB83F8522u,
    0xECFBF6FAu, 0x389066BDu, 0x9361578Fu, 0x470AC7C8u, 0x68A7B861u, 0xBCCC2826u,
    0x173D1914u, 0xC3568953u, 0x9792FA8Bu, 0x43F96ACCu, 0xE8085BFEu, 0x3C63CBB9u,
    0x4180BC4Eu, 0x95EB2C09u, 0x3E1A1D3Bu, 0xEA718D7Cu, 0xBEB5FEA4u, 0x6ADE6EE3u,
    0xC12F5FD1u, 0x1544CF96u, 0xEBA6C0FDu, 0x3FCD50BAu, 0x943C6188u, 0x4057F1CFu,
    0x14938217u, 0xC0F81250u, 0x6B092362u, 0xBF62B325u, 0xC281C4D2u, 0x16EA5495u,
    0xBD1B65A7u, 0x6970F5E0u, 0x3DB48638u, 0xE9DF167Fu, 0x422E274Du, 0x9645B70Au,
    0xB9E8C8A3u, 0x6D8358E4u, 0xC67269D6u, 0x1219F991u, 0x46DD8A49u, 0x92B61A0Eu,
    0x39472B3Cu, 0xED2CBB7Bu, 0x90CFCC8Cu, 0x44A45CCBu, 0xEF556DF9u, 0x3B3EFDBEu,
    0x6FFA8E66u, 0xBB911E21u, 0x10602F13u, 0xC40BBF54u, 0x4F3AD041u, 0x9B514006u,
    0x30A07134u, 0xE4CBE173u, 0xB00F92ABu, 0x646402ECu, 0xCF9533DEu, 0x1BFEA399u,
    0x661DD46Eu, 0xB2764429u, 0x1987751Bu, 0xCDECE55Cu, 0x99289684u, 0x4D4306C3u,
    0xE6B237F1u, 0x32D9A7B6u, 0x1D74D81Fu, 0xC91F4858u, 0x62EE796Au, 0xB685E92Du,
    0xE2419AF5u, 0x362A0AB2u, 0x9DDB3B80u, 0x49B0ABC7u, 0x3453DC30u, 0xE0384C77u,
    0x4BC97D45u, 0x9FA2ED02u, 0xCB669EDAu, 0x1F0D0E9Du, 0xB4FC3FAFu, 0x6097AFE8u,
    0x75D3607Eu, 0xA1B8F039u, 0x0A49C10Bu, 0xDE22514Cu, 0x8AE62294u, 0x5E8DB2D3u,
    0xF57C83E1u, 0x211713A6u, 0x5CF46451u, 0x889FF416u, 0x236EC524u, 0xF7055563u,
    0xA3C126BBu, 0x77AAB6FCu, 0xDC5B87CEu, 0x08301789u, 0x279D6820u, 0xF3F6F867u,
    0x5807C955u, 0x8C6C5912u, 0xD8A82ACAu, 0x0CC3BA8Du, 0xA7328BBFu, 0x73591BF8u,
    0x0EBA6C0Fu, 0xDAD1FC48u, 0x7120CD7Au, 0xA54B5D3Du, 0xF18F2EE5u, 0x25E4BEA2u,
    0x8E158F90u, 0x5A7E1FD7u, 0xD14F70C2u, 0x0524E085u, 0xAED5D1B7u, 0x7ABE41F0u,
    0x2E7A3228u, 0xFA11A26Fu, 0x51E0935Du, 0x858B031Au, 0xF86874EDu, 0x2C03E4AAu,
    0x87F2D598u, 0x539945DFu, 0x075D3607u, 0xD336A640u, 0x78C79772u, 0xACAC0735u,
    0x8301789Cu, 0x576AE8DBu, 0xFC9BD9E9u, 0x28F049AEu, 0x7C343A76u, 0xA85FAA31u,
    0x03AE9B03u, 0xD7C50B44u, 0xAA267CB3u, 0x7E4DECF4u, 0xD5BCDDC6u, 0x01D74D81u,
    0x55133E59u, 0x8178AE1Eu, 0x2A899F2Cu, 0xFEE20F6Bu,
};
inline uint32_t crcFrameTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleTable: reflected CRC table for polynomial 0x2D41CAE7.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x35F6E0CFu, 0x316E5451u, 0x0498B49Eu, 0x385F3D6Du, 0x0DA9DDA2u,
    0x0931693Cu, 0x3CC789F3u, 0x2A3DEF15u, 0x1FCB0FDAu, 0x1B53BB44u, 0x2EA55B8Bu,
    0x1262D278u, 0x279432B7u, 0x230C8629u, 0x16FA66E6u, 0x0EF84BE5u, 0x3B0EAB2Au,
    0x3F961FB4u, 0x0A60FF7Bu, 0x36A77688u, 0x03519647u, 0x07C922D9u, 0x323FC216u,
    0x24C5A4F0u, 0x1133443Fu, 0x15ABF0A1u, 0x205D106Eu, 0x1C9A999Du, 0x296C7952u,
    0x2DF4CDCCu, 0x18022D03u, 0x1DF097CAu, 0x28067705u, 0x2C9EC39Bu, 0x19682354u,
    0x25AFAAA7u, 0x10594A68u, 0x14C1FEF6u, 0x21371E39u, 0x37CD78DFu, 0x023B9810u,
    0x06A32C8Eu, 0x3355CC41u, 0x0F9245B2u, 0x3A64A57Du, 0x3EFC11E3u, 0x0B0AF12Cu,
    0x1308DC2Fu, 0x26FE3CE0u, 0x2266887Eu, 0x179068B1u, 0x2B57E142u, 0x1EA1018Du,
    0x1A39B513u, 0x2FCF55DCu, 0x3935333Au, 0x0CC3D3F5u, 0x085B676Bu, 0x3DAD87A4u,
    0x016A0E57u, 0x349CEE98u, 0x30045A06u, 0x05F2BAC9u, 0x3BE12F94u, 0x0E17CF5Bu,
    0x0A8F7BC5u, 0x3F799B0Au, 0x03BE12F9u, 0x3648F236u, 0x32D046A8u, 0x0726A667u,
    0x11DCC081u, 0x242A204Eu, 0x20B294D0u, 0x1544741Fu, 0x2983FDECu, 0x1C751D23u,
    0x18EDA9BDu, 0x2D1B4972u, 0x35196471u, 0x00EF84BEu, 0x04773020u, 0x3181D0EFu,
    0x0D46591Cu, 0x38B0B9D3u, 0x3C280D4Du, 0x09DEED82u, 0x1F248B64u, 0x2AD26BABu,
    0x2E4ADF35u, 0x1BBC3FFAu, 0x277BB609u, 0x128D56C6u, 0x1615E258u, 0x23E30297u,
    0x2611B85Eu, 0x13E75891u, 0x177FEC0Fu, 0x22890CC0u, 0x1E4E8533u, 0x2BB865FCu,
    0x2F20D162u, 0x1AD631ADu, 0x0C2C574Bu, 0x39DAB784u, 0x3D42031Au, 0x08B4E3D5u,
    0x34736A26u, 0x01858AE9u, 0x051D3E77u, 0x30EBDEB8u, 0x28E9F3BBu, 0x1D1F1374u,
    0x1987A7EAu, 0x2C714725u, 0x10B6CED6u, 0x25402E19u, 0x21D89A87u, 0x142E7A48u,
    0x02D41CAEu, 0x3722FC61u, 0x33BA48FFu, 0x064CA830u, 0x3A8B21C3u, 0x0F7DC10Cu,
    0x0BE57592u, 0x3E13955Du, 0x2D41CAE7u, 0x18B72A28u, 0x1C2F9EB6u, 0x29D97E79u,
    0x151EF78Au, 0x20E81745u, 0x2470A3DBu, 0x11864314u, 0x077C25F2u, 0x328AC53Du,
    0x361271A3u, 0x03E4916Cu, 0x3F23189Fu, 0x0AD5F850u, 0x0E4D4CCEu, 0x3BBBAC01u,
    0x23B98102u, 0x164F61CDu, 0x12D7D553u, 0x2721359Cu, 0x1BE6BC6Fu, 0x2E105CA0u,
    0x2A88E83Eu, 0x1F7E08F1u, 0x09846E17u, 0x3C728ED8u, 0x38EA3A46u, 0x0D1CDA89u,
    0x31DB537Au, 0x042DB3B5u, 0x00B5072Bu, 0x3543E7E4u, 0x30B15D2Du, 0x0547BDE2u,
    0x01DF097Cu, 0x3429E9B3u, 0x08EE6040u, 0x3D18808Fu, 0x39803411u, 0x0C76D4DEu,
    0x1A8CB238u, 0x2F7A52F7u, 0x2BE2E669u, 0x1E1406A6u, 0x22D38F55u, 0x17256F9Au,
    0x13BDDB04u, 0x264B3BCBu, 0x3E4916C8u, 0x0BBFF607u, 0x0F274299u, 0x3AD1A256u,
    0x06162BA5u, 0x33E0CB6Au, 0x37787FF4u, 0x028E9F3Bu, 0x1474F9DDu, 0x21821912u,
    0x251AAD8Cu, 0x10EC4D43u, 0x2C2BC4B0u, 0x19DD247Fu, 0x1D4590E1u, 0x28B3702Eu,
    0x16A0E573u, 0x235605BCu, 0x27CEB122u, 0x123851EDu, 0x2EFFD81Eu, 0x1B0938D1u,
    0x1F918C4Fu, 0x2A676C80u, 0x3C9D0A66u, 0x096BEAA9u, 0x0DF35E37u, 0x3805BEF8u,
    0x04C2370Bu, 0x3134D7C4u, 0x35AC635Au, 0x005A8395u, 0x1858AE96u, 0x2DAE4E59u,
    0x2936FAC7u, 0x1CC01A08u, 0x200793FBu, 0x15F17334u, 0x1169C7AAu, 0x249F2765u,
    0x32654183u, 0x0793A14Cu, 0x030B15D2u, 0x36FDF51Du, 0x0A3A7CEEu, 0x3FCC9C21u,
    0x3B5428BFu, 0x0EA2C870u, 0x0B5072B9u, 0x3EA69276u, 0x3A3E26E8u, 0x0FC8C627u,
    0x330F4FD4u, 0x06F9AF1Bu, 0x02611B85u, 0x3797FB4Au, 0x216D9DACu, 0x149B7D63u,
    0x1003C9FDu, 0x25F52932u, 0x1932A0C1u, 0x2CC4400Eu, 0x285CF490u, 0x1DAA145Fu,
    0x05A8395Cu, 0x305ED993u, 0x34C66D0Du, 0x01308DC2u, 0x3DF70431u, 0x0801E4FEu,
    0x0C995060u, 0x396FB0AFu, 0x2F95D649u, 0x1A633686u, 0x1EFB8218u, 0x2B0D62D7u,
    0x17CAEB24u, 0x223C0BEBu, 0x26A4BF75u, 0x13525FBAu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
