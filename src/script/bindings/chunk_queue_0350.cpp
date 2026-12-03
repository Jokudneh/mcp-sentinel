// src/script/bindings/chunk_queue_0350.cpp
// ath engine 41.30-beta -- script/bindings
#include <cstdlib>
#include <string>
#include <vector>
#include <cstddef>
#include <functional>

namespace ath::script {

static constexpr const char* kBuild_0350 = "41.30-beta";

// BatchMapLinear: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BatchMapLinear {
public:
    explicit BatchMapLinear(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4140661874305809831ull) >> 40) & mask_; }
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

// PixelMachineDense: stack interpreter, 15 opcodes, bounded by a step budget.
class PixelMachineDense {
public:
    enum class Op : int32_t { Pop, Dup, Call, Store, Div, Add, Jz, Lt, Sub, Swap, Not, Load, Mul, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// VoiceResolver: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class VoiceResolver {
public:
    explicit VoiceResolver(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2573261058735598185ull) >> 35) & mask_; }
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

// LayerMapOrdered: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class LayerMapOrdered {
public:
    explicit LayerMapOrdered(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8553991408602944471ull) >> 20) & mask_; }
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

// ContactTable: reflected CRC table for polynomial 0x8AABDAAB.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0xC46B728Bu, 0x9D815041u, 0x59EA22CAu, 0x2E5515D5u, 0xEA3E675Eu,
    0xB3D44594u, 0x77BF371Fu, 0x5CAA2BAAu, 0x98C15921u, 0xC12B7BEBu, 0x05400960u,
    0x72FF3E7Fu, 0xB6944CF4u, 0xEF7E6E3Eu, 0x2B151CB5u, 0xB9545754u, 0x7D3F25DFu,
    0x24D50715u, 0xE0BE759Eu, 0x97014281u, 0x536A300Au, 0x0A8012C0u, 0xCEEB604Bu,
    0xE5FE7CFEu, 0x21950E75u, 0x787F2CBFu, 0xBC145E34u, 0xCBAB692Bu, 0x0FC01BA0u,
    0x562A396Au, 0x92414BE1u, 0x67FF1BFFu, 0xA3946974u, 0xFA7E4BBEu, 0x3E153935u,
    0x49AA0E2Au, 0x8DC17CA1u, 0xD42B5E6Bu, 0x10402CE0u, 0x3B553055u, 0xFF3E42DEu,
    0xA6D46014u, 0x62BF129Fu, 0x15002580u, 0xD16B570Bu, 0x888175C1u, 0x4CEA074Au,
    0xDEAB4CABu, 0x1AC03E20u, 0x432A1CEAu, 0x87416E61u, 0xF0FE597Eu, 0x34952BF5u,
    0x6D7F093Fu, 0xA9147BB4u, 0x82016701u, 0x466A158Au, 0x1F803740u, 0xDBEB45CBu,
    0xAC5472D4u, 0x683F005Fu, 0x31D52295u, 0xF5BE501Eu, 0xCFFE37FEu, 0x0B954575u,
    0x527F67BFu, 0x96141534u, 0xE1AB222Bu, 0x25C050A0u, 0x7C2A726Au, 0xB84100E1u,
    0x93541C54u, 0x573F6EDFu, 0x0ED54C15u, 0xCABE3E9Eu, 0xBD010981u, 0x796A7B0Au,
    0x208059C0u, 0xE4EB2B4Bu, 0x76AA60AAu, 0xB2C11221u, 0xEB2B30EBu, 0x2F404260u,
    0x58FF757Fu, 0x9C9407F4u, 0xC57E253Eu, 0x011557B5u, 0x2A004B00u, 0xEE6B398Bu,
    0xB7811B41u, 0x73EA69CAu, 0x04555ED5u, 0xC03E2C5Eu, 0x99D40E94u, 0x5DBF7C1Fu,
    0xA8012C01u, 0x6C6A5E8Au, 0x35807C40u, 0xF1EB0ECBu, 0x865439D4u, 0x423F4B5Fu,
    0x1BD56995u, 0xDFBE1B1Eu, 0xF4AB07ABu, 0x30C07520u, 0x692A57EAu, 0xAD412561u,
    0xDAFE127Eu, 0x1E9560F5u, 0x477F423Fu, 0x831430B4u, 0x11557B55u, 0xD53E09DEu,
    0x8CD42B14u, 0x48BF599Fu, 0x3F006E80u, 0xFB6B1C0Bu, 0xA2813EC1u, 0x66EA4C4Au,
    0x4DFF50FFu, 0x89942274u, 0xD07E00BEu, 0x14157235u, 0x63AA452Au, 0xA7C137A1u,
    0xFE2B156Bu, 0x3A4067E0u, 0x8AABDAABu, 0x4EC0A820u, 0x172A8AEAu, 0xD341F861u,
    0xA4FECF7Eu, 0x6095BDF5u, 0x397F9F3Fu, 0xFD14EDB4u, 0xD601F101u, 0x126A838Au,
    0x4B80A140u, 0x8FEBD3CBu, 0xF854E4D4u, 0x3C3F965Fu, 0x65D5B495u, 0xA1BEC61Eu,
    0x33FF8DFFu, 0xF794FF74u, 0xAE7EDDBEu, 0x6A15AF35u, 0x1DAA982Au, 0xD9C1EAA1u,
    0x802BC86Bu, 0x4440BAE0u, 0x6F55A655u, 0xAB3ED4DEu, 0xF2D4F614u, 0x36BF849Fu,
    0x4100B380u, 0x856BC10Bu, 0xDC81E3C1u, 0x18EA914Au, 0xED54C154u, 0x293FB3DFu,
    0x70D59115u, 0xB4BEE39Eu, 0xC301D481u, 0x076AA60Au, 0x5E8084C0u, 0x9AEBF64Bu,
    0xB1FEEAFEu, 0x75959875u, 0x2C7FBABFu, 0xE814C834u, 0x9FABFF2Bu, 0x5BC08DA0u,
    0x022AAF6Au, 0xC641DDE1u, 0x54009600u, 0x906BE48Bu, 0xC981C641u, 0x0DEAB4CAu,
    0x7A5583D5u, 0xBE3EF15Eu, 0xE7D4D394u, 0x23BFA11Fu, 0x08AABDAAu, 0xCCC1CF21u,
    0x952BEDEBu, 0x51409F60u, 0x26FFA87Fu, 0xE294DAF4u, 0xBB7EF83Eu, 0x7F158AB5u,
    0x4555ED55u, 0x813E9FDEu, 0xD8D4BD14u, 0x1CBFCF9Fu, 0x6B00F880u, 0xAF6B8A0Bu,
    0xF681A8C1u, 0x32EADA4Au, 0x19FFC6FFu, 0xDD94B474u, 0x847E96BEu, 0x4015E435u,
    0x37AAD32Au, 0xF3C1A1A1u, 0xAA2B836Bu, 0x6E40F1E0u, 0xFC01BA01u, 0x386AC88Au,
    0x6180EA40u, 0xA5EB98CBu, 0xD254AFD4u, 0x163FDD5Fu, 0x4FD5FF95u, 0x8BBE8D1Eu,
    0xA0AB91ABu, 0x64C0E320u, 0x3D2AC1EAu, 0xF941B361u, 0x8EFE847Eu, 0x4A95F6F5u,
    0x137FD43Fu, 0xD714A6B4u, 0x22AAF6AAu, 0xE6C18421u, 0xBF2BA6EBu, 0x7B40D460u,
    0x0CFFE37Fu, 0xC89491F4u, 0x917EB33Eu, 0x5515C1B5u, 0x7E00DD00u, 0xBA6BAF8Bu,
    0xE3818D41u, 0x27EAFFCAu, 0x5055C8D5u, 0x943EBA5Eu, 0xCDD49894u, 0x09BFEA1Fu,
    0x9BFEA1FEu, 0x5F95D375u, 0x067FF1BFu, 0xC2148334u, 0xB5ABB42Bu, 0x71C0C6A0u,
    0x282AE46Au, 0xEC4196E1u, 0xC7548A54u, 0x033FF8DFu, 0x5AD5DA15u, 0x9EBEA89Eu,
    0xE9019F81u, 0x2D6AED0Au, 0x7480CFC0u, 0xB0EBBD4Bu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeSinkEx: ring of formatted log records; oldest overwritten when full.
