// src/platform/posix/socket_filter_04a8.cpp
// ath engine 41.30-beta -- platform/posix
#include <memory>
#include <string>
#include <algorithm>
#include <thread>
#include <cstddef>

namespace ath::platform {

static constexpr const char* kBuild_04a8 = "41.30-beta";

// ProbeTable: reflected CRC table for polynomial 0xE600D737.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x8B94A4B8u, 0xDB28E71Fu, 0x50BC43A7u, 0x7A506051u, 0xF1C4C4E9u,
    0xA178874Eu, 0x2AEC23F6u, 0xF4A0C0A2u, 0x7F34641Au, 0x2F8827BDu, 0xA41C8305u,
    0x8EF0A0F3u, 0x0564044Bu, 0x55D847ECu, 0xDE4CE354u, 0x25402F2Bu, 0xAED48B93u,
    0xFE68C834u, 0x75FC6C8Cu, 0x5F104F7Au, 0xD484EBC2u, 0x8438A865u, 0x0FAC0CDDu,
    0xD1E0EF89u, 0x5A744B31u, 0x0AC80896u, 0x815CAC2Eu, 0xABB08FD8u, 0x20242B60u,
    0x709868C7u, 0xFB0CCC7Fu, 0x4A805E56u, 0xC114FAEEu, 0x91A8B949u, 0x1A3C1DF1u,
    0x30D03E07u, 0xBB449ABFu, 0xEBF8D918u, 0x606C7DA0u, 0xBE209EF4u, 0x35B43A4Cu,
    0x650879EBu, 0xEE9CDD53u, 0xC470FEA5u, 0x4FE45A1Du, 0x1F5819BAu, 0x94CCBD02u,
    0x6FC0717Du, 0xE454D5C5u, 0xB4E89662u, 0x3F7C32DAu, 0x1590112Cu, 0x9E04B594u,
    0xCEB8F633u, 0x452C528Bu, 0x9B60B1DFu, 0x10F41567u, 0x404856C0u, 0xCBDCF278u,
    0xE130D18Eu, 0x6AA47536u, 0x3A183691u, 0xB18C9229u, 0x9500BCACu, 0x1E941814u,
    0x4E285BB3u, 0xC5BCFF0Bu, 0xEF50DCFDu, 0x64C47845u, 0x34783BE2u, 0xBFEC9F5Au,
    0x61A07C0Eu, 0xEA34D8B6u, 0xBA889B11u, 0x311C3FA9u, 0x1BF01C5Fu, 0x9064B8E7u,
    0xC0D8FB40u, 0x4B4C5FF8u, 0xB0409387u, 0x3BD4373Fu, 0x6B687498u, 0xE0FCD020u,
    0xCA10F3D6u, 0x4184576Eu, 0x113814C9u, 0x9AACB071u, 0x44E05325u, 0xCF74F79Du,
    0x9FC8B43Au, 0x145C1082u, 0x3EB03374u, 0xB52497CCu, 0xE598D46Bu, 0x6E0C70D3u,
    0xDF80E2FAu, 0x54144642u, 0x04A805E5u, 0x8F3CA15Du, 0xA5D082ABu, 0x2E442613u,
    0x7EF865B4u, 0xF56CC10Cu, 0x2B202258u, 0xA0B486E0u, 0xF008C547u, 0x7B9C61FFu,
    0x51704209u, 0xDAE4E6B1u, 0x8A58A516u, 0x01CC01AEu, 0xFAC0CDD1u, 0x71546969u,
    0x21E82ACEu, 0xAA7C8E76u, 0x8090AD80u, 0x0B040938u, 0x5BB84A9Fu, 0xD02CEE27u,
    0x0E600D73u, 0x85F4A9CBu, 0xD548EA6Cu, 0x5EDC4ED4u, 0x74306D22u, 0xFFA4C99Au,
    0xAF188A3Du, 0x248C2E85u, 0xE600D737u, 0x6D94738Fu, 0x3D283028u, 0xB6BC9490u,
    0x9C50B766u, 0x17C413DEu, 0x47785079u, 0xCCECF4C1u, 0x12A01795u, 0x9934B32Du,
    0xC988F08Au, 0x421C5432u, 0x68F077C4u, 0xE364D37Cu, 0xB3D890DBu, 0x384C3463u,
    0xC340F81Cu, 0x48D45CA4u, 0x18681F03u, 0x93FCBBBBu, 0xB910984Du, 0x32843CF5u,
    0x62387F52u, 0xE9ACDBEAu, 0x37E038BEu, 0xBC749C06u, 0xECC8DFA1u, 0x675C7B19u,
    0x4DB058EFu, 0xC624FC57u, 0x9698BFF0u, 0x1D0C1B48u, 0xAC808961u, 0x27142DD9u,
    0x77A86E7Eu, 0xFC3CCAC6u, 0xD6D0E930u, 0x5D444D88u, 0x0DF80E2Fu, 0x866CAA97u,
    0x582049C3u, 0xD3B4ED7Bu, 0x8308AEDCu, 0x089C0A64u, 0x22702992u, 0xA9E48D2Au,
    0xF958CE8Du, 0x72CC6A35u, 0x89C0A64Au, 0x025402F2u, 0x52E84155u, 0xD97CE5EDu,
    0xF390C61Bu, 0x780462A3u, 0x28B82104u, 0xA32C85BCu, 0x7D6066E8u, 0xF6F4C250u,
    0xA64881F7u, 0x2DDC254Fu, 0x073006B9u, 0x8CA4A201u, 0xDC18E1A6u, 0x578C451Eu,
    0x73006B9Bu, 0xF894CF23u, 0xA8288C84u, 0x23BC283Cu, 0x09500BCAu, 0x82C4AF72u,
    0xD278ECD5u, 0x59EC486Du, 0x87A0AB39u, 0x0C340F81u, 0x5C884C26u, 0xD71CE89Eu,
    0xFDF0CB68u, 0x76646FD0u, 0x26D82C77u, 0xAD4C88CFu, 0x564044B0u, 0xDDD4E008u,
    0x8D68A3AFu, 0x06FC0717u, 0x2C1024E1u, 0xA7848059u, 0xF738C3FEu, 0x7CAC6746u,
    0xA2E08412u, 0x297420AAu, 0x79C8630Du, 0xF25CC7B5u, 0xD8B0E443u, 0x532440FBu,
    0x0398035Cu, 0x880CA7E4u, 0x398035CDu, 0xB2149175u, 0xE2A8D2D2u, 0x693C766Au,
    0x43D0559Cu, 0xC844F124u, 0x98F8B283u, 0x136C163Bu, 0xCD20F56Fu, 0x46B451D7u,
    0x16081270u, 0x9D9CB6C8u, 0xB770953Eu, 0x3CE43186u, 0x6C587221u, 0xE7CCD699u,
    0x1CC01AE6u, 0x9754BE5Eu, 0xC7E8FDF9u, 0x4C7C5941u, 0x66907AB7u, 0xED04DE0Fu,
    0xBDB89DA8u, 0x362C3910u, 0xE860DA44u, 0x63F47EFCu, 0x33483D5Bu, 0xB8DC99E3u,
    0x9230BA15u, 0x19A41EADu, 0x49185D0Au, 0xC28CF9B2u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochSinkStable: ring of formatted log records; oldest overwritten when full.
class EpochSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~ReplicaMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// AnchorMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMappingFast {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~AnchorMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
