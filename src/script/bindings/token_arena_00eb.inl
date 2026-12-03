// src/script/bindings/token_arena_00eb.inl
// ath engine 41.30-beta -- script/bindings
#include <condition_variable>
#include <cstdint>
#include <string>
#include <new>
#include <utility>
#include "ath/net/entry_scheduler_0590.h"
#include "ath/core/probe_planner_0d8f.h"

namespace ath::script {

static constexpr const char* kBuild_00eb = "41.30-beta";

// FrameMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class FrameMachine {
public:
    enum class Op : int32_t { Pop, Load, Mul, Jz, Dup, Ret, Jmp, Lt, Call, Push, Sub, Eq, Not, Swap, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// BatchMachineDense: stack interpreter, 16 opcodes, bounded by a step budget.
class BatchMachineDense {
public:
    enum class Op : int32_t { Div, Eq, Call, Not, Jmp, Dup, Lt, Swap, Sub, Load, Store, Jz, Add, Ret, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorFilterLocal: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class AnchorFilterLocal {
public:
    explicit AnchorFilterLocal(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6874708836397712721ull) >> 27) & mask_; }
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

// TicketMachineLinear: stack interpreter, 11 opcodes, bounded by a step budget.
class TicketMachineLinear {
public:
    enum class Op : int32_t { Div, Call, Push, Jz, Load, Swap, Store, Pop, Sub, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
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

// NodeTable: reflected CRC table for polynomial 0xEFACADDF.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x75B7BD03u, 0xEB6F7A06u, 0x9ED8C705u, 0x0987AFB3u, 0x7C3012B0u,
    0xE2E8D5B5u, 0x975F68B6u, 0x130F5F66u, 0x66B8E265u, 0xF8602560u, 0x8DD79863u,
    0x1A88F0D5u, 0x6F3F4DD6u, 0xF1E78AD3u, 0x845037D0u, 0x261EBECCu, 0x53A903CFu,
    0xCD71C4CAu, 0xB8C679C9u, 0x2F99117Fu, 0x5A2EAC7Cu, 0xC4F66B79u, 0xB141D67Au,
    0x3511E1AAu, 0x40A65CA9u, 0xDE7E9BACu, 0xABC926AFu, 0x3C964E19u, 0x4921F31Au,
    0xD7F9341Fu, 0xA24E891Cu, 0x4C3D7D98u, 0x398AC09Bu, 0xA752079Eu, 0xD2E5BA9Du,
    0x45BAD22Bu, 0x300D6F28u, 0xAED5A82Du, 0xDB62152Eu, 0x5F3222FEu, 0x2A859FFDu,
    0xB45D58F8u, 0xC1EAE5FBu, 0x56B58D4Du, 0x2302304Eu, 0xBDDAF74Bu, 0xC86D4A48u,
    0x6A23C354u, 0x1F947E57u, 0x814CB952u, 0xF4FB0451u, 0x63A46CE7u, 0x1613D1E4u,
    0x88CB16E1u, 0xFD7CABE2u, 0x792C9C32u, 0x0C9B2131u, 0x9243E634u, 0xE7F45B37u,
    0x70AB3381u, 0x051C8E82u, 0x9BC44987u, 0xEE73F484u, 0x987AFB30u, 0xEDCD4633u,
    0x73158136u, 0x06A23C35u, 0x91FD5483u, 0xE44AE980u, 0x7A922E85u, 0x0F259386u,
    0x8B75A456u, 0xFEC21955u, 0x601ADE50u, 0x15AD6353u, 0x82F20BE5u, 0xF745B6E6u,
    0x699D71E3u, 0x1C2ACCE0u, 0xBE6445FCu, 0xCBD3F8FFu, 0x550B3FFAu, 0x20BC82F9u,
    0xB7E3EA4Fu, 0xC254574Cu, 0x5C8C9049u, 0x293B2D4Au, 0xAD6B1A9Au, 0xD8DCA799u,
    0x4604609Cu, 0x33B3DD9Fu, 0xA4ECB529u, 0xD15B082Au, 0x4F83CF2Fu, 0x3A34722Cu,
    0xD44786A8u, 0xA1F03BABu, 0x3F28FCAEu, 0x4A9F41ADu, 0xDDC0291Bu, 0xA8779418u,
    0x36AF531Du, 0x4318EE1Eu, 0xC748D9CEu, 0xB2FF64CDu, 0x2C27A3C8u, 0x59901ECBu,
    0xCECF767Du, 0xBB78CB7Eu, 0x25A00C7Bu, 0x5017B178u, 0xF2593864u, 0x87EE8567u,
    0x19364262u, 0x6C81FF61u, 0xFBDE97D7u, 0x8E692AD4u, 0x10B1EDD1u, 0x650650D2u,
    0xE1566702u, 0x94E1DA01u, 0x0A391D04u, 0x7F8EA007u, 0xE8D1C8B1u, 0x9D6675B2u,
    0x03BEB2B7u, 0x76090FB4u, 0xEFACADDFu, 0x9A1B10DCu, 0x04C3D7D9u, 0x71746ADAu,
    0xE62B026Cu, 0x939CBF6Fu, 0x0D44786Au, 0x78F3C569u, 0xFCA3F2B9u, 0x89144FBAu,
    0x17CC88BFu, 0x627B35BCu, 0xF5245D0Au, 0x8093E009u, 0x1E4B270Cu, 0x6BFC9A0Fu,
    0xC9B21313u, 0xBC05AE10u, 0x22DD6915u, 0x576AD416u, 0xC035BCA0u, 0xB58201A3u,
    0x2B5AC6A6u, 0x5EED7BA5u, 0xDABD4C75u, 0xAF0AF176u, 0x31D23673u, 0x44658B70u,
    0xD33AE3C6u, 0xA68D5EC5u, 0x385599C0u, 0x4DE224C3u, 0xA391D047u, 0xD6266D44u,
    0x48FEAA41u, 0x3D491742u, 0xAA167FF4u, 0xDFA1C2F7u, 0x417905F2u, 0x34CEB8F1u,
    0xB09E8F21u, 0xC5293222u, 0x5BF1F527u, 0x2E464824u, 0xB9192092u, 0xCCAE9D91u,
    0x52765A94u, 0x27C1E797u, 0x858F6E8Bu, 0xF038D388u, 0x6EE0148Du, 0x1B57A98Eu,
    0x8C08C138u, 0xF9BF7C3Bu, 0x6767BB3Eu, 0x12D0063Du, 0x968031EDu, 0xE3378CEEu,
    0x7DEF4BEBu, 0x0858F6E8u, 0x9F079E5Eu, 0xEAB0235Du, 0x7468E458u, 0x01DF595Bu,
    0x77D656EFu, 0x0261EBECu, 0x9CB92CE9u, 0xE90E91EAu, 0x7E51F95Cu, 0x0BE6445Fu,
    0x953E835Au, 0xE0893E59u, 0x64D90989u, 0x116EB48Au, 0x8FB6738Fu, 0xFA01CE8Cu,
    0x6D5EA63Au, 0x18E91B39u, 0x8631DC3Cu, 0xF386613Fu, 0x51C8E823u, 0x247F5520u,
    0xBAA79225u, 0xCF102F26u, 0x584F4790u, 0x2DF8FA93u, 0xB3203D96u, 0xC6978095u,
    0x42C7B745u, 0x37700A46u, 0xA9A8CD43u, 0xDC1F7040u, 0x4B4018F6u, 0x3EF7A5F5u,
    0xA02F62F0u, 0xD598DFF3u, 0x3BEB2B77u, 0x4E5C9674u, 0xD0845171u, 0xA533EC72u,
    0x326C84C4u, 0x47DB39C7u, 0xD903FEC2u, 0xACB443C1u, 0x28E47411u, 0x5D53C912u,
    0xC38B0E17u, 0xB63CB314u, 0x2163DBA2u, 0x54D466A1u, 0xCA0CA1A4u, 0xBFBB1CA7u,
    0x1DF595BBu, 0x684228B8u, 0xF69AEFBDu, 0x832D52BEu, 0x14723A08u, 0x61C5870Bu,
    0xFF1D400Eu, 0x8AAAFD0Du, 0x0EFACADDu, 0x7B4D77DEu, 0xE595B0DBu, 0x90220DD8u,
    0x077D656Eu, 0x72CAD86Du, 0xEC121F68u, 0x99A5A26Bu,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileMachineSparse: stack interpreter, 14 opcodes, bounded by a step budget.
class TileMachineSparse {
public:
    enum class Op : int32_t { Pop, Add, Eq, Div, Mul, Store, Jmp, Ret, Jz, Call, Lt, Swap, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// VoiceMachineSparse: stack interpreter, 16 opcodes, bounded by a step budget.
class VoiceMachineSparse {
public:
    enum class Op : int32_t { Not, Sub, Mul, Call, Store, Dup, Add, Jz, Jmp, Pop, Load, Eq, Swap, Div, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// InputTable: reflected CRC table for polynomial 0x725A371D.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x27049B43u, 0x4E093686u, 0x690DADC5u, 0x78A60337u, 0x5FA29874u,
    0x36AF35B1u, 0x11ABAEF2u, 0x15F86855u, 0x32FCF316u, 0x5BF15ED3u, 0x7CF5C590u,
    0x6D5E6B62u, 0x4A5AF021u, 0x23575DE4u, 0x0453C6A7u, 0x2BF0D0AAu, 0x0CF44BE9u,
    0x65F9E62Cu, 0x42FD7D6Fu, 0x5356D39Du, 0x745248DEu, 0x1D5FE51Bu, 0x3A5B7E58u,
    0x3E08B8FFu, 0x190C23BCu, 0x70018E79u, 0x5705153Au, 0x46AEBBC8u, 0x61AA208Bu,
    0x08A78D4Eu, 0x2FA3160Du, 0x57E1A154u, 0x70E53A17u, 0x19E897D2u, 0x3EEC0C91u,
    0x2F47A263u, 0x08433920u, 0x614E94E5u, 0x464A0FA6u, 0x4219C901u, 0x651D5242u,
    0x0C10FF87u, 0x2B1464C4u, 0x3ABFCA36u, 0x1DBB5175u, 0x74B6FCB0u, 0x53B267F3u,
    0x7C1171FEu, 0x5B15EABDu, 0x32184778u, 0x151CDC3Bu, 0x04B772C9u, 0x23B3E98Au,
    0x4ABE444Fu, 0x6DBADF0Cu, 0x69E919ABu, 0x4EED82E8u, 0x27E02F2Du, 0x00E4B46Eu,
    0x114F1A9Cu, 0x364B81DFu, 0x5F462C1Au, 0x7842B759u, 0x4B772C93u, 0x6C73B7D0u,
    0x057E1A15u, 0x227A8156u, 0x33D12FA4u, 0x14D5B4E7u, 0x7DD81922u, 0x5ADC8261u,
    0x5E8F44C6u, 0x798BDF85u, 0x10867240u, 0x3782E903u, 0x262947F1u, 0x012DDCB2u,
    0x68207177u, 0x4F24EA34u, 0x6087FC39u, 0x4783677Au, 0x2E8ECABFu, 0x098A51FCu,
    0x1821FF0Eu, 0x3F25644Du, 0x5628C988u, 0x712C52CBu, 0x757F946Cu, 0x527B0F2Fu,
    0x3B76A2EAu, 0x1C7239A9u, 0x0DD9975Bu, 0x2ADD0C18u, 0x43D0A1DDu, 0x64D43A9Eu,
    0x1C968DC7u, 0x3B921684u, 0x529FBB41u, 0x759B2002u, 0x64308EF0u, 0x433415B3u,
    0x2A39B876u, 0x0D3D2335u, 0x096EE592u, 0x2E6A7ED1u, 0x4767D314u, 0x60634857u,
    0x71C8E6A5u, 0x56CC7DE6u, 0x3FC1D023u, 0x18C54B60u, 0x37665D6Du, 0x1062C62Eu,
    0x796F6BEBu, 0x5E6BF0A8u, 0x4FC05E5Au, 0x68C4C519u, 0x01C968DCu, 0x26CDF39Fu,
    0x229E3538u, 0x059AAE7Bu, 0x6C9703BEu, 0x4B9398FDu, 0x5A38360Fu, 0x7D3CAD4Cu,
    0x14310089u, 0x33359BCAu, 0x725A371Du, 0x555EAC5Eu, 0x3C53019Bu, 0x1B579AD8u,
    0x0AFC342Au, 0x2DF8AF69u, 0x44F502ACu, 0x63F199EFu, 0x67A25F48u, 0x40A6C40Bu,
    0x29AB69CEu, 0x0EAFF28Du, 0x1F045C7Fu, 0x3800C73Cu, 0x510D6AF9u, 0x7609F1BAu,
    0x59AAE7B7u, 0x7EAE7CF4u, 0x17A3D131u, 0x30A74A72u, 0x210CE480u, 0x06087FC3u,
    0x6F05D206u, 0x48014945u, 0x4C528FE2u, 0x6B5614A1u, 0x025BB964u, 0x255F2227u,
    0x34F48CD5u, 0x13F01796u, 0x7AFDBA53u, 0x5DF92110u, 0x25BB9649u, 0x02BF0D0Au,
    0x6BB2A0CFu, 0x4CB63B8Cu, 0x5D1D957Eu, 0x7A190E3Du, 0x1314A3F8u, 0x341038BBu,
    0x3043FE1Cu, 0x1747655Fu, 0x7E4AC89Au, 0x594E53D9u, 0x48E5FD2Bu, 0x6FE16668u,
    0x06ECCBADu, 0x21E850EEu, 0x0E4B46E3u, 0x294FDDA0u, 0x40427065u, 0x6746EB26u,
    0x76ED45D4u, 0x51E9DE97u, 0x38E47352u, 0x1FE0E811u, 0x1BB32EB6u, 0x3CB7B5F5u,
    0x55BA1830u, 0x72BE8373u, 0x63152D81u, 0x4411B6C2u, 0x2D1C1B07u, 0x0A188044u,
    0x392D1B8Eu, 0x1E2980CDu, 0x77242D08u, 0x5020B64Bu, 0x418B18B9u, 0x668F83FAu,
    0x0F822E3Fu, 0x2886B57Cu, 0x2CD573DBu, 0x0BD1E898u, 0x62DC455Du, 0x45D8DE1Eu,
    0x547370ECu, 0x7377EBAFu, 0x1A7A466Au, 0x3D7EDD29u, 0x12DDCB24u, 0x35D95067u,
    0x5CD4FDA2u, 0x7BD066E1u, 0x6A7BC813u, 0x4D7F5350u, 0x2472FE95u, 0x037665D6u,
    0x0725A371u, 0x20213832u, 0x492C95F7u, 0x6E280EB4u, 0x7F83A046u, 0x58873B05u,
    0x318A96C0u, 0x168E0D83u, 0x6ECCBADAu, 0x49C82199u, 0x20C58C5Cu, 0x07C1171Fu,
    0x166AB9EDu, 0x316E22AEu, 0x58638F6Bu, 0x7F671428u, 0x7B34D28Fu, 0x5C3049CCu,
    0x353DE409u, 0x12397F4Au, 0x0392D1B8u, 0x24964AFBu, 0x4D9BE73Eu, 0x6A9F7C7Du,
    0x453C6A70u, 0x6238F133u, 0x0B355CF6u, 0x2C31C7B5u, 0x3D9A6947u, 0x1A9EF204u,
    0x73935FC1u, 0x5497C482u, 0x50C40225u, 0x77C09966u, 0x1ECD34A3u, 0x39C9AFE0u,
    0x28620112u, 0x0F669A51u, 0x666B3794u, 0x416FACD7u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