class ProbeSinkEx {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleHeap: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class HandleHeap {
public:
    explicit HandleHeap(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7142451726178463433ull) >> 31) & mask_; }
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

enum class ChunkStateShared : uint16_t {
    Looping = 0,
    Resolved = 1,
    Pending = 2,
    Reliable = 3,
    Sensor = 8,
    Occluded = 10,
    Ordered = 24,
    Idle = 14,
    Open = 9,
    Visible = 18,
    Trigger = 20,
    Awake = 11,
    Corrected = 12,
    Staged = 26,
    Acked = 15,
    Active = 30
};
inline const char* toString(ChunkStateShared v) {
    switch (v) {
        case ChunkStateShared::Looping: return "Looping";
        case ChunkStateShared::Resolved: return "Resolved";
        case ChunkStateShared::Pending: return "Pending";
        case ChunkStateShared::Reliable: return "Reliable";
        case ChunkStateShared::Sensor: return "Sensor";
        case ChunkStateShared::Occluded: return "Occluded";
        case ChunkStateShared::Ordered: return "Ordered";
        case ChunkStateShared::Idle: return "Idle";
        case ChunkStateShared::Open: return "Open";
        case ChunkStateShared::Visible: return "Visible";
        case ChunkStateShared::Trigger: return "Trigger";
        case ChunkStateShared::Awake: return "Awake";
        case ChunkStateShared::Corrected: return "Corrected";
        case ChunkStateShared::Staged: return "Staged";
        case ChunkStateShared::Acked: return "Acked";
        case ChunkStateShared::Active: return "Active";
    }
    return "?";
}

// FrameMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class FrameMachine {
public:
    enum class Op : int32_t { Sub, Div, Lt, Swap, Ret, Not, Call, Jmp, Load, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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

// LaneMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class LaneMachine {
public:
    enum class Op : int32_t { Pop, Call, Sub, Eq, Div, Not, Jmp, Store, Add, Dup, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

inline uint32_t hashEntryMixLite(const void* data, size_t n, uint32_t seed = 0x413E0BCEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7E57C06Fu; k = (k << 13) | (k >> 19); k *= 0xD63EFE4Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD7360806u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7E57C06Fu; t = (t << 13) | (t >> 19); t *= 0xD63EFE4Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class GlyphMachine {
public:
    enum class Op : int32_t { Load, Add, Store, Jz, Div, Sub, Pop, Call, Eq, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

// CursorMachineEx: stack interpreter, 15 opcodes, bounded by a step budget.
class CursorMachineEx {
public:
    enum class Op : int32_t { Swap, Jz, Load, Add, Sub, Jmp, Eq, Call, Pop, Ret, Not, Lt, Div, Dup, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// BatchMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class BatchMachine {
public:
    enum class Op : int32_t { Div, Load, Jmp, Pop, Add, Dup, Lt, Eq, Swap, Push, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// BoneWindowDense: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class BoneWindowDense {
public:
    explicit BoneWindowDense(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1534595458500571819ull) >> 33) & mask_; }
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

// TokenGrid: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class TokenGrid {
public:
    explicit TokenGrid(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7536760466896712283ull) >> 29) & mask_; }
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

// ShardRegistrySparse: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ShardRegistrySparse {
public:
    explicit ShardRegistrySparse(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2497997100815602185ull) >> 21) & mask_; }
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

// PixelMachineEx: stack interpreter, 16 opcodes, bounded by a step budget.
class PixelMachineEx {
public:
    enum class Op : int32_t { Jmp, Div, Store, Call, Ret, Swap, Pop, Load, Sub, Lt, Add, Not, Push, Jz, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// GlyphMachineDense: stack interpreter, 11 opcodes, bounded by a step budget.
class GlyphMachineDense {
public:
    enum class Op : int32_t { Dup, Store, Sub, Load, Jmp, Not, Add, Call, Mul, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// ChunkListPacked: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ChunkListPacked {
public:
    explicit ChunkListPacked(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6231886881721847175ull) >> 27) & mask_; }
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

// FenceTableDense: reflected CRC table for polynomial 0x8FFC751D.
static const uint32_t kFenceTableDense[256] = {
    0x00000000u, 0x635ECD5Fu, 0xC6BD9ABEu, 0xA5E357E1u, 0x9283DF47u, 0xF1DD1218u,
    0x543E45F9u, 0x376088A6u, 0x3AFF54B5u, 0x59A199EAu, 0xFC42CE0Bu, 0x9F1C0354u,
    0xA87C8BF2u, 0xCB2246ADu, 0x6EC1114Cu, 0x0D9FDC13u, 0x75FEA96Au, 0x16A06435u,
    0xB34333D4u, 0xD01DFE8Bu, 0xE77D762Du, 0x8423BB72u, 0x21C0EC93u, 0x429E21CCu,
    0x4F01FDDFu, 0x2C5F3080u, 0x89BC6761u, 0xEAE2AA3Eu, 0xDD822298u, 0xBEDCEFC7u,
    0x1B3FB826u, 0x78617579u, 0xEBFD52D4u, 0x88A39F8Bu, 0x2D40C86Au, 0x4E1E0535u,
    0x797E8D93u, 0x1A2040CCu, 0xBFC3172Du, 0xDC9DDA72u, 0xD1020661u, 0xB25CCB3Eu,
    0x17BF9CDFu, 0x74E15180u, 0x4381D926u, 0x20DF1479u, 0x853C4398u, 0xE6628EC7u,
    0x9E03FBBEu, 0xFD5D36E1u, 0x58BE6100u, 0x3BE0AC5Fu, 0x0C8024F9u, 0x6FDEE9A6u,
    0xCA3DBE47u, 0xA9637318u, 0xA4FCAF0Bu, 0xC7A26254u, 0x624135B5u, 0x011FF8EAu,
    0x367F704Cu, 0x5521BD13u, 0xF0C2EAF2u, 0x939C27ADu, 0xC8024F93u, 0xAB5C82CCu,
    0x0EBFD52Du, 0x6DE11872u, 0x5A8190D4u, 0x39DF5D8Bu, 0x9C3C0A6Au, 0xFF62C735u,
    0xF2FD1B26u, 0x91A3D679u, 0x34408198u, 0x571E4CC7u, 0x607EC461u, 0x0320093Eu,
    0xA6C35EDFu, 0xC59D9380u, 0xBDFCE6F9u, 0xDEA22BA6u, 0x7B417C47u, 0x181FB118u,
    0x2F7F39BEu, 0x4C21F4E1u, 0xE9C2A300u, 0x8A9C6E5Fu, 0x8703B24Cu, 0xE45D7F13u,
    0x41BE28F2u, 0x22E0E5ADu, 0x15806D0Bu, 0x76DEA054u, 0xD33DF7B5u, 0xB0633AEAu,
    0x23FF1D47u, 0x40A1D018u, 0xE54287F9u, 0x861C4AA6u, 0xB17CC200u, 0xD2220F5Fu,
    0x77C158BEu, 0x149F95E1u, 0x190049F2u, 0x7A5E84ADu, 0xDFBDD34Cu, 0xBCE31E13u,
    0x8B8396B5u, 0xE8DD5BEAu, 0x4D3E0C0Bu, 0x2E60C154u, 0x5601B42Du, 0x355F7972u,
    0x90BC2E93u, 0xF3E2E3CCu, 0xC4826B6Au, 0xA7DCA635u, 0x023FF1D4u, 0x61613C8Bu,
    0x6CFEE098u, 0x0FA02DC7u, 0xAA437A26u, 0xC91DB779u, 0xFE7D3FDFu, 0x9D23F280u,
    0x38C0A561u, 0x5B9E683Eu, 0x8FFC751Du, 0xECA2B842u, 0x4941EFA3u, 0x2A1F22FCu,
    0x1D7FAA5Au, 0x7E216705u, 0xDBC230E4u, 0xB89CFDBBu, 0xB50321A8u, 0xD65DECF7u,
    0x73BEBB16u, 0x10E07649u, 0x2780FEEFu, 0x44DE33B0u, 0xE13D6451u, 0x8263A90Eu,
    0xFA02DC77u, 0x995C1128u, 0x3CBF46C9u, 0x5FE18B96u, 0x68810330u, 0x0BDFCE6Fu,
    0xAE3C998Eu, 0xCD6254D1u, 0xC0FD88C2u, 0xA3A3459Du, 0x0640127Cu, 0x651EDF23u,
    0x527E5785u, 0x31209ADAu, 0x94C3CD3Bu, 0xF79D0064u, 0x640127C9u, 0x075FEA96u,
    0xA2BCBD77u, 0xC1E27028u, 0xF682F88Eu, 0x95DC35D1u, 0x303F6230u, 0x5361AF6Fu,
    0x5EFE737Cu, 0x3DA0BE23u, 0x9843E9C2u, 0xFB1D249Du, 0xCC7DAC3Bu, 0xAF236164u,
    0x0AC03685u, 0x699EFBDAu, 0x11FF8EA3u, 0x72A143FCu, 0xD742141Du, 0xB41CD942u,
    0x837C51E4u, 0xE0229CBBu, 0x45C1CB5Au, 0x269F0605u, 0x2B00DA16u, 0x485E1749u,
    0xEDBD40A8u, 0x8EE38DF7u, 0xB9830551u, 0xDADDC80Eu, 0x7F3E9FEFu, 0x1C6052B0u,
    0x47FE3A8Eu, 0x24A0F7D1u, 0x8143A030u, 0xE21D6D6Fu, 0xD57DE5C9u, 0xB6232896u,
    0x13C07F77u, 0x709EB228u, 0x7D016E3Bu, 0x1E5FA364u, 0xBBBCF485u, 0xD8E239DAu,
    0xEF82B17Cu, 0x8CDC7C23u, 0x293F2BC2u, 0x4A61E69Du, 0x320093E4u, 0x515E5EBBu,
    0xF4BD095Au, 0x97E3C405u, 0xA0834CA3u, 0xC3DD81FCu, 0x663ED61Du, 0x05601B42u,
    0x08FFC751u, 0x6BA10A0Eu, 0xCE425DEFu, 0xAD1C90B0u, 0x9A7C1816u, 0xF922D549u,
    0x5CC182A8u, 0x3F9F4FF7u, 0xAC03685Au, 0xCF5DA505u, 0x6ABEF2E4u, 0x09E03FBBu,
    0x3E80B71Du, 0x5DDE7A42u, 0xF83D2DA3u, 0x9B63E0FCu, 0x96FC3CEFu, 0xF5A2F1B0u,
    0x5041A651u, 0x331F6B0Eu, 0x047FE3A8u, 0x67212EF7u, 0xC2C27916u, 0xA19CB449u,
    0xD9FDC130u, 0xBAA30C6Fu, 0x1F405B8Eu, 0x7C1E96D1u, 0x4B7E1E77u, 0x2820D328u,
    0x8DC384C9u, 0xEE9D4996u, 0xE3029585u, 0x805C58DAu, 0x25BF0F3Bu, 0x46E1C264u,
    0x71814AC2u, 0x12DF879Du, 0xB73CD07Cu, 0xD4621D23u,
};
inline uint32_t crcFenceTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
