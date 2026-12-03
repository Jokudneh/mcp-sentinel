// src/net/schema/token_window_01fe.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstdlib>
#include <thread>
#include <atomic>
#include <string>
#include <vector>
#include "ath/render/anchor_ring_0cea.h"

namespace ath::net {

static constexpr const char* kBuild_01fe = "41.30-beta";

enum class ProbeModeSparse : uint16_t {
    Sleeping = 0,
    Unreliable = 2,
    Sensor = 4,
    Ready = 3,
    Muted = 16,
    Acked = 10,
    Locked = 6,
    Draining = 14,
    Ordered = 32,
    Sequenced = 36,
    Corrected = 40,
    Open = 22,
    Interpolated = 48,
    Predicted = 26,
    Reliable = 28,
    Ducked = 60,
    Dynamic = 17,
    Stalled = 68,
    Clean = 18,
    Pending = 19,
    Awake = 20,
    Static = 42,
    Duplicate = 23,
    Resolved = 24,
    Trigger = 25,
    Culled = 27,
    None = 104,
    Unique = 54,
    Looping = 112,
    Idle = 58,
    Shared = 120,
    Staged = 31,
    Evicted = 64,
    Faded = 33
};
inline const char* toString(ProbeModeSparse v) {
    switch (v) {
        case ProbeModeSparse::Sleeping: return "Sleeping";
        case ProbeModeSparse::Unreliable: return "Unreliable";
        case ProbeModeSparse::Sensor: return "Sensor";
        case ProbeModeSparse::Ready: return "Ready";
        case ProbeModeSparse::Muted: return "Muted";
        case ProbeModeSparse::Acked: return "Acked";
        case ProbeModeSparse::Locked: return "Locked";
        case ProbeModeSparse::Draining: return "Draining";
        case ProbeModeSparse::Ordered: return "Ordered";
        case ProbeModeSparse::Sequenced: return "Sequenced";
        case ProbeModeSparse::Corrected: return "Corrected";
        case ProbeModeSparse::Open: return "Open";
        case ProbeModeSparse::Interpolated: return "Interpolated";
        case ProbeModeSparse::Predicted: return "Predicted";
        case ProbeModeSparse::Reliable: return "Reliable";
        case ProbeModeSparse::Ducked: return "Ducked";
        case ProbeModeSparse::Dynamic: return "Dynamic";
        case ProbeModeSparse::Stalled: return "Stalled";
        case ProbeModeSparse::Clean: return "Clean";
        case ProbeModeSparse::Pending: return "Pending";
        case ProbeModeSparse::Awake: return "Awake";
        case ProbeModeSparse::Static: return "Static";
        case ProbeModeSparse::Duplicate: return "Duplicate";
        case ProbeModeSparse::Resolved: return "Resolved";
        case ProbeModeSparse::Trigger: return "Trigger";
        case ProbeModeSparse::Culled: return "Culled";
        case ProbeModeSparse::None: return "None";
        case ProbeModeSparse::Unique: return "Unique";
        case ProbeModeSparse::Looping: return "Looping";
        case ProbeModeSparse::Idle: return "Idle";
        case ProbeModeSparse::Shared: return "Shared";
        case ProbeModeSparse::Staged: return "Staged";
        case ProbeModeSparse::Evicted: return "Evicted";
        case ProbeModeSparse::Faded: return "Faded";
    }
    return "?";
}

enum class SocketKind : uint16_t {
    Static = 0,
    Clean = 2,
    Interpolated = 8,
    Evicted = 6,
    Muted = 4,
    Reliable = 10,
    Sleeping = 7,
    Looping = 9,
    Occluded = 16,
    Open = 18,
    Ordered = 40,
    Faded = 11,
    Queued = 24,
    Lost = 13,
    Active = 56,
    Resolved = 15,
    Dirty = 32,
    Resident = 17,
    Pending = 19,
    Culled = 20,
    Awake = 80,
    Duplicate = 84,
    Staged = 88,
    Kinematic = 23,
    Unique = 96,
    Ducked = 25,
    Sensor = 26,
    Authoritative = 27,
    Locked = 57,
    Closed = 116,
    Shared = 120,
    Dynamic = 62,
    Predicted = 128,
    Draining = 66,
    OneShot = 68,
    Trigger = 35,
    Retired = 72,
    Ready = 37,
    Sequenced = 76
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Static: return "Static";
        case SocketKind::Clean: return "Clean";
        case SocketKind::Interpolated: return "Interpolated";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Muted: return "Muted";
        case SocketKind::Reliable: return "Reliable";
        case SocketKind::Sleeping: return "Sleeping";
        case SocketKind::Looping: return "Looping";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Open: return "Open";
        case SocketKind::Ordered: return "Ordered";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Queued: return "Queued";
        case SocketKind::Lost: return "Lost";
        case SocketKind::Active: return "Active";
        case SocketKind::Resolved: return "Resolved";
        case SocketKind::Dirty: return "Dirty";
        case SocketKind::Resident: return "Resident";
        case SocketKind::Pending: return "Pending";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Awake: return "Awake";
        case SocketKind::Duplicate: return "Duplicate";
        case SocketKind::Staged: return "Staged";
        case SocketKind::Kinematic: return "Kinematic";
        case SocketKind::Unique: return "Unique";
        case SocketKind::Ducked: return "Ducked";
        case SocketKind::Sensor: return "Sensor";
        case SocketKind::Authoritative: return "Authoritative";
        case SocketKind::Locked: return "Locked";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Shared: return "Shared";
        case SocketKind::Dynamic: return "Dynamic";
        case SocketKind::Predicted: return "Predicted";
        case SocketKind::Draining: return "Draining";
        case SocketKind::OneShot: return "OneShot";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Retired: return "Retired";
        case SocketKind::Ready: return "Ready";
        case SocketKind::Sequenced: return "Sequenced";
    }
    return "?";
}

