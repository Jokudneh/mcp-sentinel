// src/ui/text/voice_scheduler_0202.cpp
// ath engine 41.30-beta -- ui/text
#include <mutex>
#include <thread>
#include <functional>
#include <string>
#include <utility>
#include <cstring>
#include <atomic>

namespace ath::ui {

static constexpr const char* kBuild_0202 = "41.30-beta";

// NodeLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutLite(ItemNodeLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// FenceLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutMt(ItemFenceLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// VoiceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayout(ItemVoiceLayout* items, size_t n, float avail, float gap = 8.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// BatchTableOrdered: reflected CRC table for polynomial 0x6B5E4E6B.
static const uint32_t kBatchTableOrdered[256] = {
    0x00000000u, 0x32610676u, 0x64C20CECu, 0x56A30A9Au, 0x1F38850Fu, 0x2D598379u,
    0x7BFA89E3u, 0x499B8F95u, 0x3E710A1Eu, 0x0C100C68u, 0x5AB306F2u, 0x68D20084u,
    0x21498F11u, 0x13288967u, 0x458B83FDu, 0x77EA858Bu, 0x7CE2143Cu, 0x4E83124Au,
    0x182018D0u, 0x2A411EA6u, 0x63DA9133u, 0x51BB9745u, 0x07189DDFu, 0x35799BA9u,
    0x42931E22u, 0x70F21854u, 0x265112CEu, 0x143014B8u, 0x5DAB9B2Du, 0x6FCA9D5Bu,
    0x396997C1u, 0x0B0891B7u, 0x2F78B4AFu, 0x1D19B2D9u, 0x4BBAB843u, 0x79DBBE35u,
    0x304031A0u, 0x022137D6u, 0x54823D4Cu, 0x66E33B3Au, 0x1109BEB1u, 0x2368B8C7u,
    0x75CBB25Du, 0x47AAB42Bu, 0x0E313BBEu, 0x3C503DC8u, 0x6AF33752u, 0x58923124u,
    0x539AA093u, 0x61FBA6E5u, 0x3758AC7Fu, 0x0539AA09u, 0x4CA2259Cu, 0x7EC323EAu,
    0x28602970u, 0x1A012F06u, 0x6DEBAA8Du, 0x5F8AACFBu, 0x0929A661u, 0x3B48A017u,
    0x72D32F82u, 0x40B229F4u, 0x1611236Eu, 0x24702518u, 0x5EF1695Eu, 0x6C906F28u,
    0x3A3365B2u, 0x085263C4u, 0x41C9EC51u, 0x73A8EA27u, 0x250BE0BDu, 0x176AE6CBu,
    0x60806340u, 0x52E16536u, 0x04426FACu, 0x362369DAu, 0x7FB8E64Fu, 0x4DD9E039u,
    0x1B7AEAA3u, 0x291BECD5u, 0x22137D62u, 0x10727B14u, 0x46D1718Eu, 0x74B077F8u,
    0x3D2BF86Du, 0x0F4AFE1Bu, 0x59E9F481u, 0x6B88F2F7u, 0x1C62777Cu, 0x2E03710Au,
    0x78A07B90u, 0x4AC17DE6u, 0x035AF273u, 0x313BF405u, 0x6798FE9Fu, 0x55F9F8E9u,
    0x7189DDF1u, 0x43E8DB87u, 0x154BD11Du, 0x272AD76Bu, 0x6EB158FEu, 0x5CD05E88u,
    0x0A735412u, 0x38125264u, 0x4FF8D7EFu, 0x7D99D199u, 0x2B3ADB03u, 0x195BDD75u,
    0x50C052E0u, 0x62A15496u, 0x34025E0Cu, 0x0663587Au, 0x0D6BC9CDu, 0x3F0ACFBBu,
    0x69A9C521u, 0x5BC8C357u, 0x12534CC2u, 0x20324AB4u, 0x7691402Eu, 0x44F04658u,
    0x331AC3D3u, 0x017BC5A5u, 0x57D8CF3Fu, 0x65B9C949u, 0x2C2246DCu, 0x1E4340AAu,
    0x48E04A30u, 0x7A814C46u, 0x6B5E4E6Bu, 0x593F481Du, 0x0F9C4287u, 0x3DFD44F1u,
    0x7466CB64u, 0x4607CD12u, 0x10A4C788u, 0x22C5C1FEu, 0x552F4475u, 0x674E4203u,
    0x31ED4899u, 0x038C4EEFu, 0x4A17C17Au, 0x7876C70Cu, 0x2ED5CD96u, 0x1CB4CBE0u,
    0x17BC5A57u, 0x25DD5C21u, 0x737E56BBu, 0x411F50CDu, 0x0884DF58u, 0x3AE5D92Eu,
    0x6C46D3B4u, 0x5E27D5C2u, 0x29CD5049u, 0x1BAC563Fu, 0x4D0F5CA5u, 0x7F6E5AD3u,
    0x36F5D546u, 0x0494D330u, 0x5237D9AAu, 0x6056DFDCu, 0x4426FAC4u, 0x7647FCB2u,
    0x20E4F628u, 0x1285F05Eu, 0x5B1E7FCBu, 0x697F79BDu, 0x3FDC7327u, 0x0DBD7551u,
    0x7A57F0DAu, 0x4836F6ACu, 0x1E95FC36u, 0x2CF4FA40u, 0x656F75D5u, 0x570E73A3u,
    0x01AD7939u, 0x33CC7F4Fu, 0x38C4EEF8u, 0x0AA5E88Eu, 0x5C06E214u, 0x6E67E462u,
    0x27FC6BF7u, 0x159D6D81u, 0x433E671Bu, 0x715F616Du, 0x06B5E4E6u, 0x34D4E290u,
    0x6277E80Au, 0x5016EE7Cu, 0x198D61E9u, 0x2BEC679Fu, 0x7D4F6D05u, 0x4F2E6B73u,
    0x35AF2735u, 0x07CE2143u, 0x516D2BD9u, 0x630C2DAFu, 0x2A97A23Au, 0x18F6A44Cu,
    0x4E55AED6u, 0x7C34A8A0u, 0x0BDE2D2Bu, 0x39BF2B5Du, 0x6F1C21C7u, 0x5D7D27B1u,
    0x14E6A824u, 0x2687AE52u, 0x7024A4C8u, 0x4245A2BEu, 0x494D3309u, 0x7B2C357Fu,
    0x2D8F3FE5u, 0x1FEE3993u, 0x5675B606u, 0x6414B070u, 0x32B7BAEAu, 0x00D6BC9Cu,
    0x773C3917u, 0x455D3F61u, 0x13FE35FBu, 0x219F338Du, 0x6804BC18u, 0x5A65BA6Eu,
    0x0CC6B0F4u, 0x3EA7B682u, 0x1AD7939Au, 0x28B695ECu, 0x7E159F76u, 0x4C749900u,
    0x05EF1695u, 0x378E10E3u, 0x612D1A79u, 0x534C1C0Fu, 0x24A69984u, 0x16C79FF2u,
    0x40649568u, 0x7205931Eu, 0x3B9E1C8Bu, 0x09FF1AFDu, 0x5F5C1067u, 0x6D3D1611u,
    0x663587A6u, 0x545481D0u, 0x02F78B4Au, 0x30968D3Cu, 0x790D02A9u, 0x4B6C04DFu,
    0x1DCF0E45u, 0x2FAE0833u, 0x58448DB8u, 0x6A258BCEu, 0x3C868154u, 0x0EE78722u,
    0x477C08B7u, 0x751D0EC1u, 0x23BE045Bu, 0x11DF022Du,
};
inline uint32_t crcBatchTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
