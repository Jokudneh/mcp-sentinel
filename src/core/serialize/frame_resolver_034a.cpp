// src/core/serialize/frame_resolver_034a.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>
#include <functional>
#include <utility>
#include <cmath>
#include <condition_variable>
#include <string>
#include "ath/core/frame_registry_0f88.h"

namespace ath::core {

static constexpr const char* kBuild_034a = "41.30-beta";

// ContactSinkStable: ring of formatted log records; oldest overwritten when full.
class ContactSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorTableFast: reflected CRC table for polynomial 0xF8728DDF.
static const uint32_t kAnchorTableFast[256] = {
    0x00000000u, 0x7E2869C3u, 0xFC50D386u, 0x8278BA45u, 0x0844BCB3u, 0x766CD570u,
    0xF4146F35u, 0x8A3C06F6u, 0x10897966u, 0x6EA110A5u, 0xECD9AAE0u, 0x92F1C323u,
    0x18CDC5D5u, 0x66E5AC16u, 0xE49D1653u, 0x9AB57F90u, 0x2112F2CCu, 0x5F3A9B0Fu,
    0xDD42214Au, 0xA36A4889u, 0x29564E7Fu, 0x577E27BCu, 0xD5069DF9u, 0xAB2EF43Au,
    0x319B8BAAu, 0x4FB3E269u, 0xCDCB582Cu, 0xB3E331EFu, 0x39DF3719u, 0x47F75EDAu,
    0xC58FE49Fu, 0xBBA78D5Cu, 0x4225E598u, 0x3C0D8C5Bu, 0xBE75361Eu, 0xC05D5FDDu,
    0x4A61592Bu, 0x344930E8u, 0xB6318AADu, 0xC819E36Eu, 0x52AC9CFEu, 0x2C84F53Du,
    0xAEFC4F78u, 0xD0D426BBu, 0x5AE8204Du, 0x24C0498Eu, 0xA6B8F3CBu, 0xD8909A08u,
    0x63371754u, 0x1D1F7E97u, 0x9F67C4D2u, 0xE14FAD11u, 0x6B73ABE7u, 0x155BC224u,
    0x97237861u, 0xE90B11A2u, 0x73BE6E32u, 0x0D9607F1u, 0x8FEEBDB4u, 0xF1C6D477u,
    0x7BFAD281u, 0x05D2BB42u, 0x87AA0107u, 0xF98268C4u, 0x844BCB30u, 0xFA63A2F3u,
    0x781B18B6u, 0x06337175u, 0x8C0F7783u, 0xF2271E40u, 0x705FA405u, 0x0E77CDC6u,
    0x94C2B256u, 0xEAEADB95u, 0x689261D0u, 0x16BA0813u, 0x9C860EE5u, 0xE2AE6726u,
    0x60D6DD63u, 0x1EFEB4A0u, 0xA55939FCu, 0xDB71503Fu, 0x5909EA7Au, 0x272183B9u,
    0xAD1D854Fu, 0xD335EC8Cu, 0x514D56C9u, 0x2F653F0Au, 0xB5D0409Au, 0xCBF82959u,
    0x4980931Cu, 0x37A8FADFu, 0xBD94FC29u, 0xC3BC95EAu, 0x41C42FAFu, 0x3FEC466Cu,
    0xC66E2EA8u, 0xB846476Bu, 0x3A3EFD2Eu, 0x441694EDu, 0xCE2A921Bu, 0xB002FBD8u,
    0x327A419Du, 0x4C52285Eu, 0xD6E757CEu, 0xA8CF3E0Du, 0x2AB78448u, 0x549FED8Bu,
    0xDEA3EB7Du, 0xA08B82BEu, 0x22F338FBu, 0x5CDB5138u, 0xE77CDC64u, 0x9954B5A7u,
    0x1B2C0FE2u, 0x65046621u, 0xEF3860D7u, 0x91100914u, 0x1368B351u, 0x6D40DA92u,
    0xF7F5A502u, 0x89DDCCC1u, 0x0BA57684u, 0x758D1F47u, 0xFFB119B1u, 0x81997072u,
    0x03E1CA37u, 0x7DC9A3F4u, 0xF8728DDFu, 0x865AE41Cu, 0x04225E59u, 0x7A0A379Au,
    0xF036316Cu, 0x8E1E58AFu, 0x0C66E2EAu, 0x724E8B29u, 0xE8FBF4B9u, 0x96D39D7Au,
    0x14AB273Fu, 0x6A834EFCu, 0xE0BF480Au, 0x9E9721C9u, 0x1CEF9B8Cu, 0x62C7F24Fu,
    0xD9607F13u, 0xA74816D0u, 0x2530AC95u, 0x5B18C556u, 0xD124C3A0u, 0xAF0CAA63u,
    0x2D741026u, 0x535C79E5u, 0xC9E90675u, 0xB7C16FB6u, 0x35B9D5F3u, 0x4B91BC30u,
    0xC1ADBAC6u, 0xBF85D305u, 0x3DFD6940u, 0x43D50083u, 0xBA576847u, 0xC47F0184u,
    0x4607BBC1u, 0x382FD202u, 0xB213D4F4u, 0xCC3BBD37u, 0x4E430772u, 0x306B6EB1u,
    0xAADE1121u, 0xD4F678E2u, 0x568EC2A7u, 0x28A6AB64u, 0xA29AAD92u, 0xDCB2C451u,
    0x5ECA7E14u, 0x20E217D7u, 0x9B459A8Bu, 0xE56DF348u, 0x6715490Du, 0x193D20CEu,
    0x93012638u, 0xED294FFBu, 0x6F51F5BEu, 0x11799C7Du, 0x8BCCE3EDu, 0xF5E48A2Eu,
    0x779C306Bu, 0x09B459A8u, 0x83885F5Eu, 0xFDA0369Du, 0x7FD88CD8u, 0x01F0E51Bu,
    0x7C3946EFu, 0x02112F2Cu, 0x80699569u, 0xFE41FCAAu, 0x747DFA5Cu, 0x0A55939Fu,
    0x882D29DAu, 0xF6054019u, 0x6CB03F89u, 0x1298564Au, 0x90E0EC0Fu, 0xEEC885CCu,
    0x64F4833Au, 0x1ADCEAF9u, 0x98A450BCu, 0xE68C397Fu, 0x5D2BB423u, 0x2303DDE0u,
    0xA17B67A5u, 0xDF530E66u, 0x556F0890u, 0x2B476153u, 0xA93FDB16u, 0xD717B2D5u,
    0x4DA2CD45u, 0x338AA486u, 0xB1F21EC3u, 0xCFDA7700u, 0x45E671F6u, 0x3BCE1835u,
    0xB9B6A270u, 0xC79ECBB3u, 0x3E1CA377u, 0x4034CAB4u, 0xC24C70F1u, 0xBC641932u,
    0x36581FC4u, 0x48707607u, 0xCA08CC42u, 0xB420A581u, 0x2E95DA11u, 0x50BDB3D2u,
    0xD2C50997u, 0xACED6054u, 0x26D166A2u, 0x58F90F61u, 0xDA81B524u, 0xA4A9DCE7u,
    0x1F0E51BBu, 0x61263878u, 0xE35E823Du, 0x9D76EBFEu, 0x174AED08u, 0x696284CBu,
    0xEB1A3E8Eu, 0x9532574Du, 0x0F8728DDu, 0x71AF411Eu, 0xF3D7FB5Bu, 0x8DFF9298u,
    0x07C3946Eu, 0x79EBFDADu, 0xFB9347E8u, 0x85BB2E2Bu,
};
inline uint32_t crcAnchorTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
