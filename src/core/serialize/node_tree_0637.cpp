// src/core/serialize/node_tree_0637.cpp
// ath engine 41.30-beta -- core/serialize
#include <cmath>
#include <array>
#include <functional>
#include <string>
#include <algorithm>
#include <memory>
#include <mutex>
#include <cstdlib>

namespace ath::core {

static constexpr const char* kBuild_0637 = "41.30-beta";

// InputSinkShared: ring of formatted log records; oldest overwritten when full.
class InputSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class TokenStateStable : uint16_t {
    Reliable = 0,
    Resolved = 1,
    Unreliable = 4,
    Retired = 3,
    Closed = 8,
    Muted = 5,
    Sensor = 12,
    Sleeping = 14,
    Clean = 32,
    Draining = 36,
    Acked = 10,
    Ready = 44,
    Evicted = 13
};
inline const char* toString(TokenStateStable v) {
    switch (v) {
        case TokenStateStable::Reliable: return "Reliable";
        case TokenStateStable::Resolved: return "Resolved";
        case TokenStateStable::Unreliable: return "Unreliable";
        case TokenStateStable::Retired: return "Retired";
        case TokenStateStable::Closed: return "Closed";
        case TokenStateStable::Muted: return "Muted";
        case TokenStateStable::Sensor: return "Sensor";
        case TokenStateStable::Sleeping: return "Sleeping";
        case TokenStateStable::Clean: return "Clean";
        case TokenStateStable::Draining: return "Draining";
        case TokenStateStable::Acked: return "Acked";
        case TokenStateStable::Ready: return "Ready";
        case TokenStateStable::Evicted: return "Evicted";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0x78D4C7A3.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x7151E9BCu, 0x130A5C3Fu, 0x625BB583u, 0x2614B87Eu, 0x574551C2u,
    0x351EE441u, 0x444F0DFDu, 0x4C2970FCu, 0x3D789940u, 0x5F232CC3u, 0x2E72C57Fu,
    0x6A3DC882u, 0x1B6C213Eu, 0x793794BDu, 0x08667D01u, 0x69FB6EBFu, 0x18AA8703u,
    0x7AF13280u, 0x0BA0DB3Cu, 0x4FEFD6C1u, 0x3EBE3F7Du, 0x5CE58AFEu, 0x2DB46342u,
    0x25D21E43u, 0x5483F7FFu, 0x36D8427Cu, 0x4789ABC0u, 0x03C6A63Du, 0x72974F81u,
    0x10CCFA02u, 0x619D13BEu, 0x225F5239u, 0x530EBB85u, 0x31550E06u, 0x4004E7BAu,
    0x044BEA47u, 0x751A03FBu, 0x1741B678u, 0x66105FC4u, 0x6E7622C5u, 0x1F27CB79u,
    0x7D7C7EFAu, 0x0C2D9746u, 0x48629ABBu, 0x39337307u, 0x5B68C684u, 0x2A392F38u,
    0x4BA43C86u, 0x3AF5D53Au, 0x58AE60B9u, 0x29FF8905u, 0x6DB084F8u, 0x1CE16D44u,
    0x7EBAD8C7u, 0x0FEB317Bu, 0x078D4C7Au, 0x76DCA5C6u, 0x14871045u, 0x65D6F9F9u,
    0x2199F404u, 0x50C81DB8u, 0x3293A83Bu, 0x43C24187u, 0x44BEA472u, 0x35EF4DCEu,
    0x57B4F84Du, 0x26E511F1u, 0x62AA1C0Cu, 0x13FBF5B0u, 0x71A04033u, 0x00F1A98Fu,
    0x0897D48Eu, 0x79C63D32u, 0x1B9D88B1u, 0x6ACC610Du, 0x2E836CF0u, 0x5FD2854Cu,
    0x3D8930CFu, 0x4CD8D973u, 0x2D45CACDu, 0x5C142371u, 0x3E4F96F2u, 0x4F1E7F4Eu,
    0x0B5172B3u, 0x7A009B0Fu, 0x185B2E8Cu, 0x690AC730u, 0x616CBA31u, 0x103D538Du,
    0x7266E60Eu, 0x03370FB2u, 0x4778024Fu, 0x3629EBF3u, 0x54725E70u, 0x2523B7CCu,
    0x66E1F64Bu, 0x17B01FF7u, 0x75EBAA74u, 0x04BA43C8u, 0x40F54E35u, 0x31A4A789u,
    0x53FF120Au, 0x22AEFBB6u, 0x2AC886B7u, 0x5B996F0Bu, 0x39C2DA88u, 0x48933334u,
    0x0CDC3EC9u, 0x7D8DD775u, 0x1FD662F6u, 0x6E878B4Au, 0x0F1A98F4u, 0x7E4B7148u,
    0x1C10C4CBu, 0x6D412D77u, 0x290E208Au, 0x585FC936u, 0x3A047CB5u, 0x4B559509u,
    0x4333E808u, 0x326201B4u, 0x5039B437u, 0x21685D8Bu, 0x65275076u, 0x1476B9CAu,
    0x762D0C49u, 0x077CE5F5u, 0x78D4C7A3u, 0x09852E1Fu, 0x6BDE9B9Cu, 0x1A8F7220u,
    0x5EC07FDDu, 0x2F919661u, 0x4DCA23E2u, 0x3C9BCA5Eu, 0x34FDB75Fu, 0x45AC5EE3u,
    0x27F7EB60u, 0x56A602DCu, 0x12E90F21u, 0x63B8E69Du, 0x01E3531Eu, 0x70B2BAA2u,
    0x112FA91Cu, 0x607E40A0u, 0x0225F523u, 0x73741C9Fu, 0x373B1162u, 0x466AF8DEu,
    0x24314D5Du, 0x5560A4E1u, 0x5D06D9E0u, 0x2C57305Cu, 0x4E0C85DFu, 0x3F5D6C63u,
    0x7B12619Eu, 0x0A438822u, 0x68183DA1u, 0x1949D41Du, 0x5A8B959Au, 0x2BDA7C26u,
    0x4981C9A5u, 0x38D02019u, 0x7C9F2DE4u, 0x0DCEC458u, 0x6F9571DBu, 0x1EC49867u,
    0x16A2E566u, 0x67F30CDAu, 0x05A8B959u, 0x74F950E5u, 0x30B65D18u, 0x41E7B4A4u,
    0x23BC0127u, 0x52EDE89Bu, 0x3370FB25u, 0x42211299u, 0x207AA71Au, 0x512B4EA6u,
    0x1564435Bu, 0x6435AAE7u, 0x066E1F64u, 0x773FF6D8u, 0x7F598BD9u, 0x0E086265u,
    0x6C53D7E6u, 0x1D023E5Au, 0x594D33A7u, 0x281CDA1Bu, 0x4A476F98u, 0x3B168624u,
    0x3C6A63D1u, 0x4D3B8A6Du, 0x2F603FEEu, 0x5E31D652u, 0x1A7EDBAFu, 0x6B2F3213u,
    0x09748790u, 0x78256E2Cu, 0x7043132Du, 0x0112FA91u, 0x63494F12u, 0x1218A6AEu,
    0x5657AB53u, 0x270642EFu, 0x455DF76Cu, 0x340C1ED0u, 0x55910D6Eu, 0x24C0E4D2u,
    0x469B5151u, 0x37CAB8EDu, 0x7385B510u, 0x02D45CACu, 0x608FE92Fu, 0x11DE0093u,
    0x19B87D92u, 0x68E9942Eu, 0x0AB221ADu, 0x7BE3C811u, 0x3FACC5ECu, 0x4EFD2C50u,
    0x2CA699D3u, 0x5DF7706Fu, 0x1E3531E8u, 0x6F64D854u, 0x0D3F6DD7u, 0x7C6E846Bu,
    0x38218996u, 0x4970602Au, 0x2B2BD5A9u, 0x5A7A3C15u, 0x521C4114u, 0x234DA8A8u,
    0x41161D2Bu, 0x3047F497u, 0x7408F96Au, 0x055910D6u, 0x6702A555u, 0x16534CE9u,
    0x77CE5F57u, 0x069FB6EBu, 0x64C40368u, 0x1595EAD4u, 0x51DAE729u, 0x208B0E95u,
    0x42D0BB16u, 0x338152AAu, 0x3BE72FABu, 0x4AB6C617u, 0x28ED7394u, 0x59BC9A28u,
    0x1DF397D5u, 0x6CA27E69u, 0x0EF9CBEAu, 0x7FA82256u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class AnchorWriterEx {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class HandleReaderDense {
public:
    HandleReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct RegionStateShared {
    uint64_t entityId{};
    int32_t ammo{};
    float yaw{};
    float velY{};
    float posY{};
};
inline void write(AnchorWriterEx& w, const RegionStateShared& s) {
    w.writeVarint(0x995D);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
}
inline bool read(HandleReaderDense& r, RegionStateShared& s) {
    if (r.readVarint() != 0x995Du) return false;
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<int32_t>(r.readBits(16));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// BatchTable: reflected CRC table for polynomial 0x61431E95.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x163536C4u, 0x2C6A6D88u, 0x3A5F5B4Cu, 0x58D4DB10u, 0x4EE1EDD4u,
    0x74BEB698u, 0x628B805Cu, 0x732F8B0Bu, 0x651ABDCFu, 0x5F45E683u, 0x4970D047u,
    0x2BFB501Bu, 0x3DCE66DFu, 0x07913D93u, 0x11A40B57u, 0x24D92B3Du, 0x32EC1DF9u,
    0x08B346B5u, 0x1E867071u, 0x7C0DF02Du, 0x6A38C6E9u, 0x50679DA5u, 0x4652AB61u,
    0x57F6A036u, 0x41C396F2u, 0x7B9CCDBEu, 0x6DA9FB7Au, 0x0F227B26u, 0x19174DE2u,
    0x234816AEu, 0x357D206Au, 0x49B2567Au, 0x5F8760BEu, 0x65D83BF2u, 0x73ED0D36u,
    0x11668D6Au, 0x0753BBAEu, 0x3D0CE0E2u, 0x2B39D626u, 0x3A9DDD71u, 0x2CA8EBB5u,
    0x16F7B0F9u, 0x00C2863Du, 0x62490661u, 0x747C30A5u, 0x4E236BE9u, 0x58165D2Du,
    0x6D6B7D47u, 0x7B5E4B83u, 0x410110CFu, 0x5734260Bu, 0x35BFA657u, 0x238A9093u,
    0x19D5CBDFu, 0x0FE0FD1Bu, 0x1E44F64Cu, 0x0871C088u, 0x322E9BC4u, 0x241BAD00u,
    0x46902D5Cu, 0x50A51B98u, 0x6AFA40D4u, 0x7CCF7610u, 0x51E291DFu, 0x47D7A71Bu,
    0x7D88FC57u, 0x6BBDCA93u, 0x09364ACFu, 0x1F037C0Bu, 0x255C2747u, 0x33691183u,
    0x22CD1AD4u, 0x34F82C10u, 0x0EA7775Cu, 0x18924198u, 0x7A19C1C4u, 0x6C2CF700u,
    0x5673AC4Cu, 0x40469A88u, 0x753BBAE2u, 0x630E8C26u, 0x5951D76Au, 0x4F64E1AEu,
    0x2DEF61F2u, 0x3BDA5736u, 0x01850C7Au, 0x17B03ABEu, 0x061431E9u, 0x1021072Du,
    0x2A7E5C61u, 0x3C4B6AA5u, 0x5EC0EAF9u, 0x48F5DC3Du, 0x72AA8771u, 0x649FB1B5u,
    0x1850C7A5u, 0x0E65F161u, 0x343AAA2Du, 0x220F9CE9u, 0x40841CB5u, 0x56B12A71u,
    0x6CEE713Du, 0x7ADB47F9u, 0x6B7F4CAEu, 0x7D4A7A6Au, 0x47152126u, 0x512017E2u,
    0x33AB97BEu, 0x259EA17Au, 0x1FC1FA36u, 0x09F4CCF2u, 0x3C89EC98u, 0x2ABCDA5Cu,
    0x10E38110u, 0x06D6B7D4u, 0x645D3788u, 0x7268014Cu, 0x48375A00u, 0x5E026CC4u,
    0x4FA66793u, 0x59935157u, 0x63CC0A1Bu, 0x75F93CDFu, 0x1772BC83u, 0x01478A47u,
    0x3B18D10Bu, 0x2D2DE7CFu, 0x61431E95u, 0x77762851u, 0x4D29731Du, 0x5B1C45D9u,
    0x3997C585u, 0x2FA2F341u, 0x15FDA80Du, 0x03C89EC9u, 0x126C959Eu, 0x0459A35Au,
    0x3E06F816u, 0x2833CED2u, 0x4AB84E8Eu, 0x5C8D784Au, 0x66D22306u, 0x70E715C2u,
    0x459A35A8u, 0x53AF036Cu, 0x69F05820u, 0x7FC56EE4u, 0x1D4EEEB8u, 0x0B7BD87Cu,
    0x31248330u, 0x2711B5F4u, 0x36B5BEA3u, 0x20808867u, 0x1ADFD32Bu, 0x0CEAE5EFu,
    0x6E6165B3u, 0x78545377u, 0x420B083Bu, 0x543E3EFFu, 0x28F148EFu, 0x3EC47E2Bu,
    0x049B2567u, 0x12AE13A3u, 0x702593FFu, 0x6610A53Bu, 0x5C4FFE77u, 0x4A7AC8B3u,
    0x5BDEC3E4u, 0x4DEBF520u, 0x77B4AE6Cu, 0x618198A8u, 0x030A18F4u, 0x153F2E30u,
    0x2F60757Cu, 0x395543B8u, 0x0C2863D2u, 0x1A1D5516u, 0x20420E5Au, 0x3677389Eu,
    0x54FCB8C2u, 0x42C98E06u, 0x7896D54Au, 0x6EA3E38Eu, 0x7F07E8D9u, 0x6932DE1Du,
    0x536D8551u, 0x4558B395u, 0x27D333C9u, 0x31E6050Du, 0x0BB95E41u, 0x1D8C6885u,
    0x30A18F4Au, 0x2694B98Eu, 0x1CCBE2C2u, 0x0AFED406u, 0x6875545Au, 0x7E40629Eu,
    0x441F39D2u, 0x522A0F16u, 0x438E0441u, 0x55BB3285u, 0x6FE469C9u, 0x79D15F0Du,
    0x1B5ADF51u, 0x0D6FE995u, 0x3730B2D9u, 0x2105841Du, 0x1478A477u, 0x024D92B3u,
    0x3812C9FFu, 0x2E27FF3Bu, 0x4CAC7F67u, 0x5A9949A3u, 0x60C612EFu, 0x76F3242Bu,
    0x67572F7Cu, 0x716219B8u, 0x4B3D42F4u, 0x5D087430u, 0x3F83F46Cu, 0x29B6C2A8u,
    0x13E999E4u, 0x05DCAF20u, 0x7913D930u, 0x6F26EFF4u, 0x5579B4B8u, 0x434C827Cu,
    0x21C70220u, 0x37F234E4u, 0x0DAD6FA8u, 0x1B98596Cu, 0x0A3C523Bu, 0x1C0964FFu,
    0x26563FB3u, 0x30630977u, 0x52E8892Bu, 0x44DDBFEFu, 0x7E82E4A3u, 0x68B7D267u,
    0x5DCAF20Du, 0x4BFFC4C9u, 0x71A09F85u, 0x6795A941u, 0x051E291Du, 0x132B1FD9u,
    0x29744495u, 0x3F417251u, 0x2EE57906u, 0x38D04FC2u, 0x028F148Eu, 0x14BA224Au,
    0x7631A216u, 0x600494D2u, 0x5A5BCF9Eu, 0x4C6EF95Au,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactSinkShared: ring of formatted log records; oldest overwritten when full.
class ContactSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class TileWriterDense {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct EntryRecordLocal {
    float pitch{};
    uint32_t mask{};
    float yaw{};
    uint64_t health{};
    float velY{};
    uint64_t flags{};
};
inline void write(TileWriterDense& w, const EntryRecordLocal& s) {
    w.writeVarint(0x8554);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
}
inline bool read(SlotReader& r, EntryRecordLocal& s) {
    if (r.readVarint() != 0x8554u) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.flags = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// EntrySinkFast: ring of formatted log records; oldest overwritten when full.
class EntrySinkFast {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xCEFABBCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x41454A89u; k = (k << 17) | (k >> 15); k *= 0xE081386Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5C087955u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x41454A89u; t = (t << 17) | (t >> 15); t *= 0xE081386Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class FrameWriterDense {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class PacketReaderStable {
public:
    PacketReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct VoiceState {
    uint32_t tick{};
    uint8_t lod{};
    uint8_t entityId{};
    uint16_t flags{};
    int32_t stance{};
    float posX{};
    uint32_t ammo{};
};
inline void write(FrameWriterDense& w, const VoiceState& s) {
    w.writeVarint(0x6358);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
}
inline bool read(PacketReaderStable& r, VoiceState& s) {
    if (r.readVarint() != 0x6358u) return false;
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.ammo = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::core
