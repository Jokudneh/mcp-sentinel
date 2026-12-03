// include/ath/audio/cursor_resolver_03af.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdlib>
#include <functional>
#include <cstddef>
#include <memory>
#include <cstdint>
#include <algorithm>
#include <mutex>
#include "ath/net/cell_reader_0931.h"

namespace ath::audio {

static constexpr const char* kBuild_03af = "41.30-beta";

// ChannelSinkLite: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandTable: reflected CRC table for polynomial 0x494C1B21.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x555F97BCu, 0x3827193Bu, 0x6D788E87u, 0x704E3276u, 0x2511A5CAu,
    0x48692B4Du, 0x1D36BCF1u, 0x720452AFu, 0x275BC513u, 0x4A234B94u, 0x1F7CDC28u,
    0x024A60D9u, 0x5715F765u, 0x3A6D79E2u, 0x6F32EE5Eu, 0x7690931Du, 0x23CF04A1u,
    0x4EB78A26u, 0x1BE81D9Au, 0x06DEA16Bu, 0x538136D7u, 0x3EF9B850u, 0x6BA62FECu,
    0x0494C1B2u, 0x51CB560Eu, 0x3CB3D889u, 0x69EC4F35u, 0x74DAF3C4u, 0x21856478u,
    0x4CFDEAFFu, 0x19A27D43u, 0x7FB91079u, 0x2AE687C5u, 0x479E0942u, 0x12C19EFEu,
    0x0FF7220Fu, 0x5AA8B5B3u, 0x37D03B34u, 0x628FAC88u, 0x0DBD42D6u, 0x58E2D56Au,
    0x359A5BEDu, 0x60C5CC51u, 0x7DF370A0u, 0x28ACE71Cu, 0x45D4699Bu, 0x108BFE27u,
    0x09298364u, 0x5C7614D8u, 0x310E9A5Fu, 0x64510DE3u, 0x7967B112u, 0x2C3826AEu,
    0x4140A829u, 0x141F3F95u, 0x7B2DD1CBu, 0x2E724677u, 0x430AC8F0u, 0x16555F4Cu,
    0x0B63E3BDu, 0x5E3C7401u, 0x3344FA86u, 0x661B6D3Au, 0x6DEA16B1u, 0x38B5810Du,
    0x55CD0F8Au, 0x00929836u, 0x1DA424C7u, 0x48FBB37Bu, 0x25833DFCu, 0x70DCAA40u,
    0x1FEE441Eu, 0x4AB1D3A2u, 0x27C95D25u, 0x7296CA99u, 0x6FA07668u, 0x3AFFE1D4u,
    0x57876F53u, 0x02D8F8EFu, 0x1B7A85ACu, 0x4E251210u, 0x235D9C97u, 0x76020B2Bu,
    0x6B34B7DAu, 0x3E6B2066u, 0x5313AEE1u, 0x064C395Du, 0x697ED703u, 0x3C2140BFu,
    0x5159CE38u, 0x04065984u, 0x1930E575u, 0x4C6F72C9u, 0x2117FC4Eu, 0x74486BF2u,
    0x125306C8u, 0x470C9174u, 0x2A741FF3u, 0x7F2B884Fu, 0x621D34BEu, 0x3742A302u,
    0x5A3A2D85u, 0x0F65BA39u, 0x60575467u, 0x3508C3DBu, 0x58704D5Cu, 0x0D2FDAE0u,
    0x10196611u, 0x4546F1ADu, 0x283E7F2Au, 0x7D61E896u, 0x64C395D5u, 0x319C0269u,
    0x5CE48CEEu, 0x09BB1B52u, 0x148DA7A3u, 0x41D2301Fu, 0x2CAABE98u, 0x79F52924u,
    0x16C7C77Au, 0x439850C6u, 0x2EE0DE41u, 0x7BBF49FDu, 0x6689F50Cu, 0x33D662B0u,
    0x5EAEEC37u, 0x0BF17B8Bu, 0x494C1B21u, 0x1C138C9Du, 0x716B021Au, 0x243495A6u,
    0x39022957u, 0x6C5DBEEBu, 0x0125306Cu, 0x547AA7D0u, 0x3B48498Eu, 0x6E17DE32u,
    0x036F50B5u, 0x5630C709u, 0x4B067BF8u, 0x1E59EC44u, 0x732162C3u, 0x267EF57Fu,
    0x3FDC883Cu, 0x6A831F80u, 0x07FB9107u, 0x52A406BBu, 0x4F92BA4Au, 0x1ACD2DF6u,
    0x77B5A371u, 0x22EA34CDu, 0x4DD8DA93u, 0x18874D2Fu, 0x75FFC3A8u, 0x20A05414u,
    0x3D96E8E5u, 0x68C97F59u, 0x05B1F1DEu, 0x50EE6662u, 0x36F50B58u, 0x63AA9CE4u,
    0x0ED21263u, 0x5B8D85DFu, 0x46BB392Eu, 0x13E4AE92u, 0x7E9C2015u, 0x2BC3B7A9u,
    0x44F159F7u, 0x11AECE4Bu, 0x7CD640CCu, 0x2989D770u, 0x34BF6B81u, 0x61E0FC3Du,
    0x0C9872BAu, 0x59C7E506u, 0x40659845u, 0x153A0FF9u, 0x7842817Eu, 0x2D1D16C2u,
    0x302BAA33u, 0x65743D8Fu, 0x080CB308u, 0x5D5324B4u, 0x3261CAEAu, 0x673E5D56u,
    0x0A46D3D1u, 0x5F19446Du, 0x422FF89Cu, 0x17706F20u, 0x7A08E1A7u, 0x2F57761Bu,
    0x24A60D90u, 0x71F99A2Cu, 0x1C8114ABu, 0x49DE8317u, 0x54E83FE6u, 0x01B7A85Au,
    0x6CCF26DDu, 0x3990B161u, 0x56A25F3Fu, 0x03FDC883u, 0x6E854604u, 0x3BDAD1B8u,
    0x26EC6D49u, 0x73B3FAF5u, 0x1ECB7472u, 0x4B94E3CEu, 0x52369E8Du, 0x07690931u,
    0x6A1187B6u, 0x3F4E100Au, 0x2278ACFBu, 0x77273B47u, 0x1A5FB5C0u, 0x4F00227Cu,
    0x2032CC22u, 0x756D5B9Eu, 0x1815D519u, 0x4D4A42A5u, 0x507CFE54u, 0x052369E8u,
    0x685BE76Fu, 0x3D0470D3u, 0x5B1F1DE9u, 0x0E408A55u, 0x633804D2u, 0x3667936Eu,
    0x2B512F9Fu, 0x7E0EB823u, 0x137636A4u, 0x4629A118u, 0x291B4F46u, 0x7C44D8FAu,
    0x113C567Du, 0x4463C1C1u, 0x59557D30u, 0x0C0AEA8Cu, 0x6172640Bu, 0x342DF3B7u,
    0x2D8F8EF4u, 0x78D01948u, 0x15A897CFu, 0x40F70073u, 0x5DC1BC82u, 0x089E2B3Eu,
    0x65E6A5B9u, 0x30B93205u, 0x5F8BDC5Bu, 0x0AD44BE7u, 0x67ACC560u, 0x32F352DCu,
    0x2FC5EE2Du, 0x7A9A7991u, 0x17E2F716u, 0x42BD60AAu,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
