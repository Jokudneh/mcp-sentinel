// include/ath/audio/voice_codec_0386.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <new>
#include <array>
#include <cstddef>
#include <algorithm>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <cstdlib>

namespace ath::audio {

static constexpr const char* kBuild_0386 = "41.30-beta";

// FrameMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceFrameMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class FrameMixerSparse {
public:
    void add(const VoiceFrameMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceFrameMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceFrameMixerSparse> voices_;
};

// EntryTable: reflected CRC table for polynomial 0x010AF3B9.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x009BBF53u, 0x01377EA6u, 0x01ACC1F5u, 0x007B1A3Fu, 0x00E0A56Cu,
    0x014C6499u, 0x01D7DBCAu, 0x00F6347Eu, 0x006D8B2Du, 0x01C14AD8u, 0x015AF58Bu,
    0x008D2E41u, 0x00169112u, 0x01BA50E7u, 0x0121EFB4u, 0x01EC68FCu, 0x0177D7AFu,
    0x00DB165Au, 0x0040A909u, 0x019772C3u, 0x010CCD90u, 0x00A00C65u, 0x003BB336u,
    0x011A5C82u, 0x0181E3D1u, 0x002D2224u, 0x00B69D77u, 0x016146BDu, 0x01FAF9EEu,
    0x0056381Bu, 0x00CD8748u, 0x01CD368Bu, 0x015689D8u, 0x00FA482Du, 0x0061F77Eu,
    0x01B62CB4u, 0x012D93E7u, 0x00815212u, 0x001AED41u, 0x013B02F5u, 0x01A0BDA6u,
    0x000C7C53u, 0x0097C300u, 0x014018CAu, 0x01DBA799u, 0x0077666Cu, 0x00ECD93Fu,
    0x00215E77u, 0x00BAE124u, 0x011620D1u, 0x018D9F82u, 0x005A4448u, 0x00C1FB1Bu,
    0x016D3AEEu, 0x01F685BDu, 0x00D76A09u, 0x004CD55Au, 0x01E014AFu, 0x017BABFCu,
    0x00AC7036u, 0x0037CF65u, 0x019B0E90u, 0x0100B1C3u, 0x018F8A65u, 0x01143536u,
    0x00B8F4C3u, 0x00234B90u, 0x01F4905Au, 0x016F2F09u, 0x00C3EEFCu, 0x005851AFu,
    0x0179BE1Bu, 0x01E20148u, 0x004EC0BDu, 0x00D57FEEu, 0x0102A424u, 0x01991B77u,
    0x0035DA82u, 0x00AE65D1u, 0x0063E299u, 0x00F85DCAu, 0x01549C3Fu, 0x01CF236Cu,
    0x0018F8A6u, 0x008347F5u, 0x012F8600u, 0x01B43953u, 0x0095D6E7u, 0x000E69B4u,
    0x01A2A841u, 0x01391712u, 0x00EECCD8u, 0x0075738Bu, 0x01D9B27Eu, 0x01420D2Du,
    0x0042BCEEu, 0x00D903BDu, 0x0175C248u, 0x01EE7D1Bu, 0x0039A6D1u, 0x00A21982u,
    0x010ED877u, 0x01956724u, 0x00B48890u, 0x002F37C3u, 0x0183F636u, 0x01184965u,
    0x00CF92AFu, 0x00542DFCu, 0x01F8EC09u, 0x0163535Au, 0x01AED412u, 0x01356B41u,
    0x0099AAB4u, 0x000215E7u, 0x01D5CE2Du, 0x014E717Eu, 0x00E2B08Bu, 0x00790FD8u,
    0x0158E06Cu, 0x01C35F3Fu, 0x006F9ECAu, 0x00F42199u, 0x0123FA53u, 0x01B84500u,
    0x001484F5u, 0x008F3BA6u, 0x010AF3B9u, 0x01914CEAu, 0x003D8D1Fu, 0x00A6324Cu,
    0x0171E986u, 0x01EA56D5u, 0x00469720u, 0x00DD2873u, 0x01FCC7C7u, 0x01677894u,
    0x00CBB961u, 0x00500632u, 0x0187DDF8u, 0x011C62ABu, 0x00B0A35Eu, 0x002B1C0Du,
    0x00E69B45u, 0x007D2416u, 0x01D1E5E3u, 0x014A5AB0u, 0x009D817Au, 0x00063E29u,
    0x01AAFFDCu, 0x0131408Fu, 0x0010AF3Bu, 0x008B1068u, 0x0127D19Du, 0x01BC6ECEu,
    0x006BB504u, 0x00F00A57u, 0x015CCBA2u, 0x01C774F1u, 0x00C7C532u, 0x005C7A61u,
    0x01F0BB94u, 0x016B04C7u, 0x00BCDF0Du, 0x0027605Eu, 0x018BA1ABu, 0x01101EF8u,
    0x0031F14Cu, 0x00AA4E1Fu, 0x01068FEAu, 0x019D30B9u, 0x004AEB73u, 0x00D15420u,
    0x017D95D5u, 0x01E62A86u, 0x012BADCEu, 0x01B0129Du, 0x001CD368u, 0x00876C3Bu,
    0x0150B7F1u, 0x01CB08A2u, 0x0067C957u, 0x00FC7604u, 0x01DD99B0u, 0x014626E3u,
    0x00EAE716u, 0x00715845u, 0x01A6838Fu, 0x013D3CDCu, 0x0091FD29u, 0x000A427Au,
    0x008579DCu, 0x001EC68Fu, 0x01B2077Au, 0x0129B829u, 0x00FE63E3u, 0x0065DCB0u,
    0x01C91D45u, 0x0152A216u, 0x00734DA2u, 0x00E8F2F1u, 0x01443304u, 0x01DF8C57u,
    0x0008579Du, 0x0093E8CEu, 0x013F293Bu, 0x01A49668u, 0x01691120u, 0x01F2AE73u,
    0x005E6F86u, 0x00C5D0D5u, 0x01120B1Fu, 0x0189B44Cu, 0x002575B9u, 0x00BECAEAu,
    0x019F255Eu, 0x01049A0Du, 0x00A85BF8u, 0x0033E4ABu, 0x01E43F61u, 0x017F8032u,
    0x00D341C7u, 0x0048FE94u, 0x01484F57u, 0x01D3F004u, 0x007F31F1u, 0x00E48EA2u,
    0x01335568u, 0x01A8EA3Bu, 0x00042BCEu, 0x009F949Du, 0x01BE7B29u, 0x0125C47Au,
    0x0089058Fu, 0x0012BADCu, 0x01C56116u, 0x015EDE45u, 0x00F21FB0u, 0x0069A0E3u,
    0x00A427ABu, 0x003F98F8u, 0x0193590Du, 0x0108E65Eu, 0x00DF3D94u, 0x004482C7u,
    0x01E84332u, 0x0173FC61u, 0x005213D5u, 0x00C9AC86u, 0x01656D73u, 0x01FED220u,
    0x002909EAu, 0x00B2B6B9u, 0x011E774Cu, 0x0185C81Fu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
