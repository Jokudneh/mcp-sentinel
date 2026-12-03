// src/audio/stream/island_heap_006f.cpp
// ath engine 41.30-beta -- audio/stream
#include <memory>
#include <vector>
#include <functional>
#include <utility>
#include <cmath>
#include <cstdlib>
#include <new>
#include <condition_variable>

namespace ath::audio {

static constexpr const char* kBuild_006f = "41.30-beta";

// GlyphTable: reflected CRC table for polynomial 0xDF5BFBB5.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x47A97B85u, 0x8F52F70Au, 0xC8FB8C8Fu, 0xA012197Fu, 0xE7BB62FAu,
    0x2F40EE75u, 0x68E995F0u, 0xFE93C595u, 0xB93ABE10u, 0x71C1329Fu, 0x3668491Au,
    0x5E81DCEAu, 0x1928A76Fu, 0xD1D32BE0u, 0x967A5065u, 0x43907C41u, 0x043907C4u,
    0xCCC28B4Bu, 0x8B6BF0CEu, 0xE382653Eu, 0xA42B1EBBu, 0x6CD09234u, 0x2B79E9B1u,
    0xBD03B9D4u, 0xFAAAC251u, 0x32514EDEu, 0x75F8355Bu, 0x1D11A0ABu, 0x5AB8DB2Eu,
    0x924357A1u, 0xD5EA2C24u, 0x8720F882u, 0xC0898307u, 0x08720F88u, 0x4FDB740Du,
    0x2732E1FDu, 0x609B9A78u, 0xA86016F7u, 0xEFC96D72u, 0x79B33D17u, 0x3E1A4692u,
    0xF6E1CA1Du, 0xB148B198u, 0xD9A12468u, 0x9E085FEDu, 0x56F3D362u, 0x115AA8E7u,
    0xC4B084C3u, 0x8319FF46u, 0x4BE273C9u, 0x0C4B084Cu, 0x64A29DBCu, 0x230BE639u,
    0xEBF06AB6u, 0xAC591133u, 0x3A234156u, 0x7D8A3AD3u, 0xB571B65Cu, 0xF2D8CDD9u,
    0x9A315829u, 0xDD9823ACu, 0x1563AF23u, 0x52CAD4A6u, 0xB0F6066Fu, 0xF75F7DEAu,
    0x3FA4F165u, 0x780D8AE0u, 0x10E41F10u, 0x574D6495u, 0x9FB6E81Au, 0xD81F939Fu,
    0x4E65C3FAu, 0x09CCB87Fu, 0xC13734F0u, 0x869E4F75u, 0xEE77DA85u, 0xA9DEA100u,
    0x61252D8Fu, 0x268C560Au, 0xF3667A2Eu, 0xB4CF01ABu, 0x7C348D24u, 0x3B9DF6A1u,
    0x53746351u, 0x14DD18D4u, 0xDC26945Bu, 0x9B8FEFDEu, 0x0DF5BFBBu, 0x4A5CC43Eu,
    0x82A748B1u, 0xC50E3334u, 0xADE7A6C4u, 0xEA4EDD41u, 0x22B551CEu, 0x651C2A4Bu,
    0x37D6FEEDu, 0x707F8568u, 0xB88409E7u, 0xFF2D7262u, 0x97C4E792u, 0xD06D9C17u,
    0x18961098u, 0x5F3F6B1Du, 0xC9453B78u, 0x8EEC40FDu, 0x4617CC72u, 0x01BEB7F7u,
    0x69572207u, 0x2EFE5982u, 0xE605D50Du, 0xA1ACAE88u, 0x744682ACu, 0x33EFF929u,
    0xFB1475A6u, 0xBCBD0E23u, 0xD4549BD3u, 0x93FDE056u, 0x5B066CD9u, 0x1CAF175Cu,
    0x8AD54739u, 0xCD7C3CBCu, 0x0587B033u, 0x422ECBB6u, 0x2AC75E46u, 0x6D6E25C3u,
    0xA595A94Cu, 0xE23CD2C9u, 0xDF5BFBB5u, 0x98F28030u, 0x50090CBFu, 0x17A0773Au,
    0x7F49E2CAu, 0x38E0994Fu, 0xF01B15C0u, 0xB7B26E45u, 0x21C83E20u, 0x666145A5u,
    0xAE9AC92Au, 0xE933B2AFu, 0x81DA275Fu, 0xC6735CDAu, 0x0E88D055u, 0x4921ABD0u,
    0x9CCB87F4u, 0xDB62FC71u, 0x139970FEu, 0x54300B7Bu, 0x3CD99E8Bu, 0x7B70E50Eu,
    0xB38B6981u, 0xF4221204u, 0x62584261u, 0x25F139E4u, 0xED0AB56Bu, 0xAAA3CEEEu,
    0xC24A5B1Eu, 0x85E3209Bu, 0x4D18AC14u, 0x0AB1D791u, 0x587B0337u, 0x1FD278B2u,
    0xD729F43Du, 0x90808FB8u, 0xF8691A48u, 0xBFC061CDu, 0x773BED42u, 0x309296C7u,
    0xA6E8C6A2u, 0xE141BD27u, 0x29BA31A8u, 0x6E134A2Du, 0x06FADFDDu, 0x4153A458u,
    0x89A828D7u, 0xCE015352u, 0x1BEB7F76u, 0x5C4204F3u, 0x94B9887Cu, 0xD310F3F9u,
    0xBBF96609u, 0xFC501D8Cu, 0x34AB9103u, 0x7302EA86u, 0xE578BAE3u, 0xA2D1C166u,
    0x6A2A4DE9u, 0x2D83366Cu, 0x456AA39Cu, 0x02C3D819u, 0xCA385496u, 0x8D912F13u,
    0x6FADFDDAu, 0x2804865Fu, 0xE0FF0AD0u, 0xA7567155u, 0xCFBFE4A5u, 0x88169F20u,
    0x40ED13AFu, 0x0744682Au, 0x913E384Fu, 0xD69743CAu, 0x1E6CCF45u, 0x59C5B4C0u,
    0x312C2130u, 0x76855AB5u, 0xBE7ED63Au, 0xF9D7ADBFu, 0x2C3D819Bu, 0x6B94FA1Eu,
    0xA36F7691u, 0xE4C60D14u, 0x8C2F98E4u, 0xCB86E361u, 0x037D6FEEu, 0x44D4146Bu,
    0xD2AE440Eu, 0x95073F8Bu, 0x5DFCB304u, 0x1A55C881u, 0x72BC5D71u, 0x351526F4u,
    0xFDEEAA7Bu, 0xBA47D1FEu, 0xE88D0558u, 0xAF247EDDu, 0x67DFF252u, 0x207689D7u,
    0x489F1C27u, 0x0F3667A2u, 0xC7CDEB2Du, 0x806490A8u, 0x161EC0CDu, 0x51B7BB48u,
    0x994C37C7u, 0xDEE54C42u, 0xB60CD9B2u, 0xF1A5A237u, 0x395E2EB8u, 0x7EF7553Du,
    0xAB1D7919u, 0xECB4029Cu, 0x244F8E13u, 0x63E6F596u, 0x0B0F6066u, 0x4CA61BE3u,
    0x845D976Cu, 0xC3F4ECE9u, 0x558EBC8Cu, 0x1227C709u, 0xDADC4B86u, 0x9D753003u,
    0xF59CA5F3u, 0xB235DE76u, 0x7ACE52F9u, 0x3D67297Cu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceGlyphMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class GlyphMixer {
public:
    void add(const VoiceGlyphMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceGlyphMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceGlyphMixer> voices_;
};

// SlotTable: reflected CRC table for polynomial 0xF8CE1D79.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x8EF126B6u, 0xEC7E779Fu, 0x628F5129u, 0x2960D5CDu, 0xA791F37Bu,
    0xC51EA252u, 0x4BEF84E4u, 0x52C1AB9Au, 0xDC308D2Cu, 0xBEBFDC05u, 0x304EFAB3u,
    0x7BA17E57u, 0xF55058E1u, 0x97DF09C8u, 0x192E2F7Eu, 0xA5835734u, 0x2B727182u,
    0x49FD20ABu, 0xC70C061Du, 0x8CE382F9u, 0x0212A44Fu, 0x609DF566u, 0xEE6CD3D0u,
    0xF742FCAEu, 0x79B3DA18u, 0x1B3C8B31u, 0x95CDAD87u, 0xDE222963u, 0x50D30FD5u,
    0x325C5EFCu, 0xBCAD784Au, 0xBA9A949Bu, 0x346BB22Du, 0x56E4E304u, 0xD815C5B2u,
    0x93FA4156u, 0x1D0B67E0u, 0x7F8436C9u, 0xF175107Fu, 0xE85B3F01u, 0x66AA19B7u,
    0x0425489Eu, 0x8AD46E28u, 0xC13BEACCu, 0x4FCACC7Au, 0x2D459D53u, 0xA3B4BBE5u,
    0x1F19C3AFu, 0x91E8E519u, 0xF367B430u, 0x7D969286u, 0x36791662u, 0xB88830D4u,
    0xDA0761FDu, 0x54F6474Bu, 0x4DD86835u, 0xC3294E83u, 0xA1A61FAAu, 0x2F57391Cu,
    0x64B8BDF8u, 0xEA499B4Eu, 0x88C6CA67u, 0x0637ECD1u, 0x84A913C5u, 0x0A583573u,
    0x68D7645Au, 0xE62642ECu, 0xADC9C608u, 0x2338E0BEu, 0x41B7B197u, 0xCF469721u,
    0xD668B85Fu, 0x58999EE9u, 0x3A16CFC0u, 0xB4E7E976u, 0xFF086D92u, 0x71F94B24u,
    0x13761A0Du, 0x9D873CBBu, 0x212A44F1u, 0xAFDB6247u, 0xCD54336Eu, 0x43A515D8u,
    0x084A913Cu, 0x86BBB78Au, 0xE434E6A3u, 0x6AC5C015u, 0x73EBEF6Bu, 0xFD1AC9DDu,
    0x9F9598F4u, 0x1164BE42u, 0x5A8B3AA6u, 0xD47A1C10u, 0xB6F54D39u, 0x38046B8Fu,
    0x3E33875Eu, 0xB0C2A1E8u, 0xD24DF0C1u, 0x5CBCD677u, 0x17535293u, 0x99A27425u,
    0xFB2D250Cu, 0x75DC03BAu, 0x6CF22CC4u, 0xE2030A72u, 0x808C5B5Bu, 0x0E7D7DEDu,
    0x4592F909u, 0xCB63DFBFu, 0xA9EC8E96u, 0x271DA820u, 0x9BB0D06Au, 0x1541F6DCu,
    0x77CEA7F5u, 0xF93F8143u, 0xB2D005A7u, 0x3C212311u, 0x5EAE7238u, 0xD05F548Eu,
    0xC9717BF0u, 0x47805D46u, 0x250F0C6Fu, 0xABFE2AD9u, 0xE011AE3Du, 0x6EE0888Bu,
    0x0C6FD9A2u, 0x829EFF14u, 0xF8CE1D79u, 0x763F3BCFu, 0x14B06AE6u, 0x9A414C50u,
    0xD1AEC8B4u, 0x5F5FEE02u, 0x3DD0BF2Bu, 0xB321999Du, 0xAA0FB6E3u, 0x24FE9055u,
    0x4671C17Cu, 0xC880E7CAu, 0x836F632Eu, 0x0D9E4598u, 0x6F1114B1u, 0xE1E03207u,
    0x5D4D4A4Du, 0xD3BC6CFBu, 0xB1333DD2u, 0x3FC21B64u, 0x742D9F80u, 0xFADCB936u,
    0x9853E81Fu, 0x16A2CEA9u, 0x0F8CE1D7u, 0x817DC761u, 0xE3F29648u, 0x6D03B0FEu,
    0x26EC341Au, 0xA81D12ACu, 0xCA924385u, 0x44636533u, 0x425489E2u, 0xCCA5AF54u,
    0xAE2AFE7Du, 0x20DBD8CBu, 0x6B345C2Fu, 0xE5C57A99u, 0x874A2BB0u, 0x09BB0D06u,
    0x10952278u, 0x9E6404CEu, 0xFCEB55E7u, 0x721A7351u, 0x39F5F7B5u, 0xB704D103u,
    0xD58B802Au, 0x5B7AA69Cu, 0xE7D7DED6u, 0x6926F860u, 0x0BA9A949u, 0x85588FFFu,
    0xCEB70B1Bu, 0x40462DADu, 0x22C97C84u, 0xAC385A32u, 0xB516754Cu, 0x3BE753FAu,
    0x596802D3u, 0xD7992465u, 0x9C76A081u, 0x12878637u, 0x7008D71Eu, 0xFEF9F1A8u,
    0x7C670EBCu, 0xF296280Au, 0x90197923u, 0x1EE85F95u, 0x5507DB71u, 0xDBF6FDC7u,
    0xB979ACEEu, 0x37888A58u, 0x2EA6A526u, 0xA0578390u, 0xC2D8D2B9u, 0x4C29F40Fu,
    0x07C670EBu, 0x8937565Du, 0xEBB80774u, 0x654921C2u, 0xD9E45988u, 0x57157F3Eu,
    0x359A2E17u, 0xBB6B08A1u, 0xF0848C45u, 0x7E75AAF3u, 0x1CFAFBDAu, 0x920BDD6Cu,
    0x8B25F212u, 0x05D4D4A4u, 0x675B858Du, 0xE9AAA33Bu, 0xA24527DFu, 0x2CB40169u,
    0x4E3B5040u, 0xC0CA76F6u, 0xC6FD9A27u, 0x480CBC91u, 0x2A83EDB8u, 0xA472CB0Eu,
    0xEF9D4FEAu, 0x616C695Cu, 0x03E33875u, 0x8D121EC3u, 0x943C31BDu, 0x1ACD170Bu,
    0x78424622u, 0xF6B36094u, 0xBD5CE470u, 0x33ADC2C6u, 0x512293EFu, 0xDFD3B559u,
    0x637ECD13u, 0xED8FEBA5u, 0x8F00BA8Cu, 0x01F19C3Au, 0x4A1E18DEu, 0xC4EF3E68u,
    0xA6606F41u, 0x289149F7u, 0x31BF6689u, 0xBF4E403Fu, 0xDDC11116u, 0x533037A0u,
    0x18DFB344u, 0x962E95F2u, 0xF4A1C4DBu, 0x7A50E26Du,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionMixerFast: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceRegionMixerFast { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class RegionMixerFast {
public:
    void add(const VoiceRegionMixerFast& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceRegionMixerFast& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceRegionMixerFast> voices_;
};

// IslandTable: reflected CRC table for polynomial 0x41634D25.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x6A72D3D4u, 0x56233DE3u, 0x3C51EE37u, 0x2E80E18Du, 0x44F23259u,
    0x78A3DC6Eu, 0x12D10FBAu, 0x5D01C31Au, 0x377310CEu, 0x0B22FEF9u, 0x61502D2Du,
    0x73812297u, 0x19F3F143u, 0x25A21F74u, 0x4FD0CCA0u, 0x38C51C7Fu, 0x52B7CFABu,
    0x6EE6219Cu, 0x0494F248u, 0x1645FDF2u, 0x7C372E26u, 0x4066C011u, 0x2A1413C5u,
    0x65C4DF65u, 0x0FB60CB1u, 0x33E7E286u, 0x59953152u, 0x4B443EE8u, 0x2136ED3Cu,
    0x1D67030Bu, 0x7715D0DFu, 0x718A38FEu, 0x1BF8EB2Au, 0x27A9051Du, 0x4DDBD6C9u,
    0x5F0AD973u, 0x35780AA7u, 0x0929E490u, 0x635B3744u, 0x2C8BFBE4u, 0x46F92830u,
    0x7AA8C607u, 0x10DA15D3u, 0x020B1A69u, 0x6879C9BDu, 0x5428278Au, 0x3E5AF45Eu,
    0x494F2481u, 0x233DF755u, 0x1F6C1962u, 0x751ECAB6u, 0x67CFC50Cu, 0x0DBD16D8u,
    0x31ECF8EFu, 0x5B9E2B3Bu, 0x144EE79Bu, 0x7E3C344Fu, 0x426DDA78u, 0x281F09ACu,
    0x3ACE0616u, 0x50BCD5C2u, 0x6CED3BF5u, 0x069FE821u, 0x61D2EBB7u, 0x0BA03863u,
    0x37F1D654u, 0x5D830580u, 0x4F520A3Au, 0x2520D9EEu, 0x197137D9u, 0x7303E40Du,
    0x3CD328ADu, 0x56A1FB79u, 0x6AF0154Eu, 0x0082C69Au, 0x1253C920u, 0x78211AF4u,
    0x4470F4C3u, 0x2E022717u, 0x5917F7C8u, 0x3365241Cu, 0x0F34CA2Bu, 0x654619FFu,
    0x77971645u, 0x1DE5C591u, 0x21B42BA6u, 0x4BC6F872u, 0x041634D2u, 0x6E64E706u,
    0x52350931u, 0x3847DAE5u, 0x2A96D55Fu, 0x40E4068Bu, 0x7CB5E8BCu, 0x16C73B68u,
    0x1058D349u, 0x7A2A009Du, 0x467BEEAAu, 0x2C093D7Eu, 0x3ED832C4u, 0x54AAE110u,
    0x68FB0F27u, 0x0289DCF3u, 0x4D591053u, 0x272BC387u, 0x1B7A2DB0u, 0x7108FE64u,
    0x63D9F1DEu, 0x09AB220Au, 0x35FACC3Du, 0x5F881FE9u, 0x289DCF36u, 0x42EF1CE2u,
    0x7EBEF2D5u, 0x14CC2101u, 0x061D2EBBu, 0x6C6FFD6Fu, 0x503E1358u, 0x3A4CC08Cu,
    0x759C0C2Cu, 0x1FEEDFF8u, 0x23BF31CFu, 0x49CDE21Bu, 0x5B1CEDA1u, 0x316E3E75u,
    0x0D3FD042u, 0x674D0396u, 0x41634D25u, 0x2B119EF1u, 0x174070C6u, 0x7D32A312u,
    0x6FE3ACA8u, 0x05917F7Cu, 0x39C0914Bu, 0x53B2429Fu, 0x1C628E3Fu, 0x76105DEBu,
    0x4A41B3DCu, 0x20336008u, 0x32E26FB2u, 0x5890BC66u, 0x64C15251u, 0x0EB38185u,
    0x79A6515Au, 0x13D4828Eu, 0x2F856CB9u, 0x45F7BF6Du, 0x5726B0D7u, 0x3D546303u,
    0x01058D34u, 0x6B775EE0u, 0x24A79240u, 0x4ED54194u, 0x7284AFA3u, 0x18F67C77u,
    0x0A2773CDu, 0x6055A019u, 0x5C044E2Eu, 0x36769DFAu, 0x30E975DBu, 0x5A9BA60Fu,
    0x66CA4838u, 0x0CB89BECu, 0x1E699456u, 0x741B4782u, 0x484AA9B5u, 0x22387A61u,
    0x6DE8B6C1u, 0x079A6515u, 0x3BCB8B22u, 0x51B958F6u, 0x4368574Cu, 0x291A8498u,
    0x154B6AAFu, 0x7F39B97Bu, 0x082C69A4u, 0x625EBA70u, 0x5E0F5447u, 0x347D8793u,
    0x26AC8829u, 0x4CDE5BFDu, 0x708FB5CAu, 0x1AFD661Eu, 0x552DAABEu, 0x3F5F796Au,
    0x030E975Du, 0x697C4489u, 0x7BAD4B33u, 0x11DF98E7u, 0x2D8E76D0u, 0x47FCA504u,
    0x20B1A692u, 0x4AC37546u, 0x76929B71u, 0x1CE048A5u, 0x0E31471Fu, 0x644394CBu,
    0x58127AFCu, 0x3260A928u, 0x7DB06588u, 0x17C2B65Cu, 0x2B93586Bu, 0x41E18BBFu,
    0x53308405u, 0x394257D1u, 0x0513B9E6u, 0x6F616A32u, 0x1874BAEDu, 0x72066939u,
    0x4E57870Eu, 0x242554DAu, 0x36F45B60u, 0x5C8688B4u, 0x60D76683u, 0x0AA5B557u,
    0x457579F7u, 0x2F07AA23u, 0x13564414u, 0x792497C0u, 0x6BF5987Au, 0x01874BAEu,
    0x3DD6A599u, 0x57A4764Du, 0x513B9E6Cu, 0x3B494DB8u, 0x0718A38Fu, 0x6D6A705Bu,
    0x7FBB7FE1u, 0x15C9AC35u, 0x29984202u, 0x43EA91D6u, 0x0C3A5D76u, 0x66488EA2u,
    0x5A196095u, 0x306BB341u, 0x22BABCFBu, 0x48C86F2Fu, 0x74998118u, 0x1EEB52CCu,
    0x69FE8213u, 0x038C51C7u, 0x3FDDBFF0u, 0x55AF6C24u, 0x477E639Eu, 0x2D0CB04Au,
    0x115D5E7Du, 0x7B2F8DA9u, 0x34FF4109u, 0x5E8D92DDu, 0x62DC7CEAu, 0x08AEAF3Eu,
    0x1A7FA084u, 0x700D7350u, 0x4C5C9D67u, 0x262E4EB3u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ContactState : uint16_t {
    Idle = 0,
    Acked = 2,
    Dynamic = 4,
    Sequenced = 6,
    Evicted = 5,
    Stalled = 7,
    Sensor = 24,
    Muted = 8,
    Unreliable = 32,
    Resident = 9,
    Static = 10,
    Culled = 22,
    None = 12,
    Lost = 13,
    Interpolated = 14,
    Trigger = 30,
    Ordered = 16,
    Queued = 17,
    Late = 18,
    Open = 76,
    Active = 20,
    Occluded = 42,
    Duplicate = 23,
    Dirty = 25,
    Visible = 26,
    Pending = 27,
    Shared = 28,
    Sleeping = 54,
    Ducked = 112,
    Retired = 116,
    Locked = 31
};
inline const char* toString(ContactState v) {
    switch (v) {
        case ContactState::Idle: return "Idle";
        case ContactState::Acked: return "Acked";
        case ContactState::Dynamic: return "Dynamic";
        case ContactState::Sequenced: return "Sequenced";
        case ContactState::Evicted: return "Evicted";
        case ContactState::Stalled: return "Stalled";
        case ContactState::Sensor: return "Sensor";
        case ContactState::Muted: return "Muted";
        case ContactState::Unreliable: return "Unreliable";
        case ContactState::Resident: return "Resident";
        case ContactState::Static: return "Static";
        case ContactState::Culled: return "Culled";
        case ContactState::None: return "None";
        case ContactState::Lost: return "Lost";
        case ContactState::Interpolated: return "Interpolated";
        case ContactState::Trigger: return "Trigger";
        case ContactState::Ordered: return "Ordered";
        case ContactState::Queued: return "Queued";
        case ContactState::Late: return "Late";
        case ContactState::Open: return "Open";
        case ContactState::Active: return "Active";
        case ContactState::Occluded: return "Occluded";
        case ContactState::Duplicate: return "Duplicate";
        case ContactState::Dirty: return "Dirty";
        case ContactState::Visible: return "Visible";
        case ContactState::Pending: return "Pending";
        case ContactState::Shared: return "Shared";
        case ContactState::Sleeping: return "Sleeping";
        case ContactState::Ducked: return "Ducked";
        case ContactState::Retired: return "Retired";
        case ContactState::Locked: return "Locked";
    }
    return "?";
}

} // namespace ath::audio
