// src/script/vm/packet_store_0310.cpp
// ath engine 41.30-beta -- script/vm
#include <mutex>
#include <cstdint>
#include <condition_variable>
#include <memory>
#include <thread>
#include <vector>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include "ath/net/token_resolver_0463.h"
#include "ath/net/voice_pool_0245.h"

namespace ath::script {

static constexpr const char* kBuild_0310 = "41.30-beta";

// HandleMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class HandleMachine {
public:
    enum class Op : int32_t { Div, Jmp, Add, Call, Push, Pop, Load, Sub, Dup, Store, Jz, Lt, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

// PacketVecLocal: 3-component vector helpers.
struct PacketVecLocal { float x, y, z; };
inline PacketVecLocal operator+(PacketVecLocal a, PacketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLocal operator-(PacketVecLocal a, PacketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLocal operator*(PacketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLocal a, PacketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLocal cross(PacketVecLocal a, PacketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLocal a) { return std::sqrt(dot(a, a)); }
inline PacketVecLocal normalize(PacketVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecLocal{0, 0, 0}; }
inline PacketVecLocal lerp(PacketVecLocal a, PacketVecLocal b, float t) { return a + (b - a) * t; }

// FrameTableSparse: reflected CRC table for polynomial 0x3FD97C53.
static const uint32_t kFrameTableSparse[256] = {
    0x00000000u, 0x2B45F228u, 0x29391CF7u, 0x027CEEDFu, 0x2DC0C149u, 0x06853361u,
    0x04F9DDBEu, 0x2FBC2F96u, 0x24337A35u, 0x0F76881Du, 0x0D0A66C2u, 0x264F94EAu,
    0x09F3BB7Cu, 0x22B64954u, 0x20CAA78Bu, 0x0B8F55A3u, 0x37D40CCDu, 0x1C91FEE5u,
    0x1EED103Au, 0x35A8E212u, 0x1A14CD84u, 0x31513FACu, 0x332DD173u, 0x1868235Bu,
    0x13E776F8u, 0x38A284D0u, 0x3ADE6A0Fu, 0x119B9827u, 0x3E27B7B1u, 0x15624599u,
    0x171EAB46u, 0x3C5B596Eu, 0x101AE13Du, 0x3B5F1315u, 0x3923FDCAu, 0x12660FE2u,
    0x3DDA2074u, 0x169FD25Cu, 0x14E33C83u, 0x3FA6CEABu, 0x34299B08u, 0x1F6C6920u,
    0x1D1087FFu, 0x365575D7u, 0x19E95A41u, 0x32ACA869u, 0x30D046B6u, 0x1B95B49Eu,
    0x27CEEDF0u, 0x0C8B1FD8u, 0x0EF7F107u, 0x25B2032Fu, 0x0A0E2CB9u, 0x214BDE91u,
    0x2337304Eu, 0x0872C266u, 0x03FD97C5u, 0x28B865EDu, 0x2AC48B32u, 0x0181791Au,
    0x2E3D568Cu, 0x0578A4A4u, 0x07044A7Bu, 0x2C41B853u, 0x2035C27Au, 0x0B703052u,
    0x090CDE8Du, 0x22492CA5u, 0x0DF50333u, 0x26B0F11Bu, 0x24CC1FC4u, 0x0F89EDECu,
    0x0406B84Fu, 0x2F434A67u, 0x2D3FA4B8u, 0x067A5690u, 0x29C67906u, 0x02838B2Eu,
    0x00FF65F1u, 0x2BBA97D9u, 0x17E1CEB7u, 0x3CA43C9Fu, 0x3ED8D240u, 0x159D2068u,
    0x3A210FFEu, 0x1164FDD6u, 0x13181309u, 0x385DE121u, 0x33D2B482u, 0x189746AAu,
    0x1AEBA875u, 0x31AE5A5Du, 0x1E1275CBu, 0x355787E3u, 0x372B693Cu, 0x1C6E9B14u,
    0x302F2347u, 0x1B6AD16Fu, 0x19163FB0u, 0x3253CD98u, 0x1DEFE20Eu, 0x36AA1026u,
    0x34D6FEF9u, 0x1F930CD1u, 0x141C5972u, 0x3F59AB5Au, 0x3D254585u, 0x1660B7ADu,
    0x39DC983Bu, 0x12996A13u, 0x10E584CCu, 0x3BA076E4u, 0x07FB2F8Au, 0x2CBEDDA2u,
    0x2EC2337Du, 0x0587C155u, 0x2A3BEEC3u, 0x017E1CEBu, 0x0302F234u, 0x2847001Cu,
    0x23C855BFu, 0x088DA797u, 0x0AF14948u, 0x21B4BB60u, 0x0E0894F6u, 0x254D66DEu,
    0x27318801u, 0x0C747A29u, 0x3FD97C53u, 0x149C8E7Bu, 0x16E060A4u, 0x3DA5928Cu,
    0x1219BD1Au, 0x395C4F32u, 0x3B20A1EDu, 0x106553C5u, 0x1BEA0666u, 0x30AFF44Eu,
    0x32D31A91u, 0x1996E8B9u, 0x362AC72Fu, 0x1D6F3507u, 0x1F13DBD8u, 0x345629F0u,
    0x080D709Eu, 0x234882B6u, 0x21346C69u, 0x0A719E41u, 0x25CDB1D7u, 0x0E8843FFu,
    0x0CF4AD20u, 0x27B15F08u, 0x2C3E0AABu, 0x077BF883u, 0x0507165Cu, 0x2E42E474u,
    0x01FECBE2u, 0x2ABB39CAu, 0x28C7D715u, 0x0382253Du, 0x2FC39D6Eu, 0x04866F46u,
    0x06FA8199u, 0x2DBF73B1u, 0x02035C27u, 0x2946AE0Fu, 0x2B3A40D0u, 0x007FB2F8u,
    0x0BF0E75Bu, 0x20B51573u, 0x22C9FBACu, 0x098C0984u, 0x26302612u, 0x0D75D43Au,
    0x0F093AE5u, 0x244CC8CDu, 0x181791A3u, 0x3352638Bu, 0x312E8D54u, 0x1A6B7F7Cu,
    0x35D750EAu, 0x1E92A2C2u, 0x1CEE4C1Du, 0x37ABBE35u, 0x3C24EB96u, 0x176119BEu,
    0x151DF761u, 0x3E580549u, 0x11E42ADFu, 0x3AA1D8F7u, 0x38DD3628u, 0x1398C400u,
    0x1FECBE29u, 0x34A94C01u, 0x36D5A2DEu, 0x1D9050F6u, 0x322C7F60u, 0x19698D48u,
    0x1B156397u, 0x305091BFu, 0x3BDFC41Cu, 0x109A3634u, 0x12E6D8EBu, 0x39A32AC3u,
    0x161F0555u, 0x3D5AF77Du, 0x3F2619A2u, 0x1463EB8Au, 0x2838B2E4u, 0x037D40CCu,
    0x0101AE13u, 0x2A445C3Bu, 0x05F873ADu, 0x2EBD8185u, 0x2CC16F5Au, 0x07849D72u,
    0x0C0BC8D1u, 0x274E3AF9u, 0x2532D426u, 0x0E77260Eu, 0x21CB0998u, 0x0A8EFBB0u,
    0x08F2156Fu, 0x23B7E747u, 0x0FF65F14u, 0x24B3AD3Cu, 0x26CF43E3u, 0x0D8AB1CBu,
    0x22369E5Du, 0x09736C75u, 0x0B0F82AAu, 0x204A7082u, 0x2BC52521u, 0x0080D709u,
    0x02FC39D6u, 0x29B9CBFEu, 0x0605E468u, 0x2D401640u, 0x2F3CF89Fu, 0x04790AB7u,
    0x382253D9u, 0x1367A1F1u, 0x111B4F2Eu, 0x3A5EBD06u, 0x15E29290u, 0x3EA760B8u,
    0x3CDB8E67u, 0x179E7C4Fu, 0x1C1129ECu, 0x3754DBC4u, 0x3528351Bu, 0x1E6DC733u,
    0x31D1E8A5u, 0x1A941A8Du, 0x18E8F452u, 0x33AD067Au,
};
inline uint32_t crcFrameTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellTree: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class CellTree {
public:
    explicit CellTree(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 689172040179264913ull) >> 35) & mask_; }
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

} // namespace ath::script
