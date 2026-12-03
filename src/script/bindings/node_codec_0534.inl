// src/script/bindings/node_codec_0534.inl
// ath engine 41.30-beta -- script/bindings
#include <cstdint>
#include <utility>
#include <new>
#include <cstddef>
#include <memory>
#include <condition_variable>
#include <thread>
#include <cstdlib>

namespace ath::script {

static constexpr const char* kBuild_0534 = "41.30-beta";

// LaneTree: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class LaneTree {
public:
    explicit LaneTree(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5599505003912590171ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// LaneMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class LaneMachine {
public:
    enum class Op : int32_t { Not, Sub, Call, Jmp, Push, Pop, Dup, Jz, Mul, Eq, Swap, Ret, Lt, Store, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// GlyphTableLite: reflected CRC table for polynomial 0x9582D2EB.
static const uint32_t kGlyphTableLite[256] = {
    0x00000000u, 0x40E44AB5u, 0x81C8956Au, 0xC12CDFDFu, 0x28948F03u, 0x6870C5B6u,
    0xA95C1A69u, 0xE9B850DCu, 0x51291E06u, 0x11CD54B3u, 0xD0E18B6Cu, 0x9005C1D9u,
    0x79BD9105u, 0x3959DBB0u, 0xF875046Fu, 0xB8914EDAu, 0xA2523C0Cu, 0xE2B676B9u,
    0x239AA966u, 0x637EE3D3u, 0x8AC6B30Fu, 0xCA22F9BAu, 0x0B0E2665u, 0x4BEA6CD0u,
    0xF37B220Au, 0xB39F68BFu, 0x72B3B760u, 0x3257FDD5u, 0xDBEFAD09u, 0x9B0BE7BCu,
    0x5A273863u, 0x1AC372D6u, 0x6FA1DDCFu, 0x2F45977Au, 0xEE6948A5u, 0xAE8D0210u,
    0x473552CCu, 0x07D11879u, 0xC6FDC7A6u, 0x86198D13u, 0x3E88C3C9u, 0x7E6C897Cu,
    0xBF4056A3u, 0xFFA41C16u, 0x161C4CCAu, 0x56F8067Fu, 0x97D4D9A0u, 0xD7309315u,
    0xCDF3E1C3u, 0x8D17AB76u, 0x4C3B74A9u, 0x0CDF3E1Cu, 0xE5676EC0u, 0xA5832475u,
    0x64AFFBAAu, 0x244BB11Fu, 0x9CDAFFC5u, 0xDC3EB570u, 0x1D126AAFu, 0x5DF6201Au,
    0xB44E70C6u, 0xF4AA3A73u, 0x3586E5ACu, 0x7562AF19u, 0xDF43BB9Eu, 0x9FA7F12Bu,
    0x5E8B2EF4u, 0x1E6F6441u, 0xF7D7349Du, 0xB7337E28u, 0x761FA1F7u, 0x36FBEB42u,
    0x8E6AA598u, 0xCE8EEF2Du, 0x0FA230F2u, 0x4F467A47u, 0xA6FE2A9Bu, 0xE61A602Eu,
    0x2736BFF1u, 0x67D2F544u, 0x7D118792u, 0x3DF5CD27u, 0xFCD912F8u, 0xBC3D584Du,
    0x55850891u, 0x15614224u, 0xD44D9DFBu, 0x94A9D74Eu, 0x2C389994u, 0x6CDCD321u,
    0xADF00CFEu, 0xED14464Bu, 0x04AC1697u, 0x44485C22u, 0x856483FDu, 0xC580C948u,
    0xB0E26651u, 0xF0062CE4u, 0x312AF33Bu, 0x71CEB98Eu, 0x9876E952u, 0xD892A3E7u,
    0x19BE7C38u, 0x595A368Du, 0xE1CB7857u, 0xA12F32E2u, 0x6003ED3Du, 0x20E7A788u,
    0xC95FF754u, 0x89BBBDE1u, 0x4897623Eu, 0x0873288Bu, 0x12B05A5Du, 0x525410E8u,
    0x9378CF37u, 0xD39C8582u, 0x3A24D55Eu, 0x7AC09FEBu, 0xBBEC4034u, 0xFB080A81u,
    0x4399445Bu, 0x037D0EEEu, 0xC251D131u, 0x82B59B84u, 0x6B0DCB58u, 0x2BE981EDu,
    0xEAC55E32u, 0xAA211487u, 0x9582D2EBu, 0xD566985Eu, 0x144A4781u, 0x54AE0D34u,
    0xBD165DE8u, 0xFDF2175Du, 0x3CDEC882u, 0x7C3A8237u, 0xC4ABCCEDu, 0x844F8658u,
    0x45635987u, 0x05871332u, 0xEC3F43EEu, 0xACDB095Bu, 0x6DF7D684u, 0x2D139C31u,
    0x37D0EEE7u, 0x7734A452u, 0xB6187B8Du, 0xF6FC3138u, 0x1F4461E4u, 0x5FA02B51u,
    0x9E8CF48Eu, 0xDE68BE3Bu, 0x66F9F0E1u, 0x261DBA54u, 0xE731658Bu, 0xA7D52F3Eu,
    0x4E6D7FE2u, 0x0E893557u, 0xCFA5EA88u, 0x8F41A03Du, 0xFA230F24u, 0xBAC74591u,
    0x7BEB9A4Eu, 0x3B0FD0FBu, 0xD2B78027u, 0x9253CA92u, 0x537F154Du, 0x139B5FF8u,
    0xAB0A1122u, 0xEBEE5B97u, 0x2AC28448u, 0x6A26CEFDu, 0x839E9E21u, 0xC37AD494u,
    0x02560B4Bu, 0x42B241FEu, 0x58713328u, 0x1895799Du, 0xD9B9A642u, 0x995DECF7u,
    0x70E5BC2Bu, 0x3001F69Eu, 0xF12D2941u, 0xB1C963F4u, 0x09582D2Eu, 0x49BC679Bu,
    0x8890B844u, 0xC874F2F1u, 0x21CCA22Du, 0x6128E898u, 0xA0043747u, 0xE0E07DF2u,
    0x4AC16975u, 0x0A2523C0u, 0xCB09FC1Fu, 0x8BEDB6AAu, 0x6255E676u, 0x22B1ACC3u,
    0xE39D731Cu, 0xA37939A9u, 0x1BE87773u, 0x5B0C3DC6u, 0x9A20E219u, 0xDAC4A8ACu,
    0x337CF870u, 0x7398B2C5u, 0xB2B46D1Au, 0xF25027AFu, 0xE8935579u, 0xA8771FCCu,
    0x695BC013u, 0x29BF8AA6u, 0xC007DA7Au, 0x80E390CFu, 0x41CF4F10u, 0x012B05A5u,
    0xB9BA4B7Fu, 0xF95E01CAu, 0x3872DE15u, 0x789694A0u, 0x912EC47Cu, 0xD1CA8EC9u,
    0x10E65116u, 0x50021BA3u, 0x2560B4BAu, 0x6584FE0Fu, 0xA4A821D0u, 0xE44C6B65u,
    0x0DF43BB9u, 0x4D10710Cu, 0x8C3CAED3u, 0xCCD8E466u, 0x7449AABCu, 0x34ADE009u,
    0xF5813FD6u, 0xB5657563u, 0x5CDD25BFu, 0x1C396F0Au, 0xDD15B0D5u, 0x9DF1FA60u,
    0x873288B6u, 0xC7D6C203u, 0x06FA1DDCu, 0x461E5769u, 0xAFA607B5u, 0xEF424D00u,
    0x2E6E92DFu, 0x6E8AD86Au, 0xD61B96B0u, 0x96FFDC05u, 0x57D303DAu, 0x1737496Fu,
    0xFE8F19B3u, 0xBE6B5306u, 0x7F478CD9u, 0x3FA3C66Cu,
};
inline uint32_t crcGlyphTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketTable: reflected CRC table for polynomial 0x076FEB31.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x00B31CF6u, 0x016639ECu, 0x01D5251Au, 0x02CC73D8u, 0x027F6F2Eu,
    0x03AA4A34u, 0x031956C2u, 0x0598E7B0u, 0x052BFB46u, 0x04FEDE5Cu, 0x044DC2AAu,
    0x07549468u, 0x07E7889Eu, 0x0632AD84u, 0x0681B172u, 0x05EE1903u, 0x055D05F5u,
    0x048820EFu, 0x043B3C19u, 0x07226ADBu, 0x0791762Du, 0x06445337u, 0x06F74FC1u,
    0x0076FEB3u, 0x00C5E245u, 0x0110C75Fu, 0x01A3DBA9u, 0x02BA8D6Bu, 0x0209919Du,
    0x03DCB487u, 0x036FA871u, 0x0503E465u, 0x05B0F893u, 0x0465DD89u, 0x04D6C17Fu,
    0x07CF97BDu, 0x077C8B4Bu, 0x06A9AE51u, 0x061AB2A7u, 0x009B03D5u, 0x00281F23u,
    0x01FD3A39u, 0x014E26CFu, 0x0257700Du, 0x02E46CFBu, 0x033149E1u, 0x03825517u,
    0x00EDFD66u, 0x005EE190u, 0x018BC48Au, 0x0138D87Cu, 0x02218EBEu, 0x02929248u,
    0x0347B752u, 0x03F4ABA4u, 0x05751AD6u, 0x05C60620u, 0x0413233Au, 0x04A03FCCu,
    0x07B9690Eu, 0x070A75F8u, 0x06DF50E2u, 0x066C4C14u, 0x04D81EA9u, 0x046B025Fu,
    0x05BE2745u, 0x050D3BB3u, 0x06146D71u, 0x06A77187u, 0x0772549Du, 0x07C1486Bu,
    0x0140F919u, 0x01F3E5EFu, 0x0026C0F5u, 0x0095DC03u, 0x038C8AC1u, 0x033F9637u,
    0x02EAB32Du, 0x0259AFDBu, 0x013607AAu, 0x01851B5Cu, 0x00503E46u, 0x00E322B0u,
    0x03FA7472u, 0x03496884u, 0x029C4D9Eu, 0x022F5168u, 0x04AEE01Au, 0x041DFCECu,
    0x05C8D9F6u, 0x057BC500u, 0x066293C2u, 0x06D18F34u, 0x0704AA2Eu, 0x07B7B6D8u,
    0x01DBFACCu, 0x0168E63Au, 0x00BDC320u, 0x000EDFD6u, 0x03178914u, 0x03A495E2u,
    0x0271B0F8u, 0x02C2AC0Eu, 0x04431D7Cu, 0x04F0018Au, 0x05252490u, 0x05963866u,
    0x068F6EA4u, 0x063C7252u, 0x07E95748u, 0x075A4BBEu, 0x0435E3CFu, 0x0486FF39u,
    0x0553DA23u, 0x05E0C6D5u, 0x06F99017u, 0x064A8CE1u, 0x079FA9FBu, 0x072CB50Du,
    0x01AD047Fu, 0x011E1889u, 0x00CB3D93u, 0x00782165u, 0x036177A7u, 0x03D26B51u,
    0x02074E4Bu, 0x02B452BDu, 0x076FEB31u, 0x07DCF7C7u, 0x0609D2DDu, 0x06BACE2Bu,
    0x05A398E9u, 0x0510841Fu, 0x04C5A105u, 0x0476BDF3u, 0x02F70C81u, 0x02441077u,
    0x0391356Du, 0x0322299Bu, 0x003B7F59u, 0x008863AFu, 0x015D46B5u, 0x01EE5A43u,
    0x0281F232u, 0x0232EEC4u, 0x03E7CBDEu, 0x0354D728u, 0x004D81EAu, 0x00FE9D1Cu,
    0x012BB806u, 0x0198A4F0u, 0x07191582u, 0x07AA0974u, 0x067F2C6Eu, 0x06CC3098u,
    0x05D5665Au, 0x05667AACu, 0x04B35FB6u, 0x04004340u, 0x026C0F54u, 0x02DF13A2u,
    0x030A36B8u, 0x03B92A4Eu, 0x00A07C8Cu, 0x0013607Au, 0x01C64560u, 0x01755996u,
    0x07F4E8E4u, 0x0747F412u, 0x0692D108u, 0x0621CDFEu, 0x05389B3Cu, 0x058B87CAu,
    0x045EA2D0u, 0x04EDBE26u, 0x07821657u, 0x07310AA1u, 0x06E42FBBu, 0x0657334Du,
    0x054E658Fu, 0x05FD7979u, 0x04285C63u, 0x049B4095u, 0x021AF1E7u, 0x02A9ED11u,
    0x037CC80Bu, 0x03CFD4FDu, 0x00D6823Fu, 0x00659EC9u, 0x01B0BBD3u, 0x0103A725u,
    0x03B7F598u, 0x0304E96Eu, 0x02D1CC74u, 0x0262D082u, 0x017B8640u, 0x01C89AB6u,
    0x001DBFACu, 0x00AEA35Au, 0x062F1228u, 0x069C0EDEu, 0x07492BC4u, 0x07FA3732u,
    0x04E361F0u, 0x04507D06u, 0x0585581Cu, 0x053644EAu, 0x0659EC9Bu, 0x06EAF06Du,
    0x073FD577u, 0x078CC981u, 0x04959F43u, 0x042683B5u, 0x05F3A6AFu, 0x0540BA59u,
    0x03C10B2Bu, 0x037217DDu, 0x02A732C7u, 0x02142E31u, 0x010D78F3u, 0x01BE6405u,
    0x006B411Fu, 0x00D85DE9u, 0x06B411FDu, 0x06070D0Bu, 0x07D22811u, 0x076134E7u,
    0x04786225u, 0x04CB7ED3u, 0x051E5BC9u, 0x05AD473Fu, 0x032CF64Du, 0x039FEABBu,
    0x024ACFA1u, 0x02F9D357u, 0x01E08595u, 0x01539963u, 0x0086BC79u, 0x0035A08Fu,
    0x035A08FEu, 0x03E91408u, 0x023C3112u, 0x028F2DE4u, 0x01967B26u, 0x012567D0u,
    0x00F042CAu, 0x00435E3Cu, 0x06C2EF4Eu, 0x0671F3B8u, 0x07A4D6A2u, 0x0717CA54u,
    0x040E9C96u, 0x04BD8060u, 0x0568A57Au, 0x05DBB98Cu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
