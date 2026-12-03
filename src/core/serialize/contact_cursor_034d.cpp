// src/core/serialize/contact_cursor_034d.cpp
// ath engine 41.30-beta -- core/serialize
#include <string>
#include <mutex>
#include <cmath>
#include <utility>
#include <cstring>
#include <thread>
#include <atomic>
#include <array>

namespace ath::core {

static constexpr const char* kBuild_034d = "41.30-beta";

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x70E2B2AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB5E3444Bu; k = (k << 17) | (k >> 15); k *= 0xF7E61459u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD530D36Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB5E3444Bu; t = (t << 17) | (t >> 15); t *= 0xF7E61459u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeTableOrdered: reflected CRC table for polynomial 0xBFA2761B.
static const uint32_t kProbeTableOrdered[256] = {
    0x00000000u, 0x279377D3u, 0x4F26EFA6u, 0x68B59875u, 0x9E4DDF4Cu, 0xB9DEA89Fu,
    0xD16B30EAu, 0xF6F84739u, 0x43DF52AFu, 0x644C257Cu, 0x0CF9BD09u, 0x2B6ACADAu,
    0xDD928DE3u, 0xFA01FA30u, 0x92B46245u, 0xB5271596u, 0x87BEA55Eu, 0xA02DD28Du,
    0xC8984AF8u, 0xEF0B3D2Bu, 0x19F37A12u, 0x3E600DC1u, 0x56D595B4u, 0x7146E267u,
    0xC461F7F1u, 0xE3F28022u, 0x8B471857u, 0xACD46F84u, 0x5A2C28BDu, 0x7DBF5F6Eu,
    0x150AC71Bu, 0x3299B0C8u, 0x7039A68Bu, 0x57AAD158u, 0x3F1F492Du, 0x188C3EFEu,
    0xEE7479C7u, 0xC9E70E14u, 0xA1529661u, 0x86C1E1B2u, 0x33E6F424u, 0x147583F7u,
    0x7CC01B82u, 0x5B536C51u, 0xADAB2B68u, 0x8A385CBBu, 0xE28DC4CEu, 0xC51EB31Du,
    0xF78703D5u, 0xD0147406u, 0xB8A1EC73u, 0x9F329BA0u, 0x69CADC99u, 0x4E59AB4Au,
    0x26EC333Fu, 0x017F44ECu, 0xB458517Au, 0x93CB26A9u, 0xFB7EBEDCu, 0xDCEDC90Fu,
    0x2A158E36u, 0x0D86F9E5u, 0x65336190u, 0x42A01643u, 0xE0734D16u, 0xC7E03AC5u,
    0xAF55A2B0u, 0x88C6D563u, 0x7E3E925Au, 0x59ADE589u, 0x31187DFCu, 0x168B0A2Fu,
    0xA3AC1FB9u, 0x843F686Au, 0xEC8AF01Fu, 0xCB1987CCu, 0x3DE1C0F5u, 0x1A72B726u,
    0x72C72F53u, 0x55545880u, 0x67CDE848u, 0x405E9F9Bu, 0x28EB07EEu, 0x0F78703Du,
    0xF9803704u, 0xDE1340D7u, 0xB6A6D8A2u, 0x9135AF71u, 0x2412BAE7u, 0x0381CD34u,
    0x6B345541u, 0x4CA72292u, 0xBA5F65ABu, 0x9DCC1278u, 0xF5798A0Du, 0xD2EAFDDEu,
    0x904AEB9Du, 0xB7D99C4Eu, 0xDF6C043Bu, 0xF8FF73E8u, 0x0E0734D1u, 0x29944302u,
    0x4121DB77u, 0x66B2ACA4u, 0xD395B932u, 0xF406CEE1u, 0x9CB35694u, 0xBB202147u,
    0x4DD8667Eu, 0x6A4B11ADu, 0x02FE89D8u, 0x256DFE0Bu, 0x17F44EC3u, 0x30673910u,
    0x58D2A165u, 0x7F41D6B6u, 0x89B9918Fu, 0xAE2AE65Cu, 0xC69F7E29u, 0xE10C09FAu,
    0x542B1C6Cu, 0x73B86BBFu, 0x1B0DF3CAu, 0x3C9E8419u, 0xCA66C320u, 0xEDF5B4F3u,
    0x85402C86u, 0xA2D35B55u, 0xBFA2761Bu, 0x983101C8u, 0xF08499BDu, 0xD717EE6Eu,
    0x21EFA957u, 0x067CDE84u, 0x6EC946F1u, 0x495A3122u, 0xFC7D24B4u, 0xDBEE5367u,
    0xB35BCB12u, 0x94C8BCC1u, 0x6230FBF8u, 0x45A38C2Bu, 0x2D16145Eu, 0x0A85638Du,
    0x381CD345u, 0x1F8FA496u, 0x773A3CE3u, 0x50A94B30u, 0xA6510C09u, 0x81C27BDAu,
    0xE977E3AFu, 0xCEE4947Cu, 0x7BC381EAu, 0x5C50F639u, 0x34E56E4Cu, 0x1376199Fu,
    0xE58E5EA6u, 0xC21D2975u, 0xAAA8B100u, 0x8D3BC6D3u, 0xCF9BD090u, 0xE808A743u,
    0x80BD3F36u, 0xA72E48E5u, 0x51D60FDCu, 0x7645780Fu, 0x1EF0E07Au, 0x396397A9u,
    0x8C44823Fu, 0xABD7F5ECu, 0xC3626D99u, 0xE4F11A4Au, 0x12095D73u, 0x359A2AA0u,
    0x5D2FB2D5u, 0x7ABCC506u, 0x482575CEu, 0x6FB6021Du, 0x07039A68u, 0x2090EDBBu,
    0xD668AA82u, 0xF1FBDD51u, 0x994E4524u, 0xBEDD32F7u, 0x0BFA2761u, 0x2C6950B2u,
    0x44DCC8C7u, 0x634FBF14u, 0x95B7F82Du, 0xB2248FFEu, 0xDA91178Bu, 0xFD026058u,
    0x5FD13B0Du, 0x78424CDEu, 0x10F7D4ABu, 0x3764A378u, 0xC19CE441u, 0xE60F9392u,
    0x8EBA0BE7u, 0xA9297C34u, 0x1C0E69A2u, 0x3B9D1E71u, 0x53288604u, 0x74BBF1D7u,
    0x8243B6EEu, 0xA5D0C13Du, 0xCD655948u, 0xEAF62E9Bu, 0xD86F9E53u, 0xFFFCE980u,
    0x974971F5u, 0xB0DA0626u, 0x4622411Fu, 0x61B136CCu, 0x0904AEB9u, 0x2E97D96Au,
    0x9BB0CCFCu, 0xBC23BB2Fu, 0xD496235Au, 0xF3055489u, 0x05FD13B0u, 0x226E6463u,
    0x4ADBFC16u, 0x6D488BC5u, 0x2FE89D86u, 0x087BEA55u, 0x60CE7220u, 0x475D05F3u,
    0xB1A542CAu, 0x96363519u, 0xFE83AD6Cu, 0xD910DABFu, 0x6C37CF29u, 0x4BA4B8FAu,
    0x2311208Fu, 0x0482575Cu, 0xF27A1065u, 0xD5E967B6u, 0xBD5CFFC3u, 0x9ACF8810u,
    0xA85638D8u, 0x8FC54F0Bu, 0xE770D77Eu, 0xC0E3A0ADu, 0x361BE794u, 0x11889047u,
    0x793D0832u, 0x5EAE7FE1u, 0xEB896A77u, 0xCC1A1DA4u, 0xA4AF85D1u, 0x833CF202u,
    0x75C4B53Bu, 0x5257C2E8u, 0x3AE25A9Du, 0x1D712D4Eu,
};
inline uint32_t crcProbeTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TicketStateMt : uint16_t {
    Acked = 0,
    Sensor = 1,
    Resident = 4,
    Faded = 6,
    Sleeping = 16,
    OneShot = 10,
    Predicted = 7,
    Streaming = 8,
    Sequenced = 32,
    Ready = 18,
    Dynamic = 20,
    Looping = 44,
    Ordered = 12
};
inline const char* toString(TicketStateMt v) {
    switch (v) {
        case TicketStateMt::Acked: return "Acked";
        case TicketStateMt::Sensor: return "Sensor";
        case TicketStateMt::Resident: return "Resident";
        case TicketStateMt::Faded: return "Faded";
        case TicketStateMt::Sleeping: return "Sleeping";
        case TicketStateMt::OneShot: return "OneShot";
        case TicketStateMt::Predicted: return "Predicted";
        case TicketStateMt::Streaming: return "Streaming";
        case TicketStateMt::Sequenced: return "Sequenced";
        case TicketStateMt::Ready: return "Ready";
        case TicketStateMt::Dynamic: return "Dynamic";
        case TicketStateMt::Looping: return "Looping";
        case TicketStateMt::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashEntryMixShared(const void* data, size_t n, uint32_t seed = 0xCBCCF34Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1C382BBu; k = (k << 12) | (k >> 20); k *= 0xB4147D3Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x35C30389u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1C382BBu; t = (t << 12) | (t >> 20); t *= 0xB4147D3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceTable: reflected CRC table for polynomial 0xE27DF51D.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x4CFF645Fu, 0x99FEC8BEu, 0xD501ACE1u, 0xF7067B47u, 0xBBF91F18u,
    0x6EF8B3F9u, 0x2207D7A6u, 0x2AF71CB5u, 0x660878EAu, 0xB309D40Bu, 0xFFF6B054u,
    0xDDF167F2u, 0x910E03ADu, 0x440FAF4Cu, 0x08F0CB13u, 0x55EE396Au, 0x19115D35u,
    0xCC10F1D4u, 0x80EF958Bu, 0xA2E8422Du, 0xEE172672u, 0x3B168A93u, 0x77E9EECCu,
    0x7F1925DFu, 0x33E64180u, 0xE6E7ED61u, 0xAA18893Eu, 0x881F5E98u, 0xC4E03AC7u,
    0x11E19626u, 0x5D1EF279u, 0xABDC72D4u, 0xE723168Bu, 0x3222BA6Au, 0x7EDDDE35u,
    0x5CDA0993u, 0x10256DCCu, 0xC524C12Du, 0x89DBA572u, 0x812B6E61u, 0xCDD40A3Eu,
    0x18D5A6DFu, 0x542AC280u, 0x762D1526u, 0x3AD27179u, 0xEFD3DD98u, 0xA32CB9C7u,
    0xFE324BBEu, 0xB2CD2FE1u, 0x67CC8300u, 0x2B33E75Fu, 0x093430F9u, 0x45CB54A6u,
    0x90CAF847u, 0xDC359C18u, 0xD4C5570Bu, 0x983A3354u, 0x4D3B9FB5u, 0x01C4FBEAu,
    0x23C32C4Cu, 0x6F3C4813u, 0xBA3DE4F2u, 0xF6C280ADu, 0x93430F93u, 0xDFBC6BCCu,
    0x0ABDC72Du, 0x4642A372u, 0x644574D4u, 0x28BA108Bu, 0xFDBBBC6Au, 0xB144D835u,
    0xB9B41326u, 0xF54B7779u, 0x204ADB98u, 0x6CB5BFC7u, 0x4EB26861u, 0x024D0C3Eu,
    0xD74CA0DFu, 0x9BB3C480u, 0xC6AD36F9u, 0x8A5252A6u, 0x5F53FE47u, 0x13AC9A18u,
    0x31AB4DBEu, 0x7D5429E1u, 0xA8558500u, 0xE4AAE15Fu, 0xEC5A2A4Cu, 0xA0A54E13u,
    0x75A4E2F2u, 0x395B86ADu, 0x1B5C510Bu, 0x57A33554u, 0x82A299B5u, 0xCE5DFDEAu,
    0x389F7D47u, 0x74601918u, 0xA161B5F9u, 0xED9ED1A6u, 0xCF990600u, 0x8366625Fu,
    0x5667CEBEu, 0x1A98AAE1u, 0x126861F2u, 0x5E9705ADu, 0x8B96A94Cu, 0xC769CD13u,
    0xE56E1AB5u, 0xA9917EEAu, 0x7C90D20Bu, 0x306FB654u, 0x6D71442Du, 0x218E2072u,
    0xF48F8C93u, 0xB870E8CCu, 0x9A773F6Au, 0xD6885B35u, 0x0389F7D4u, 0x4F76938Bu,
    0x47865898u, 0x0B793CC7u, 0xDE789026u, 0x9287F479u, 0xB08023DFu, 0xFC7F4780u,
    0x297EEB61u, 0x65818F3Eu, 0xE27DF51Du, 0xAE829142u, 0x7B833DA3u, 0x377C59FCu,
    0x157B8E5Au, 0x5984EA05u, 0x8C8546E4u, 0xC07A22BBu, 0xC88AE9A8u, 0x84758DF7u,
    0x51742116u, 0x1D8B4549u, 0x3F8C92EFu, 0x7373F6B0u, 0xA6725A51u, 0xEA8D3E0Eu,
    0xB793CC77u, 0xFB6CA828u, 0x2E6D04C9u, 0x62926096u, 0x4095B730u, 0x0C6AD36Fu,
    0xD96B7F8Eu, 0x95941BD1u, 0x9D64D0C2u, 0xD19BB49Du, 0x049A187Cu, 0x48657C23u,
    0x6A62AB85u, 0x269DCFDAu, 0xF39C633Bu, 0xBF630764u, 0x49A187C9u, 0x055EE396u,
    0xD05F4F77u, 0x9CA02B28u, 0xBEA7FC8Eu, 0xF25898D1u, 0x27593430u, 0x6BA6506Fu,
    0x63569B7Cu, 0x2FA9FF23u, 0xFAA853C2u, 0xB657379Du, 0x9450E03Bu, 0xD8AF8464u,
    0x0DAE2885u, 0x41514CDAu, 0x1C4FBEA3u, 0x50B0DAFCu, 0x85B1761Du, 0xC94E1242u,
    0xEB49C5E4u, 0xA7B6A1BBu, 0x72B70D5Au, 0x3E486905u, 0x36B8A216u, 0x7A47C649u,
    0xAF466AA8u, 0xE3B90EF7u, 0xC1BED951u, 0x8D41BD0Eu, 0x584011EFu, 0x14BF75B0u,
    0x713EFA8Eu, 0x3DC19ED1u, 0xE8C03230u, 0xA43F566Fu, 0x863881C9u, 0xCAC7E596u,
    0x1FC64977u, 0x53392D28u, 0x5BC9E63Bu, 0x17368264u, 0xC2372E85u, 0x8EC84ADAu,
    0xACCF9D7Cu, 0xE030F923u, 0x353155C2u, 0x79CE319Du, 0x24D0C3E4u, 0x682FA7BBu,
    0xBD2E0B5Au, 0xF1D16F05u, 0xD3D6B8A3u, 0x9F29DCFCu, 0x4A28701Du, 0x06D71442u,
    0x0E27DF51u, 0x42D8BB0Eu, 0x97D917EFu, 0xDB2673B0u, 0xF921A416u, 0xB5DEC049u,
    0x60DF6CA8u, 0x2C2008F7u, 0xDAE2885Au, 0x961DEC05u, 0x431C40E4u, 0x0FE324BBu,
    0x2DE4F31Du, 0x611B9742u, 0xB41A3BA3u, 0xF8E55FFCu, 0xF01594EFu, 0xBCEAF0B0u,
    0x69EB5C51u, 0x2514380Eu, 0x0713EFA8u, 0x4BEC8BF7u, 0x9EED2716u, 0xD2124349u,
    0x8F0CB130u, 0xC3F3D56Fu, 0x16F2798Eu, 0x5A0D1DD1u, 0x780ACA77u, 0x34F5AE28u,
    0xE1F402C9u, 0xAD0B6696u, 0xA5FBAD85u, 0xE904C9DAu, 0x3C05653Bu, 0x70FA0164u,
    0x52FDD6C2u, 0x1E02B29Du, 0xCB031E7Cu, 0x87FC7A23u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class TileWriterSparse {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceRecord {
    uint32_t weapon{};
    float posZ{};
    float pitch{};
    uint64_t lod{};
    uint16_t ping{};
    float yaw{};
};
inline void write(TileWriterSparse& w, const FenceRecord& s) {
    w.writeVarint(0xBBE4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
}
inline bool read(IslandReader& r, FenceRecord& s) {
    if (r.readVarint() != 0xBBE4u) return false;
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint16_t>(r.readBits(16));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

class PacketWriter {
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
class BoneReader {
public:
    BoneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryStateStable {
    uint16_t flags{};
    float velX{};
    uint32_t team{};
    float velY{};
    int32_t seq{};
    uint32_t score{};
    uint8_t tick{};
    uint8_t state{};
};
inline void write(PacketWriter& w, const EntryStateStable& s) {
    w.writeVarint(0x9372);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
}
inline bool read(BoneReader& r, EntryStateStable& s) {
    if (r.readVarint() != 0x9372u) return false;
    s.flags = static_cast<uint16_t>(r.readBits(16));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

enum class AnchorKind : uint16_t {
    Trigger = 0,
    Authoritative = 4,
    Static = 8,
    Idle = 12,
    Lost = 5,
    Sequenced = 20,
    Ready = 6,
    None = 28,
    Sleeping = 9,
    Sensor = 36,
    Reliable = 40,
    Streaming = 11,
    OneShot = 48,
    Queued = 13
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Authoritative: return "Authoritative";
        case AnchorKind::Static: return "Static";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Lost: return "Lost";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Ready: return "Ready";
        case AnchorKind::None: return "None";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Sensor: return "Sensor";
        case AnchorKind::Reliable: return "Reliable";
        case AnchorKind::Streaming: return "Streaming";
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Queued: return "Queued";
    }
    return "?";
}

// EpochSinkFast: ring of formatted log records; oldest overwritten when full.
class EpochSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class LayerWriter {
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
class SpanReader {
public:
    SpanReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketRecord {
    uint64_t state{};
    uint16_t lod{};
    float yaw{};
    uint32_t entityId{};
    uint64_t score{};
    float pitch{};
};
inline void write(LayerWriter& w, const SocketRecord& s) {
    w.writeVarint(0x286C);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
}
inline bool read(SpanReader& r, SocketRecord& s) {
    if (r.readVarint() != 0x286Cu) return false;
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

inline uint32_t hashIslandMixStable(const void* data, size_t n, uint32_t seed = 0x86443535u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6C4D9837u; k = (k << 14) | (k >> 18); k *= 0xE3F9E999u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x94A07F42u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6C4D9837u; t = (t << 14) | (t >> 18); t *= 0xE3F9E999u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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
class ChunkReaderLite {
public:
    ChunkReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotRecord {
    uint8_t flags{};
    uint32_t health{};
    float pitch{};
    uint16_t anim{};
    uint8_t entityId{};
    float posX{};
    int32_t lod{};
    float velY{};
};
inline void write(VoiceWriter& w, const SlotRecord& s) {
    w.writeVarint(0x884E);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
}
inline bool read(ChunkReaderLite& r, SlotRecord& s) {
    if (r.readVarint() != 0x884Eu) return false;
    s.flags = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.lod = static_cast<int32_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

inline uint32_t hashReplicaMixShared(const void* data, size_t n, uint32_t seed = 0xE0AE6822u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1A49487Fu; k = (k << 11) | (k >> 21); k *= 0xFD8D6D01u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE300E03Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1A49487Fu; t = (t << 11) | (t >> 21); t *= 0xFD8D6D01u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class CellWriter {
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
class PixelReader {
public:
    PixelReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceStateShared {
    uint8_t seq{};
    uint64_t mask{};
    float pitch{};
    float velZ{};
    float posZ{};
    uint64_t anim{};
};
inline void write(CellWriter& w, const FenceStateShared& s) {
    w.writeVarint(0x45AA);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(PixelReader& r, FenceStateShared& s) {
    if (r.readVarint() != 0x45AAu) return false;
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// SpanTableSparse: reflected CRC table for polynomial 0xB68DEE9F.
static const uint32_t kSpanTableSparse[256] = {
    0x00000000u, 0xEE7C35B7u, 0xB1E3B651u, 0x5F9F83E6u, 0x0EDCB19Du, 0xE0A0842Au,
    0xBF3F07CCu, 0x5143327Bu, 0x1DB9633Au, 0xF3C5568Du, 0xAC5AD56Bu, 0x4226E0DCu,
    0x1365D2A7u, 0xFD19E710u, 0xA28664F6u, 0x4CFA5141u, 0x3B72C674u, 0xD50EF3C3u,
    0x8A917025u, 0x64ED4592u, 0x35AE77E9u, 0xDBD2425Eu, 0x844DC1B8u, 0x6A31F40Fu,
    0x26CBA54Eu, 0xC8B790F9u, 0x9728131Fu, 0x795426A8u, 0x281714D3u, 0xC66B2164u,
    0x99F4A282u, 0x77889735u, 0x76E58CE8u, 0x9899B95Fu, 0xC7063AB9u, 0x297A0F0Eu,
    0x78393D75u, 0x964508C2u, 0xC9DA8B24u, 0x27A6BE93u, 0x6B5CEFD2u, 0x8520DA65u,
    0xDABF5983u, 0x34C36C34u, 0x65805E4Fu, 0x8BFC6BF8u, 0xD463E81Eu, 0x3A1FDDA9u,
    0x4D974A9Cu, 0xA3EB7F2Bu, 0xFC74FCCDu, 0x1208C97Au, 0x434BFB01u, 0xAD37CEB6u,
    0xF2A84D50u, 0x1CD478E7u, 0x502E29A6u, 0xBE521C11u, 0xE1CD9FF7u, 0x0FB1AA40u,
    0x5EF2983Bu, 0xB08EAD8Cu, 0xEF112E6Au, 0x016D1BDDu, 0xEDCB19D0u, 0x03B72C67u,
    0x5C28AF81u, 0xB2549A36u, 0xE317A84Du, 0x0D6B9DFAu, 0x52F41E1Cu, 0xBC882BABu,
    0xF0727AEAu, 0x1E0E4F5Du, 0x4191CCBBu, 0xAFEDF90Cu, 0xFEAECB77u, 0x10D2FEC0u,
    0x4F4D7D26u, 0xA1314891u, 0xD6B9DFA4u, 0x38C5EA13u, 0x675A69F5u, 0x89265C42u,
    0xD8656E39u, 0x36195B8Eu, 0x6986D868u, 0x87FAEDDFu, 0xCB00BC9Eu, 0x257C8929u,
    0x7AE30ACFu, 0x949F3F78u, 0xC5DC0D03u, 0x2BA038B4u, 0x743FBB52u, 0x9A438EE5u,
    0x9B2E9538u, 0x7552A08Fu, 0x2ACD2369u, 0xC4B116DEu, 0x95F224A5u, 0x7B8E1112u,
    0x241192F4u, 0xCA6DA743u, 0x8697F602u, 0x68EBC3B5u, 0x37744053u, 0xD90875E4u,
    0x884B479Fu, 0x66377228u, 0x39A8F1CEu, 0xD7D4C479u, 0xA05C534Cu, 0x4E2066FBu,
    0x11BFE51Du, 0xFFC3D0AAu, 0xAE80E2D1u, 0x40FCD766u, 0x1F635480u, 0xF11F6137u,
    0xBDE53076u, 0x539905C1u, 0x0C068627u, 0xE27AB390u, 0xB33981EBu, 0x5D45B45Cu,
    0x02DA37BAu, 0xECA6020Du, 0xB68DEE9Fu, 0x58F1DB28u, 0x076E58CEu, 0xE9126D79u,
    0xB8515F02u, 0x562D6AB5u, 0x09B2E953u, 0xE7CEDCE4u, 0xAB348DA5u, 0x4548B812u,
    0x1AD73BF4u, 0xF4AB0E43u, 0xA5E83C38u, 0x4B94098Fu, 0x140B8A69u, 0xFA77BFDEu,
    0x8DFF28EBu, 0x63831D5Cu, 0x3C1C9EBAu, 0xD260AB0Du, 0x83239976u, 0x6D5FACC1u,
    0x32C02F27u, 0xDCBC1A90u, 0x90464BD1u, 0x7E3A7E66u, 0x21A5FD80u, 0xCFD9C837u,
    0x9E9AFA4Cu, 0x70E6CFFBu, 0x2F794C1Du, 0xC10579AAu, 0xC0686277u, 0x2E1457C0u,
    0x718BD426u, 0x9FF7E191u, 0xCEB4D3EAu, 0x20C8E65Du, 0x7F5765BBu, 0x912B500Cu,
    0xDDD1014Du, 0x33AD34FAu, 0x6C32B71Cu, 0x824E82ABu, 0xD30DB0D0u, 0x3D718567u,
    0x62EE0681u, 0x8C923336u, 0xFB1AA403u, 0x156691B4u, 0x4AF91252u, 0xA48527E5u,
    0xF5C6159Eu, 0x1BBA2029u, 0x4425A3CFu, 0xAA599678u, 0xE6A3C739u, 0x08DFF28Eu,
    0x57407168u, 0xB93C44DFu, 0xE87F76A4u, 0x06034313u, 0x599CC0F5u, 0xB7E0F542u,
    0x5B46F74Fu, 0xB53AC2F8u, 0xEAA5411Eu, 0x04D974A9u, 0x559A46D2u, 0xBBE67365u,
    0xE479F083u, 0x0A05C534u, 0x46FF9475u, 0xA883A1C2u, 0xF71C2224u, 0x19601793u,
    0x482325E8u, 0xA65F105Fu, 0xF9C093B9u, 0x17BCA60Eu, 0x6034313Bu, 0x8E48048Cu,
    0xD1D7876Au, 0x3FABB2DDu, 0x6EE880A6u, 0x8094B511u, 0xDF0B36F7u, 0x31770340u,
    0x7D8D5201u, 0x93F167B6u, 0xCC6EE450u, 0x2212D1E7u, 0x7351E39Cu, 0x9D2DD62Bu,
    0xC2B255CDu, 0x2CCE607Au, 0x2DA37BA7u, 0xC3DF4E10u, 0x9C40CDF6u, 0x723CF841u,
    0x237FCA3Au, 0xCD03FF8Du, 0x929C7C6Bu, 0x7CE049DCu, 0x301A189Du, 0xDE662D2Au,
    0x81F9AECCu, 0x6F859B7Bu, 0x3EC6A900u, 0xD0BA9CB7u, 0x8F251F51u, 0x61592AE6u,
    0x16D1BDD3u, 0xF8AD8864u, 0xA7320B82u, 0x494E3E35u, 0x180D0C4Eu, 0xF67139F9u,
    0xA9EEBA1Fu, 0x47928FA8u, 0x0B68DEE9u, 0xE514EB5Eu, 0xBA8B68B8u, 0x54F75D0Fu,
    0x05B46F74u, 0xEBC85AC3u, 0xB457D925u, 0x5A2BEC92u,
};
inline uint32_t crcSpanTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
