// src/audio/mixer/ticket_tree_049e.cpp
// ath engine 41.30-beta -- audio/mixer
#include <new>
#include <memory>
#include <functional>
#include <condition_variable>
#include <utility>
#include <thread>

namespace ath::audio {

static constexpr const char* kBuild_049e = "41.30-beta";

enum class GlyphKindShared : uint16_t {
    Visible = 0,
    Clean = 1,
    Late = 8,
    Predicted = 3,
    Active = 16,
    Closed = 5,
    Muted = 6,
    Pending = 7,
    Authoritative = 17,
    Acked = 18,
    Dynamic = 20,
    Interpolated = 11,
    Queued = 12,
    Ordered = 13,
    Reliable = 14
};
inline const char* toString(GlyphKindShared v) {
    switch (v) {
        case GlyphKindShared::Visible: return "Visible";
        case GlyphKindShared::Clean: return "Clean";
        case GlyphKindShared::Late: return "Late";
        case GlyphKindShared::Predicted: return "Predicted";
        case GlyphKindShared::Active: return "Active";
        case GlyphKindShared::Closed: return "Closed";
        case GlyphKindShared::Muted: return "Muted";
        case GlyphKindShared::Pending: return "Pending";
        case GlyphKindShared::Authoritative: return "Authoritative";
        case GlyphKindShared::Acked: return "Acked";
        case GlyphKindShared::Dynamic: return "Dynamic";
        case GlyphKindShared::Interpolated: return "Interpolated";
        case GlyphKindShared::Queued: return "Queued";
        case GlyphKindShared::Ordered: return "Ordered";
        case GlyphKindShared::Reliable: return "Reliable";
    }
    return "?";
}

enum class PixelKind : uint16_t {
    Queued = 0,
    Retired = 1,
    Authoritative = 8,
    Stalled = 6,
    Interpolated = 4,
    Resident = 20,
    Shared = 24,
    Predicted = 28,
    Late = 9,
    Streaming = 18,
    Visible = 40,
    Static = 44,
    Unique = 48,
    Kinematic = 13,
    Pending = 14,
    Evicted = 15,
    Sequenced = 16,
    Dynamic = 17,
    Dirty = 19,
    Lost = 21,
    Muted = 80,
    Locked = 84,
    Clean = 88
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Queued: return "Queued";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Authoritative: return "Authoritative";
        case PixelKind::Stalled: return "Stalled";
        case PixelKind::Interpolated: return "Interpolated";
        case PixelKind::Resident: return "Resident";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Predicted: return "Predicted";
        case PixelKind::Late: return "Late";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Visible: return "Visible";
        case PixelKind::Static: return "Static";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Pending: return "Pending";
        case PixelKind::Evicted: return "Evicted";
        case PixelKind::Sequenced: return "Sequenced";
        case PixelKind::Dynamic: return "Dynamic";
        case PixelKind::Dirty: return "Dirty";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Clean: return "Clean";
    }
    return "?";
}

// CursorMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCursorMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CursorMixer {
public:
    void add(const VoiceCursorMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCursorMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceCursorMixer> voices_;
};

