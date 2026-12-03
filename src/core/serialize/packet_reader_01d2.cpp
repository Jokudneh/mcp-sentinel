// src/core/serialize/packet_reader_01d2.cpp
// ath engine 41.30-beta -- core/serialize
#include <vector>
#include <atomic>
#include <cstdlib>
#include <utility>
#include <algorithm>
#include <string>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_01d2 = "41.30-beta";

// EntryTable: reflected CRC table for polynomial 0x15BB9077.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x08172354u, 0x102E46A8u, 0x183965FCu, 0x0B2BADBFu, 0x033C8EEBu,
    0x1B05EB17u, 0x1312C843u, 0x16575B7Eu, 0x1E40782Au, 0x06791DD6u, 0x0E6E3E82u,
    0x1D7CF6C1u, 0x156BD595u, 0x0D52B069u, 0x0545933Du, 0x07D99613u, 0x0FCEB547u,
    0x17F7D0BBu, 0x1FE0F3EFu, 0x0CF23BACu, 0x04E518F8u, 0x1CDC7D04u, 0x14CB5E50u,
    0x118ECD6Du, 0x1999EE39u, 0x01A08BC5u, 0x09B7A891u, 0x1AA560D2u, 0x12B24386u,
    0x0A8B267Au, 0x029C052Eu, 0x0FB32C26u, 0x07A40F72u, 0x1F9D6A8Eu, 0x178A49DAu,
    0x04988199u, 0x0C8FA2CDu, 0x14B6C731u, 0x1CA1E465u, 0x19E47758u, 0x11F3540Cu,
    0x09CA31F0u, 0x01DD12A4u, 0x12CFDAE7u, 0x1AD8F9B3u, 0x02E19C4Fu, 0x0AF6BF1Bu,
    0x086ABA35u, 0x007D9961u, 0x1844FC9Du, 0x1053DFC9u, 0x0341178Au, 0x0B5634DEu,
    0x136F5122u, 0x1B787276u, 0x1E3DE14Bu, 0x162AC21Fu, 0x0E13A7E3u, 0x060484B7u,
    0x15164CF4u, 0x1D016FA0u, 0x05380A5Cu, 0x0D2F2908u, 0x1F66584Cu, 0x17717B18u,
    0x0F481EE4u, 0x075F3DB0u, 0x144DF5F3u, 0x1C5AD6A7u, 0x0463B35Bu, 0x0C74900Fu,
    0x09310332u, 0x01262066u, 0x191F459Au, 0x110866CEu, 0x021AAE8Du, 0x0A0D8DD9u,
    0x1234E825u, 0x1A23CB71u, 0x18BFCE5Fu, 0x10A8ED0Bu, 0x089188F7u, 0x0086ABA3u,
    0x139463E0u, 0x1B8340B4u, 0x03BA2548u, 0x0BAD061Cu, 0x0EE89521u, 0x06FFB675u,
    0x1EC6D389u, 0x16D1F0DDu, 0x05C3389Eu, 0x0DD41BCAu, 0x15ED7E36u, 0x1DFA5D62u,
    0x10D5746Au, 0x18C2573Eu, 0x00FB32C2u, 0x08EC1196u, 0x1BFED9D5u, 0x13E9FA81u,
    0x0BD09F7Du, 0x03C7BC29u, 0x06822F14u, 0x0E950C40u, 0x16AC69BCu, 0x1EBB4AE8u,
    0x0DA982ABu, 0x05BEA1FFu, 0x1D87C403u, 0x1590E757u, 0x170CE279u, 0x1F1BC12Du,
    0x0722A4D1u, 0x0F358785u, 0x1C274FC6u, 0x14306C92u, 0x0C09096Eu, 0x041E2A3Au,
    0x015BB907u, 0x094C9A53u, 0x1175FFAFu, 0x1962DCFBu, 0x0A7014B8u, 0x026737ECu,
    0x1A5E5210u, 0x12497144u, 0x15BB9077u, 0x1DACB323u, 0x0595D6DFu, 0x0D82F58Bu,
    0x1E903DC8u, 0x16871E9Cu, 0x0EBE7B60u, 0x06A95834u, 0x03ECCB09u, 0x0BFBE85Du,
    0x13C28DA1u, 0x1BD5AEF5u, 0x08C766B6u, 0x00D045E2u, 0x18E9201Eu, 0x10FE034Au,
    0x12620664u, 0x1A752530u, 0x024C40CCu, 0x0A5B6398u, 0x1949ABDBu, 0x115E888Fu,
    0x0967ED73u, 0x0170CE27u, 0x04355D1Au, 0x0C227E4Eu, 0x141B1BB2u, 0x1C0C38E6u,
    0x0F1EF0A5u, 0x0709D3F1u, 0x1F30B60Du, 0x17279559u, 0x1A08BC51u, 0x121F9F05u,
    0x0A26FAF9u, 0x0231D9ADu, 0x112311EEu, 0x193432BAu, 0x010D5746u, 0x091A7412u,
    0x0C5FE72Fu, 0x0448C47Bu, 0x1C71A187u, 0x146682D3u, 0x07744A90u, 0x0F6369C4u,
    0x175A0C38u, 0x1F4D2F6Cu, 0x1DD12A42u, 0x15C60916u, 0x0DFF6CEAu, 0x05E84FBEu,
    0x16FA87FDu, 0x1EEDA4A9u, 0x06D4C155u, 0x0EC3E201u, 0x0B86713Cu, 0x03915268u,
    0x1BA83794u, 0x13BF14C0u, 0x00ADDC83u, 0x08BAFFD7u, 0x10839A2Bu, 0x1894B97Fu,
    0x0ADDC83Bu, 0x02CAEB6Fu, 0x1AF38E93u, 0x12E4ADC7u, 0x01F66584u, 0x09E146D0u,
    0x11D8232Cu, 0x19CF0078u, 0x1C8A9345u, 0x149DB011u, 0x0CA4D5EDu, 0x04B3F6B9u,
    0x17A13EFAu, 0x1FB61DAEu, 0x078F7852u, 0x0F985B06u, 0x0D045E28u, 0x05137D7Cu,
    0x1D2A1880u, 0x153D3BD4u, 0x062FF397u, 0x0E38D0C3u, 0x1601B53Fu, 0x1E16966Bu,
    0x1B530556u, 0x13442602u, 0x0B7D43FEu, 0x036A60AAu, 0x1078A8E9u, 0x186F8BBDu,
    0x0056EE41u, 0x0841CD15u, 0x056EE41Du, 0x0D79C749u, 0x1540A2B5u, 0x1D5781E1u,
    0x0E4549A2u, 0x06526AF6u, 0x1E6B0F0Au, 0x167C2C5Eu, 0x1339BF63u, 0x1B2E9C37u,
    0x0317F9CBu, 0x0B00DA9Fu, 0x181212DCu, 0x10053188u, 0x083C5474u, 0x002B7720u,
    0x02B7720Eu, 0x0AA0515Au, 0x129934A6u, 0x1A8E17F2u, 0x099CDFB1u, 0x018BFCE5u,
    0x19B29919u, 0x11A5BA4Du, 0x14E02970u, 0x1CF70A24u, 0x04CE6FD8u, 0x0CD94C8Cu,
    0x1FCB84CFu, 0x17DCA79Bu, 0x0FE5C267u, 0x07F2E133u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class VoiceWriter {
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
class LaneReaderDense {
public:
    LaneReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketState {
    int32_t entityId{};
    uint32_t ammo{};
    uint16_t flags{};
    uint8_t health{};
    uint16_t anim{};
    float posX{};
};
inline void write(VoiceWriter& w, const PacketState& s) {
    w.writeVarint(0xD8F1);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
}
inline bool read(LaneReaderDense& r, PacketState& s) {
    if (r.readVarint() != 0xD8F1u) return false;
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// BucketVecMt: 3-component vector helpers.
struct BucketVecMt { float x, y, z; };
inline BucketVecMt operator+(BucketVecMt a, BucketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecMt operator-(BucketVecMt a, BucketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecMt operator*(BucketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecMt a, BucketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecMt cross(BucketVecMt a, BucketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecMt a) { return std::sqrt(dot(a, a)); }
inline BucketVecMt normalize(BucketVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecMt{0, 0, 0}; }
inline BucketVecMt lerp(BucketVecMt a, BucketVecMt b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// BatchTable: reflected CRC table for polynomial 0x79A396C9.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x1B2A091Eu, 0x3654123Cu, 0x2D7E1B22u, 0x6CA82478u, 0x77822D66u,
    0x5AFC3644u, 0x41D63F5Au, 0x2A176563u, 0x313D6C7Du, 0x1C43775Fu, 0x07697E41u,
    0x46BF411Bu, 0x5D954805u, 0x70EB5327u, 0x6BC15A39u, 0x542ECAC6u, 0x4F04C3D8u,
    0x627AD8FAu, 0x7950D1E4u, 0x3886EEBEu, 0x23ACE7A0u, 0x0ED2FC82u, 0x15F8F59Cu,
    0x7E39AFA5u, 0x6513A6BBu, 0x486DBD99u, 0x5347B487u, 0x12918BDDu, 0x09BB82C3u,
    0x24C599E1u, 0x3FEF90FFu, 0x5B1AB81Fu, 0x4030B101u, 0x6D4EAA23u, 0x7664A33Du,
    0x37B29C67u, 0x2C989579u, 0x01E68E5Bu, 0x1ACC8745u, 0x710DDD7Cu, 0x6A27D462u,
    0x4759CF40u, 0x5C73C65Eu, 0x1DA5F904u, 0x068FF01Au, 0x2BF1EB38u, 0x30DBE226u,
    0x0F3472D9u, 0x141E7BC7u, 0x396060E5u, 0x224A69FBu, 0x639C56A1u, 0x78B65FBFu,
    0x55C8449Du, 0x4EE24D83u, 0x252317BAu, 0x3E091EA4u, 0x13770586u, 0x085D0C98u,
    0x498B33C2u, 0x52A13ADCu, 0x7FDF21FEu, 0x64F528E0u, 0x45725DADu, 0x5E5854B3u,
    0x73264F91u, 0x680C468Fu, 0x29DA79D5u, 0x32F070CBu, 0x1F8E6BE9u, 0x04A462F7u,
    0x6F6538CEu, 0x744F31D0u, 0x59312AF2u, 0x421B23ECu, 0x03CD1CB6u, 0x18E715A8u,
    0x35990E8Au, 0x2EB30794u, 0x115C976Bu, 0x0A769E75u, 0x27088557u, 0x3C228C49u,
    0x7DF4B313u, 0x66DEBA0Du, 0x4BA0A12Fu, 0x508AA831u, 0x3B4BF208u, 0x2061FB16u,
    0x0D1FE034u, 0x1635E92Au, 0x57E3D670u, 0x4CC9DF6Eu, 0x61B7C44Cu, 0x7A9DCD52u,
    0x1E68E5B2u, 0x0542ECACu, 0x283CF78Eu, 0x3316FE90u, 0x72C0C1CAu, 0x69EAC8D4u,
    0x4494D3F6u, 0x5FBEDAE8u, 0x347F80D1u, 0x2F5589CFu, 0x022B92EDu, 0x19019BF3u,
    0x58D7A4A9u, 0x43FDADB7u, 0x6E83B695u, 0x75A9BF8Bu, 0x4A462F74u, 0x516C266Au,
    0x7C123D48u, 0x67383456u, 0x26EE0B0Cu, 0x3DC40212u, 0x10BA1930u, 0x0B90102Eu,
    0x60514A17u, 0x7B7B4309u, 0x5605582Bu, 0x4D2F5135u, 0x0CF96E6Fu, 0x17D36771u,
    0x3AAD7C53u, 0x2187754Du, 0x79A396C9u, 0x62899FD7u, 0x4FF784F5u, 0x54DD8DEBu,
    0x150BB2B1u, 0x0E21BBAFu, 0x235FA08Du, 0x3875A993u, 0x53B4F3AAu, 0x489EFAB4u,
    0x65E0E196u, 0x7ECAE888u, 0x3F1CD7D2u, 0x2436DECCu, 0x0948C5EEu, 0x1262CCF0u,
    0x2D8D5C0Fu, 0x36A75511u, 0x1BD94E33u, 0x00F3472Du, 0x41257877u, 0x5A0F7169u,
    0x77716A4Bu, 0x6C5B6355u, 0x079A396Cu, 0x1CB03072u, 0x31CE2B50u, 0x2AE4224Eu,
    0x6B321D14u, 0x7018140Au, 0x5D660F28u, 0x464C0636u, 0x22B92ED6u, 0x399327C8u,
    0x14ED3CEAu, 0x0FC735F4u, 0x4E110AAEu, 0x553B03B0u, 0x78451892u, 0x636F118Cu,
    0x08AE4BB5u, 0x138442ABu, 0x3EFA5989u, 0x25D05097u, 0x64066FCDu, 0x7F2C66D3u,
    0x52527DF1u, 0x497874EFu, 0x7697E410u, 0x6DBDED0Eu, 0x40C3F62Cu, 0x5BE9FF32u,
    0x1A3FC068u, 0x0115C976u, 0x2C6BD254u, 0x3741DB4Au, 0x5C808173u, 0x47AA886Du,
    0x6AD4934Fu, 0x71FE9A51u, 0x3028A50Bu, 0x2B02AC15u, 0x067CB737u, 0x1D56BE29u,
    0x3CD1CB64u, 0x27FBC27Au, 0x0A85D958u, 0x11AFD046u, 0x5079EF1Cu, 0x4B53E602u,
    0x662DFD20u, 0x7D07F43Eu, 0x16C6AE07u, 0x0DECA719u, 0x2092BC3Bu, 0x3BB8B525u,
    0x7A6E8A7Fu, 0x61448361u, 0x4C3A9843u, 0x5710915Du, 0x68FF01A2u, 0x73D508BCu,
    0x5EAB139Eu, 0x45811A80u, 0x045725DAu, 0x1F7D2CC4u, 0x320337E6u, 0x29293EF8u,
    0x42E864C1u, 0x59C26DDFu, 0x74BC76FDu, 0x6F967FE3u, 0x2E4040B9u, 0x356A49A7u,
    0x18145285u, 0x033E5B9Bu, 0x67CB737Bu, 0x7CE17A65u, 0x519F6147u, 0x4AB56859u,
    0x0B635703u, 0x10495E1Du, 0x3D37453Fu, 0x261D4C21u, 0x4DDC1618u, 0x56F61F06u,
    0x7B880424u, 0x60A20D3Au, 0x21743260u, 0x3A5E3B7Eu, 0x1720205Cu, 0x0C0A2942u,
    0x33E5B9BDu, 0x28CFB0A3u, 0x05B1AB81u, 0x1E9BA29Fu, 0x5F4D9DC5u, 0x446794DBu,
    0x69198FF9u, 0x723386E7u, 0x19F2DCDEu, 0x02D8D5C0u, 0x2FA6CEE2u, 0x348CC7FCu,
    0x755AF8A6u, 0x6E70F1B8u, 0x430EEA9Au, 0x5824E384u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class LaneWriterLinear {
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
class BucketReaderStable {
public:
    BucketReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleStateSparse {
    uint32_t anim{};
    float velZ{};
    float yaw{};
    uint64_t lod{};
    uint16_t state{};
    uint16_t weapon{};
};
inline void write(LaneWriterLinear& w, const HandleStateSparse& s) {
    w.writeVarint(0x75F2);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
}
inline bool read(BucketReaderStable& r, HandleStateSparse& s) {
    if (r.readVarint() != 0x75F2u) return false;
    s.anim = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xF356B241u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BD1D5A5u; k = (k << 15) | (k >> 17); k *= 0xDF247C87u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDE6D1557u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BD1D5A5u; t = (t << 15) | (t >> 17); t *= 0xDF247C87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketTable: reflected CRC table for polynomial 0x48F828D5.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x502CF64Eu, 0x31A9BD37u, 0x61854B79u, 0x63537A6Eu, 0x337F8C20u,
    0x52FAC759u, 0x02D63117u, 0x5756A577u, 0x077A5339u, 0x66FF1840u, 0x36D3EE0Eu,
    0x3405DF19u, 0x64292957u, 0x05AC622Eu, 0x55809460u, 0x3F5D1B45u, 0x6F71ED0Bu,
    0x0EF4A672u, 0x5ED8503Cu, 0x5C0E612Bu, 0x0C229765u, 0x6DA7DC1Cu, 0x3D8B2A52u,
    0x680BBE32u, 0x3827487Cu, 0x59A20305u, 0x098EF54Bu, 0x0B58C45Cu, 0x5B743212u,
    0x3AF1796Bu, 0x6ADD8F25u, 0x7EBA368Au, 0x2E96C0C4u, 0x4F138BBDu, 0x1F3F7DF3u,
    0x1DE94CE4u, 0x4DC5BAAAu, 0x2C40F1D3u, 0x7C6C079Du, 0x29EC93FDu, 0x79C065B3u,
    0x18452ECAu, 0x4869D884u, 0x4ABFE993u, 0x1A931FDDu, 0x7B1654A4u, 0x2B3AA2EAu,
    0x41E72DCFu, 0x11CBDB81u, 0x704E90F8u, 0x206266B6u, 0x22B457A1u, 0x7298A1EFu,
    0x131DEA96u, 0x43311CD8u, 0x16B188B8u, 0x469D7EF6u, 0x2718358Fu, 0x7734C3C1u,
    0x75E2F2D6u, 0x25CE0498u, 0x444B4FE1u, 0x1467B9AFu, 0x6C843CBFu, 0x3CA8CAF1u,
    0x5D2D8188u, 0x0D0177C6u, 0x0FD746D1u, 0x5FFBB09Fu, 0x3E7EFBE6u, 0x6E520DA8u,
    0x3BD299C8u, 0x6BFE6F86u, 0x0A7B24FFu, 0x5A57D2B1u, 0x5881E3A6u, 0x08AD15E8u,
    0x69285E91u, 0x3904A8DFu, 0x53D927FAu, 0x03F5D1B4u, 0x62709ACDu, 0x325C6C83u,
    0x308A5D94u, 0x60A6ABDAu, 0x0123E0A3u, 0x510F16EDu, 0x048F828Du, 0x54A374C3u,
    0x35263FBAu, 0x650AC9F4u, 0x67DCF8E3u, 0x37F00EADu, 0x567545D4u, 0x0659B39Au,
    0x123E0A35u, 0x4212FC7Bu, 0x2397B702u, 0x73BB414Cu, 0x716D705Bu, 0x21418615u,
    0x40C4CD6Cu, 0x10E83B22u, 0x4568AF42u, 0x1544590Cu, 0x74C11275u, 0x24EDE43Bu,
    0x263BD52Cu, 0x76172362u, 0x1792681Bu, 0x47BE9E55u, 0x2D631170u, 0x7D4FE73Eu,
    0x1CCAAC47u, 0x4CE65A09u, 0x4E306B1Eu, 0x1E1C9D50u, 0x7F99D629u, 0x2FB52067u,
    0x7A35B407u, 0x2A194249u, 0x4B9C0930u, 0x1BB0FF7Eu, 0x1966CE69u, 0x494A3827u,
    0x28CF735Eu, 0x78E38510u, 0x48F828D5u, 0x18D4DE9Bu, 0x795195E2u, 0x297D63ACu,
    0x2BAB52BBu, 0x7B87A4F5u, 0x1A02EF8Cu, 0x4A2E19C2u, 0x1FAE8DA2u, 0x4F827BECu,
    0x2E073095u, 0x7E2BC6DBu, 0x7CFDF7CCu, 0x2CD10182u, 0x4D544AFBu, 0x1D78BCB5u,
    0x77A53390u, 0x2789C5DEu, 0x460C8EA7u, 0x162078E9u, 0x14F649FEu, 0x44DABFB0u,
    0x255FF4C9u, 0x75730287u, 0x20F396E7u, 0x70DF60A9u, 0x115A2BD0u, 0x4176DD9Eu,
    0x43A0EC89u, 0x138C1AC7u, 0x720951BEu, 0x2225A7F0u, 0x36421E5Fu, 0x666EE811u,
    0x07EBA368u, 0x57C75526u, 0x55116431u, 0x053D927Fu, 0x64B8D906u, 0x34942F48u,
    0x6114BB28u, 0x31384D66u, 0x50BD061Fu, 0x0091F051u, 0x0247C146u, 0x526B3708u,
    0x33EE7C71u, 0x63C28A3Fu, 0x091F051Au, 0x5933F354u, 0x38B6B82Du, 0x689A4E63u,
    0x6A4C7F74u, 0x3A60893Au, 0x5BE5C243u, 0x0BC9340Du, 0x5E49A06Du, 0x0E655623u,
    0x6FE01D5Au, 0x3FCCEB14u, 0x3D1ADA03u, 0x6D362C4Du, 0x0CB36734u, 0x5C9F917Au,
    0x247C146Au, 0x7450E224u, 0x15D5A95Du, 0x45F95F13u, 0x472F6E04u, 0x1703984Au,
    0x7686D333u, 0x26AA257Du, 0x732AB11Du, 0x23064753u, 0x42830C2Au, 0x12AFFA64u,
    0x1079CB73u, 0x40553D3Du, 0x21D07644u, 0x71FC800Au, 0x1B210F2Fu, 0x4B0DF961u,
    0x2A88B218u, 0x7AA44456u, 0x78727541u, 0x285E830Fu, 0x49DBC876u, 0x19F73E38u,
    0x4C77AA58u, 0x1C5B5C16u, 0x7DDE176Fu, 0x2DF2E121u, 0x2F24D036u, 0x7F082678u,
    0x1E8D6D01u, 0x4EA19B4Fu, 0x5AC622E0u, 0x0AEAD4AEu, 0x6B6F9FD7u, 0x3B436999u,
    0x3995588Eu, 0x69B9AEC0u, 0x083CE5B9u, 0x581013F7u, 0x0D908797u, 0x5DBC71D9u,
    0x3C393AA0u, 0x6C15CCEEu, 0x6EC3FDF9u, 0x3EEF0BB7u, 0x5F6A40CEu, 0x0F46B680u,
    0x659B39A5u, 0x35B7CFEBu, 0x54328492u, 0x041E72DCu, 0x06C843CBu, 0x56E4B585u,
    0x3761FEFCu, 0x674D08B2u, 0x32CD9CD2u, 0x62E16A9Cu, 0x036421E5u, 0x5348D7ABu,
    0x519EE6BCu, 0x01B210F2u, 0x60375B8Bu, 0x301BADC5u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xA9582A2Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3BE1722Fu; k = (k << 14) | (k >> 18); k *= 0x2F8FE411u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCA5549CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3BE1722Fu; t = (t << 14) | (t >> 18); t *= 0x2F8FE411u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class AnchorWriter {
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
class ProbeReaderShared {
public:
    ProbeReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphStateOrdered {
    uint8_t entityId{};
    uint16_t tick{};
    uint16_t weapon{};
    uint64_t ammo{};
    float pitch{};
    uint32_t stance{};
    uint32_t score{};
    float velX{};
    uint8_t flags{};
};
inline void write(AnchorWriter& w, const GlyphStateOrdered& s) {
    w.writeVarint(0x1936);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
}
inline bool read(ProbeReaderShared& r, GlyphStateOrdered& s) {
    if (r.readVarint() != 0x1936u) return false;
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.score = static_cast<uint32_t>(r.readBits(16));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

inline uint32_t hashCursorMixLocal(const void* data, size_t n, uint32_t seed = 0x2FC07046u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3874392Fu; k = (k << 13) | (k >> 19); k *= 0xF901E291u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF7B3FE86u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3874392Fu; t = (t << 13) | (t >> 19); t *= 0xF901E291u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceTableLocal: reflected CRC table for polynomial 0xA7D0F97B.
static const uint32_t kFenceTableLocal[256] = {
    0x00000000u, 0xD4615618u, 0xE7635EC7u, 0x330208DFu, 0x81674F79u, 0x55061961u,
    0x660411BEu, 0xB26547A6u, 0x4D6F6C05u, 0x990E3A1Du, 0xAA0C32C2u, 0x7E6D64DAu,
    0xCC08237Cu, 0x18697564u, 0x2B6B7DBBu, 0xFF0A2BA3u, 0x9ADED80Au, 0x4EBF8E12u,
    0x7DBD86CDu, 0xA9DCD0D5u, 0x1BB99773u, 0xCFD8C16Bu, 0xFCDAC9B4u, 0x28BB9FACu,
    0xD7B1B40Fu, 0x03D0E217u, 0x30D2EAC8u, 0xE4B3BCD0u, 0x56D6FB76u, 0x82B7AD6Eu,
    0xB1B5A5B1u, 0x65D4F3A9u, 0x7A1C42E3u, 0xAE7D14FBu, 0x9D7F1C24u, 0x491E4A3Cu,
    0xFB7B0D9Au, 0x2F1A5B82u, 0x1C18535Du, 0xC8790545u, 0x37732EE6u, 0xE31278FEu,
    0xD0107021u, 0x04712639u, 0xB614619Fu, 0x62753787u, 0x51773F58u, 0x85166940u,
    0xE0C29AE9u, 0x34A3CCF1u, 0x07A1C42Eu, 0xD3C09236u, 0x61A5D590u, 0xB5C48388u,
    0x86C68B57u, 0x52A7DD4Fu, 0xADADF6ECu, 0x79CCA0F4u, 0x4ACEA82Bu, 0x9EAFFE33u,
    0x2CCAB995u, 0xF8ABEF8Du, 0xCBA9E752u, 0x1FC8B14Au, 0xF43885C6u, 0x2059D3DEu,
    0x135BDB01u, 0xC73A8D19u, 0x755FCABFu, 0xA13E9CA7u, 0x923C9478u, 0x465DC260u,
    0xB957E9C3u, 0x6D36BFDBu, 0x5E34B704u, 0x8A55E11Cu, 0x3830A6BAu, 0xEC51F0A2u,
    0xDF53F87Du, 0x0B32AE65u, 0x6EE65DCCu, 0xBA870BD4u, 0x8985030Bu, 0x5DE45513u,
    0xEF8112B5u, 0x3BE044ADu, 0x08E24C72u, 0xDC831A6Au, 0x238931C9u, 0xF7E867D1u,
    0xC4EA6F0Eu, 0x108B3916u, 0xA2EE7EB0u, 0x768F28A8u, 0x458D2077u, 0x91EC766Fu,
    0x8E24C725u, 0x5A45913Du, 0x694799E2u, 0xBD26CFFAu, 0x0F43885Cu, 0xDB22DE44u,
    0xE820D69Bu, 0x3C418083u, 0xC34BAB20u, 0x172AFD38u, 0x2428F5E7u, 0xF049A3FFu,
    0x422CE459u, 0x964DB241u, 0xA54FBA9Eu, 0x712EEC86u, 0x14FA1F2Fu, 0xC09B4937u,
    0xF39941E8u, 0x27F817F0u, 0x959D5056u, 0x41FC064Eu, 0x72FE0E91u, 0xA69F5889u,
    0x5995732Au, 0x8DF42532u, 0xBEF62DEDu, 0x6A977BF5u, 0xD8F23C53u, 0x0C936A4Bu,
    0x3F916294u, 0xEBF0348Cu, 0xA7D0F97Bu, 0x73B1AF63u, 0x40B3A7BCu, 0x94D2F1A4u,
    0x26B7B602u, 0xF2D6E01Au, 0xC1D4E8C5u, 0x15B5BEDDu, 0xEABF957Eu, 0x3EDEC366u,
    0x0DDCCBB9u, 0xD9BD9DA1u, 0x6BD8DA07u, 0xBFB98C1Fu, 0x8CBB84C0u, 0x58DAD2D8u,
    0x3D0E2171u, 0xE96F7769u, 0xDA6D7FB6u, 0x0E0C29AEu, 0xBC696E08u, 0x68083810u,
    0x5B0A30CFu, 0x8F6B66D7u, 0x70614D74u, 0xA4001B6Cu, 0x970213B3u, 0x436345ABu,
    0xF106020Du, 0x25675415u, 0x16655CCAu, 0xC2040AD2u, 0xDDCCBB98u, 0x09ADED80u,
    0x3AAFE55Fu, 0xEECEB347u, 0x5CABF4E1u, 0x88CAA2F9u, 0xBBC8AA26u, 0x6FA9FC3Eu,
    0x90A3D79Du, 0x44C28185u, 0x77C0895Au, 0xA3A1DF42u, 0x11C498E4u, 0xC5A5CEFCu,
    0xF6A7C623u, 0x22C6903Bu, 0x47126392u, 0x9373358Au, 0xA0713D55u, 0x74106B4Du,
    0xC6752CEBu, 0x12147AF3u, 0x2116722Cu, 0xF5772434u, 0x0A7D0F97u, 0xDE1C598Fu,
    0xED1E5150u, 0x397F0748u, 0x8B1A40EEu, 0x5F7B16F6u, 0x6C791E29u, 0xB8184831u,
    0x53E87CBDu, 0x87892AA5u, 0xB48B227Au, 0x60EA7462u, 0xD28F33C4u, 0x06EE65DCu,
    0x35EC6D03u, 0xE18D3B1Bu, 0x1E8710B8u, 0xCAE646A0u, 0xF9E44E7Fu, 0x2D851867u,
    0x9FE05FC1u, 0x4B8109D9u, 0x78830106u, 0xACE2571Eu, 0xC936A4B7u, 0x1D57F2AFu,
    0x2E55FA70u, 0xFA34AC68u, 0x4851EBCEu, 0x9C30BDD6u, 0xAF32B509u, 0x7B53E311u,
    0x8459C8B2u, 0x50389EAAu, 0x633A9675u, 0xB75BC06Du, 0x053E87CBu, 0xD15FD1D3u,
    0xE25DD90Cu, 0x363C8F14u, 0x29F43E5Eu, 0xFD956846u, 0xCE976099u, 0x1AF63681u,
    0xA8937127u, 0x7CF2273Fu, 0x4FF02FE0u, 0x9B9179F8u, 0x649B525Bu, 0xB0FA0443u,
    0x83F80C9Cu, 0x57995A84u, 0xE5FC1D22u, 0x319D4B3Au, 0x029F43E5u, 0xD6FE15FDu,
    0xB32AE654u, 0x674BB04Cu, 0x5449B893u, 0x8028EE8Bu, 0x324DA92Du, 0xE62CFF35u,
    0xD52EF7EAu, 0x014FA1F2u, 0xFE458A51u, 0x2A24DC49u, 0x1926D496u, 0xCD47828Eu,
    0x7F22C528u, 0xAB439330u, 0x98419BEFu, 0x4C20CDF7u,
};
inline uint32_t crcFenceTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