// LayerTableFast: reflected CRC table for polynomial 0x425D4399.
static const uint32_t kLayerTableFast[256] = {
    0x00000000u, 0x07BAF1ACu, 0x0F75E358u, 0x08CF12F4u, 0x1EEBC6B0u, 0x1951371Cu,
    0x119E25E8u, 0x1624D444u, 0x3DD78D60u, 0x3A6D7CCCu, 0x32A26E38u, 0x35189F94u,
    0x233C4BD0u, 0x2486BA7Cu, 0x2C49A888u, 0x2BF35924u, 0x7BAF1AC0u, 0x7C15EB6Cu,
    0x74DAF998u, 0x73600834u, 0x6544DC70u, 0x62FE2DDCu, 0x6A313F28u, 0x6D8BCE84u,
    0x467897A0u, 0x41C2660Cu, 0x490D74F8u, 0x4EB78554u, 0x58935110u, 0x5F29A0BCu,
    0x57E6B248u, 0x505C43E4u, 0x73E4B2B3u, 0x745E431Fu, 0x7C9151EBu, 0x7B2BA047u,
    0x6D0F7403u, 0x6AB585AFu, 0x627A975Bu, 0x65C066F7u, 0x4E333FD3u, 0x4989CE7Fu,
    0x4146DC8Bu, 0x46FC2D27u, 0x50D8F963u, 0x576208CFu, 0x5FAD1A3Bu, 0x5817EB97u,
    0x084BA873u, 0x0FF159DFu, 0x073E4B2Bu, 0x0084BA87u, 0x16A06EC3u, 0x111A9F6Fu,
    0x19D58D9Bu, 0x1E6F7C37u, 0x359C2513u, 0x3226D4BFu, 0x3AE9C64Bu, 0x3D5337E7u,
    0x2B77E3A3u, 0x2CCD120Fu, 0x240200FBu, 0x23B8F157u, 0x6373E255u, 0x64C913F9u,
    0x6C06010Du, 0x6BBCF0A1u, 0x7D9824E5u, 0x7A22D549u, 0x72EDC7BDu, 0x75573611u,
    0x5EA46F35u, 0x591E9E99u, 0x51D18C6Du, 0x566B7DC1u, 0x404FA985u, 0x47F55829u,
    0x4F3A4ADDu, 0x4880BB71u, 0x18DCF895u, 0x1F660939u, 0x17A91BCDu, 0x1013EA61u,
    0x06373E25u, 0x018DCF89u, 0x0942DD7Du, 0x0EF82CD1u, 0x250B75F5u, 0x22B18459u,
    0x2A7E96ADu, 0x2DC46701u, 0x3BE0B345u, 0x3C5A42E9u, 0x3495501Du, 0x332FA1B1u,
    0x109750E6u, 0x172DA14Au, 0x1FE2B3BEu, 0x18584212u, 0x0E7C9656u, 0x09C667FAu,
    0x0109750Eu, 0x06B384A2u, 0x2D40DD86u, 0x2AFA2C2Au, 0x22353EDEu, 0x258FCF72u,
    0x33AB1B36u, 0x3411EA9Au, 0x3CDEF86Eu, 0x3B6409C2u, 0x6B384A26u, 0x6C82BB8Au,
    0x644DA97Eu, 0x63F758D2u, 0x75D38C96u, 0x72697D3Au, 0x7AA66FCEu, 0x7D1C9E62u,
    0x56EFC746u, 0x515536EAu, 0x599A241Eu, 0x5E20D5B2u, 0x480401F6u, 0x4FBEF05Au,
    0x4771E2AEu, 0x40CB1302u, 0x425D4399u, 0x45E7B235u, 0x4D28A0C1u, 0x4A92516Du,
    0x5CB68529u, 0x5B0C7485u, 0x53C36671u, 0x547997DDu, 0x7F8ACEF9u, 0x78303F55u,
    0x70FF2DA1u, 0x7745DC0Du, 0x61610849u, 0x66DBF9E5u, 0x6E14EB11u, 0x69AE1ABDu,
    0x39F25959u, 0x3E48A8F5u, 0x3687BA01u, 0x313D4BADu, 0x27199FE9u, 0x20A36E45u,
    0x286C7CB1u, 0x2FD68D1Du, 0x0425D439u, 0x039F2595u, 0x0B503761u, 0x0CEAC6CDu,
    0x1ACE1289u, 0x1D74E325u, 0x15BBF1D1u, 0x1201007Du, 0x31B9F12Au, 0x36030086u,
    0x3ECC1272u, 0x3976E3DEu, 0x2F52379Au, 0x28E8C636u, 0x2027D4C2u, 0x279D256Eu,
    0x0C6E7C4Au, 0x0BD48DE6u, 0x031B9F12u, 0x04A16EBEu, 0x1285BAFAu, 0x153F4B56u,
    0x1DF059A2u, 0x1A4AA80Eu, 0x4A16EBEAu, 0x4DAC1A46u, 0x456308B2u, 0x42D9F91Eu,
    0x54FD2D5Au, 0x5347DCF6u, 0x5B88CE02u, 0x5C323FAEu, 0x77C1668Au, 0x707B9726u,
    0x78B485D2u, 0x7F0E747Eu, 0x692AA03Au, 0x6E905196u, 0x665F4362u, 0x61E5B2CEu,
    0x212EA1CCu, 0x26945060u, 0x2E5B4294u, 0x29E1B338u, 0x3FC5677Cu, 0x387F96D0u,
    0x30B08424u, 0x370A7588u, 0x1CF92CACu, 0x1B43DD00u, 0x138CCFF4u, 0x14363E58u,
    0x0212EA1Cu, 0x05A81BB0u, 0x0D670944u, 0x0ADDF8E8u, 0x5A81BB0Cu, 0x5D3B4AA0u,
    0x55F45854u, 0x524EA9F8u, 0x446A7DBCu, 0x43D08C10u, 0x4B1F9EE4u, 0x4CA56F48u,
    0x6756366Cu, 0x60ECC7C0u, 0x6823D534u, 0x6F992498u, 0x79BDF0DCu, 0x7E070170u,
    0x76C81384u, 0x7172E228u, 0x52CA137Fu, 0x5570E2D3u, 0x5DBFF027u, 0x5A05018Bu,
    0x4C21D5CFu, 0x4B9B2463u, 0x43543697u, 0x44EEC73Bu, 0x6F1D9E1Fu, 0x68A76FB3u,
    0x60687D47u, 0x67D28CEBu, 0x71F658AFu, 0x764CA903u, 0x7E83BBF7u, 0x79394A5Bu,
    0x296509BFu, 0x2EDFF813u, 0x2610EAE7u, 0x21AA1B4Bu, 0x378ECF0Fu, 0x30343EA3u,
    0x38FB2C57u, 0x3F41DDFBu, 0x14B284DFu, 0x13087573u, 0x1BC76787u, 0x1C7D962Bu,
    0x0A59426Fu, 0x0DE3B3C3u, 0x052CA137u, 0x0296509Bu,
};
inline uint32_t crcLayerTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class TicketWriter {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
    float posY{};
    float pitch{};
    uint32_t armor{};
    uint32_t lod{};
    uint16_t seq{};
    uint64_t flags{};
    uint32_t stance{};
    int32_t score{};
};
inline void write(TicketWriter& w, const SocketMsg& s) {
    w.writeVarint(0xFD86);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(SlotReader& r, SocketMsg& s) {
    if (r.readVarint() != 0xFD86u) return false;
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// PixelTable: reflected CRC table for polynomial 0x09BBAC73.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x0A4C11CFu, 0x07EF7B79u, 0x0DA36AB6u, 0x0FDEF6F2u, 0x0592E73Du,
    0x08318D8Bu, 0x027D9C44u, 0x0CCAB503u, 0x0686A4CCu, 0x0B25CE7Au, 0x0169DFB5u,
    0x031443F1u, 0x0958523Eu, 0x04FB3888u, 0x0EB72947u, 0x0AE232E1u, 0x00AE232Eu,
    0x0D0D4998u, 0x07415857u, 0x053CC413u, 0x0F70D5DCu, 0x02D3BF6Au, 0x089FAEA5u,
    0x062887E2u, 0x0C64962Du, 0x01C7FC9Bu, 0x0B8BED54u, 0x09F67110u, 0x03BA60DFu,
    0x0E190A69u, 0x04551BA6u, 0x06B33D25u, 0x0CFF2CEAu, 0x015C465Cu, 0x0B105793u,
    0x096DCBD7u, 0x0321DA18u, 0x0E82B0AEu, 0x04CEA161u, 0x0A798826u, 0x003599E9u,
    0x0D96F35Fu, 0x07DAE290u, 0x05A77ED4u, 0x0FEB6F1Bu, 0x024805ADu, 0x08041462u,
    0x0C510FC4u, 0x061D1E0Bu, 0x0BBE74BDu, 0x01F26572u, 0x038FF936u, 0x09C3E8F9u,
    0x0460824Fu, 0x0E2C9380u, 0x009BBAC7u, 0x0AD7AB08u, 0x0774C1BEu, 0x0D38D071u,
    0x0F454C35u, 0x05095DFAu, 0x08AA374Cu, 0x02E62683u, 0x0D667A4Au, 0x072A6B85u,
    0x0A890133u, 0x00C510FCu, 0x02B88CB8u, 0x08F49D77u, 0x0557F7C1u, 0x0F1BE60Eu,
    0x01ACCF49u, 0x0BE0DE86u, 0x0643B430u, 0x0C0FA5FFu, 0x0E7239BBu, 0x043E2874u,
    0x099D42C2u, 0x03D1530Du, 0x078448ABu, 0x0DC85964u, 0x006B33D2u, 0x0A27221Du,
    0x085ABE59u, 0x0216AF96u, 0x0FB5C520u, 0x05F9D4EFu, 0x0B4EFDA8u, 0x0102EC67u,
    0x0CA186D1u, 0x06ED971Eu, 0x04900B5Au, 0x0EDC1A95u, 0x037F7023u, 0x093361ECu,
    0x0BD5476Fu, 0x019956A0u, 0x0C3A3C16u, 0x06762DD9u, 0x040BB19Du, 0x0E47A052u,
    0x03E4CAE4u, 0x09A8DB2Bu, 0x071FF26Cu, 0x0D53E3A3u, 0x00F08915u, 0x0ABC98DAu,
    0x08C1049Eu, 0x028D1551u, 0x0F2E7FE7u, 0x05626E28u, 0x0137758Eu, 0x0B7B6441u,
    0x06D80EF7u, 0x0C941F38u, 0x0EE9837Cu, 0x04A592B3u, 0x0906F805u, 0x034AE9CAu,
    0x0DFDC08Du, 0x07B1D142u, 0x0A12BBF4u, 0x005EAA3Bu, 0x0223367Fu, 0x086F27B0u,
    0x05CC4D06u, 0x0F805CC9u, 0x09BBAC73u, 0x03F7BDBCu, 0x0E54D70Au, 0x0418C6C5u,
    0x06655A81u, 0x0C294B4Eu, 0x018A21F8u, 0x0BC63037u, 0x05711970u, 0x0F3D08BFu,
    0x029E6209u, 0x08D273C6u, 0x0AAFEF82u, 0x00E3FE4Du, 0x0D4094FBu, 0x070C8534u,
    0x03599E92u, 0x09158F5Du, 0x04B6E5EBu, 0x0EFAF424u, 0x0C876860u, 0x06CB79AFu,
    0x0B681319u, 0x012402D6u, 0x0F932B91u, 0x05DF3A5Eu, 0x087C50E8u, 0x02304127u,
    0x004DDD63u, 0x0A01CCACu, 0x07A2A61Au, 0x0DEEB7D5u, 0x0F089156u, 0x05448099u,
    0x08E7EA2Fu, 0x02ABFBE0u, 0x00D667A4u, 0x0A9A766Bu, 0x07391CDDu, 0x0D750D12u,
    0x03C22455u, 0x098E359Au, 0x042D5F2Cu, 0x0E614EE3u, 0x0C1CD2A7u, 0x0650C368u,
    0x0BF3A9DEu, 0x01BFB811u, 0x05EAA3B7u, 0x0FA6B278u, 0x0205D8CEu, 0x0849C901u,
    0x0A345545u, 0x0078448Au, 0x0DDB2E3Cu, 0x07973FF3u, 0x092016B4u, 0x036C077Bu,
    0x0ECF6DCDu, 0x04837C02u, 0x06FEE046u, 0x0CB2F189u, 0x01119B3Fu, 0x0B5D8AF0u,
    0x04DDD639u, 0x0E91C7F6u, 0x0332AD40u, 0x097EBC8Fu, 0x0B0320CBu, 0x014F3104u,
    0x0CEC5BB2u, 0x06A04A7Du, 0x0817633Au, 0x025B72F5u, 0x0FF81843u, 0x05B4098Cu,
    0x07C995C8u, 0x0D858407u, 0x0026EEB1u, 0x0A6AFF7Eu, 0x0E3FE4D8u, 0x0473F517u,
    0x09D09FA1u, 0x039C8E6Eu, 0x01E1122Au, 0x0BAD03E5u, 0x060E6953u, 0x0C42789Cu,
    0x02F551DBu, 0x08B94014u, 0x051A2AA2u, 0x0F563B6Du, 0x0D2BA729u, 0x0767B6E6u,
    0x0AC4DC50u, 0x0088CD9Fu, 0x026EEB1Cu, 0x0822FAD3u, 0x05819065u, 0x0FCD81AAu,
    0x0DB01DEEu, 0x07FC0C21u, 0x0A5F6697u, 0x00137758u, 0x0EA45E1Fu, 0x04E84FD0u,
    0x094B2566u, 0x030734A9u, 0x017AA8EDu, 0x0B36B922u, 0x0695D394u, 0x0CD9C25Bu,
    0x088CD9FDu, 0x02C0C832u, 0x0F63A284u, 0x052FB34Bu, 0x07522F0Fu, 0x0D1E3EC0u,
    0x00BD5476u, 0x0AF145B9u, 0x04466CFEu, 0x0E0A7D31u, 0x03A91787u, 0x09E50648u,
    0x0B989A0Cu, 0x01D48BC3u, 0x0C77E175u, 0x063BF0BAu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceTable: reflected CRC table for polynomial 0xA14DCA21.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x91EE1FA2u, 0x6147AB07u, 0xF0A9B4A5u, 0xC28F560Eu, 0x536149ACu,
    0xA3C8FD09u, 0x3226E2ABu, 0xC785385Fu, 0x566B27FDu, 0xA6C29358u, 0x372C8CFAu,
    0x050A6E51u, 0x94E471F3u, 0x644DC556u, 0xF5A3DAF4u, 0xCD91E4FDu, 0x5C7FFB5Fu,
    0xACD64FFAu, 0x3D385058u, 0x0F1EB2F3u, 0x9EF0AD51u, 0x6E5919F4u, 0xFFB70656u,
    0x0A14DCA2u, 0x9BFAC300u, 0x6B5377A5u, 0xFABD6807u, 0xC89B8AACu, 0x5975950Eu,
    0xA9DC21ABu, 0x38323E09u, 0xD9B85DB9u, 0x4856421Bu, 0xB8FFF6BEu, 0x2911E91Cu,
    0x1B370BB7u, 0x8AD91415u, 0x7A70A0B0u, 0xEB9EBF12u, 0x1E3D65E6u, 0x8FD37A44u,
    0x7F7ACEE1u, 0xEE94D143u, 0xDCB233E8u, 0x4D5C2C4Au, 0xBDF598EFu, 0x2C1B874Du,
    0x1429B944u, 0x85C7A6E6u, 0x756E1243u, 0xE4800DE1u, 0xD6A6EF4Au, 0x4748F0E8u,
    0xB7E1444Du, 0x260F5BEFu, 0xD3AC811Bu, 0x42429EB9u, 0xB2EB2A1Cu, 0x230535BEu,
    0x1123D715u, 0x80CDC8B7u, 0x70647C12u, 0xE18A63B0u, 0xF1EB2F31u, 0x60053093u,
    0x90AC8436u, 0x01429B94u, 0x3364793Fu, 0xA28A669Du, 0x5223D238u, 0xC3CDCD9Au,
    0x366E176Eu, 0xA78008CCu, 0x5729BC69u, 0xC6C7A3CBu, 0xF4E14160u, 0x650F5EC2u,
    0x95A6EA67u, 0x0448F5C5u, 0x3C7ACBCCu, 0xAD94D46Eu, 0x5D3D60CBu, 0xCCD37F69u,
    0xFEF59DC2u, 0x6F1B8260u, 0x9FB236C5u, 0x0E5C2967u, 0xFBFFF393u, 0x6A11EC31u,
    0x9AB85894u, 0x0B564736u, 0x3970A59Du, 0xA89EBA3Fu, 0x58370E9Au, 0xC9D91138u,
    0x28537288u, 0xB9BD6D2Au, 0x4914D98Fu, 0xD8FAC62Du, 0xEADC2486u, 0x7B323B24u,
    0x8B9B8F81u, 0x1A759023u, 0xEFD64AD7u, 0x7E385575u, 0x8E91E1D0u, 0x1F7FFE72u,
    0x2D591CD9u, 0xBCB7037Bu, 0x4C1EB7DEu, 0xDDF0A87Cu, 0xE5C29675u, 0x742C89D7u,
    0x84853D72u, 0x156B22D0u, 0x274DC07Bu, 0xB6A3DFD9u, 0x460A6B7Cu, 0xD7E474DEu,
    0x2247AE2Au, 0xB3A9B188u, 0x4300052Du, 0xD2EE1A8Fu, 0xE0C8F824u, 0x7126E786u,
    0x818F5323u, 0x10614C81u, 0xA14DCA21u, 0x30A3D583u, 0xC00A6126u, 0x51E47E84u,
    0x63C29C2Fu, 0xF22C838Du, 0x02853728u, 0x936B288Au, 0x66C8F27Eu, 0xF726EDDCu,
    0x078F5979u, 0x966146DBu, 0xA447A470u, 0x35A9BBD2u, 0xC5000F77u, 0x54EE10D5u,
    0x6CDC2EDCu, 0xFD32317Eu, 0x0D9B85DBu, 0x9C759A79u, 0xAE5378D2u, 0x3FBD6770u,
    0xCF14D3D5u, 0x5EFACC77u, 0xAB591683u, 0x3AB70921u, 0xCA1EBD84u, 0x5BF0A226u,
    0x69D6408Du, 0xF8385F2Fu, 0x0891EB8Au, 0x997FF428u, 0x78F59798u, 0xE91B883Au,
    0x19B23C9Fu, 0x885C233Du, 0xBA7AC196u, 0x2B94DE34u, 0xDB3D6A91u, 0x4AD37533u,
    0xBF70AFC7u, 0x2E9EB065u, 0xDE3704C0u, 0x4FD91B62u, 0x7DFFF9C9u, 0xEC11E66Bu,
    0x1CB852CEu, 0x8D564D6Cu, 0xB5647365u, 0x248A6CC7u, 0xD423D862u, 0x45CDC7C0u,
    0x77EB256Bu, 0xE6053AC9u, 0x16AC8E6Cu, 0x874291CEu, 0x72E14B3Au, 0xE30F5498u,
    0x13A6E03Du, 0x8248FF9Fu, 0xB06E1D34u, 0x21800296u, 0xD129B633u, 0x40C7A991u,
    0x50A6E510u, 0xC148FAB2u, 0x31E14E17u, 0xA00F51B5u, 0x9229B31Eu, 0x03C7ACBCu,
    0xF36E1819u, 0x628007BBu, 0x9723DD4Fu, 0x06CDC2EDu, 0xF6647648u, 0x678A69EAu,
    0x55AC8B41u, 0xC44294E3u, 0x34EB2046u, 0xA5053FE4u, 0x9D3701EDu, 0x0CD91E4Fu,
    0xFC70AAEAu, 0x6D9EB548u, 0x5FB857E3u, 0xCE564841u, 0x3EFFFCE4u, 0xAF11E346u,
    0x5AB239B2u, 0xCB5C2610u, 0x3BF592B5u, 0xAA1B8D17u, 0x983D6FBCu, 0x09D3701Eu,
    0xF97AC4BBu, 0x6894DB19u, 0x891EB8A9u, 0x18F0A70Bu, 0xE85913AEu, 0x79B70C0Cu,
    0x4B91EEA7u, 0xDA7FF105u, 0x2AD645A0u, 0xBB385A02u, 0x4E9B80F6u, 0xDF759F54u,
    0x2FDC2BF1u, 0xBE323453u, 0x8C14D6F8u, 0x1DFAC95Au, 0xED537DFFu, 0x7CBD625Du,
    0x448F5C54u, 0xD56143F6u, 0x25C8F753u, 0xB426E8F1u, 0x86000A5Au, 0x17EE15F8u,
    0xE747A15Du, 0x76A9BEFFu, 0x830A640Bu, 0x12E47BA9u, 0xE24DCF0Cu, 0x73A3D0AEu,
    0x41853205u, 0xD06B2DA7u, 0x20C29902u, 0xB12C86A0u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTokenMixEx(const void* data, size_t n, uint32_t seed = 0xFE23FD2Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x19F46869u; k = (k << 16) | (k >> 16); k *= 0xC9C4D1A7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF0F58FB2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x19F46869u; t = (t << 16) | (t >> 16); t *= 0xC9C4D1A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorTable: reflected CRC table for polynomial 0x917BE793.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x74BCD0F7u, 0xE979A1EEu, 0x9DC57119u, 0xF0048CFBu, 0x84B85C0Cu,
    0x197D2D15u, 0x6DC1FDE2u, 0xC2FED6D1u, 0xB6420626u, 0x2B87773Fu, 0x5F3BA7C8u,
    0x32FA5A2Au, 0x46468ADDu, 0xDB83FBC4u, 0xAF3F2B33u, 0xA70A6285u, 0xD3B6B272u,
    0x4E73C36Bu, 0x3ACF139Cu, 0x570EEE7Eu, 0x23B23E89u, 0xBE774F90u, 0xCACB9F67u,
    0x65F4B454u, 0x114864A3u, 0x8C8D15BAu, 0xF831C54Du, 0x95F038AFu, 0xE14CE858u,
    0x7C899941u, 0x083549B6u, 0x6CE30A2Du, 0x185FDADAu, 0x859AABC3u, 0xF1267B34u,
    0x9CE786D6u, 0xE85B5621u, 0x759E2738u, 0x0122F7CFu, 0xAE1DDCFCu, 0xDAA10C0Bu,
    0x47647D12u, 0x33D8ADE5u, 0x5E195007u, 0x2AA580F0u, 0xB760F1E9u, 0xC3DC211Eu,
    0xCBE968A8u, 0xBF55B85Fu, 0x2290C946u, 0x562C19B1u, 0x3BEDE453u, 0x4F5134A4u,
    0xD29445BDu, 0xA628954Au, 0x0917BE79u, 0x7DAB6E8Eu, 0xE06E1F97u, 0x94D2CF60u,
    0xF9133282u, 0x8DAFE275u, 0x106A936Cu, 0x64D6439Bu, 0xD9C6145Au, 0xAD7AC4ADu,
    0x30BFB5B4u, 0x44036543u, 0x29C298A1u, 0x5D7E4856u, 0xC0BB394Fu, 0xB407E9B8u,
    0x1B38C28Bu, 0x6F84127Cu, 0xF2416365u, 0x86FDB392u, 0xEB3C4E70u, 0x9F809E87u,
    0x0245EF9Eu, 0x76F93F69u, 0x7ECC76DFu, 0x0A70A628u, 0x97B5D731u, 0xE30907C6u,
    0x8EC8FA24u, 0xFA742AD3u, 0x67B15BCAu, 0x130D8B3Du, 0xBC32A00Eu, 0xC88E70F9u,
    0x554B01E0u, 0x21F7D117u, 0x4C362CF5u, 0x388AFC02u, 0xA54F8D1Bu, 0xD1F35DECu,
    0xB5251E77u, 0xC199CE80u, 0x5C5CBF99u, 0x28E06F6Eu, 0x4521928Cu, 0x319D427Bu,
    0xAC583362u, 0xD8E4E395u, 0x77DBC8A6u, 0x03671851u, 0x9EA26948u, 0xEA1EB9BFu,
    0x87DF445Du, 0xF36394AAu, 0x6EA6E5B3u, 0x1A1A3544u, 0x122F7CF2u, 0x6693AC05u,
    0xFB56DD1Cu, 0x8FEA0DEBu, 0xE22BF009u, 0x969720FEu, 0x0B5251E7u, 0x7FEE8110u,
    0xD0D1AA23u, 0xA46D7AD4u, 0x39A80BCDu, 0x4D14DB3Au, 0x20D526D8u, 0x5469F62Fu,
    0xC9AC8736u, 0xBD1057C1u, 0x917BE793u, 0xE5C73764u, 0x7802467Du, 0x0CBE968Au,
    0x617F6B68u, 0x15C3BB9Fu, 0x8806CA86u, 0xFCBA1A71u, 0x53853142u, 0x2739E1B5u,
    0xBAFC90ACu, 0xCE40405Bu, 0xA381BDB9u, 0xD73D6D4Eu, 0x4AF81C57u, 0x3E44CCA0u,
    0x36718516u, 0x42CD55E1u, 0xDF0824F8u, 0xABB4F40Fu, 0xC67509EDu, 0xB2C9D91Au,
    0x2F0CA803u, 0x5BB078F4u, 0xF48F53C7u, 0x80338330u, 0x1DF6F229u, 0x694A22DEu,
    0x048BDF3Cu, 0x70370FCBu, 0xEDF27ED2u, 0x994EAE25u, 0xFD98EDBEu, 0x89243D49u,
    0x14E14C50u, 0x605D9CA7u, 0x0D9C6145u, 0x7920B1B2u, 0xE4E5C0ABu, 0x9059105Cu,
    0x3F663B6Fu, 0x4BDAEB98u, 0xD61F9A81u, 0xA2A34A76u, 0xCF62B794u, 0xBBDE6763u,
    0x261B167Au, 0x52A7C68Du, 0x5A928F3Bu, 0x2E2E5FCCu, 0xB3EB2ED5u, 0xC757FE22u,
    0xAA9603C0u, 0xDE2AD337u, 0x43EFA22Eu, 0x375372D9u, 0x986C59EAu, 0xECD0891Du,
    0x7115F804u, 0x05A928F3u, 0x6868D511u, 0x1CD405E6u, 0x811174FFu, 0xF5ADA408u,
    0x48BDF3C9u, 0x3C01233Eu, 0xA1C45227u, 0xD57882D0u, 0xB8B97F32u, 0xCC05AFC5u,
    0x51C0DEDCu, 0x257C0E2Bu, 0x8A432518u, 0xFEFFF5EFu, 0x633A84F6u, 0x17865401u,
    0x7A47A9E3u, 0x0EFB7914u, 0x933E080Du, 0xE782D8FAu, 0xEFB7914Cu, 0x9B0B41BBu,
    0x06CE30A2u, 0x7272E055u, 0x1FB31DB7u, 0x6B0FCD40u, 0xF6CABC59u, 0x82766CAEu,
    0x2D49479Du, 0x59F5976Au, 0xC430E673u, 0xB08C3684u, 0xDD4DCB66u, 0xA9F11B91u,
    0x34346A88u, 0x4088BA7Fu, 0x245EF9E4u, 0x50E22913u, 0xCD27580Au, 0xB99B88FDu,
    0xD45A751Fu, 0xA0E6A5E8u, 0x3D23D4F1u, 0x499F0406u, 0xE6A02F35u, 0x921CFFC2u,
    0x0FD98EDBu, 0x7B655E2Cu, 0x16A4A3CEu, 0x62187339u, 0xFFDD0220u, 0x8B61D2D7u,
    0x83549B61u, 0xF7E84B96u, 0x6A2D3A8Fu, 0x1E91EA78u, 0x7350179Au, 0x07ECC76Du,
    0x9A29B674u, 0xEE956683u, 0x41AA4DB0u, 0x35169D47u, 0xA8D3EC5Eu, 0xDC6F3CA9u,
    0xB1AEC14Bu, 0xC51211BCu, 0x58D760A5u, 0x2C6BB052u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xD4E65037u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC765B989u; k = (k << 16) | (k >> 16); k *= 0x582EABF3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF8659E87u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC765B989u; t = (t << 16) | (t >> 16); t *= 0x582EABF3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// RegionVecLite: 3-component vector helpers.
struct RegionVecLite { float x, y, z; };
inline RegionVecLite operator+(RegionVecLite a, RegionVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLite operator-(RegionVecLite a, RegionVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLite operator*(RegionVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLite a, RegionVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLite cross(RegionVecLite a, RegionVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLite a) { return std::sqrt(dot(a, a)); }
inline RegionVecLite normalize(RegionVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecLite{0, 0, 0}; }
inline RegionVecLite lerp(RegionVecLite a, RegionVecLite b, float t) { return a + (b - a) * t; }

// IslandTable: reflected CRC table for polynomial 0x9E689EE3.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x196EE974u, 0x32DDD2E8u, 0x2BB33B9Cu, 0x65BBA5D0u, 0x7CD54CA4u,
    0x57667738u, 0x4E089E4Cu, 0xCB774BA0u, 0xD219A2D4u, 0xF9AA9948u, 0xE0C4703Cu,
    0xAECCEE70u, 0xB7A20704u, 0x9C113C98u, 0x857FD5ECu, 0xAA3FAA87u, 0xB35143F3u,
    0x98E2786Fu, 0x818C911Bu, 0xCF840F57u, 0xD6EAE623u, 0xFD59DDBFu, 0xE43734CBu,
    0x6148E127u, 0x78260853u, 0x539533CFu, 0x4AFBDABBu, 0x04F344F7u, 0x1D9DAD83u,
    0x362E961Fu, 0x2F407F6Bu, 0x68AE68C9u, 0x71C081BDu, 0x5A73BA21u, 0x431D5355u,
    0x0D15CD19u, 0x147B246Du, 0x3FC81FF1u, 0x26A6F685u, 0xA3D92369u, 0xBAB7CA1Du,
    0x9104F181u, 0x886A18F5u, 0xC66286B9u, 0xDF0C6FCDu, 0xF4BF5451u, 0xEDD1BD25u,
    0xC291C24Eu, 0xDBFF2B3Au, 0xF04C10A6u, 0xE922F9D2u, 0xA72A679Eu, 0xBE448EEAu,
    0x95F7B576u, 0x8C995C02u, 0x09E689EEu, 0x1088609Au, 0x3B3B5B06u, 0x2255B272u,
    0x6C5D2C3Eu, 0x7533C54Au, 0x5E80FED6u, 0x47EE17A2u, 0xD15CD192u, 0xC83238E6u,
    0xE381037Au, 0xFAEFEA0Eu, 0xB4E77442u, 0xAD899D36u, 0x863AA6AAu, 0x9F544FDEu,
    0x1A2B9A32u, 0x03457346u, 0x28F648DAu, 0x3198A1AEu, 0x7F903FE2u, 0x66FED696u,
    0x4D4DED0Au, 0x5423047Eu, 0x7B637B15u, 0x620D9261u, 0x49BEA9FDu, 0x50D04089u,
    0x1ED8DEC5u, 0x07B637B1u, 0x2C050C2Du, 0x356BE559u, 0xB01430B5u, 0xA97AD9C1u,
    0x82C9E25Du, 0x9BA70B29u, 0xD5AF9565u, 0xCCC17C11u, 0xE772478Du, 0xFE1CAEF9u,
    0xB9F2B95Bu, 0xA09C502Fu, 0x8B2F6BB3u, 0x924182C7u, 0xDC491C8Bu, 0xC527F5FFu,
    0xEE94CE63u, 0xF7FA2717u, 0x7285F2FBu, 0x6BEB1B8Fu, 0x40582013u, 0x5936C967u,
    0x173E572Bu, 0x0E50BE5Fu, 0x25E385C3u, 0x3C8D6CB7u, 0x13CD13DCu, 0x0AA3FAA8u,
    0x2110C134u, 0x387E2840u, 0x7676B60Cu, 0x6F185F78u, 0x44AB64E4u, 0x5DC58D90u,
    0xD8BA587Cu, 0xC1D4B108u, 0xEA678A94u, 0xF30963E0u, 0xBD01FDACu, 0xA46F14D8u,
    0x8FDC2F44u, 0x96B2C630u, 0x9E689EE3u, 0x87067797u, 0xACB54C0Bu, 0xB5DBA57Fu,
    0xFBD33B33u, 0xE2BDD247u, 0xC90EE9DBu, 0xD06000AFu, 0x551FD543u, 0x4C713C37u,
    0x67C207ABu, 0x7EACEEDFu, 0x30A47093u, 0x29CA99E7u, 0x0279A27Bu, 0x1B174B0Fu,
    0x34573464u, 0x2D39DD10u, 0x068AE68Cu, 0x1FE40FF8u, 0x51EC91B4u, 0x488278C0u,
    0x6331435Cu, 0x7A5FAA28u, 0xFF207FC4u, 0xE64E96B0u, 0xCDFDAD2Cu, 0xD4934458u,
    0x9A9BDA14u, 0x83F53360u, 0xA84608FCu, 0xB128E188u, 0xF6C6F62Au, 0xEFA81F5Eu,
    0xC41B24C2u, 0xDD75CDB6u, 0x937D53FAu, 0x8A13BA8Eu, 0xA1A08112u, 0xB8CE6866u,
    0x3DB1BD8Au, 0x24DF54FEu, 0x0F6C6F62u, 0x16028616u, 0x580A185Au, 0x4164F12Eu,
    0x6AD7CAB2u, 0x73B923C6u, 0x5CF95CADu, 0x4597B5D9u, 0x6E248E45u, 0x774A6731u,
    0x3942F97Du, 0x202C1009u, 0x0B9F2B95u, 0x12F1C2E1u, 0x978E170Du, 0x8EE0FE79u,
    0xA553C5E5u, 0xBC3D2C91u, 0xF235B2DDu, 0xEB5B5BA9u, 0xC0E86035u, 0xD9868941u,
    0x4F344F71u, 0x565AA605u, 0x7DE99D99u, 0x648774EDu, 0x2A8FEAA1u, 0x33E103D5u,
    0x18523849u, 0x013CD13Du, 0x844304D1u, 0x9D2DEDA5u, 0xB69ED639u, 0xAFF03F4Du,
    0xE1F8A101u, 0xF8964875u, 0xD32573E9u, 0xCA4B9A9Du, 0xE50BE5F6u, 0xFC650C82u,
    0xD7D6371Eu, 0xCEB8DE6Au, 0x80B04026u, 0x99DEA952u, 0xB26D92CEu, 0xAB037BBAu,
    0x2E7CAE56u, 0x37124722u, 0x1CA17CBEu, 0x05CF95CAu, 0x4BC70B86u, 0x52A9E2F2u,
    0x791AD96Eu, 0x6074301Au, 0x279A27B8u, 0x3EF4CECCu, 0x1547F550u, 0x0C291C24u,
    0x42218268u, 0x5B4F6B1Cu, 0x70FC5080u, 0x6992B9F4u, 0xECED6C18u, 0xF583856Cu,
    0xDE30BEF0u, 0xC75E5784u, 0x8956C9C8u, 0x903820BCu, 0xBB8B1B20u, 0xA2E5F254u,
    0x8DA58D3Fu, 0x94CB644Bu, 0xBF785FD7u, 0xA616B6A3u, 0xE81E28EFu, 0xF170C19Bu,
    0xDAC3FA07u, 0xC3AD1373u, 0x46D2C69Fu, 0x5FBC2FEBu, 0x740F1477u, 0x6D61FD03u,
    0x2369634Fu, 0x3A078A3Bu, 0x11B4B1A7u, 0x08DA58D3u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BoneKindLocal : uint16_t {
    Shared = 0,
    Lost = 1,
    Kinematic = 2,
    Pending = 12,
    Static = 4,
    Visible = 5,
    Dirty = 13,
    Staged = 28,
    Closed = 32,
    Unique = 36,
    Resident = 40,
    Late = 11
};
inline const char* toString(BoneKindLocal v) {
    switch (v) {
        case BoneKindLocal::Shared: return "Shared";
        case BoneKindLocal::Lost: return "Lost";
        case BoneKindLocal::Kinematic: return "Kinematic";
        case BoneKindLocal::Pending: return "Pending";
        case BoneKindLocal::Static: return "Static";
        case BoneKindLocal::Visible: return "Visible";
        case BoneKindLocal::Dirty: return "Dirty";
        case BoneKindLocal::Staged: return "Staged";
        case BoneKindLocal::Closed: return "Closed";
        case BoneKindLocal::Unique: return "Unique";
        case BoneKindLocal::Resident: return "Resident";
        case BoneKindLocal::Late: return "Late";
    }
    return "?";
}

// CellTableEx: reflected CRC table for polynomial 0x1CB4EC23.
static const uint32_t kCellTableEx[256] = {
    0x00000000u, 0x1EA2850Du, 0x042CD25Du, 0x1A8E5750u, 0x0859A4BAu, 0x16FB21B7u,
    0x0C7576E7u, 0x12D7F3EAu, 0x10B34974u, 0x0E11CC79u, 0x149F9B29u, 0x0A3D1E24u,
    0x18EAEDCEu, 0x064868C3u, 0x1CC63F93u, 0x0264BA9Eu, 0x180F4AAFu, 0x06ADCFA2u,
    0x1C2398F2u, 0x02811DFFu, 0x1056EE15u, 0x0EF46B18u, 0x147A3C48u, 0x0AD8B945u,
    0x08BC03DBu, 0x161E86D6u, 0x0C90D186u, 0x1232548Bu, 0x00E5A761u, 0x1E47226Cu,
    0x04C9753Cu, 0x1A6BF031u, 0x09774D19u, 0x17D5C814u, 0x0D5B9F44u, 0x13F91A49u,
    0x012EE9A3u, 0x1F8C6CAEu, 0x05023BFEu, 0x1BA0BEF3u, 0x19C4046Du, 0x07668160u,
    0x1DE8D630u, 0x034A533Du, 0x119DA0D7u, 0x0F3F25DAu, 0x15B1728Au, 0x0B13F787u,
    0x117807B6u, 0x0FDA82BBu, 0x1554D5EBu, 0x0BF650E6u, 0x1921A30Cu, 0x07832601u,
    0x1D0D7151u, 0x03AFF45Cu, 0x01CB4EC2u, 0x1F69CBCFu, 0x05E79C9Fu, 0x1B451992u,
    0x0992EA78u, 0x17306F75u, 0x0DBE3825u, 0x131CBD28u, 0x12EE9A32u, 0x0C4C1F3Fu,
    0x16C2486Fu, 0x0860CD62u, 0x1AB73E88u, 0x0415BB85u, 0x1E9BECD5u, 0x003969D8u,
    0x025DD346u, 0x1CFF564Bu, 0x0671011Bu, 0x18D38416u, 0x0A0477FCu, 0x14A6F2F1u,
    0x0E28A5A1u, 0x108A20ACu, 0x0AE1D09Du, 0x14435590u, 0x0ECD02C0u, 0x106F87CDu,
    0x02B87427u, 0x1C1AF12Au, 0x0694A67Au, 0x18362377u, 0x1A5299E9u, 0x04F01CE4u,
    0x1E7E4BB4u, 0x00DCCEB9u, 0x120B3D53u, 0x0CA9B85Eu, 0x1627EF0Eu, 0x08856A03u,
    0x1B99D72Bu, 0x053B5226u, 0x1FB50576u, 0x0117807Bu, 0x13C07391u, 0x0D62F69Cu,
    0x17ECA1CCu, 0x094E24C1u, 0x0B2A9E5Fu, 0x15881B52u, 0x0F064C02u, 0x11A4C90Fu,
    0x03733AE5u, 0x1DD1BFE8u, 0x075FE8B8u, 0x19FD6DB5u, 0x03969D84u, 0x1D341889u,
    0x07BA4FD9u, 0x1918CAD4u, 0x0BCF393Eu, 0x156DBC33u, 0x0FE3EB63u, 0x11416E6Eu,
    0x1325D4F0u, 0x0D8751FDu, 0x170906ADu, 0x09AB83A0u, 0x1B7C704Au, 0x05DEF547u,
    0x1F50A217u, 0x01F2271Au, 0x1CB4EC23u, 0x0216692Eu, 0x18983E7Eu, 0x063ABB73u,
    0x14ED4899u, 0x0A4FCD94u, 0x10C19AC4u, 0x0E631FC9u, 0x0C07A557u, 0x12A5205Au,
    0x082B770Au, 0x1689F207u, 0x045E01EDu, 0x1AFC84E0u, 0x0072D3B0u, 0x1ED056BDu,
    0x04BBA68Cu, 0x1A192381u, 0x009774D1u, 0x1E35F1DCu, 0x0CE20236u, 0x1240873Bu,
    0x08CED06Bu, 0x166C5566u, 0x1408EFF8u, 0x0AAA6AF5u, 0x10243DA5u, 0x0E86B8A8u,
    0x1C514B42u, 0x02F3CE4Fu, 0x187D991Fu, 0x06DF1C12u, 0x15C3A13Au, 0x0B612437u,
    0x11EF7367u, 0x0F4DF66Au, 0x1D9A0580u, 0x0338808Du, 0x19B6D7DDu, 0x071452D0u,
    0x0570E84Eu, 0x1BD26D43u, 0x015C3A13u, 0x1FFEBF1Eu, 0x0D294CF4u, 0x138BC9F9u,
    0x09059EA9u, 0x17A71BA4u, 0x0DCCEB95u, 0x136E6E98u, 0x09E039C8u, 0x1742BCC5u,
    0x05954F2Fu, 0x1B37CA22u, 0x01B99D72u, 0x1F1B187Fu, 0x1D7FA2E1u, 0x03DD27ECu,
    0x195370BCu, 0x07F1F5B1u, 0x1526065Bu, 0x0B848356u, 0x110AD406u, 0x0FA8510Bu,
    0x0E5A7611u, 0x10F8F31Cu, 0x0A76A44Cu, 0x14D42141u, 0x0603D2ABu, 0x18A157A6u,
    0x022F00F6u, 0x1C8D85FBu, 0x1EE93F65u, 0x004BBA68u, 0x1AC5ED38u, 0x04676835u,
    0x16B09BDFu, 0x08121ED2u, 0x129C4982u, 0x0C3ECC8Fu, 0x16553CBEu, 0x08F7B9B3u,
    0x1279EEE3u, 0x0CDB6BEEu, 0x1E0C9804u, 0x00AE1D09u, 0x1A204A59u, 0x0482CF54u,
    0x06E675CAu, 0x1844F0C7u, 0x02CAA797u, 0x1C68229Au, 0x0EBFD170u, 0x101D547Du,
    0x0A93032Du, 0x14318620u, 0x072D3B08u, 0x198FBE05u, 0x0301E955u, 0x1DA36C58u,
    0x0F749FB2u, 0x11D61ABFu, 0x0B584DEFu, 0x15FAC8E2u, 0x179E727Cu, 0x093CF771u,
    0x13B2A021u, 0x0D10252Cu, 0x1FC7D6C6u, 0x016553CBu, 0x1BEB049Bu, 0x05498196u,
    0x1F2271A7u, 0x0180F4AAu, 0x1B0EA3FAu, 0x05AC26F7u, 0x177BD51Du, 0x09D95010u,
    0x13570740u, 0x0DF5824Du, 0x0F9138D3u, 0x1133BDDEu, 0x0BBDEA8Eu, 0x151F6F83u,
    0x07C89C69u, 0x196A1964u, 0x03E44E34u, 0x1D46CB39u,
};
inline uint32_t crcCellTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
