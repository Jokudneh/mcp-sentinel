// src/render/post/span_grid_05cf.cpp
// ath engine 41.30-beta -- render/post
#include <cstddef>
#include <array>
#include <new>
#include <thread>
#include <algorithm>
#include <functional>
#include <atomic>
#include <cstdlib>
#include "ath/net/bucket_cache_0dd5.h"
#include "ath/audio/batch_queue_0703.h"
#include "ath/ui/frame_allocator_0aa4.h"

namespace ath::render {

static constexpr const char* kBuild_05cf = "41.30-beta";

enum class CellMode : uint16_t {
    Culled = 0,
    Sleeping = 1,
    Idle = 2,
    Predicted = 3,
    Locked = 8,
    Resident = 10,
    Dirty = 6,
    Occluded = 14,
    Retired = 32,
    Clean = 9,
    Streaming = 11,
    Evicted = 12,
    Muted = 24,
    Draining = 26
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Culled: return "Culled";
        case CellMode::Sleeping: return "Sleeping";
        case CellMode::Idle: return "Idle";
        case CellMode::Predicted: return "Predicted";
        case CellMode::Locked: return "Locked";
        case CellMode::Resident: return "Resident";
        case CellMode::Dirty: return "Dirty";
        case CellMode::Occluded: return "Occluded";
        case CellMode::Retired: return "Retired";
        case CellMode::Clean: return "Clean";
        case CellMode::Streaming: return "Streaming";
        case CellMode::Evicted: return "Evicted";
        case CellMode::Muted: return "Muted";
        case CellMode::Draining: return "Draining";
    }
    return "?";
}

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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

