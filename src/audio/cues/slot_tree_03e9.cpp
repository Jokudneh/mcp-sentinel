// src/audio/cues/slot_tree_03e9.cpp
// ath engine 41.30-beta -- audio/cues
#include <functional>
#include <string>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include "ath/ui/region_filter_0f0e.h"
#include "ath/net/fence_allocator_02dc.h"

namespace ath::audio {

static constexpr const char* kBuild_03e9 = "41.30-beta";

// PacketMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePacketMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PacketMixer {
public:
    void add(const VoicePacketMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePacketMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoicePacketMixer> voices_;
};

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// ChunkTableShared: reflected CRC table for polynomial 0xCA4A448B.
static const uint32_t kChunkTableShared[256] = {
    0x00000000u, 0xC4535D58u, 0x1C3233A7u, 0xD8616EFFu, 0x3864674Eu, 0xFC373A16u,
    0x245654E9u, 0xE00509B1u, 0x70C8CE9Cu, 0xB49B93C4u, 0x6CFAFD3Bu, 0xA8A9A063u,
    0x48ACA9D2u, 0x8CFFF48Au, 0x549E9A75u, 0x90CDC72Du, 0xE1919D38u, 0x25C2C060u,
    0xFDA3AE9Fu, 0x39F0F3C7u, 0xD9F5FA76u, 0x1DA6A72Eu, 0xC5C7C9D1u, 0x01949489u,
    0x915953A4u, 0x550A0EFCu, 0x8D6B6003u, 0x49383D5Bu, 0xA93D34EAu, 0x6D6E69B2u,
    0xB50F074Du, 0x715C5A15u, 0x57B7B367u, 0x93E4EE3Fu, 0x4B8580C0u, 0x8FD6DD98u,
    0x6FD3D429u, 0xAB808971u, 0x73E1E78Eu, 0xB7B2BAD6u, 0x277F7DFBu, 0xE32C20A3u,
    0x3B4D4E5Cu, 0xFF1E1304u, 0x1F1B1AB5u, 0xDB4847EDu, 0x03292912u, 0xC77A744Au,
    0xB6262E5Fu, 0x72757307u, 0xAA141DF8u, 0x6E4740A0u, 0x8E424911u, 0x4A111449u,
    0x92707AB6u, 0x562327EEu, 0xC6EEE0C3u, 0x02BDBD9Bu, 0xDADCD364u, 0x1E8F8E3Cu,
    0xFE8A878Du, 0x3AD9DAD5u, 0xE2B8B42Au, 0x26EBE972u, 0xAF6F66CEu, 0x6B3C3B96u,
    0xB35D5569u, 0x770E0831u, 0x970B0180u, 0x53585CD8u, 0x8B393227u, 0x4F6A6F7Fu,
    0xDFA7A852u, 0x1BF4F50Au, 0xC3959BF5u, 0x07C6C6ADu, 0xE7C3CF1Cu, 0x23909244u,
    0xFBF1FCBBu, 0x3FA2A1E3u, 0x4EFEFBF6u, 0x8AADA6AEu, 0x52CCC851u, 0x969F9509u,
    0x769A9CB8u, 0xB2C9C1E0u, 0x6AA8AF1Fu, 0xAEFBF247u, 0x3E36356Au, 0xFA656832u,
    0x220406CDu, 0xE6575B95u, 0x06525224u, 0xC2010F7Cu, 0x1A606183u, 0xDE333CDBu,
    0xF8D8D5A9u, 0x3C8B88F1u, 0xE4EAE60Eu, 0x20B9BB56u, 0xC0BCB2E7u, 0x04EFEFBFu,
    0xDC8E8140u, 0x18DDDC18u, 0x88101B35u, 0x4C43466Du, 0x94222892u, 0x507175CAu,
    0xB0747C7Bu, 0x74272123u, 0xAC464FDCu, 0x68151284u, 0x19494891u, 0xDD1A15C9u,
    0x057B7B36u, 0xC128266Eu, 0x212D2FDFu, 0xE57E7287u, 0x3D1F1C78u, 0xF94C4120u,
    0x6981860Du, 0xADD2DB55u, 0x75B3B5AAu, 0xB1E0E8F2u, 0x51E5E143u, 0x95B6BC1Bu,
    0x4DD7D2E4u, 0x89848FBCu, 0xCA4A448Bu, 0x0E1919D3u, 0xD678772Cu, 0x122B2A74u,
    0xF22E23C5u, 0x367D7E9Du, 0xEE1C1062u, 0x2A4F4D3Au, 0xBA828A17u, 0x7ED1D74Fu,
    0xA6B0B9B0u, 0x62E3E4E8u, 0x82E6ED59u, 0x46B5B001u, 0x9ED4DEFEu, 0x5A8783A6u,
    0x2BDBD9B3u, 0xEF8884EBu, 0x37E9EA14u, 0xF3BAB74Cu, 0x13BFBEFDu, 0xD7ECE3A5u,
    0x0F8D8D5Au, 0xCBDED002u, 0x5B13172Fu, 0x9F404A77u, 0x47212488u, 0x837279D0u,
    0x63777061u, 0xA7242D39u, 0x7F4543C6u, 0xBB161E9Eu, 0x9DFDF7ECu, 0x59AEAAB4u,
    0x81CFC44Bu, 0x459C9913u, 0xA59990A2u, 0x61CACDFAu, 0xB9ABA305u, 0x7DF8FE5Du,
    0xED353970u, 0x29666428u, 0xF1070AD7u, 0x3554578Fu, 0xD5515E3Eu, 0x11020366u,
    0xC9636D99u, 0x0D3030C1u, 0x7C6C6AD4u, 0xB83F378Cu, 0x605E5973u, 0xA40D042Bu,
    0x44080D9Au, 0x805B50C2u, 0x583A3E3Du, 0x9C696365u, 0x0CA4A448u, 0xC8F7F910u,
    0x109697EFu, 0xD4C5CAB7u, 0x34C0C306u, 0xF0939E5Eu, 0x28F2F0A1u, 0xECA1ADF9u,
    0x65252245u, 0xA1767F1Du, 0x791711E2u, 0xBD444CBAu, 0x5D41450Bu, 0x99121853u,
    0x417376ACu, 0x85202BF4u, 0x15EDECD9u, 0xD1BEB181u, 0x09DFDF7Eu, 0xCD8C8226u,
    0x2D898B97u, 0xE9DAD6CFu, 0x31BBB830u, 0xF5E8E568u, 0x84B4BF7Du, 0x40E7E225u,
    0x98868CDAu, 0x5CD5D182u, 0xBCD0D833u, 0x7883856Bu, 0xA0E2EB94u, 0x64B1B6CCu,
    0xF47C71E1u, 0x302F2CB9u, 0xE84E4246u, 0x2C1D1F1Eu, 0xCC1816AFu, 0x084B4BF7u,
    0xD02A2508u, 0x14797850u, 0x32929122u, 0xF6C1CC7Au, 0x2EA0A285u, 0xEAF3FFDDu,
    0x0AF6F66Cu, 0xCEA5AB34u, 0x16C4C5CBu, 0xD2979893u, 0x425A5FBEu, 0x860902E6u,
    0x5E686C19u, 0x9A3B3141u, 0x7A3E38F0u, 0xBE6D65A8u, 0x660C0B57u, 0xA25F560Fu,
    0xD3030C1Au, 0x17505142u, 0xCF313FBDu, 0x0B6262E5u, 0xEB676B54u, 0x2F34360Cu,
    0xF75558F3u, 0x330605ABu, 0xA3CBC286u, 0x67989FDEu, 0xBFF9F121u, 0x7BAAAC79u,
    0x9BAFA5C8u, 0x5FFCF890u, 0x879D966Fu, 0x43CECB37u,
};
inline uint32_t crcChunkTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactTable: reflected CRC table for polynomial 0x6E1F6E5F.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x366BF44Au, 0x6CD7E894u, 0x5ABC1CDEu, 0x05910D97u, 0x33FAF9DDu,
    0x6946E503u, 0x5F2D1149u, 0x0B221B2Eu, 0x3D49EF64u, 0x67F5F3BAu, 0x519E07F0u,
    0x0EB316B9u, 0x38D8E2F3u, 0x6264FE2Du, 0x540F0A67u, 0x1644365Cu, 0x202FC216u,
    0x7A93DEC8u, 0x4CF82A82u, 0x13D53BCBu, 0x25BECF81u, 0x7F02D35Fu, 0x49692715u,
    0x1D662D72u, 0x2B0DD938u, 0x71B1C5E6u, 0x47DA31ACu, 0x18F720E5u, 0x2E9CD4AFu,
    0x7420C871u, 0x424B3C3Bu, 0x2C886CB8u, 0x1AE398F2u, 0x405F842Cu, 0x76347066u,
    0x2919612Fu, 0x1F729565u, 0x45CE89BBu, 0x73A57DF1u, 0x27AA7796u, 0x11C183DCu,
    0x4B7D9F02u, 0x7D166B48u, 0x223B7A01u, 0x14508E4Bu, 0x4EEC9295u, 0x788766DFu,
    0x3ACC5AE4u, 0x0CA7AEAEu, 0x561BB270u, 0x6070463Au, 0x3F5D5773u, 0x0936A339u,
    0x538ABFE7u, 0x65E14BADu, 0x31EE41CAu, 0x0785B580u, 0x5D39A95Eu, 0x6B525D14u,
    0x347F4C5Du, 0x0214B817u, 0x58A8A4C9u, 0x6EC35083u, 0x5910D970u, 0x6F7B2D3Au,
    0x35C731E4u, 0x03ACC5AEu, 0x5C81D4E7u, 0x6AEA20ADu, 0x30563C73u, 0x063DC839u,
    0x5232C25Eu, 0x64593614u, 0x3EE52ACAu, 0x088EDE80u, 0x57A3CFC9u, 0x61C83B83u,
    0x3B74275Du, 0x0D1FD317u, 0x4F54EF2Cu, 0x793F1B66u, 0x238307B8u, 0x15E8F3F2u,
    0x4AC5E2BBu, 0x7CAE16F1u, 0x26120A2Fu, 0x1079FE65u, 0x4476F402u, 0x721D0048u,
    0x28A11C96u, 0x1ECAE8DCu, 0x41E7F995u, 0x778C0DDFu, 0x2D301101u, 0x1B5BE54Bu,
    0x7598B5C8u, 0x43F34182u, 0x194F5D5Cu, 0x2F24A916u, 0x7009B85Fu, 0x46624C15u,
    0x1CDE50CBu, 0x2AB5A481u, 0x7EBAAEE6u, 0x48D15AACu, 0x126D4672u, 0x2406B238u,
    0x7B2BA371u, 0x4D40573Bu, 0x17FC4BE5u, 0x2197BFAFu, 0x63DC8394u, 0x55B777DEu,
    0x0F0B6B00u, 0x39609F4Au, 0x664D8E03u, 0x50267A49u, 0x0A9A6697u, 0x3CF192DDu,
    0x68FE98BAu, 0x5E956CF0u, 0x0429702Eu, 0x32428464u, 0x6D6F952Du, 0x5B046167u,
    0x01B87DB9u, 0x37D389F3u, 0x6E1F6E5Fu, 0x58749A15u, 0x02C886CBu, 0x34A37281u,
    0x6B8E63C8u, 0x5DE59782u, 0x07598B5Cu, 0x31327F16u, 0x653D7571u, 0x5356813Bu,
    0x09EA9DE5u, 0x3F8169AFu, 0x60AC78E6u, 0x56C78CACu, 0x0C7B9072u, 0x3A106438u,
    0x785B5803u, 0x4E30AC49u, 0x148CB097u, 0x22E744DDu, 0x7DCA5594u, 0x4BA1A1DEu,
    0x111DBD00u, 0x2776494Au, 0x7379432Du, 0x4512B767u, 0x1FAEABB9u, 0x29C55FF3u,
    0x76E84EBAu, 0x4083BAF0u, 0x1A3FA62Eu, 0x2C545264u, 0x429702E7u, 0x74FCF6ADu,
    0x2E40EA73u, 0x182B1E39u, 0x47060F70u, 0x716DFB3Au, 0x2BD1E7E4u, 0x1DBA13AEu,
    0x49B519C9u, 0x7FDEED83u, 0x2562F15Du, 0x13090517u, 0x4C24145Eu, 0x7A4FE014u,
    0x20F3FCCAu, 0x16980880u, 0x54D334BBu, 0x62B8C0F1u, 0x3804DC2Fu, 0x0E6F2865u,
    0x5142392Cu, 0x6729CD66u, 0x3D95D1B8u, 0x0BFE25F2u, 0x5FF12F95u, 0x699ADBDFu,
    0x3326C701u, 0x054D334Bu, 0x5A602202u, 0x6C0BD648u, 0x36B7CA96u, 0x00DC3EDCu,
    0x370FB72Fu, 0x01644365u, 0x5BD85FBBu, 0x6DB3ABF1u, 0x329EBAB8u, 0x04F54EF2u,
    0x5E49522Cu, 0x6822A666u, 0x3C2DAC01u, 0x0A46584Bu, 0x50FA4495u, 0x6691B0DFu,
    0x39BCA196u, 0x0FD755DCu, 0x556B4902u, 0x6300BD48u, 0x214B8173u, 0x17207539u,
    0x4D9C69E7u, 0x7BF79DADu, 0x24DA8CE4u, 0x12B178AEu, 0x480D6470u, 0x7E66903Au,
    0x2A699A5Du, 0x1C026E17u, 0x46BE72C9u, 0x70D58683u, 0x2FF897CAu, 0x19936380u,
    0x432F7F5Eu, 0x75448B14u, 0x1B87DB97u, 0x2DEC2FDDu, 0x77503303u, 0x413BC749u,
    0x1E16D600u, 0x287D224Au, 0x72C13E94u, 0x44AACADEu, 0x10A5C0B9u, 0x26CE34F3u,
    0x7C72282Du, 0x4A19DC67u, 0x1534CD2Eu, 0x235F3964u, 0x79E325BAu, 0x4F88D1F0u,
    0x0DC3EDCBu, 0x3BA81981u, 0x6114055Fu, 0x577FF115u, 0x0852E05Cu, 0x3E391416u,
    0x648508C8u, 0x52EEFC82u, 0x06E1F6E5u, 0x308A02AFu, 0x6A361E71u, 0x5C5DEA3Bu,
    0x0370FB72u, 0x351B0F38u, 0x6FA713E6u, 0x59CCE7ACu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// ShardTable: reflected CRC table for polynomial 0xB7666723.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0xA94F98E7u, 0x3C53FF89u, 0x951C676Eu, 0x78A7FF12u, 0xD1E867F5u,
    0x44F4009Bu, 0xEDBB987Cu, 0xF14FFE24u, 0x580066C3u, 0xCD1C01ADu, 0x6453994Au,
    0x89E80136u, 0x20A799D1u, 0xB5BBFEBFu, 0x1CF46658u, 0x8C53320Fu, 0x251CAAE8u,
    0xB000CD86u, 0x194F5561u, 0xF4F4CD1Du, 0x5DBB55FAu, 0xC8A73294u, 0x61E8AA73u,
    0x7D1CCC2Bu, 0xD45354CCu, 0x414F33A2u, 0xE800AB45u, 0x05BB3339u, 0xACF4ABDEu,
    0x39E8CCB0u, 0x90A75457u, 0x766AAA59u, 0xDF2532BEu, 0x4A3955D0u, 0xE376CD37u,
    0x0ECD554Bu, 0xA782CDACu, 0x329EAAC2u, 0x9BD13225u, 0x8725547Du, 0x2E6ACC9Au,
    0xBB76ABF4u, 0x12393313u, 0xFF82AB6Fu, 0x56CD3388u, 0xC3D154E6u, 0x6A9ECC01u,
    0xFA399856u, 0x537600B1u, 0xC66A67DFu, 0x6F25FF38u, 0x829E6744u, 0x2BD1FFA3u,
    0xBECD98CDu, 0x1782002Au, 0x0B766672u, 0xA239FE95u, 0x372599FBu, 0x9E6A011Cu,
    0x73D19960u, 0xDA9E0187u, 0x4F8266E9u, 0xE6CDFE0Eu, 0xECD554B2u, 0x459ACC55u,
    0xD086AB3Bu, 0x79C933DCu, 0x9472ABA0u, 0x3D3D3347u, 0xA8215429u, 0x016ECCCEu,
    0x1D9AAA96u, 0xB4D53271u, 0x21C9551Fu, 0x8886CDF8u, 0x653D5584u, 0xCC72CD63u,
    0x596EAA0Du, 0xF02132EAu, 0x608666BDu, 0xC9C9FE5Au, 0x5CD59934u, 0xF59A01D3u,
    0x182199AFu, 0xB16E0148u, 0x24726626u, 0x8D3DFEC1u, 0x91C99899u, 0x3886007Eu,
    0xAD9A6710u, 0x04D5FFF7u, 0xE96E678Bu, 0x4021FF6Cu, 0xD53D9802u, 0x7C7200E5u,
    0x9ABFFEEBu, 0x33F0660Cu, 0xA6EC0162u, 0x0FA39985u, 0xE21801F9u, 0x4B57991Eu,
    0xDE4BFE70u, 0x77046697u, 0x6BF000CFu, 0xC2BF9828u, 0x57A3FF46u, 0xFEEC67A1u,
    0x1357FFDDu, 0xBA18673Au, 0x2F040054u, 0x864B98B3u, 0x16ECCCE4u, 0xBFA35403u,
    0x2ABF336Du, 0x83F0AB8Au, 0x6E4B33F6u, 0xC704AB11u, 0x5218CC7Fu, 0xFB575498u,
    0xE7A332C0u, 0x4EECAA27u, 0xDBF0CD49u, 0x72BF55AEu, 0x9F04CDD2u, 0x364B5535u,
    0xA357325Bu, 0x0A18AABCu, 0xB7666723u, 0x1E29FFC4u, 0x8B3598AAu, 0x227A004Du,
    0xCFC19831u, 0x668E00D6u, 0xF39267B8u, 0x5ADDFF5Fu, 0x46299907u, 0xEF6601E0u,
    0x7A7A668Eu, 0xD335FE69u, 0x3E8E6615u, 0x97C1FEF2u, 0x02DD999Cu, 0xAB92017Bu,
    0x3B35552Cu, 0x927ACDCBu, 0x0766AAA5u, 0xAE293242u, 0x4392AA3Eu, 0xEADD32D9u,
    0x7FC155B7u, 0xD68ECD50u, 0xCA7AAB08u, 0x633533EFu, 0xF6295481u, 0x5F66CC66u,
    0xB2DD541Au, 0x1B92CCFDu, 0x8E8EAB93u, 0x27C13374u, 0xC10CCD7Au, 0x6843559Du,
    0xFD5F32F3u, 0x5410AA14u, 0xB9AB3268u, 0x10E4AA8Fu, 0x85F8CDE1u, 0x2CB75506u,
    0x3043335Eu, 0x990CABB9u, 0x0C10CCD7u, 0xA55F5430u, 0x48E4CC4Cu, 0xE1AB54ABu,
    0x74B733C5u, 0xDDF8AB22u, 0x4D5FFF75u, 0xE4106792u, 0x710C00FCu, 0xD843981Bu,
    0x35F80067u, 0x9CB79880u, 0x09ABFFEEu, 0xA0E46709u, 0xBC100151u, 0x155F99B6u,
    0x8043FED8u, 0x290C663Fu, 0xC4B7FE43u, 0x6DF866A4u, 0xF8E401CAu, 0x51AB992Du,
    0x5BB33391u, 0xF2FCAB76u, 0x67E0CC18u, 0xCEAF54FFu, 0x2314CC83u, 0x8A5B5464u,
    0x1F47330Au, 0xB608ABEDu, 0xAAFCCDB5u, 0x03B35552u, 0x96AF323Cu, 0x3FE0AADBu,
    0xD25B32A7u, 0x7B14AA40u, 0xEE08CD2Eu, 0x474755C9u, 0xD7E0019Eu, 0x7EAF9979u,
    0xEBB3FE17u, 0x42FC66F0u, 0xAF47FE8Cu, 0x0608666Bu, 0x93140105u, 0x3A5B99E2u,
    0x26AFFFBAu, 0x8FE0675Du, 0x1AFC0033u, 0xB3B398D4u, 0x5E0800A8u, 0xF747984Fu,
    0x625BFF21u, 0xCB1467C6u, 0x2DD999C8u, 0x8496012Fu, 0x118A6641u, 0xB8C5FEA6u,
    0x557E66DAu, 0xFC31FE3Du, 0x692D9953u, 0xC06201B4u, 0xDC9667ECu, 0x75D9FF0Bu,
    0xE0C59865u, 0x498A0082u, 0xA43198FEu, 0x0D7E0019u, 0x98626777u, 0x312DFF90u,
    0xA18AABC7u, 0x08C53320u, 0x9DD9544Eu, 0x3496CCA9u, 0xD92D54D5u, 0x7062CC32u,
    0xE57EAB5Cu, 0x4C3133BBu, 0x50C555E3u, 0xF98ACD04u, 0x6C96AA6Au, 0xC5D9328Du,
    0x2862AAF1u, 0x812D3216u, 0x14315578u, 0xBD7ECD9Fu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketMapLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class PacketMapLite {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileMixerLinear: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceTileMixerLinear { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class TileMixerLinear {
public:
    void add(const VoiceTileMixerLinear& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceTileMixerLinear& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceTileMixerLinear> voices_;
};

} // namespace ath::audio
