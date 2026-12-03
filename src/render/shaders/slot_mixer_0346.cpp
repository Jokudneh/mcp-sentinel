// src/render/shaders/slot_mixer_0346.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstdlib>
#include <vector>
#include <functional>
#include <cstddef>
#include <mutex>
#include <thread>
#include "ath/ui/cursor_list_0bea.h"
#include "ath/render/slot_mixer_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0346 = "41.30-beta";

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeVecStable: 3-component vector helpers.
struct NodeVecStable { float x, y, z; };
inline NodeVecStable operator+(NodeVecStable a, NodeVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecStable operator-(NodeVecStable a, NodeVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecStable operator*(NodeVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecStable a, NodeVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecStable cross(NodeVecStable a, NodeVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecStable a) { return std::sqrt(dot(a, a)); }
inline NodeVecStable normalize(NodeVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecStable{0, 0, 0}; }
inline NodeVecStable lerp(NodeVecStable a, NodeVecStable b, float t) { return a + (b - a) * t; }

// GlyphTable: reflected CRC table for polynomial 0xD9959487.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x2F82AACAu, 0x5F055594u, 0x7087FF5Eu, 0xBE0AAB28u, 0x918801E2u,
    0xE10FFEBCu, 0xCE8D5476u, 0xCF3E7F5Fu, 0xE0BCD595u, 0x903B2ACBu, 0xBFB98001u,
    0x7134D477u, 0x5EB67EBDu, 0x2E3181E3u, 0x01B32B29u, 0x2D57D7B1u, 0x02D57D7Bu,
    0x72528225u, 0x5DD028EFu, 0x935D7C99u, 0xBCDFD653u, 0xCC58290Du, 0xE3DA83C7u,
    0xE269A8EEu, 0xCDEB0224u, 0xBD6CFD7Au, 0x92EE57B0u, 0x5C6303C6u, 0x73E1A90Cu,
    0x03665652u, 0x2CE4FC98u, 0x5AAFAF62u, 0x752D05A8u, 0x05AAFAF6u, 0x2A28503Cu,
    0xE4A5044Au, 0xCB27AE80u, 0xBBA051DEu, 0x9422FB14u, 0x9591D03Du, 0xBA137AF7u,
    0xCA9485A9u, 0xE5162F63u, 0x2B9B7B15u, 0x0419D1DFu, 0x749E2E81u, 0x5B1C844Bu,
    0x77F878D3u, 0x587AD219u, 0x28FD2D47u, 0x077F878Du, 0xC9F2D3FBu, 0xE6707931u,
    0x96F7866Fu, 0xB9752CA5u, 0xB8C6078Cu, 0x9744AD46u, 0xE7C35218u, 0xC841F8D2u,
    0x06CCACA4u, 0x294E066Eu, 0x59C9F930u, 0x764B53FAu, 0xB55F5EC4u, 0x9ADDF40Eu,
    0xEA5A0B50u, 0xC5D8A19Au, 0x0B55F5ECu, 0x24D75F26u, 0x5450A078u, 0x7BD20AB2u,
    0x7A61219Bu, 0x55E38B51u, 0x2564740Fu, 0x0AE6DEC5u, 0xC46B8AB3u, 0xEBE92079u,
    0x9B6EDF27u, 0xB4EC75EDu, 0x98088975u, 0xB78A23BFu, 0xC70DDCE1u, 0xE88F762Bu,
    0x2602225Du, 0x09808897u, 0x790777C9u, 0x5685DD03u, 0x5736F62Au, 0x78B45CE0u,
    0x0833A3BEu, 0x27B10974u, 0xE93C5D02u, 0xC6BEF7C8u, 0xB6390896u, 0x99BBA25Cu,
    0xEFF0F1A6u, 0xC0725B6Cu, 0xB0F5A432u, 0x9F770EF8u, 0x51FA5A8Eu, 0x7E78F044u,
    0x0EFF0F1Au, 0x217DA5D0u, 0x20CE8EF9u, 0x0F4C2433u, 0x7FCBDB6Du, 0x504971A7u,
    0x9EC425D1u, 0xB1468F1Bu, 0xC1C17045u, 0xEE43DA8Fu, 0xC2A72617u, 0xED258CDDu,
    0x9DA27383u, 0xB220D949u, 0x7CAD8D3Fu, 0x532F27F5u, 0x23A8D8ABu, 0x0C2A7261u,
    0x0D995948u, 0x221BF382u, 0x529C0CDCu, 0x7D1EA616u, 0xB393F260u, 0x9C1158AAu,
    0xEC96A7F4u, 0xC3140D3Eu, 0xD9959487u, 0xF6173E4Du, 0x8690C113u, 0xA9126BD9u,
    0x679F3FAFu, 0x481D9565u, 0x389A6A3Bu, 0x1718C0F1u, 0x16ABEBD8u, 0x39294112u,
    0x49AEBE4Cu, 0x662C1486u, 0xA8A140F0u, 0x8723EA3Au, 0xF7A41564u, 0xD826BFAEu,
    0xF4C24336u, 0xDB40E9FCu, 0xABC716A2u, 0x8445BC68u, 0x4AC8E81Eu, 0x654A42D4u,
    0x15CDBD8Au, 0x3A4F1740u, 0x3BFC3C69u, 0x147E96A3u, 0x64F969FDu, 0x4B7BC337u,
    0x85F69741u, 0xAA743D8Bu, 0xDAF3C2D5u, 0xF571681Fu, 0x833A3BE5u, 0xACB8912Fu,
    0xDC3F6E71u, 0xF3BDC4BBu, 0x3D3090CDu, 0x12B23A07u, 0x6235C559u, 0x4DB76F93u,
    0x4C0444BAu, 0x6386EE70u, 0x1301112Eu, 0x3C83BBE4u, 0xF20EEF92u, 0xDD8C4558u,
    0xAD0BBA06u, 0x828910CCu, 0xAE6DEC54u, 0x81EF469Eu, 0xF168B9C0u, 0xDEEA130Au,
    0x1067477Cu, 0x3FE5EDB6u, 0x4F6212E8u, 0x60E0B822u, 0x6153930Bu, 0x4ED139C1u,
    0x3E56C69Fu, 0x11D46C55u, 0xDF593823u, 0xF0DB92E9u, 0x805C6DB7u, 0xAFDEC77Du,
    0x6CCACA43u, 0x43486089u, 0x33CF9FD7u, 0x1C4D351Du, 0xD2C0616Bu, 0xFD42CBA1u,
    0x8DC534FFu, 0xA2479E35u, 0xA3F4B51Cu, 0x8C761FD6u, 0xFCF1E088u, 0xD3734A42u,
    0x1DFE1E34u, 0x327CB4FEu, 0x42FB4BA0u, 0x6D79E16Au, 0x419D1DF2u, 0x6E1FB738u,
    0x1E984866u, 0x311AE2ACu, 0xFF97B6DAu, 0xD0151C10u, 0xA092E34Eu, 0x8F104984u,
    0x8EA362ADu, 0xA121C867u, 0xD1A63739u, 0xFE249DF3u, 0x30A9C985u, 0x1F2B634Fu,
    0x6FAC9C11u, 0x402E36DBu, 0x36656521u, 0x19E7CFEBu, 0x696030B5u, 0x46E29A7Fu,
    0x886FCE09u, 0xA7ED64C3u, 0xD76A9B9Du, 0xF8E83157u, 0xF95B1A7Eu, 0xD6D9B0B4u,
    0xA65E4FEAu, 0x89DCE520u, 0x4751B156u, 0x68D31B9Cu, 0x1854E4C2u, 0x37D64E08u,
    0x1B32B290u, 0x34B0185Au, 0x4437E704u, 0x6BB54DCEu, 0xA53819B8u, 0x8ABAB372u,
    0xFA3D4C2Cu, 0xD5BFE6E6u, 0xD40CCDCFu, 0xFB8E6705u, 0x8B09985Bu, 0xA48B3291u,
    0x6A0666E7u, 0x4584CC2Du, 0x35033373u, 0x1A8199B9u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
