// src/script/vm/bone_writer_0039.cpp
// ath engine 41.30-beta -- script/vm
#include <thread>
#include <new>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <cmath>
#include <utility>
#include "ath/render/entry_filter_0003.h"

namespace ath::script {

static constexpr const char* kBuild_0039 = "41.30-beta";

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class SpanState : uint16_t {
    Sequenced = 0,
    Resolved = 1,
    Acked = 2,
    Stalled = 12,
    Authoritative = 8,
    Lost = 5,
    Evicted = 13,
    Resident = 7,
    Retired = 9,
    Late = 18,
    Faded = 20,
    Predicted = 44,
    Pending = 48,
    Duplicate = 52,
    Muted = 28,
    Open = 60,
    Trigger = 16,
    OneShot = 17,
    Static = 36,
    Awake = 19,
    Draining = 40,
    Active = 21,
    Streaming = 45,
    Kinematic = 46
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Resolved: return "Resolved";
        case SpanState::Acked: return "Acked";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Authoritative: return "Authoritative";
        case SpanState::Lost: return "Lost";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Resident: return "Resident";
        case SpanState::Retired: return "Retired";
        case SpanState::Late: return "Late";
        case SpanState::Faded: return "Faded";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Pending: return "Pending";
        case SpanState::Duplicate: return "Duplicate";
        case SpanState::Muted: return "Muted";
        case SpanState::Open: return "Open";
        case SpanState::Trigger: return "Trigger";
        case SpanState::OneShot: return "OneShot";
        case SpanState::Static: return "Static";
        case SpanState::Awake: return "Awake";
        case SpanState::Draining: return "Draining";
        case SpanState::Active: return "Active";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Kinematic: return "Kinematic";
    }
    return "?";
}

// NodeMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class NodeMachine {
public:
    enum class Op : int32_t { Sub, Push, Lt, Jz, Not, Call, Mul, Store, Div, Eq, Load, Add, Dup, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// EntryMachineDense: stack interpreter, 11 opcodes, bounded by a step budget.
class EntryMachineDense {
public:
    enum class Op : int32_t { Pop, Load, Not, Jz, Jmp, Swap, Div, Add, Dup, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// SlotTable: reflected CRC table for polynomial 0x5F6BBD7F.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x01C3798Fu, 0x0386F31Eu, 0x02458A91u, 0x070DE63Cu, 0x06CE9FB3u,
    0x048B1522u, 0x05486CADu, 0x0E1BCC78u, 0x0FD8B5F7u, 0x0D9D3F66u, 0x0C5E46E9u,
    0x09162A44u, 0x08D553CBu, 0x0A90D95Au, 0x0B53A0D5u, 0x1C3798F0u, 0x1DF4E17Fu,
    0x1FB16BEEu, 0x1E721261u, 0x1B3A7ECCu, 0x1AF90743u, 0x18BC8DD2u, 0x197FF45Du,
    0x122C5488u, 0x13EF2D07u, 0x11AAA796u, 0x1069DE19u, 0x1521B2B4u, 0x14E2CB3Bu,
    0x16A741AAu, 0x17643825u, 0x386F31E0u, 0x39AC486Fu, 0x3BE9C2FEu, 0x3A2ABB71u,
    0x3F62D7DCu, 0x3EA1AE53u, 0x3CE424C2u, 0x3D275D4Du, 0x3674FD98u, 0x37B78417u,
    0x35F20E86u, 0x34317709u, 0x31791BA4u, 0x30BA622Bu, 0x32FFE8BAu, 0x333C9135u,
    0x2458A910u, 0x259BD09Fu, 0x27DE5A0Eu, 0x261D2381u, 0x23554F2Cu, 0x229636A3u,
    0x20D3BC32u, 0x2110C5BDu, 0x2A436568u, 0x2B801CE7u, 0x29C59676u, 0x2806EFF9u,
    0x2D4E8354u, 0x2C8DFADBu, 0x2EC8704Au, 0x2F0B09C5u, 0x70DE63C0u, 0x711D1A4Fu,
    0x735890DEu, 0x729BE951u, 0x77D385FCu, 0x7610FC73u, 0x745576E2u, 0x75960F6Du,
    0x7EC5AFB8u, 0x7F06D637u, 0x7D435CA6u, 0x7C802529u, 0x79C84984u, 0x780B300Bu,
    0x7A4EBA9Au, 0x7B8DC315u, 0x6CE9FB30u, 0x6D2A82BFu, 0x6F6F082Eu, 0x6EAC71A1u,
    0x6BE41D0Cu, 0x6A276483u, 0x6862EE12u, 0x69A1979Du, 0x62F23748u, 0x63314EC7u,
    0x6174C456u, 0x60B7BDD9u, 0x65FFD174u, 0x643CA8FBu, 0x6679226Au, 0x67BA5BE5u,
    0x48B15220u, 0x49722BAFu, 0x4B37A13Eu, 0x4AF4D8B1u, 0x4FBCB41Cu, 0x4E7FCD93u,
    0x4C3A4702u, 0x4DF93E8Du, 0x46AA9E58u, 0x4769E7D7u, 0x452C6D46u, 0x44EF14C9u,
    0x41A77864u, 0x406401EBu, 0x42218B7Au, 0x43E2F2F5u, 0x5486CAD0u, 0x5545B35Fu,
    0x570039CEu, 0x56C34041u, 0x538B2CECu, 0x52485563u, 0x500DDFF2u, 0x51CEA67Du,
    0x5A9D06A8u, 0x5B5E7F27u, 0x591BF5B6u, 0x58D88C39u, 0x5D90E094u, 0x5C53991Bu,
    0x5E16138Au, 0x5FD56A05u, 0x5F6BBD7Fu, 0x5EA8C4F0u, 0x5CED4E61u, 0x5D2E37EEu,
    0x58665B43u, 0x59A522CCu, 0x5BE0A85Du, 0x5A23D1D2u, 0x51707107u, 0x50B30888u,
    0x52F68219u, 0x5335FB96u, 0x567D973Bu, 0x57BEEEB4u, 0x55FB6425u, 0x54381DAAu,
    0x435C258Fu, 0x429F5C00u, 0x40DAD691u, 0x4119AF1Eu, 0x4451C3B3u, 0x4592BA3Cu,
    0x47D730ADu, 0x46144922u, 0x4D47E9F7u, 0x4C849078u, 0x4EC11AE9u, 0x4F026366u,
    0x4A4A0FCBu, 0x4B897644u, 0x49CCFCD5u, 0x480F855Au, 0x67048C9Fu, 0x66C7F510u,
    0x64827F81u, 0x6541060Eu, 0x60096AA3u, 0x61CA132Cu, 0x638F99BDu, 0x624CE032u,
    0x691F40E7u, 0x68DC3968u, 0x6A99B3F9u, 0x6B5ACA76u, 0x6E12A6DBu, 0x6FD1DF54u,
    0x6D9455C5u, 0x6C572C4Au, 0x7B33146Fu, 0x7AF06DE0u, 0x78B5E771u, 0x79769EFEu,
    0x7C3EF253u, 0x7DFD8BDCu, 0x7FB8014Du, 0x7E7B78C2u, 0x7528D817u, 0x74EBA198u,
    0x76AE2B09u, 0x776D5286u, 0x72253E2Bu, 0x73E647A4u, 0x71A3CD35u, 0x7060B4BAu,
    0x2FB5DEBFu, 0x2E76A730u, 0x2C332DA1u, 0x2DF0542Eu, 0x28B83883u, 0x297B410Cu,
    0x2B3ECB9Du, 0x2AFDB212u, 0x21AE12C7u, 0x206D6B48u, 0x2228E1D9u, 0x23EB9856u,
    0x26A3F4FBu, 0x27608D74u, 0x252507E5u, 0x24E67E6Au, 0x3382464Fu, 0x32413FC0u,
    0x3004B551u, 0x31C7CCDEu, 0x348FA073u, 0x354CD9FCu, 0x3709536Du, 0x36CA2AE2u,
    0x3D998A37u, 0x3C5AF3B8u, 0x3E1F7929u, 0x3FDC00A6u, 0x3A946C0Bu, 0x3B571584u,
    0x39129F15u, 0x38D1E69Au, 0x17DAEF5Fu, 0x161996D0u, 0x145C1C41u, 0x159F65CEu,
    0x10D70963u, 0x111470ECu, 0x1351FA7Du, 0x129283F2u, 0x19C12327u, 0x18025AA8u,
    0x1A47D039u, 0x1B84A9B6u, 0x1ECCC51Bu, 0x1F0FBC94u, 0x1D4A3605u, 0x1C894F8Au,
    0x0BED77AFu, 0x0A2E0E20u, 0x086B84B1u, 0x09A8FD3Eu, 0x0CE09193u, 0x0D23E81Cu,
    0x0F66628Du, 0x0EA51B02u, 0x05F6BBD7u, 0x0435C258u, 0x067048C9u, 0x07B33146u,
    0x02FB5DEBu, 0x03382464u, 0x017DAEF5u, 0x00BED77Au,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BatchModeSparse : uint16_t {
    Visible = 0,
    Retired = 4,
    Streaming = 8,
    None = 3,
    Trigger = 5,
    Locked = 6,
    Ducked = 7,
    Clean = 28,
    Reliable = 9,
    Pending = 10,
    Resolved = 40,
    Lost = 22,
    Acked = 12,
    Evicted = 13,
    Dirty = 29,
    Authoritative = 15,
    Queued = 16,
    Sleeping = 17,
    Shared = 18,
    Dynamic = 19,
    Interpolated = 20,
    Staged = 42,
    Ready = 23,
    Draining = 24
};
inline const char* toString(BatchModeSparse v) {
    switch (v) {
        case BatchModeSparse::Visible: return "Visible";
        case BatchModeSparse::Retired: return "Retired";
        case BatchModeSparse::Streaming: return "Streaming";
        case BatchModeSparse::None: return "None";
        case BatchModeSparse::Trigger: return "Trigger";
        case BatchModeSparse::Locked: return "Locked";
        case BatchModeSparse::Ducked: return "Ducked";
        case BatchModeSparse::Clean: return "Clean";
        case BatchModeSparse::Reliable: return "Reliable";
        case BatchModeSparse::Pending: return "Pending";
        case BatchModeSparse::Resolved: return "Resolved";
        case BatchModeSparse::Lost: return "Lost";
        case BatchModeSparse::Acked: return "Acked";
        case BatchModeSparse::Evicted: return "Evicted";
        case BatchModeSparse::Dirty: return "Dirty";
        case BatchModeSparse::Authoritative: return "Authoritative";
        case BatchModeSparse::Queued: return "Queued";
        case BatchModeSparse::Sleeping: return "Sleeping";
        case BatchModeSparse::Shared: return "Shared";
        case BatchModeSparse::Dynamic: return "Dynamic";
        case BatchModeSparse::Interpolated: return "Interpolated";
        case BatchModeSparse::Staged: return "Staged";
        case BatchModeSparse::Ready: return "Ready";
        case BatchModeSparse::Draining: return "Draining";
    }
    return "?";
}

} // namespace ath::script
