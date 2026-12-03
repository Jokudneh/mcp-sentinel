// src/audio/mixer/island_grid_01f8.inl
// ath engine 41.30-beta -- audio/mixer
#include <cmath>
#include <utility>
#include <cstddef>
#include <array>
#include <string>
#include <mutex>
#include <cstdint>
#include <thread>
#include <cstdlib>
#include <new>
#include "ath/ui/replica_scheduler_0498.h"
#include "ath/ui/input_writer_0e37.h"

namespace ath::audio {

static constexpr const char* kBuild_01f8 = "41.30-beta";

// ProbeTable: reflected CRC table for polynomial 0xB8568AF7.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x48B0631Bu, 0x9160C636u, 0xD9D0A52Du, 0x526C9983u, 0x1ADCFA98u,
    0xC30C5FB5u, 0x8BBC3CAEu, 0xA4D93306u, 0xEC69501Du, 0x35B9F530u, 0x7D09962Bu,
    0xF6B5AA85u, 0xBE05C99Eu, 0x67D56CB3u, 0x2F650FA8u, 0x391F73E3u, 0x71AF10F8u,
    0xA87FB5D5u, 0xE0CFD6CEu, 0x6B73EA60u, 0x23C3897Bu, 0xFA132C56u, 0xB2A34F4Du,
    0x9DC640E5u, 0xD57623FEu, 0x0CA686D3u, 0x4416E5C8u, 0xCFAAD966u, 0x871ABA7Du,
    0x5ECA1F50u, 0x167A7C4Bu, 0x723EE7C6u, 0x3A8E84DDu, 0xE35E21F0u, 0xABEE42EBu,
    0x20527E45u, 0x68E21D5Eu, 0xB132B873u, 0xF982DB68u, 0xD6E7D4C0u, 0x9E57B7DBu,
    0x478712F6u, 0x0F3771EDu, 0x848B4D43u, 0xCC3B2E58u, 0x15EB8B75u, 0x5D5BE86Eu,
    0x4B219425u, 0x0391F73Eu, 0xDA415213u, 0x92F13108u, 0x194D0DA6u, 0x51FD6EBDu,
    0x882DCB90u, 0xC09DA88Bu, 0xEFF8A723u, 0xA748C438u, 0x7E986115u, 0x3628020Eu,
    0xBD943EA0u, 0xF5245DBBu, 0x2CF4F896u, 0x64449B8Du, 0xE47DCF8Cu, 0xACCDAC97u,
    0x751D09BAu, 0x3DAD6AA1u, 0xB611560Fu, 0xFEA13514u, 0x27719039u, 0x6FC1F322u,
    0x40A4FC8Au, 0x08149F91u, 0xD1C43ABCu, 0x997459A7u, 0x12C86509u, 0x5A780612u,
    0x83A8A33Fu, 0xCB18C024u, 0xDD62BC6Fu, 0x95D2DF74u, 0x4C027A59u, 0x04B21942u,
    0x8F0E25ECu, 0xC7BE46F7u, 0x1E6EE3DAu, 0x56DE80C1u, 0x79BB8F69u, 0x310BEC72u,
    0xE8DB495Fu, 0xA06B2A44u, 0x2BD716EAu, 0x636775F1u, 0xBAB7D0DCu, 0xF207B3C7u,
    0x9643284Au, 0xDEF34B51u, 0x0723EE7Cu, 0x4F938D67u, 0xC42FB1C9u, 0x8C9FD2D2u,
    0x554F77FFu, 0x1DFF14E4u, 0x329A1B4Cu, 0x7A2A7857u, 0xA3FADD7Au, 0xEB4ABE61u,
    0x60F682CFu, 0x2846E1D4u, 0xF19644F9u, 0xB92627E2u, 0xAF5C5BA9u, 0xE7EC38B2u,
    0x3E3C9D9Fu, 0x768CFE84u, 0xFD30C22Au, 0xB580A131u, 0x6C50041Cu, 0x24E06707u,
    0x0B8568AFu, 0x43350BB4u, 0x9AE5AE99u, 0xD255CD82u, 0x59E9F12Cu, 0x11599237u,
    0xC889371Au, 0x80395401u, 0xB8568AF7u, 0xF0E6E9ECu, 0x29364CC1u, 0x61862FDAu,
    0xEA3A1374u, 0xA28A706Fu, 0x7B5AD542u, 0x33EAB659u, 0x1C8FB9F1u, 0x543FDAEAu,
    0x8DEF7FC7u, 0xC55F1CDCu, 0x4EE32072u, 0x06534369u, 0xDF83E644u, 0x9733855Fu,
    0x8149F914u, 0xC9F99A0Fu, 0x10293F22u, 0x58995C39u, 0xD3256097u, 0x9B95038Cu,
    0x4245A6A1u, 0x0AF5C5BAu, 0x2590CA12u, 0x6D20A909u, 0xB4F00C24u, 0xFC406F3Fu,
    0x77FC5391u, 0x3F4C308Au, 0xE69C95A7u, 0xAE2CF6BCu, 0xCA686D31u, 0x82D80E2Au,
    0x5B08AB07u, 0x13B8C81Cu, 0x9804F4B2u, 0xD0B497A9u, 0x09643284u, 0x41D4519Fu,
    0x6EB15E37u, 0x26013D2Cu, 0xFFD19801u, 0xB761FB1Au, 0x3CDDC7B4u, 0x746DA4AFu,
    0xADBD0182u, 0xE50D6299u, 0xF3771ED2u, 0xBBC77DC9u, 0x6217D8E4u, 0x2AA7BBFFu,
    0xA11B8751u, 0xE9ABE44Au, 0x307B4167u, 0x78CB227Cu, 0x57AE2DD4u, 0x1F1E4ECFu,
    0xC6CEEBE2u, 0x8E7E88F9u, 0x05C2B457u, 0x4D72D74Cu, 0x94A27261u, 0xDC12117Au,
    0x5C2B457Bu, 0x149B2660u, 0xCD4B834Du, 0x85FBE056u, 0x0E47DCF8u, 0x46F7BFE3u,
    0x9F271ACEu, 0xD79779D5u, 0xF8F2767Du, 0xB0421566u, 0x6992B04Bu, 0x2122D350u,
    0xAA9EEFFEu, 0xE22E8CE5u, 0x3BFE29C8u, 0x734E4AD3u, 0x65343698u, 0x2D845583u,
    0xF454F0AEu, 0xBCE493B5u, 0x3758AF1Bu, 0x7FE8CC00u, 0xA638692Du, 0xEE880A36u,
    0xC1ED059Eu, 0x895D6685u, 0x508DC3A8u, 0x183DA0B3u, 0x93819C1Du, 0xDB31FF06u,
    0x02E15A2Bu, 0x4A513930u, 0x2E15A2BDu, 0x66A5C1A6u, 0xBF75648Bu, 0xF7C50790u,
    0x7C793B3Eu, 0x34C95825u, 0xED19FD08u, 0xA5A99E13u, 0x8ACC91BBu, 0xC27CF2A0u,
    0x1BAC578Du, 0x531C3496u, 0xD8A00838u, 0x90106B23u, 0x49C0CE0Eu, 0x0170AD15u,
    0x170AD15Eu, 0x5FBAB245u, 0x866A1768u, 0xCEDA7473u, 0x456648DDu, 0x0DD62BC6u,
    0xD4068EEBu, 0x9CB6EDF0u, 0xB3D3E258u, 0xFB638143u, 0x22B3246Eu, 0x6A034775u,
    0xE1BF7BDBu, 0xA90F18C0u, 0x70DFBDEDu, 0x386FDEF6u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotTableOrdered: reflected CRC table for polynomial 0xE9FB4E2F.
static const uint32_t kSlotTableOrdered[256] = {
    0x00000000u, 0x380AC82Fu, 0x7015905Eu, 0x481F5871u, 0xE02B20BCu, 0xD821E893u,
    0x903EB0E2u, 0xA83478CDu, 0x13A0DD27u, 0x2BAA1508u, 0x63B54D79u, 0x5BBF8556u,
    0xF38BFD9Bu, 0xCB8135B4u, 0x839E6DC5u, 0xBB94A5EAu, 0x2741BA4Eu, 0x1F4B7261u,
    0x57542A10u, 0x6F5EE23Fu, 0xC76A9AF2u, 0xFF6052DDu, 0xB77F0AACu, 0x8F75C283u,
    0x34E16769u, 0x0CEBAF46u, 0x44F4F737u, 0x7CFE3F18u, 0xD4CA47D5u, 0xECC08FFAu,
    0xA4DFD78Bu, 0x9CD51FA4u, 0x4E83749Cu, 0x7689BCB3u, 0x3E96E4C2u, 0x069C2CEDu,
    0xAEA85420u, 0x96A29C0Fu, 0xDEBDC47Eu, 0xE6B70C51u, 0x5D23A9BBu, 0x65296194u,
    0x2D3639E5u, 0x153CF1CAu, 0xBD088907u, 0x85024128u, 0xCD1D1959u, 0xF517D176u,
    0x69C2CED2u, 0x51C806FDu, 0x19D75E8Cu, 0x21DD96A3u, 0x89E9EE6Eu, 0xB1E32641u,
    0xF9FC7E30u, 0xC1F6B61Fu, 0x7A6213F5u, 0x4268DBDAu, 0x0A7783ABu, 0x327D4B84u,
    0x9A493349u, 0xA243FB66u, 0xEA5CA317u, 0xD2566B38u, 0x9D06E938u, 0xA50C2117u,
    0xED137966u, 0xD519B149u, 0x7D2DC984u, 0x452701ABu, 0x0D3859DAu, 0x353291F5u,
    0x8EA6341Fu, 0xB6ACFC30u, 0xFEB3A441u, 0xC6B96C6Eu, 0x6E8D14A3u, 0x5687DC8Cu,
    0x1E9884FDu, 0x26924CD2u, 0xBA475376u, 0x824D9B59u, 0xCA52C328u, 0xF2580B07u,
    0x5A6C73CAu, 0x6266BBE5u, 0x2A79E394u, 0x12732BBBu, 0xA9E78E51u, 0x91ED467Eu,
    0xD9F21E0Fu, 0xE1F8D620u, 0x49CCAEEDu, 0x71C666C2u, 0x39D93EB3u, 0x01D3F69Cu,
    0xD3859DA4u, 0xEB8F558Bu, 0xA3900DFAu, 0x9B9AC5D5u, 0x33AEBD18u, 0x0BA47537u,
    0x43BB2D46u, 0x7BB1E569u, 0xC0254083u, 0xF82F88ACu, 0xB030D0DDu, 0x883A18F2u,
    0x200E603Fu, 0x1804A810u, 0x501BF061u, 0x6811384Eu, 0xF4C427EAu, 0xCCCEEFC5u,
    0x84D1B7B4u, 0xBCDB7F9Bu, 0x14EF0756u, 0x2CE5CF79u, 0x64FA9708u, 0x5CF05F27u,
    0xE764FACDu, 0xDF6E32E2u, 0x97716A93u, 0xAF7BA2BCu, 0x074FDA71u, 0x3F45125Eu,
    0x775A4A2Fu, 0x4F508200u, 0xE9FB4E2Fu, 0xD1F18600u, 0x99EEDE71u, 0xA1E4165Eu,
    0x09D06E93u, 0x31DAA6BCu, 0x79C5FECDu, 0x41CF36E2u, 0xFA5B9308u, 0xC2515B27u,
    0x8A4E0356u, 0xB244CB79u, 0x1A70B3B4u, 0x227A7B9Bu, 0x6A6523EAu, 0x526FEBC5u,
    0xCEBAF461u, 0xF6B03C4Eu, 0xBEAF643Fu, 0x86A5AC10u, 0x2E91D4DDu, 0x169B1CF2u,
    0x5E844483u, 0x668E8CACu, 0xDD1A2946u, 0xE510E169u, 0xAD0FB918u, 0x95057137u,
    0x3D3109FAu, 0x053BC1D5u, 0x4D2499A4u, 0x752E518Bu, 0xA7783AB3u, 0x9F72F29Cu,
    0xD76DAAEDu, 0xEF6762C2u, 0x47531A0Fu, 0x7F59D220u, 0x37468A51u, 0x0F4C427Eu,
    0xB4D8E794u, 0x8CD22FBBu, 0xC4CD77CAu, 0xFCC7BFE5u, 0x54F3C728u, 0x6CF90F07u,
    0x24E65776u, 0x1CEC9F59u, 0x803980FDu, 0xB83348D2u, 0xF02C10A3u, 0xC826D88Cu,
    0x6012A041u, 0x5818686Eu, 0x1007301Fu, 0x280DF830u, 0x93995DDAu, 0xAB9395F5u,
    0xE38CCD84u, 0xDB8605ABu, 0x73B27D66u, 0x4BB8B549u, 0x03A7ED38u, 0x3BAD2517u,
    0x74FDA717u, 0x4CF76F38u, 0x04E83749u, 0x3CE2FF66u, 0x94D687ABu, 0xACDC4F84u,
    0xE4C317F5u, 0xDCC9DFDAu, 0x675D7A30u, 0x5F57B21Fu, 0x1748EA6Eu, 0x2F422241u,
    0x87765A8Cu, 0xBF7C92A3u, 0xF763CAD2u, 0xCF6902FDu, 0x53BC1D59u, 0x6BB6D576u,
    0x23A98D07u, 0x1BA34528u, 0xB3973DE5u, 0x8B9DF5CAu, 0xC382ADBBu, 0xFB886594u,
    0x401CC07Eu, 0x78160851u, 0x30095020u, 0x0803980Fu, 0xA037E0C2u, 0x983D28EDu,
    0xD022709Cu, 0xE828B8B3u, 0x3A7ED38Bu, 0x02741BA4u, 0x4A6B43D5u, 0x72618BFAu,
    0xDA55F337u, 0xE25F3B18u, 0xAA406369u, 0x924AAB46u, 0x29DE0EACu, 0x11D4C683u,
    0x59CB9EF2u, 0x61C156DDu, 0xC9F52E10u, 0xF1FFE63Fu, 0xB9E0BE4Eu, 0x81EA7661u,
    0x1D3F69C5u, 0x2535A1EAu, 0x6D2AF99Bu, 0x552031B4u, 0xFD144979u, 0xC51E8156u,
    0x8D01D927u, 0xB50B1108u, 0x0E9FB4E2u, 0x36957CCDu, 0x7E8A24BCu, 0x4680EC93u,
    0xEEB4945Eu, 0xD6BE5C71u, 0x9EA10400u, 0xA6ABCC2Fu,
};
inline uint32_t crcSlotTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixer {
public:
    void add(const VoicePixelMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixer> voices_;
};

// HandleTableLinear: reflected CRC table for polynomial 0x3D15C285.
static const uint32_t kHandleTableLinear[256] = {
    0x00000000u, 0x3BD1A84Eu, 0x0D88D597u, 0x36597DD9u, 0x1B11AB2Eu, 0x20C00360u,
    0x16997EB9u, 0x2D48D6F7u, 0x3623565Cu, 0x0DF2FE12u, 0x3BAB83CBu, 0x007A2B85u,
    0x2D32FD72u, 0x16E3553Cu, 0x20BA28E5u, 0x1B6B80ABu, 0x166D29B3u, 0x2DBC81FDu,
    0x1BE5FC24u, 0x2034546Au, 0x0D7C829Du, 0x36AD2AD3u, 0x00F4570Au, 0x3B25FF44u,
    0x204E7FEFu, 0x1B9FD7A1u, 0x2DC6AA78u, 0x16170236u, 0x3B5FD4C1u, 0x008E7C8Fu,
    0x36D70156u, 0x0D06A918u, 0x2CDA5366u, 0x170BFB28u, 0x215286F1u, 0x1A832EBFu,
    0x37CBF848u, 0x0C1A5006u, 0x3A432DDFu, 0x01928591u, 0x1AF9053Au, 0x2128AD74u,
    0x1771D0ADu, 0x2CA078E3u, 0x01E8AE14u, 0x3A39065Au, 0x0C607B83u, 0x37B1D3CDu,
    0x3AB77AD5u, 0x0166D29Bu, 0x373FAF42u, 0x0CEE070Cu, 0x21A6D1FBu, 0x1A7779B5u,
    0x2C2E046Cu, 0x17FFAC22u, 0x0C942C89u, 0x374584C7u, 0x011CF91Eu, 0x3ACD5150u,
    0x178587A7u, 0x2C542FE9u, 0x1A0D5230u, 0x21DCFA7Eu, 0x239F23C7u, 0x184E8B89u,
    0x2E17F650u, 0x15C65E1Eu, 0x388E88E9u, 0x035F20A7u, 0x35065D7Eu, 0x0ED7F530u,
    0x15BC759Bu, 0x2E6DDDD5u, 0x1834A00Cu, 0x23E50842u, 0x0EADDEB5u, 0x357C76FBu,
    0x03250B22u, 0x38F4A36Cu, 0x35F20A74u, 0x0E23A23Au, 0x387ADFE3u, 0x03AB77ADu,
    0x2EE3A15Au, 0x15320914u, 0x236B74CDu, 0x18BADC83u, 0x03D15C28u, 0x3800F466u,
    0x0E5989BFu, 0x358821F1u, 0x18C0F706u, 0x23115F48u, 0x15482291u, 0x2E998ADFu,
    0x0F4570A1u, 0x3494D8EFu, 0x02CDA536u, 0x391C0D78u, 0x1454DB8Fu, 0x2F8573C1u,
    0x19DC0E18u, 0x220DA656u, 0x396626FDu, 0x02B78EB3u, 0x34EEF36Au, 0x0F3F5B24u,
    0x22778DD3u, 0x19A6259Du, 0x2FFF5844u, 0x142EF00Au, 0x19285912u, 0x22F9F15Cu,
    0x14A08C85u, 0x2F7124CBu, 0x0239F23Cu, 0x39E85A72u, 0x0FB127ABu, 0x34608FE5u,
    0x2F0B0F4Eu, 0x14DAA700u, 0x2283DAD9u, 0x19527297u, 0x341AA460u, 0x0FCB0C2Eu,
    0x399271F7u, 0x0243D9B9u, 0x3D15C285u, 0x06C46ACBu, 0x309D1712u, 0x0B4CBF5Cu,
    0x260469ABu, 0x1DD5C1E5u, 0x2B8CBC3Cu, 0x105D1472u, 0x0B3694D9u, 0x30E73C97u,
    0x06BE414Eu, 0x3D6FE900u, 0x10273FF7u, 0x2BF697B9u, 0x1DAFEA60u, 0x267E422Eu,
    0x2B78EB36u, 0x10A94378u, 0x26F03EA1u, 0x1D2196EFu, 0x30694018u, 0x0BB8E856u,
    0x3DE1958Fu, 0x06303DC1u, 0x1D5BBD6Au, 0x268A1524u, 0x10D368FDu, 0x2B02C0B3u,
    0x064A1644u, 0x3D9BBE0Au, 0x0BC2C3D3u, 0x30136B9Du, 0x11CF91E3u, 0x2A1E39ADu,
    0x1C474474u, 0x2796EC3Au, 0x0ADE3ACDu, 0x310F9283u, 0x0756EF5Au, 0x3C874714u,
    0x27ECC7BFu, 0x1C3D6FF1u, 0x2A641228u, 0x11B5BA66u, 0x3CFD6C91u, 0x072CC4DFu,
    0x3175B906u, 0x0AA41148u, 0x07A2B850u, 0x3C73101Eu, 0x0A2A6DC7u, 0x31FBC589u,
    0x1CB3137Eu, 0x2762BB30u, 0x113BC6E9u, 0x2AEA6EA7u, 0x3181EE0Cu, 0x0A504642u,
    0x3C093B9Bu, 0x07D893D5u, 0x2A904522u, 0x1141ED6Cu, 0x271890B5u, 0x1CC938FBu,
    0x1E8AE142u, 0x255B490Cu, 0x130234D5u, 0x28D39C9Bu, 0x059B4A6Cu, 0x3E4AE222u,
    0x08139FFBu, 0x33C237B5u, 0x28A9B71Eu, 0x13781F50u, 0x25216289u, 0x1EF0CAC7u,
    0x33B81C30u, 0x0869B47Eu, 0x3E30C9A7u, 0x05E161E9u, 0x08E7C8F1u, 0x333660BFu,
    0x056F1D66u, 0x3EBEB528u, 0x13F663DFu, 0x2827CB91u, 0x1E7EB648u, 0x25AF1E06u,
    0x3EC49EADu, 0x051536E3u, 0x334C4B3Au, 0x089DE374u, 0x25D53583u, 0x1E049DCDu,
    0x285DE014u, 0x138C485Au, 0x3250B224u, 0x09811A6Au, 0x3FD867B3u, 0x0409CFFDu,
    0x2941190Au, 0x1290B144u, 0x24C9CC9Du, 0x1F1864D3u, 0x0473E478u, 0x3FA24C36u,
    0x09FB31EFu, 0x322A99A1u, 0x1F624F56u, 0x24B3E718u, 0x12EA9AC1u, 0x293B328Fu,
    0x243D9B97u, 0x1FEC33D9u, 0x29B54E00u, 0x1264E64Eu, 0x3F2C30B9u, 0x04FD98F7u,
    0x32A4E52Eu, 0x09754D60u, 0x121ECDCBu, 0x29CF6585u, 0x1F96185Cu, 0x2447B012u,
    0x090F66E5u, 0x32DECEABu, 0x0487B372u, 0x3F561B3Cu,
};
inline uint32_t crcHandleTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelTableShared: reflected CRC table for polynomial 0xB572CCD9.
static const uint32_t kChannelTableShared[256] = {
    0x00000000u, 0xB83158D8u, 0x1A872803u, 0xA2B670DBu, 0x350E5006u, 0x8D3F08DEu,
    0x2F897805u, 0x97B820DDu, 0x6A1CA00Cu, 0xD22DF8D4u, 0x709B880Fu, 0xC8AAD0D7u,
    0x5F12F00Au, 0xE723A8D2u, 0x4595D809u, 0xFDA480D1u, 0xD4394018u, 0x6C0818C0u,
    0xCEBE681Bu, 0x768F30C3u, 0xE137101Eu, 0x590648C6u, 0xFBB0381Du, 0x438160C5u,
    0xBE25E014u, 0x0614B8CCu, 0xA4A2C817u, 0x1C9390CFu, 0x8B2BB012u, 0x331AE8CAu,
    0x91AC9811u, 0x299DC0C9u, 0xC2971983u, 0x7AA6415Bu, 0xD8103180u, 0x60216958u,
    0xF7994985u, 0x4FA8115Du, 0xED1E6186u, 0x552F395Eu, 0xA88BB98Fu, 0x10BAE157u,
    0xB20C918Cu, 0x0A3DC954u, 0x9D85E989u, 0x25B4B151u, 0x8702C18Au, 0x3F339952u,
    0x16AE599Bu, 0xAE9F0143u, 0x0C297198u, 0xB4182940u, 0x23A0099Du, 0x9B915145u,
    0x3927219Eu, 0x81167946u, 0x7CB2F997u, 0xC483A14Fu, 0x6635D194u, 0xDE04894Cu,
    0x49BCA991u, 0xF18DF149u, 0x533B8192u, 0xEB0AD94Au, 0xEFCBAAB5u, 0x57FAF26Du,
    0xF54C82B6u, 0x4D7DDA6Eu, 0xDAC5FAB3u, 0x62F4A26Bu, 0xC042D2B0u, 0x78738A68u,
    0x85D70AB9u, 0x3DE65261u, 0x9F5022BAu, 0x27617A62u, 0xB0D95ABFu, 0x08E80267u,
    0xAA5E72BCu, 0x126F2A64u, 0x3BF2EAADu, 0x83C3B275u, 0x2175C2AEu, 0x99449A76u,
    0x0EFCBAABu, 0xB6CDE273u, 0x147B92A8u, 0xAC4ACA70u, 0x51EE4AA1u, 0xE9DF1279u,
    0x4B6962A2u, 0xF3583A7Au, 0x64E01AA7u, 0xDCD1427Fu, 0x7E6732A4u, 0xC6566A7Cu,
    0x2D5CB336u, 0x956DEBEEu, 0x37DB9B35u, 0x8FEAC3EDu, 0x1852E330u, 0xA063BBE8u,
    0x02D5CB33u, 0xBAE493EBu, 0x4740133Au, 0xFF714BE2u, 0x5DC73B39u, 0xE5F663E1u,
    0x724E433Cu, 0xCA7F1BE4u, 0x68C96B3Fu, 0xD0F833E7u, 0xF965F32Eu, 0x4154ABF6u,
    0xE3E2DB2Du, 0x5BD383F5u, 0xCC6BA328u, 0x745AFBF0u, 0xD6EC8B2Bu, 0x6EDDD3F3u,
    0x93795322u, 0x2B480BFAu, 0x89FE7B21u, 0x31CF23F9u, 0xA6770324u, 0x1E465BFCu,
    0xBCF02B27u, 0x04C173FFu, 0xB572CCD9u, 0x0D439401u, 0xAFF5E4DAu, 0x17C4BC02u,
    0x807C9CDFu, 0x384DC407u, 0x9AFBB4DCu, 0x22CAEC04u, 0xDF6E6CD5u, 0x675F340Du,
    0xC5E944D6u, 0x7DD81C0Eu, 0xEA603CD3u, 0x5251640Bu, 0xF0E714D0u, 0x48D64C08u,
    0x614B8CC1u, 0xD97AD419u, 0x7BCCA4C2u, 0xC3FDFC1Au, 0x5445DCC7u, 0xEC74841Fu,
    0x4EC2F4C4u, 0xF6F3AC1Cu, 0x0B572CCDu, 0xB3667415u, 0x11D004CEu, 0xA9E15C16u,
    0x3E597CCBu, 0x86682413u, 0x24DE54C8u, 0x9CEF0C10u, 0x77E5D55Au, 0xCFD48D82u,
    0x6D62FD59u, 0xD553A581u, 0x42EB855Cu, 0xFADADD84u, 0x586CAD5Fu, 0xE05DF587u,
    0x1DF97556u, 0xA5C82D8Eu, 0x077E5D55u, 0xBF4F058Du, 0x28F72550u, 0x90C67D88u,
    0x32700D53u, 0x8A41558Bu, 0xA3DC9542u, 0x1BEDCD9Au, 0xB95BBD41u, 0x016AE599u,
    0x96D2C544u, 0x2EE39D9Cu, 0x8C55ED47u, 0x3464B59Fu, 0xC9C0354Eu, 0x71F16D96u,
    0xD3471D4Du, 0x6B764595u, 0xFCCE6548u, 0x44FF3D90u, 0xE6494D4Bu, 0x5E781593u,
    0x5AB9666Cu, 0xE2883EB4u, 0x403E4E6Fu, 0xF80F16B7u, 0x6FB7366Au, 0xD7866EB2u,
    0x75301E69u, 0xCD0146B1u, 0x30A5C660u, 0x88949EB8u, 0x2A22EE63u, 0x9213B6BBu,
    0x05AB9666u, 0xBD9ACEBEu, 0x1F2CBE65u, 0xA71DE6BDu, 0x8E802674u, 0x36B17EACu,
    0x94070E77u, 0x2C3656AFu, 0xBB8E7672u, 0x03BF2EAAu, 0xA1095E71u, 0x193806A9u,
    0xE49C8678u, 0x5CADDEA0u, 0xFE1BAE7Bu, 0x462AF6A3u, 0xD192D67Eu, 0x69A38EA6u,
    0xCB15FE7Du, 0x7324A6A5u, 0x982E7FEFu, 0x201F2737u, 0x82A957ECu, 0x3A980F34u,
    0xAD202FE9u, 0x15117731u, 0xB7A707EAu, 0x0F965F32u, 0xF232DFE3u, 0x4A03873Bu,
    0xE8B5F7E0u, 0x5084AF38u, 0xC73C8FE5u, 0x7F0DD73Du, 0xDDBBA7E6u, 0x658AFF3Eu,
    0x4C173FF7u, 0xF426672Fu, 0x569017F4u, 0xEEA14F2Cu, 0x79196FF1u, 0xC1283729u,
    0x639E47F2u, 0xDBAF1F2Au, 0x260B9FFBu, 0x9E3AC723u, 0x3C8CB7F8u, 0x84BDEF20u,
    0x1305CFFDu, 0xAB349725u, 0x0982E7FEu, 0xB1B3BF26u,
};
inline uint32_t crcChannelTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EntryMap {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceMixerMt: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceFenceMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FenceMixerMt {
public:
    void add(const VoiceFenceMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFenceMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceFenceMixerMt> voices_;
};

// IslandMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceIslandMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class IslandMixer {
public:
    void add(const VoiceIslandMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceIslandMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceIslandMixer> voices_;
};

// BatchMixerLite: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBatchMixerLite { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixerLite {
public:
    void add(const VoiceBatchMixerLite& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixerLite& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixerLite> voices_;
};

} // namespace ath::audio