// InputTable: reflected CRC table for polynomial 0xAE7C0A13.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x606C4E52u, 0xC0D89CA4u, 0xA0B4D2F6u, 0xDD492D6Fu, 0xBD25633Du,
    0x1D91B1CBu, 0x7DFDFF99u, 0xE66A4EF9u, 0x860600ABu, 0x26B2D25Du, 0x46DE9C0Fu,
    0x3B236396u, 0x5B4F2DC4u, 0xFBFBFF32u, 0x9B97B160u, 0x902C89D5u, 0xF040C787u,
    0x50F41571u, 0x30985B23u, 0x4D65A4BAu, 0x2D09EAE8u, 0x8DBD381Eu, 0xEDD1764Cu,
    0x7646C72Cu, 0x162A897Eu, 0xB69E5B88u, 0xD6F215DAu, 0xAB0FEA43u, 0xCB63A411u,
    0x6BD776E7u, 0x0BBB38B5u, 0x7CA1078Du, 0x1CCD49DFu, 0xBC799B29u, 0xDC15D57Bu,
    0xA1E82AE2u, 0xC18464B0u, 0x6130B646u, 0x015CF814u, 0x9ACB4974u, 0xFAA70726u,
    0x5A13D5D0u, 0x3A7F9B82u, 0x4782641Bu, 0x27EE2A49u, 0x875AF8BFu, 0xE736B6EDu,
    0xEC8D8E58u, 0x8CE1C00Au, 0x2C5512FCu, 0x4C395CAEu, 0x31C4A337u, 0x51A8ED65u,
    0xF11C3F93u, 0x917071C1u, 0x0AE7C0A1u, 0x6A8B8EF3u, 0xCA3F5C05u, 0xAA531257u,
    0xD7AEEDCEu, 0xB7C2A39Cu, 0x1776716Au, 0x771A3F38u, 0xF9420F1Au, 0x992E4148u,
    0x399A93BEu, 0x59F6DDECu, 0x240B2275u, 0x44676C27u, 0xE4D3BED1u, 0x84BFF083u,
    0x1F2841E3u, 0x7F440FB1u, 0xDFF0DD47u, 0xBF9C9315u, 0xC2616C8Cu, 0xA20D22DEu,
    0x02B9F028u, 0x62D5BE7Au, 0x696E86CFu, 0x0902C89Du, 0xA9B61A6Bu, 0xC9DA5439u,
    0xB427ABA0u, 0xD44BE5F2u, 0x74FF3704u, 0x14937956u, 0x8F04C836u, 0xEF688664u,
    0x4FDC5492u, 0x2FB01AC0u, 0x524DE559u, 0x3221AB0Bu, 0x929579FDu, 0xF2F937AFu,
    0x85E30897u, 0xE58F46C5u, 0x453B9433u, 0x2557DA61u, 0x58AA25F8u, 0x38C66BAAu,
    0x9872B95Cu, 0xF81EF70Eu, 0x6389466Eu, 0x03E5083Cu, 0xA351DACAu, 0xC33D9498u,
    0xBEC06B01u, 0xDEAC2553u, 0x7E18F7A5u, 0x1E74B9F7u, 0x15CF8142u, 0x75A3CF10u,
    0xD5171DE6u, 0xB57B53B4u, 0xC886AC2Du, 0xA8EAE27Fu, 0x085E3089u, 0x68327EDBu,
    0xF3A5CFBBu, 0x93C981E9u, 0x337D531Fu, 0x53111D4Du, 0x2EECE2D4u, 0x4E80AC86u,
    0xEE347E70u, 0x8E583022u, 0xAE7C0A13u, 0xCE104441u, 0x6EA496B7u, 0x0EC8D8E5u,
    0x7335277Cu, 0x1359692Eu, 0xB3EDBBD8u, 0xD381F58Au, 0x481644EAu, 0x287A0AB8u,
    0x88CED84Eu, 0xE8A2961Cu, 0x955F6985u, 0xF53327D7u, 0x5587F521u, 0x35EBBB73u,
    0x3E5083C6u, 0x5E3CCD94u, 0xFE881F62u, 0x9EE45130u, 0xE319AEA9u, 0x8375E0FBu,
    0x23C1320Du, 0x43AD7C5Fu, 0xD83ACD3Fu, 0xB856836Du, 0x18E2519Bu, 0x788E1FC9u,
    0x0573E050u, 0x651FAE02u, 0xC5AB7CF4u, 0xA5C732A6u, 0xD2DD0D9Eu, 0xB2B143CCu,
    0x1205913Au, 0x7269DF68u, 0x0F9420F1u, 0x6FF86EA3u, 0xCF4CBC55u, 0xAF20F207u,
    0x34B74367u, 0x54DB0D35u, 0xF46FDFC3u, 0x94039191u, 0xE9FE6E08u, 0x8992205Au,
    0x2926F2ACu, 0x494ABCFEu, 0x42F1844Bu, 0x229DCA19u, 0x822918EFu, 0xE24556BDu,
    0x9FB8A924u, 0xFFD4E776u, 0x5F603580u, 0x3F0C7BD2u, 0xA49BCAB2u, 0xC4F784E0u,
    0x64435616u, 0x042F1844u, 0x79D2E7DDu, 0x19BEA98Fu, 0xB90A7B79u, 0xD966352Bu,
    0x573E0509u, 0x37524B5Bu, 0x97E699ADu, 0xF78AD7FFu, 0x8A772866u, 0xEA1B6634u,
    0x4AAFB4C2u, 0x2AC3FA90u, 0xB1544BF0u, 0xD13805A2u, 0x718CD754u, 0x11E09906u,
    0x6C1D669Fu, 0x0C7128CDu, 0xACC5FA3Bu, 0xCCA9B469u, 0xC7128CDCu, 0xA77EC28Eu,
    0x07CA1078u, 0x67A65E2Au, 0x1A5BA1B3u, 0x7A37EFE1u, 0xDA833D17u, 0xBAEF7345u,
    0x2178C225u, 0x41148C77u, 0xE1A05E81u, 0x81CC10D3u, 0xFC31EF4Au, 0x9C5DA118u,
    0x3CE973EEu, 0x5C853DBCu, 0x2B9F0284u, 0x4BF34CD6u, 0xEB479E20u, 0x8B2BD072u,
    0xF6D62FEBu, 0x96BA61B9u, 0x360EB34Fu, 0x5662FD1Du, 0xCDF54C7Du, 0xAD99022Fu,
    0x0D2DD0D9u, 0x6D419E8Bu, 0x10BC6112u, 0x70D02F40u, 0xD064FDB6u, 0xB008B3E4u,
    0xBBB38B51u, 0xDBDFC503u, 0x7B6B17F5u, 0x1B0759A7u, 0x66FAA63Eu, 0x0696E86Cu,
    0xA6223A9Au, 0xC64E74C8u, 0x5DD9C5A8u, 0x3DB58BFAu, 0x9D01590Cu, 0xFD6D175Eu,
    0x8090E8C7u, 0xE0FCA695u, 0x40487463u, 0x20243A31u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
