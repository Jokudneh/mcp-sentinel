// src/platform/posix/channel_list_0408.cpp
// ath engine 41.30-beta -- platform/posix
#include <cmath>
#include <cstring>
#include <thread>
#include <algorithm>
#include <memory>

namespace ath::platform {

static constexpr const char* kBuild_0408 = "41.30-beta";

// ReplicaVecSparse: 3-component vector helpers.
struct ReplicaVecSparse { float x, y, z; };
inline ReplicaVecSparse operator+(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecSparse operator-(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecSparse operator*(ReplicaVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecSparse a, ReplicaVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecSparse cross(ReplicaVecSparse a, ReplicaVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecSparse a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecSparse normalize(ReplicaVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecSparse{0, 0, 0}; }
inline ReplicaVecSparse lerp(ReplicaVecSparse a, ReplicaVecSparse b, float t) { return a + (b - a) * t; }

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// TicketTableFast: reflected CRC table for polynomial 0x19BEE869.
static const uint32_t kTicketTableFast[256] = {
    0x00000000u, 0x0BB3519Au, 0x1766A334u, 0x1CD5F2AEu, 0x1DB096BBu, 0x1603C721u,
    0x0AD6358Fu, 0x01656415u, 0x081CFDA5u, 0x03AFAC3Fu, 0x1F7A5E91u, 0x14C90F0Bu,
    0x15AC6B1Eu, 0x1E1F3A84u, 0x02CAC82Au, 0x097999B0u, 0x1039FB4Au, 0x1B8AAAD0u,
    0x075F587Eu, 0x0CEC09E4u, 0x0D896DF1u, 0x063A3C6Bu, 0x1AEFCEC5u, 0x115C9F5Fu,
    0x182506EFu, 0x13965775u, 0x0F43A5DBu, 0x04F0F441u, 0x05959054u, 0x0E26C1CEu,
    0x12F33360u, 0x194062FAu, 0x130E2647u, 0x18BD77DDu, 0x04688573u, 0x0FDBD4E9u,
    0x0EBEB0FCu, 0x050DE166u, 0x19D813C8u, 0x126B4252u, 0x1B12DBE2u, 0x10A18A78u,
    0x0C7478D6u, 0x07C7294Cu, 0x06A24D59u, 0x0D111CC3u, 0x11C4EE6Du, 0x1A77BFF7u,
    0x0337DD0Du, 0x08848C97u, 0x14517E39u, 0x1FE22FA3u, 0x1E874BB6u, 0x15341A2Cu,
    0x09E1E882u, 0x0252B918u, 0x0B2B20A8u, 0x00987132u, 0x1C4D839Cu, 0x17FED206u,
    0x169BB613u, 0x1D28E789u, 0x01FD1527u, 0x0A4E44BDu, 0x15619C5Du, 0x1ED2CDC7u,
    0x02073F69u, 0x09B46EF3u, 0x08D10AE6u, 0x03625B7Cu, 0x1FB7A9D2u, 0x1404F848u,
    0x1D7D61F8u, 0x16CE3062u, 0x0A1BC2CCu, 0x01A89356u, 0x00CDF743u, 0x0B7EA6D9u,
    0x17AB5477u, 0x1C1805EDu, 0x05586717u, 0x0EEB368Du, 0x123EC423u, 0x198D95B9u,
    0x18E8F1ACu, 0x135BA036u, 0x0F8E5298u, 0x043D0302u, 0x0D449AB2u, 0x06F7CB28u,
    0x1A223986u, 0x1191681Cu, 0x10F40C09u, 0x1B475D93u, 0x0792AF3Du, 0x0C21FEA7u,
    0x066FBA1Au, 0x0DDCEB80u, 0x1109192Eu, 0x1ABA48B4u, 0x1BDF2CA1u, 0x106C7D3Bu,
    0x0CB98F95u, 0x070ADE0Fu, 0x0E7347BFu, 0x05C01625u, 0x1915E48Bu, 0x12A6B511u,
    0x13C3D104u, 0x1870809Eu, 0x04A57230u, 0x0F1623AAu, 0x16564150u, 0x1DE510CAu,
    0x0130E264u, 0x0A83B3FEu, 0x0BE6D7EBu, 0x00558671u, 0x1C8074DFu, 0x17332545u,
    0x1E4ABCF5u, 0x15F9ED6Fu, 0x092C1FC1u, 0x029F4E5Bu, 0x03FA2A4Eu, 0x08497BD4u,
    0x149C897Au, 0x1F2FD8E0u, 0x19BEE869u, 0x120DB9F3u, 0x0ED84B5Du, 0x056B1AC7u,
    0x040E7ED2u, 0x0FBD2F48u, 0x1368DDE6u, 0x18DB8C7Cu, 0x11A215CCu, 0x1A114456u,
    0x06C4B6F8u, 0x0D77E762u, 0x0C128377u, 0x07A1D2EDu, 0x1B742043u, 0x10C771D9u,
    0x09871323u, 0x023442B9u, 0x1EE1B017u, 0x1552E18Du, 0x14378598u, 0x1F84D402u,
    0x035126ACu, 0x08E27736u, 0x019BEE86u, 0x0A28BF1Cu, 0x16FD4DB2u, 0x1D4E1C28u,
    0x1C2B783Du, 0x179829A7u, 0x0B4DDB09u, 0x00FE8A93u, 0x0AB0CE2Eu, 0x01039FB4u,
    0x1DD66D1Au, 0x16653C80u, 0x17005895u, 0x1CB3090Fu, 0x0066FBA1u, 0x0BD5AA3Bu,
    0x02AC338Bu, 0x091F6211u, 0x15CA90BFu, 0x1E79C125u, 0x1F1CA530u, 0x14AFF4AAu,
    0x087A0604u, 0x03C9579Eu, 0x1A893564u, 0x113A64FEu, 0x0DEF9650u, 0x065CC7CAu,
    0x0739A3DFu, 0x0C8AF245u, 0x105F00EBu, 0x1BEC5171u, 0x1295C8C1u, 0x1926995Bu,
    0x05F36BF5u, 0x0E403A6Fu, 0x0F255E7Au, 0x04960FE0u, 0x1843FD4Eu, 0x13F0ACD4u,
    0x0CDF7434u, 0x076C25AEu, 0x1BB9D700u, 0x100A869Au, 0x116FE28Fu, 0x1ADCB315u,
    0x060941BBu, 0x0DBA1021u, 0x04C38991u, 0x0F70D80Bu, 0x13A52AA5u, 0x18167B3Fu,
    0x19731F2Au, 0x12C04EB0u, 0x0E15BC1Eu, 0x05A6ED84u, 0x1CE68F7Eu, 0x1755DEE4u,
    0x0B802C4Au, 0x00337DD0u, 0x015619C5u, 0x0AE5485Fu, 0x1630BAF1u, 0x1D83EB6Bu,
    0x14FA72DBu, 0x1F492341u, 0x039CD1EFu, 0x082F8075u, 0x094AE460u, 0x02F9B5FAu,
    0x1E2C4754u, 0x159F16CEu, 0x1FD15273u, 0x146203E9u, 0x08B7F147u, 0x0304A0DDu,
    0x0261C4C8u, 0x09D29552u, 0x150767FCu, 0x1EB43666u, 0x17CDAFD6u, 0x1C7EFE4Cu,
    0x00AB0CE2u, 0x0B185D78u, 0x0A7D396Du, 0x01CE68F7u, 0x1D1B9A59u, 0x16A8CBC3u,
    0x0FE8A939u, 0x045BF8A3u, 0x188E0A0Du, 0x133D5B97u, 0x12583F82u, 0x19EB6E18u,
    0x053E9CB6u, 0x0E8DCD2Cu, 0x07F4549Cu, 0x0C470506u, 0x1092F7A8u, 0x1B21A632u,
    0x1A44C227u, 0x11F793BDu, 0x0D226113u, 0x06913089u,
};
inline uint32_t crcTicketTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
