// src/net/schema/cursor_list_031a.cpp
// ath engine 41.30-beta -- net/schema
#include <cstring>
#include <new>
#include <thread>
#include <mutex>
#include <functional>
#include <memory>
#include <cstdlib>
#include <condition_variable>
#include <algorithm>
#include "ath/ui/voice_store_01e4.h"

namespace ath::net {

static constexpr const char* kBuild_031a = "41.30-beta";

class EpochWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class IslandReaderFast {
public:
    IslandReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct TicketRecord {
    uint32_t stance{};
    uint16_t score{};
    uint32_t tick{};
    float posY{};
    float velX{};
    uint8_t seq{};
    uint64_t ammo{};
};
inline void write(EpochWriter& w, const TicketRecord& s) {
    w.writeVarint(0x5828);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(IslandReaderFast& r, TicketRecord& s) {
    if (r.readVarint() != 0x5828u) return false;
    s.stance = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.seq = static_cast<uint8_t>(r.readBits(8));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class ProbeWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class VoiceReader {
public:
    VoiceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct BoneStateSparse {
    float posX{};
    uint64_t team{};
    int32_t score{};
    uint8_t armor{};
    int32_t health{};
    float pitch{};
    float posZ{};
    uint8_t ammo{};
};
inline void write(ProbeWriter& w, const BoneStateSparse& s) {
    w.writeVarint(0x1FB2);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
}
inline bool read(VoiceReader& r, BoneStateSparse& s) {
    if (r.readVarint() != 0x1FB2u) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<int32_t>(r.readBits(8));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

enum class InputKind : uint16_t {
    Staged = 0,
    Evicted = 2,
    Idle = 4,
    Clean = 3,
    Streaming = 5,
    OneShot = 6,
    Ready = 24,
    Dirty = 7,
    Closed = 8,
    Authoritative = 36,
    Pending = 20,
    Open = 22,
    Muted = 48,
    Unique = 26,
    Occluded = 56,
    Faded = 30,
    Trigger = 16,
    Kinematic = 17,
    Interpolated = 18,
    Ducked = 76,
    Acked = 21
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Staged: return "Staged";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Idle: return "Idle";
        case InputKind::Clean: return "Clean";
        case InputKind::Streaming: return "Streaming";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Ready: return "Ready";
        case InputKind::Dirty: return "Dirty";
        case InputKind::Closed: return "Closed";
        case InputKind::Authoritative: return "Authoritative";
        case InputKind::Pending: return "Pending";
        case InputKind::Open: return "Open";
        case InputKind::Muted: return "Muted";
        case InputKind::Unique: return "Unique";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Faded: return "Faded";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Kinematic: return "Kinematic";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Ducked: return "Ducked";
        case InputKind::Acked: return "Acked";
    }
    return "?";
}

// ContactTableOrdered: reflected CRC table for polynomial 0x022602D9.
static const uint32_t kContactTableOrdered[256] = {
    0x00000000u, 0x021986ECu, 0x007F086Bu, 0x02668E87u, 0x00FE10D6u, 0x02E7963Au,
    0x008118BDu, 0x02989E51u, 0x01FC21ACu, 0x03E5A740u, 0x018329C7u, 0x039AAF2Bu,
    0x0102317Au, 0x031BB796u, 0x017D3911u, 0x0364BFFDu, 0x03F84358u, 0x01E1C5B4u,
    0x03874B33u, 0x019ECDDFu, 0x0306538Eu, 0x011FD562u, 0x03795BE5u, 0x0160DD09u,
    0x020462F4u, 0x001DE418u, 0x027B6A9Fu, 0x0062EC73u, 0x02FA7222u, 0x00E3F4CEu,
    0x02857A49u, 0x009CFCA5u, 0x03BC8303u, 0x01A505EFu, 0x03C38B68u, 0x01DA0D84u,
    0x034293D5u, 0x015B1539u, 0x033D9BBEu, 0x01241D52u, 0x0240A2AFu, 0x00592443u,
    0x023FAAC4u, 0x00262C28u, 0x02BEB279u, 0x00A73495u, 0x02C1BA12u, 0x00D83CFEu,
    0x0044C05Bu, 0x025D46B7u, 0x003BC830u, 0x02224EDCu, 0x00BAD08Du, 0x02A35661u,
    0x00C5D8E6u, 0x02DC5E0Au, 0x01B8E1F7u, 0x03A1671Bu, 0x01C7E99Cu, 0x03DE6F70u,
    0x0146F121u, 0x035F77CDu, 0x0139F94Au, 0x03207FA6u, 0x033503B5u, 0x012C8559u,
    0x034A0BDEu, 0x01538D32u, 0x03CB1363u, 0x01D2958Fu, 0x03B41B08u, 0x01AD9DE4u,
    0x02C92219u, 0x00D0A4F5u, 0x02B62A72u, 0x00AFAC9Eu, 0x023732CFu, 0x002EB423u,
    0x02483AA4u, 0x0051BC48u, 0x00CD40EDu, 0x02D4C601u, 0x00B24886u, 0x02ABCE6Au,
    0x0033503Bu, 0x022AD6D7u, 0x004C5850u, 0x0255DEBCu, 0x01316141u, 0x0328E7ADu,
    0x014E692Au, 0x0357EFC6u, 0x01CF7197u, 0x03D6F77Bu, 0x01B079FCu, 0x03A9FF10u,
    0x008980B6u, 0x0290065Au, 0x00F688DDu, 0x02EF0E31u, 0x00779060u, 0x026E168Cu,
    0x0008980Bu, 0x02111EE7u, 0x0175A11Au, 0x036C27F6u, 0x010AA971u, 0x03132F9Du,
    0x018BB1CCu, 0x03923720u, 0x01F4B9A7u, 0x03ED3F4Bu, 0x0371C3EEu, 0x01684502u,
    0x030ECB85u, 0x01174D69u, 0x038FD338u, 0x019655D4u, 0x03F0DB53u, 0x01E95DBFu,
    0x028DE242u, 0x009464AEu, 0x02F2EA29u, 0x00EB6CC5u, 0x0273F294u, 0x006A7478u,
    0x020CFAFFu, 0x00157C13u, 0x022602D9u, 0x003F8435u, 0x02590AB2u, 0x00408C5Eu,
    0x02D8120Fu, 0x00C194E3u, 0x02A71A64u, 0x00BE9C88u, 0x03DA2375u, 0x01C3A599u,
    0x03A52B1Eu, 0x01BCADF2u, 0x032433A3u, 0x013DB54Fu, 0x035B3BC8u, 0x0142BD24u,
    0x01DE4181u, 0x03C7C76Du, 0x01A149EAu, 0x03B8CF06u, 0x01205157u, 0x0339D7BBu,
    0x015F593Cu, 0x0346DFD0u, 0x0022602Du, 0x023BE6C1u, 0x005D6846u, 0x0244EEAAu,
    0x00DC70FBu, 0x02C5F617u, 0x00A37890u, 0x02BAFE7Cu, 0x019A81DAu, 0x03830736u,
    0x01E589B1u, 0x03FC0F5Du, 0x0164910Cu, 0x037D17E0u, 0x011B9967u, 0x03021F8Bu,
    0x0066A076u, 0x027F269Au, 0x0019A81Du, 0x02002EF1u, 0x0098B0A0u, 0x0281364Cu,
    0x00E7B8CBu, 0x02FE3E27u, 0x0262C282u, 0x007B446Eu, 0x021DCAE9u, 0x00044C05u,
    0x029CD254u, 0x008554B8u, 0x02E3DA3Fu, 0x00FA5CD3u, 0x039EE32Eu, 0x018765C2u,
    0x03E1EB45u, 0x01F86DA9u, 0x0360F3F8u, 0x01797514u, 0x031FFB93u, 0x01067D7Fu,
    0x0113016Cu, 0x030A8780u, 0x016C0907u, 0x03758FEBu, 0x01ED11BAu, 0x03F49756u,
    0x019219D1u, 0x038B9F3Du, 0x00EF20C0u, 0x02F6A62Cu, 0x009028ABu, 0x0289AE47u,
    0x00113016u, 0x0208B6FAu, 0x006E387Du, 0x0277BE91u, 0x02EB4234u, 0x00F2C4D8u,
    0x02944A5Fu, 0x008DCCB3u, 0x021552E2u, 0x000CD40Eu, 0x026A5A89u, 0x0073DC65u,
    0x03176398u, 0x010EE574u, 0x03686BF3u, 0x0171ED1Fu, 0x03E9734Eu, 0x01F0F5A2u,
    0x03967B25u, 0x018FFDC9u, 0x02AF826Fu, 0x00B60483u, 0x02D08A04u, 0x00C90CE8u,
    0x025192B9u, 0x00481455u, 0x022E9AD2u, 0x00371C3Eu, 0x0353A3C3u, 0x014A252Fu,
    0x032CABA8u, 0x01352D44u, 0x03ADB315u, 0x01B435F9u, 0x03D2BB7Eu, 0x01CB3D92u,
    0x0157C137u, 0x034E47DBu, 0x0128C95Cu, 0x03314FB0u, 0x01A9D1E1u, 0x03B0570Du,
    0x01D6D98Au, 0x03CF5F66u, 0x00ABE09Bu, 0x02B26677u, 0x00D4E8F0u, 0x02CD6E1Cu,
    0x0055F04Du, 0x024C76A1u, 0x002AF826u, 0x02337ECAu,
};
inline uint32_t crcContactTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ContactKindEx : uint16_t {
    Corrected = 0,
    Trigger = 1,
    Late = 4,
    Reliable = 3,
    Awake = 5,
    Ducked = 20,
    Resolved = 12,
    Ordered = 7,
    Faded = 8,
    Draining = 9,
    Dirty = 21,
    Sleeping = 44
};
inline const char* toString(ContactKindEx v) {
    switch (v) {
        case ContactKindEx::Corrected: return "Corrected";
        case ContactKindEx::Trigger: return "Trigger";
        case ContactKindEx::Late: return "Late";
        case ContactKindEx::Reliable: return "Reliable";
        case ContactKindEx::Awake: return "Awake";
        case ContactKindEx::Ducked: return "Ducked";
        case ContactKindEx::Resolved: return "Resolved";
        case ContactKindEx::Ordered: return "Ordered";
        case ContactKindEx::Faded: return "Faded";
        case ContactKindEx::Draining: return "Draining";
        case ContactKindEx::Dirty: return "Dirty";
        case ContactKindEx::Sleeping: return "Sleeping";
    }
    return "?";
}

class ChunkWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class SlotReaderSparse {
public:
    SlotReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct SocketMsg {
    uint8_t score{};
    float posY{};
    uint16_t weapon{};
    uint16_t flags{};
    uint16_t anim{};
};
inline void write(ChunkWriter& w, const SocketMsg& s) {
    w.writeVarint(0xA425);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
}
inline bool read(SlotReaderSparse& r, SocketMsg& s) {
    if (r.readVarint() != 0xA425u) return false;
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

class HandleWriterDense {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class TokenReaderPacked {
public:
    TokenReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct CellMsgShared {
    uint16_t lod{};
    float posZ{};
    int32_t ping{};
    float pitch{};
    float velX{};
    uint32_t anim{};
    uint64_t seq{};
    float yaw{};
};
inline void write(HandleWriterDense& w, const CellMsgShared& s) {
    w.writeVarint(0x47F6);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
}
inline bool read(TokenReaderPacked& r, CellMsgShared& s) {
    if (r.readVarint() != 0x47F6u) return false;
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.anim = static_cast<uint32_t>(r.readBits(16));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

} // namespace ath::net
