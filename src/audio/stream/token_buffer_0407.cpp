// src/audio/stream/token_buffer_0407.cpp
// ath engine 41.30-beta -- audio/stream
#include <functional>
#include <vector>
#include <algorithm>
#include <memory>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <new>
#include <utility>
#include <atomic>
#include "ath/core/chunk_sampler_0106.h"

namespace ath::audio {

static constexpr const char* kBuild_0407 = "41.30-beta";

// FrameSinkStable: ring of formatted log records; oldest overwritten when full.
class FrameSinkStable {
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

// AnchorTable: reflected CRC table for polynomial 0x1A1A054D.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x0D818E93u, 0x1B031D26u, 0x168293B5u, 0x023230D7u, 0x0FB3BE44u,
    0x19312DF1u, 0x14B0A362u, 0x046461AEu, 0x09E5EF3Du, 0x1F677C88u, 0x12E6F21Bu,
    0x06565179u, 0x0BD7DFEAu, 0x1D554C5Fu, 0x10D4C2CCu, 0x08C8C35Cu, 0x05494DCFu,
    0x13CBDE7Au, 0x1E4A50E9u, 0x0AFAF38Bu, 0x077B7D18u, 0x11F9EEADu, 0x1C78603Eu,
    0x0CACA2F2u, 0x012D2C61u, 0x17AFBFD4u, 0x1A2E3147u, 0x0E9E9225u, 0x031F1CB6u,
    0x159D8F03u, 0x181C0190u, 0x119186B8u, 0x1C10082Bu, 0x0A929B9Eu, 0x0713150Du,
    0x13A3B66Fu, 0x1E2238FCu, 0x08A0AB49u, 0x052125DAu, 0x15F5E716u, 0x18746985u,
    0x0EF6FA30u, 0x037774A3u, 0x17C7D7C1u, 0x1A465952u, 0x0CC4CAE7u, 0x01454474u,
    0x195945E4u, 0x14D8CB77u, 0x025A58C2u, 0x0FDBD651u, 0x1B6B7533u, 0x16EAFBA0u,
    0x00686815u, 0x0DE9E686u, 0x1D3D244Au, 0x10BCAAD9u, 0x063E396Cu, 0x0BBFB7FFu,
    0x1F0F149Du, 0x128E9A0Eu, 0x040C09BBu, 0x098D8728u, 0x171707EBu, 0x1A968978u,
    0x0C141ACDu, 0x0195945Eu, 0x1525373Cu, 0x18A4B9AFu, 0x0E262A1Au, 0x03A7A489u,
    0x13736645u, 0x1EF2E8D6u, 0x08707B63u, 0x05F1F5F0u, 0x11415692u, 0x1CC0D801u,
    0x0A424BB4u, 0x07C3C527u, 0x1FDFC4B7u, 0x125E4A24u, 0x04DCD991u, 0x095D5702u,
    0x1DEDF460u, 0x106C7AF3u, 0x06EEE946u, 0x0B6F67D5u, 0x1BBBA519u, 0x163A2B8Au,
    0x00B8B83Fu, 0x0D3936ACu, 0x198995CEu, 0x14081B5Du, 0x028A88E8u, 0x0F0B067Bu,
    0x06868153u, 0x0B070FC0u, 0x1D859C75u, 0x100412E6u, 0x04B4B184u, 0x09353F17u,
    0x1FB7ACA2u, 0x12362231u, 0x02E2E0FDu, 0x0F636E6Eu, 0x19E1FDDBu, 0x14607348u,
    0x00D0D02Au, 0x0D515EB9u, 0x1BD3CD0Cu, 0x1652439Fu, 0x0E4E420Fu, 0x03CFCC9Cu,
    0x154D5F29u, 0x18CCD1BAu, 0x0C7C72D8u, 0x01FDFC4Bu, 0x177F6FFEu, 0x1AFEE16Du,
    0x0A2A23A1u, 0x07ABAD32u, 0x11293E87u, 0x1CA8B014u, 0x08181376u, 0x05999DE5u,
    0x131B0E50u, 0x1E9A80C3u, 0x1A1A054Du, 0x179B8BDEu, 0x0119186Bu, 0x0C9896F8u,
    0x1828359Au, 0x15A9BB09u, 0x032B28BCu, 0x0EAAA62Fu, 0x1E7E64E3u, 0x13FFEA70u,
    0x057D79C5u, 0x08FCF756u, 0x1C4C5434u, 0x11CDDAA7u, 0x074F4912u, 0x0ACEC781u,
    0x12D2C611u, 0x1F534882u, 0x09D1DB37u, 0x045055A4u, 0x10E0F6C6u, 0x1D617855u,
    0x0BE3EBE0u, 0x06626573u, 0x16B6A7BFu, 0x1B37292Cu, 0x0DB5BA99u, 0x0034340Au,
    0x14849768u, 0x190519FBu, 0x0F878A4Eu, 0x020604DDu, 0x0B8B83F5u, 0x060A0D66u,
    0x10889ED3u, 0x1D091040u, 0x09B9B322u, 0x04383DB1u, 0x12BAAE04u, 0x1F3B2097u,
    0x0FEFE25Bu, 0x026E6CC8u, 0x14ECFF7Du, 0x196D71EEu, 0x0DDDD28Cu, 0x005C5C1Fu,
    0x16DECFAAu, 0x1B5F4139u, 0x034340A9u, 0x0EC2CE3Au, 0x18405D8Fu, 0x15C1D31Cu,
    0x0171707Eu, 0x0CF0FEEDu, 0x1A726D58u, 0x17F3E3CBu, 0x07272107u, 0x0AA6AF94u,
    0x1C243C21u, 0x11A5B2B2u, 0x051511D0u, 0x08949F43u, 0x1E160CF6u, 0x13978265u,
    0x0D0D02A6u, 0x008C8C35u, 0x160E1F80u, 0x1B8F9113u, 0x0F3F3271u, 0x02BEBCE2u,
    0x143C2F57u, 0x19BDA1C4u, 0x09696308u, 0x04E8ED9Bu, 0x126A7E2Eu, 0x1FEBF0BDu,
    0x0B5B53DFu, 0x06DADD4Cu, 0x10584EF9u, 0x1DD9C06Au, 0x05C5C1FAu, 0x08444F69u,
    0x1EC6DCDCu, 0x1347524Fu, 0x07F7F12Du, 0x0A767FBEu, 0x1CF4EC0Bu, 0x11756298u,
    0x01A1A054u, 0x0C202EC7u, 0x1AA2BD72u, 0x172333E1u, 0x03939083u, 0x0E121E10u,
    0x18908DA5u, 0x15110336u, 0x1C9C841Eu, 0x111D0A8Du, 0x079F9938u, 0x0A1E17ABu,
    0x1EAEB4C9u, 0x132F3A5Au, 0x05ADA9EFu, 0x082C277Cu, 0x18F8E5B0u, 0x15796B23u,
    0x03FBF896u, 0x0E7A7605u, 0x1ACAD567u, 0x174B5BF4u, 0x01C9C841u, 0x0C4846D2u,
    0x14544742u, 0x19D5C9D1u, 0x0F575A64u, 0x02D6D4F7u, 0x16667795u, 0x1BE7F906u,
    0x0D656AB3u, 0x00E4E420u, 0x103026ECu, 0x1DB1A87Fu, 0x0B333BCAu, 0x06B2B559u,
    0x1202163Bu, 0x1F8398A8u, 0x09010B1Du, 0x0480858Eu,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelBufferLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class PixelBufferLite {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0x3DF4EDA3.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x391904A0u, 0x09DBD207u, 0x30C2D6A7u, 0x13B7A40Eu, 0x2AAEA0AEu,
    0x1A6C7609u, 0x237572A9u, 0x276F481Cu, 0x1E764CBCu, 0x2EB49A1Bu, 0x17AD9EBBu,
    0x34D8EC12u, 0x0DC1E8B2u, 0x3D033E15u, 0x041A3AB5u, 0x35374B7Fu, 0x0C2E4FDFu,
    0x3CEC9978u, 0x05F59DD8u, 0x2680EF71u, 0x1F99EBD1u, 0x2F5B3D76u, 0x164239D6u,
    0x12580363u, 0x2B4107C3u, 0x1B83D164u, 0x229AD5C4u, 0x01EFA76Du, 0x38F6A3CDu,
    0x0834756Au, 0x312D71CAu, 0x11874DB9u, 0x289E4919u, 0x185C9FBEu, 0x21459B1Eu,
    0x0230E9B7u, 0x3B29ED17u, 0x0BEB3BB0u, 0x32F23F10u, 0x36E805A5u, 0x0FF10105u,
    0x3F33D7A2u, 0x062AD302u, 0x255FA1ABu, 0x1C46A50Bu, 0x2C8473ACu, 0x159D770Cu,
    0x24B006C6u, 0x1DA90266u, 0x2D6BD4C1u, 0x1472D061u, 0x3707A2C8u, 0x0E1EA668u,
    0x3EDC70CFu, 0x07C5746Fu, 0x03DF4EDAu, 0x3AC64A7Au, 0x0A049CDDu, 0x331D987Du,
    0x1068EAD4u, 0x2971EE74u, 0x19B338D3u, 0x20AA3C73u, 0x230E9B72u, 0x1A179FD2u,
    0x2AD54975u, 0x13CC4DD5u, 0x30B93F7Cu, 0x09A03BDCu, 0x3962ED7Bu, 0x007BE9DBu,
    0x0461D36Eu, 0x3D78D7CEu, 0x0DBA0169u, 0x34A305C9u, 0x17D67760u, 0x2ECF73C0u,
    0x1E0DA567u, 0x2714A1C7u, 0x1639D00Du, 0x2F20D4ADu, 0x1FE2020Au, 0x26FB06AAu,
    0x058E7403u, 0x3C9770A3u, 0x0C55A604u, 0x354CA2A4u, 0x31569811u, 0x084F9CB1u,
    0x388D4A16u, 0x01944EB6u, 0x22E13C1Fu, 0x1BF838BFu, 0x2B3AEE18u, 0x1223EAB8u,
    0x3289D6CBu, 0x0B90D26Bu, 0x3B5204CCu, 0x024B006Cu, 0x213E72C5u, 0x18277665u,
    0x28E5A0C2u, 0x11FCA462u, 0x15E69ED7u, 0x2CFF9A77u, 0x1C3D4CD0u, 0x25244870u,
    0x06513AD9u, 0x3F483E79u, 0x0F8AE8DEu, 0x3693EC7Eu, 0x07BE9DB4u, 0x3EA79914u,
    0x0E654FB3u, 0x377C4B13u, 0x140939BAu, 0x2D103D1Au, 0x1DD2EBBDu, 0x24CBEF1Du,
    0x20D1D5A8u, 0x19C8D108u, 0x290A07AFu, 0x1013030Fu, 0x336671A6u, 0x0A7F7506u,
    0x3ABDA3A1u, 0x03A4A701u, 0x3DF4EDA3u, 0x04EDE903u, 0x342F3FA4u, 0x0D363B04u,
    0x2E4349ADu, 0x175A4D0Du, 0x27989BAAu, 0x1E819F0Au, 0x1A9BA5BFu, 0x2382A11Fu,
    0x134077B8u, 0x2A597318u, 0x092C01B1u, 0x30350511u, 0x00F7D3B6u, 0x39EED716u,
    0x08C3A6DCu, 0x31DAA27Cu, 0x011874DBu, 0x3801707Bu, 0x1B7402D2u, 0x226D0672u,
    0x12AFD0D5u, 0x2BB6D475u, 0x2FACEEC0u, 0x16B5EA60u, 0x26773CC7u, 0x1F6E3867u,
    0x3C1B4ACEu, 0x05024E6Eu, 0x35C098C9u, 0x0CD99C69u, 0x2C73A01Au, 0x156AA4BAu,
    0x25A8721Du, 0x1CB176BDu, 0x3FC40414u, 0x06DD00B4u, 0x361FD613u, 0x0F06D2B3u,
    0x0B1CE806u, 0x3205ECA6u, 0x02C73A01u, 0x3BDE3EA1u, 0x18AB4C08u, 0x21B248A8u,
    0x11709E0Fu, 0x28699AAFu, 0x1944EB65u, 0x205DEFC5u, 0x109F3962u, 0x29863DC2u,
    0x0AF34F6Bu, 0x33EA4BCBu, 0x03289D6Cu, 0x3A3199CCu, 0x3E2BA379u, 0x0732A7D9u,
    0x37F0717Eu, 0x0EE975DEu, 0x2D9C0777u, 0x148503D7u, 0x2447D570u, 0x1D5ED1D0u,
    0x1EFA76D1u, 0x27E37271u, 0x1721A4D6u, 0x2E38A076u, 0x0D4DD2DFu, 0x3454D67Fu,
    0x049600D8u, 0x3D8F0478u, 0x39953ECDu, 0x008C3A6Du, 0x304EECCAu, 0x0957E86Au,
    0x2A229AC3u, 0x133B9E63u, 0x23F948C4u, 0x1AE04C64u, 0x2BCD3DAEu, 0x12D4390Eu,
    0x2216EFA9u, 0x1B0FEB09u, 0x387A99A0u, 0x01639D00u, 0x31A14BA7u, 0x08B84F07u,
    0x0CA275B2u, 0x35BB7112u, 0x0579A7B5u, 0x3C60A315u, 0x1F15D1BCu, 0x260CD51Cu,
    0x16CE03BBu, 0x2FD7071Bu, 0x0F7D3B68u, 0x36643FC8u, 0x06A6E96Fu, 0x3FBFEDCFu,
    0x1CCA9F66u, 0x25D39BC6u, 0x15114D61u, 0x2C0849C1u, 0x28127374u, 0x110B77D4u,
    0x21C9A173u, 0x18D0A5D3u, 0x3BA5D77Au, 0x02BCD3DAu, 0x327E057Du, 0x0B6701DDu,
    0x3A4A7017u, 0x035374B7u, 0x3391A210u, 0x0A88A6B0u, 0x29FDD419u, 0x10E4D0B9u,
    0x2026061Eu, 0x193F02BEu, 0x1D25380Bu, 0x243C3CABu, 0x14FEEA0Cu, 0x2DE7EEACu,
    0x0E929C05u, 0x378B98A5u, 0x07494E02u, 0x3E504AA2u,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
