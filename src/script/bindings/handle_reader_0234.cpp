// src/script/bindings/handle_reader_0234.cpp
// ath engine 41.30-beta -- script/bindings
#include <vector>
#include <functional>
#include <string>
#include <cstddef>
#include <atomic>
#include <cstdint>
#include <condition_variable>
#include <utility>
#include <memory>

namespace ath::script {

static constexpr const char* kBuild_0234 = "41.30-beta";

// CellIndex: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CellIndex {
public:
    explicit CellIndex(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7907694440914047979ull) >> 30) & mask_; }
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

// CursorMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class CursorMachine {
public:
    enum class Op : int32_t { Call, Pop, Div, Sub, Push, Load, Mul, Eq, Add, Jz, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// FenceTableShared: reflected CRC table for polynomial 0x320B3D77.
static const uint32_t kFenceTableShared[256] = {
    0x00000000u, 0x1FE8C39Au, 0x3FD18734u, 0x203944AEu, 0x1BB57487u, 0x045DB71Du,
    0x2464F3B3u, 0x3B8C3029u, 0x376AE90Eu, 0x28822A94u, 0x08BB6E3Au, 0x1753ADA0u,
    0x2CDF9D89u, 0x33375E13u, 0x130E1ABDu, 0x0CE6D927u, 0x0AC3A8F3u, 0x152B6B69u,
    0x35122FC7u, 0x2AFAEC5Du, 0x1176DC74u, 0x0E9E1FEEu, 0x2EA75B40u, 0x314F98DAu,
    0x3DA941FDu, 0x22418267u, 0x0278C6C9u, 0x1D900553u, 0x261C357Au, 0x39F4F6E0u,
    0x19CDB24Eu, 0x062571D4u, 0x158751E6u, 0x0A6F927Cu, 0x2A56D6D2u, 0x35BE1548u,
    0x0E322561u, 0x11DAE6FBu, 0x31E3A255u, 0x2E0B61CFu, 0x22EDB8E8u, 0x3D057B72u,
    0x1D3C3FDCu, 0x02D4FC46u, 0x3958CC6Fu, 0x26B00FF5u, 0x06894B5Bu, 0x196188C1u,
    0x1F44F915u, 0x00AC3A8Fu, 0x20957E21u, 0x3F7DBDBBu, 0x04F18D92u, 0x1B194E08u,
    0x3B200AA6u, 0x24C8C93Cu, 0x282E101Bu, 0x37C6D381u, 0x17FF972Fu, 0x081754B5u,
    0x339B649Cu, 0x2C73A706u, 0x0C4AE3A8u, 0x13A22032u, 0x2B0EA3CCu, 0x34E66056u,
    0x14DF24F8u, 0x0B37E762u, 0x30BBD74Bu, 0x2F5314D1u, 0x0F6A507Fu, 0x108293E5u,
    0x1C644AC2u, 0x038C8958u, 0x23B5CDF6u, 0x3C5D0E6Cu, 0x07D13E45u, 0x1839FDDFu,
    0x3800B971u, 0x27E87AEBu, 0x21CD0B3Fu, 0x3E25C8A5u, 0x1E1C8C0Bu, 0x01F44F91u,
    0x3A787FB8u, 0x2590BC22u, 0x05A9F88Cu, 0x1A413B16u, 0x16A7E231u, 0x094F21ABu,
    0x29766505u, 0x369EA69Fu, 0x0D1296B6u, 0x12FA552Cu, 0x32C31182u, 0x2D2BD218u,
    0x3E89F22Au, 0x216131B0u, 0x0158751Eu, 0x1EB0B684u, 0x253C86ADu, 0x3AD44537u,
    0x1AED0199u, 0x0505C203u, 0x09E31B24u, 0x160BD8BEu, 0x36329C10u, 0x29DA5F8Au,
    0x12566FA3u, 0x0DBEAC39u, 0x2D87E897u, 0x326F2B0Du, 0x344A5AD9u, 0x2BA29943u,
    0x0B9BDDEDu, 0x14731E77u, 0x2FFF2E5Eu, 0x3017EDC4u, 0x102EA96Au, 0x0FC66AF0u,
    0x0320B3D7u, 0x1CC8704Du, 0x3CF134E3u, 0x2319F779u, 0x1895C750u, 0x077D04CAu,
    0x27444064u, 0x38AC83FEu, 0x320B3D77u, 0x2DE3FEEDu, 0x0DDABA43u, 0x123279D9u,
    0x29BE49F0u, 0x36568A6Au, 0x166FCEC4u, 0x09870D5Eu, 0x0561D479u, 0x1A8917E3u,
    0x3AB0534Du, 0x255890D7u, 0x1ED4A0FEu, 0x013C6364u, 0x210527CAu, 0x3EEDE450u,
    0x38C89584u, 0x2720561Eu, 0x071912B0u, 0x18F1D12Au, 0x237DE103u, 0x3C952299u,
    0x1CAC6637u, 0x0344A5ADu, 0x0FA27C8Au, 0x104ABF10u, 0x3073FBBEu, 0x2F9B3824u,
    0x1417080Du, 0x0BFFCB97u, 0x2BC68F39u, 0x342E4CA3u, 0x278C6C91u, 0x3864AF0Bu,
    0x185DEBA5u, 0x07B5283Fu, 0x3C391816u, 0x23D1DB8Cu, 0x03E89F22u, 0x1C005CB8u,
    0x10E6859Fu, 0x0F0E4605u, 0x2F3702ABu, 0x30DFC131u, 0x0B53F118u, 0x14BB3282u,
    0x3482762Cu, 0x2B6AB5B6u, 0x2D4FC462u, 0x32A707F8u, 0x129E4356u, 0x0D7680CCu,
    0x36FAB0E5u, 0x2912737Fu, 0x092B37D1u, 0x16C3F44Bu, 0x1A252D6Cu, 0x05CDEEF6u,
    0x25F4AA58u, 0x3A1C69C2u, 0x019059EBu, 0x1E789A71u, 0x3E41DEDFu, 0x21A91D45u,
    0x19059EBBu, 0x06ED5D21u, 0x26D4198Fu, 0x393CDA15u, 0x02B0EA3Cu, 0x1D5829A6u,
    0x3D616D08u, 0x2289AE92u, 0x2E6F77B5u, 0x3187B42Fu, 0x11BEF081u, 0x0E56331Bu,
    0x35DA0332u, 0x2A32C0A8u, 0x0A0B8406u, 0x15E3479Cu, 0x13C63648u, 0x0C2EF5D2u,
    0x2C17B17Cu, 0x33FF72E6u, 0x087342CFu, 0x179B8155u, 0x37A2C5FBu, 0x284A0661u,
    0x24ACDF46u, 0x3B441CDCu, 0x1B7D5872u, 0x04959BE8u, 0x3F19ABC1u, 0x20F1685Bu,
    0x00C82CF5u, 0x1F20EF6Fu, 0x0C82CF5Du, 0x136A0CC7u, 0x33534869u, 0x2CBB8BF3u,
    0x1737BBDAu, 0x08DF7840u, 0x28E63CEEu, 0x370EFF74u, 0x3BE82653u, 0x2400E5C9u,
    0x0439A167u, 0x1BD162FDu, 0x205D52D4u, 0x3FB5914Eu, 0x1F8CD5E0u, 0x0064167Au,
    0x064167AEu, 0x19A9A434u, 0x3990E09Au, 0x26782300u, 0x1DF41329u, 0x021CD0B3u,
    0x2225941Du, 0x3DCD5787u, 0x312B8EA0u, 0x2EC34D3Au, 0x0EFA0994u, 0x1112CA0Eu,
    0x2A9EFA27u, 0x357639BDu, 0x154F7D13u, 0x0AA7BE89u,
};
inline uint32_t crcFenceTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
