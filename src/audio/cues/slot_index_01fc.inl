// src/audio/cues/slot_index_01fc.inl
// ath engine 41.30-beta -- audio/cues
#include <cmath>
#include <utility>
#include <array>
#include <algorithm>
#include <atomic>

namespace ath::audio {

static constexpr const char* kBuild_01fc = "41.30-beta";

// ChunkTableLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ChunkTableLite {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkMixerPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ChunkMixerPacked {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellTable: reflected CRC table for polynomial 0x80740319.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0x0F05D823u, 0x1E0BB046u, 0x110E6865u, 0x3C17608Cu, 0x3312B8AFu,
    0x221CD0CAu, 0x2D1908E9u, 0x782EC118u, 0x772B193Bu, 0x6625715Eu, 0x6920A97Du,
    0x4439A194u, 0x4B3C79B7u, 0x5A3211D2u, 0x5537C9F1u, 0xF05D8230u, 0xFF585A13u,
    0xEE563276u, 0xE153EA55u, 0xCC4AE2BCu, 0xC34F3A9Fu, 0xD24152FAu, 0xDD448AD9u,
    0x88734328u, 0x87769B0Bu, 0x9678F36Eu, 0x997D2B4Du, 0xB46423A4u, 0xBB61FB87u,
    0xAA6F93E2u, 0xA56A4BC1u, 0xE0530253u, 0xEF56DA70u, 0xFE58B215u, 0xF15D6A36u,
    0xDC4462DFu, 0xD341BAFCu, 0xC24FD299u, 0xCD4A0ABAu, 0x987DC34Bu, 0x97781B68u,
    0x8676730Du, 0x8973AB2Eu, 0xA46AA3C7u, 0xAB6F7BE4u, 0xBA611381u, 0xB564CBA2u,
    0x100E8063u, 0x1F0B5840u, 0x0E053025u, 0x0100E806u, 0x2C19E0EFu, 0x231C38CCu,
    0x321250A9u, 0x3D17888Au, 0x6820417Bu, 0x67259958u, 0x762BF13Du, 0x792E291Eu,
    0x543721F7u, 0x5B32F9D4u, 0x4A3C91B1u, 0x45394992u, 0xC04E0295u, 0xCF4BDAB6u,
    0xDE45B2D3u, 0xD1406AF0u, 0xFC596219u, 0xF35CBA3Au, 0xE252D25Fu, 0xED570A7Cu,
    0xB860C38Du, 0xB7651BAEu, 0xA66B73CBu, 0xA96EABE8u, 0x8477A301u, 0x8B727B22u,
    0x9A7C1347u, 0x9579CB64u, 0x301380A5u, 0x3F165886u, 0x2E1830E3u, 0x211DE8C0u,
    0x0C04E029u, 0x0301380Au, 0x120F506Fu, 0x1D0A884Cu, 0x483D41BDu, 0x4738999Eu,
    0x5636F1FBu, 0x593329D8u, 0x742A2131u, 0x7B2FF912u, 0x6A219177u, 0x65244954u,
    0x201D00C6u, 0x2F18D8E5u, 0x3E16B080u, 0x311368A3u, 0x1C0A604Au, 0x130FB869u,
    0x0201D00Cu, 0x0D04082Fu, 0x5833C1DEu, 0x573619FDu, 0x46387198u, 0x493DA9BBu,
    0x6424A152u, 0x6B217971u, 0x7A2F1114u, 0x752AC937u, 0xD04082F6u, 0xDF455AD5u,
    0xCE4B32B0u, 0xC14EEA93u, 0xEC57E27Au, 0xE3523A59u, 0xF25C523Cu, 0xFD598A1Fu,
    0xA86E43EEu, 0xA76B9BCDu, 0xB665F3A8u, 0xB9602B8Bu, 0x94792362u, 0x9B7CFB41u,
    0x8A729324u, 0x85774B07u, 0x80740319u, 0x8F71DB3Au, 0x9E7FB35Fu, 0x917A6B7Cu,
    0xBC636395u, 0xB366BBB6u, 0xA268D3D3u, 0xAD6D0BF0u, 0xF85AC201u, 0xF75F1A22u,
    0xE6517247u, 0xE954AA64u, 0xC44DA28Du, 0xCB487AAEu, 0xDA4612CBu, 0xD543CAE8u,
    0x70298129u, 0x7F2C590Au, 0x6E22316Fu, 0x6127E94Cu, 0x4C3EE1A5u, 0x433B3986u,
    0x523551E3u, 0x5D3089C0u, 0x08074031u, 0x07029812u, 0x160CF077u, 0x19092854u,
    0x341020BDu, 0x3B15F89Eu, 0x2A1B90FBu, 0x251E48D8u, 0x6027014Au, 0x6F22D969u,
    0x7E2CB10Cu, 0x7129692Fu, 0x5C3061C6u, 0x5335B9E5u, 0x423BD180u, 0x4D3E09A3u,
    0x1809C052u, 0x170C1871u, 0x06027014u, 0x0907A837u, 0x241EA0DEu, 0x2B1B78FDu,
    0x3A151098u, 0x3510C8BBu, 0x907A837Au, 0x9F7F5B59u, 0x8E71333Cu, 0x8174EB1Fu,
    0xAC6DE3F6u, 0xA3683BD5u, 0xB26653B0u, 0xBD638B93u, 0xE8544262u, 0xE7519A41u,
    0xF65FF224u, 0xF95A2A07u, 0xD44322EEu, 0xDB46FACDu, 0xCA4892A8u, 0xC54D4A8Bu,
    0x403A018Cu, 0x4F3FD9AFu, 0x5E31B1CAu, 0x513469E9u, 0x7C2D6100u, 0x7328B923u,
    0x6226D146u, 0x6D230965u, 0x3814C094u, 0x371118B7u, 0x261F70D2u, 0x291AA8F1u,
    0x0403A018u, 0x0B06783Bu, 0x1A08105Eu, 0x150DC87Du, 0xB06783BCu, 0xBF625B9Fu,
    0xAE6C33FAu, 0xA169EBD9u, 0x8C70E330u, 0x83753B13u, 0x927B5376u, 0x9D7E8B55u,
    0xC84942A4u, 0xC74C9A87u, 0xD642F2E2u, 0xD9472AC1u, 0xF45E2228u, 0xFB5BFA0Bu,
    0xEA55926Eu, 0xE5504A4Du, 0xA06903DFu, 0xAF6CDBFCu, 0xBE62B399u, 0xB1676BBAu,
    0x9C7E6353u, 0x937BBB70u, 0x8275D315u, 0x8D700B36u, 0xD847C2C7u, 0xD7421AE4u,
    0xC64C7281u, 0xC949AAA2u, 0xE450A24Bu, 0xEB557A68u, 0xFA5B120Du, 0xF55ECA2Eu,
    0x503481EFu, 0x5F3159CCu, 0x4E3F31A9u, 0x413AE98Au, 0x6C23E163u, 0x63263940u,
    0x72285125u, 0x7D2D8906u, 0x281A40F7u, 0x271F98D4u, 0x3611F0B1u, 0x39142892u,
    0x140D207Bu, 0x1B08F858u, 0x0A06903Du, 0x0503481Eu,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
