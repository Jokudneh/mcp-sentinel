// src/script/vm/chunk_cursor_0579.inl
// ath engine 41.30-beta -- script/vm
#include <utility>
#include <thread>
#include <vector>
#include <mutex>
#include <string>
#include <array>
#include <functional>

namespace ath::script {

static constexpr const char* kBuild_0579 = "41.30-beta";

// PixelTable: reflected CRC table for polynomial 0x30A1908D.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x29D7912Cu, 0x32EC0343u, 0x1B3B926Fu, 0x049B279Du, 0x2D4CB6B1u,
    0x367724DEu, 0x1FA0B5F2u, 0x09364F3Au, 0x20E1DE16u, 0x3BDA4C79u, 0x120DDD55u,
    0x0DAD68A7u, 0x247AF98Bu, 0x3F416BE4u, 0x1696FAC8u, 0x126C9E74u, 0x3BBB0F58u,
    0x20809D37u, 0x09570C1Bu, 0x16F7B9E9u, 0x3F2028C5u, 0x241BBAAAu, 0x0DCC2B86u,
    0x1B5AD14Eu, 0x328D4062u, 0x29B6D20Du, 0x00614321u, 0x1FC1F6D3u, 0x361667FFu,
    0x2D2DF590u, 0x04FA64BCu, 0x24D93CE8u, 0x0D0EADC4u, 0x16353FABu, 0x3FE2AE87u,
    0x20421B75u, 0x09958A59u, 0x12AE1836u, 0x3B79891Au, 0x2DEF73D2u, 0x0438E2FEu,
    0x1F037091u, 0x36D4E1BDu, 0x2974544Fu, 0x00A3C563u, 0x1B98570Cu, 0x324FC620u,
    0x36B5A29Cu, 0x1F6233B0u, 0x0459A1DFu, 0x2D8E30F3u, 0x322E8501u, 0x1BF9142Du,
    0x00C28642u, 0x2915176Eu, 0x3F83EDA6u, 0x16547C8Au, 0x0D6FEEE5u, 0x24B87FC9u,
    0x3B18CA3Bu, 0x12CF5B17u, 0x09F4C978u, 0x20235854u, 0x28F158CBu, 0x0126C9E7u,
    0x1A1D5B88u, 0x33CACAA4u, 0x2C6A7F56u, 0x05BDEE7Au, 0x1E867C15u, 0x3751ED39u,
    0x21C717F1u, 0x081086DDu, 0x132B14B2u, 0x3AFC859Eu, 0x255C306Cu, 0x0C8BA140u,
    0x17B0332Fu, 0x3E67A203u, 0x3A9DC6BFu, 0x134A5793u, 0x0871C5FCu, 0x21A654D0u,
    0x3E06E122u, 0x17D1700Eu, 0x0CEAE261u, 0x253D734Du, 0x33AB8985u, 0x1A7C18A9u,
    0x01478AC6u, 0x28901BEAu, 0x3730AE18u, 0x1EE73F34u, 0x05DCAD5Bu, 0x2C0B3C77u,
    0x0C286423u, 0x25FFF50Fu, 0x3EC46760u, 0x1713F64Cu, 0x08B343BEu, 0x2164D292u,
    0x3A5F40FDu, 0x1388D1D1u, 0x051E2B19u, 0x2CC9BA35u, 0x37F2285Au, 0x1E25B976u,
    0x01850C84u, 0x28529DA8u, 0x33690FC7u, 0x1ABE9EEBu, 0x1E44FA57u, 0x37936B7Bu,
    0x2CA8F914u, 0x057F6838u, 0x1ADFDDCAu, 0x33084CE6u, 0x2833DE89u, 0x01E44FA5u,
    0x1772B56Du, 0x3EA52441u, 0x259EB62Eu, 0x0C492702u, 0x13E992F0u, 0x3A3E03DCu,
    0x210591B3u, 0x08D2009Fu, 0x30A1908Du, 0x197601A1u, 0x024D93CEu, 0x2B9A02E2u,
    0x343AB710u, 0x1DED263Cu, 0x06D6B453u, 0x2F01257Fu, 0x3997DFB7u, 0x10404E9Bu,
    0x0B7BDCF4u, 0x22AC4DD8u, 0x3D0CF82Au, 0x14DB6906u, 0x0FE0FB69u, 0x26376A45u,
    0x22CD0EF9u, 0x0B1A9FD5u, 0x10210DBAu, 0x39F69C96u, 0x26562964u, 0x0F81B848u,
    0x14BA2A27u, 0x3D6DBB0Bu, 0x2BFB41C3u, 0x022CD0EFu, 0x19174280u, 0x30C0D3ACu,
    0x2F60665Eu, 0x06B7F772u, 0x1D8C651Du, 0x345BF431u, 0x1478AC65u, 0x3DAF3D49u,
    0x2694AF26u, 0x0F433E0Au, 0x10E38BF8u, 0x39341AD4u, 0x220F88BBu, 0x0BD81997u,
    0x1D4EE35Fu, 0x34997273u, 0x2FA2E01Cu, 0x06757130u, 0x19D5C4C2u, 0x300255EEu,
    0x2B39C781u, 0x02EE56ADu, 0x06143211u, 0x2FC3A33Du, 0x34F83152u, 0x1D2FA07Eu,
    0x028F158Cu, 0x2B5884A0u, 0x306316CFu, 0x19B487E3u, 0x0F227D2Bu, 0x26F5EC07u,
    0x3DCE7E68u, 0x1419EF44u, 0x0BB95AB6u, 0x226ECB9Au, 0x395559F5u, 0x1082C8D9u,
    0x1850C846u, 0x3187596Au, 0x2ABCCB05u, 0x036B5A29u, 0x1CCBEFDBu, 0x351C7EF7u,
    0x2E27EC98u, 0x07F07DB4u, 0x1166877Cu, 0x38B11650u, 0x238A843Fu, 0x0A5D1513u,
    0x15FDA0E1u, 0x3C2A31CDu, 0x2711A3A2u, 0x0EC6328Eu, 0x0A3C5632u, 0x23EBC71Eu,
    0x38D05571u, 0x1107C45Du, 0x0EA771AFu, 0x2770E083u, 0x3C4B72ECu, 0x159CE3C0u,
    0x030A1908u, 0x2ADD8824u, 0x31E61A4Bu, 0x18318B67u, 0x07913E95u, 0x2E46AFB9u,
    0x357D3DD6u, 0x1CAAACFAu, 0x3C89F4AEu, 0x155E6582u, 0x0E65F7EDu, 0x27B266C1u,
    0x3812D333u, 0x11C5421Fu, 0x0AFED070u, 0x2329415Cu, 0x35BFBB94u, 0x1C682AB8u,
    0x0753B8D7u, 0x2E8429FBu, 0x31249C09u, 0x18F30D25u, 0x03C89F4Au, 0x2A1F0E66u,
    0x2EE56ADAu, 0x0732FBF6u, 0x1C096999u, 0x35DEF8B5u, 0x2A7E4D47u, 0x03A9DC6Bu,
    0x18924E04u, 0x3145DF28u, 0x27D325E0u, 0x0E04B4CCu, 0x153F26A3u, 0x3CE8B78Fu,
    0x2348027Du, 0x0A9F9351u, 0x11A4013Eu, 0x38739012u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelMachinePacked: stack interpreter, 11 opcodes, bounded by a step budget.
class PixelMachinePacked {
public:
    enum class Op : int32_t { Swap, Call, Sub, Jmp, Jz, Not, Pop, Lt, Store, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Pop: --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

// NodeHeapDense: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class NodeHeapDense {
public:
    explicit NodeHeapDense(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7352716435147270647ull) >> 34) & mask_; }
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

// RegionSinkOrdered: ring of formatted log records; oldest overwritten when full.
class RegionSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputAllocator: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class InputAllocator {
public:
    explicit InputAllocator(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 728621586540521321ull) >> 34) & mask_; }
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

// SpanCacheEx: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SpanCacheEx {
public:
    explicit SpanCacheEx(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6479626106926528151ull) >> 26) & mask_; }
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

// BatchSinkShared: ring of formatted log records; oldest overwritten when full.
class BatchSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactStreamSparse: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ContactStreamSparse {
public:
    explicit ContactStreamSparse(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8568057540986626503ull) >> 34) & mask_; }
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

// ShardPoolEx: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ShardPoolEx {
public:
    explicit ShardPoolEx(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7686766389920323319ull) >> 32) & mask_; }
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

// PixelMachineMt: stack interpreter, 16 opcodes, bounded by a step budget.
class PixelMachineMt {
public:
    enum class Op : int32_t { Sub, Jz, Not, Lt, Call, Swap, Dup, Jmp, Pop, Mul, Div, Push, Load, Eq, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

} // namespace ath::script