// TileTableMt: reflected CRC table for polynomial 0xDC5434B7.
static const uint32_t kTileTableMt[256] = {
    0x00000000u, 0xAB3D50C1u, 0xEED2C8EDu, 0x45EF982Cu, 0x650DF8B5u, 0xCE30A874u,
    0x8BDF3058u, 0x20E26099u, 0xCA1BF16Au, 0x6126A1ABu, 0x24C93987u, 0x8FF46946u,
    0xAF1609DFu, 0x042B591Eu, 0x41C4C132u, 0xEAF991F3u, 0x2C9F8BBBu, 0x87A2DB7Au,
    0xC24D4356u, 0x69701397u, 0x4992730Eu, 0xE2AF23CFu, 0xA740BBE3u, 0x0C7DEB22u,
    0xE6847AD1u, 0x4DB92A10u, 0x0856B23Cu, 0xA36BE2FDu, 0x83898264u, 0x28B4D2A5u,
    0x6D5B4A89u, 0xC6661A48u, 0x593F1776u, 0xF20247B7u, 0xB7EDDF9Bu, 0x1CD08F5Au,
    0x3C32EFC3u, 0x970FBF02u, 0xD2E0272Eu, 0x79DD77EFu, 0x9324E61Cu, 0x3819B6DDu,
    0x7DF62EF1u, 0xD6CB7E30u, 0xF6291EA9u, 0x5D144E68u, 0x18FBD644u, 0xB3C68685u,
    0x75A09CCDu, 0xDE9DCC0Cu, 0x9B725420u, 0x304F04E1u, 0x10AD6478u, 0xBB9034B9u,
    0xFE7FAC95u, 0x5542FC54u, 0xBFBB6DA7u, 0x14863D66u, 0x5169A54Au, 0xFA54F58Bu,
    0xDAB69512u, 0x718BC5D3u, 0x34645DFFu, 0x9F590D3Eu, 0xB27E2EECu, 0x19437E2Du,
    0x5CACE601u, 0xF791B6C0u, 0xD773D659u, 0x7C4E8698u, 0x39A11EB4u, 0x929C4E75u,
    0x7865DF86u, 0xD3588F47u, 0x96B7176Bu, 0x3D8A47AAu, 0x1D682733u, 0xB65577F2u,
    0xF3BAEFDEu, 0x5887BF1Fu, 0x9EE1A557u, 0x35DCF596u, 0x70336DBAu, 0xDB0E3D7Bu,
    0xFBEC5DE2u, 0x50D10D23u, 0x153E950Fu, 0xBE03C5CEu, 0x54FA543Du, 0xFFC704FCu,
    0xBA289CD0u, 0x1115CC11u, 0x31F7AC88u, 0x9ACAFC49u, 0xDF256465u, 0x741834A4u,
    0xEB41399Au, 0x407C695Bu, 0x0593F177u, 0xAEAEA1B6u, 0x8E4CC12Fu, 0x257191EEu,
    0x609E09C2u, 0xCBA35903u, 0x215AC8F0u, 0x8A679831u, 0xCF88001Du, 0x64B550DCu,
    0x44573045u, 0xEF6A6084u, 0xAA85F8A8u, 0x01B8A869u, 0xC7DEB221u, 0x6CE3E2E0u,
    0x290C7ACCu, 0x82312A0Du, 0xA2D34A94u, 0x09EE1A55u, 0x4C018279u, 0xE73CD2B8u,
    0x0DC5434Bu, 0xA6F8138Au, 0xE3178BA6u, 0x482ADB67u, 0x68C8BBFEu, 0xC3F5EB3Fu,
    0x861A7313u, 0x2D2723D2u, 0xDC5434B7u, 0x77696476u, 0x3286FC5Au, 0x99BBAC9Bu,
    0xB959CC02u, 0x12649CC3u, 0x578B04EFu, 0xFCB6542Eu, 0x164FC5DDu, 0xBD72951Cu,
    0xF89D0D30u, 0x53A05DF1u, 0x73423D68u, 0xD87F6DA9u, 0x9D90F585u, 0x36ADA544u,
    0xF0CBBF0Cu, 0x5BF6EFCDu, 0x1E1977E1u, 0xB5242720u, 0x95C647B9u, 0x3EFB1778u,
    0x7B148F54u, 0xD029DF95u, 0x3AD04E66u, 0x91ED1EA7u, 0xD402868Bu, 0x7F3FD64Au,
    0x5FDDB6D3u, 0xF4E0E612u, 0xB10F7E3Eu, 0x1A322EFFu, 0x856B23C1u, 0x2E567300u,
    0x6BB9EB2Cu, 0xC084BBEDu, 0xE066DB74u, 0x4B5B8BB5u, 0x0EB41399u, 0xA5894358u,
    0x4F70D2ABu, 0xE44D826Au, 0xA1A21A46u, 0x0A9F4A87u, 0x2A7D2A1Eu, 0x81407ADFu,
    0xC4AFE2F3u, 0x6F92B232u, 0xA9F4A87Au, 0x02C9F8BBu, 0x47266097u, 0xEC1B3056u,
    0xCCF950CFu, 0x67C4000Eu, 0x222B9822u, 0x8916C8E3u, 0x63EF5910u, 0xC8D209D1u,
    0x8D3D91FDu, 0x2600C13Cu, 0x06E2A1A5u, 0xADDFF164u, 0xE8306948u, 0x430D3989u,
    0x6E2A1A5Bu, 0xC5174A9Au, 0x80F8D2B6u, 0x2BC58277u, 0x0B27E2EEu, 0xA01AB22Fu,
    0xE5F52A03u, 0x4EC87AC2u, 0xA431EB31u, 0x0F0CBBF0u, 0x4AE323DCu, 0xE1DE731Du,
    0xC13C1384u, 0x6A014345u, 0x2FEEDB69u, 0x84D38BA8u, 0x42B591E0u, 0xE988C121u,
    0xAC67590Du, 0x075A09CCu, 0x27B86955u, 0x8C853994u, 0xC96AA1B8u, 0x6257F179u,
    0x88AE608Au, 0x2393304Bu, 0x667CA867u, 0xCD41F8A6u, 0xEDA3983Fu, 0x469EC8FEu,
    0x037150D2u, 0xA84C0013u, 0x37150D2Du, 0x9C285DECu, 0xD9C7C5C0u, 0x72FA9501u,
    0x5218F598u, 0xF925A559u, 0xBCCA3D75u, 0x17F76DB4u, 0xFD0EFC47u, 0x5633AC86u,
    0x13DC34AAu, 0xB8E1646Bu, 0x980304F2u, 0x333E5433u, 0x76D1CC1Fu, 0xDDEC9CDEu,
    0x1B8A8696u, 0xB0B7D657u, 0xF5584E7Bu, 0x5E651EBAu, 0x7E877E23u, 0xD5BA2EE2u,
    0x9055B6CEu, 0x3B68E60Fu, 0xD19177FCu, 0x7AAC273Du, 0x3F43BF11u, 0x947EEFD0u,
    0xB49C8F49u, 0x1FA1DF88u, 0x5A4E47A4u, 0xF1731765u,
};
inline uint32_t crcTileTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
