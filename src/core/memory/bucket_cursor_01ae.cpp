// src/core/memory/bucket_cursor_01ae.cpp
// ath engine 41.30-beta -- core/memory
#include <string>
#include <algorithm>
#include <thread>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include "ath/ui/fence_sampler_025c.h"
#include "ath/core/anchor_sampler_090c.h"

namespace ath::core {

static constexpr const char* kBuild_01ae = "41.30-beta";

// SlotTableShared: reflected CRC table for polynomial 0x016F89CF.
static const uint32_t kSlotTableShared[256] = {
    0x00000000u, 0x0184CE6Fu, 0x01D68F41u, 0x0052412Eu, 0x01720D1Du, 0x00F6C372u,
    0x00A4825Cu, 0x01204C33u, 0x003B09A5u, 0x01BFC7CAu, 0x01ED86E4u, 0x0069488Bu,
    0x014904B8u, 0x00CDCAD7u, 0x009F8BF9u, 0x011B4596u, 0x0076134Au, 0x01F2DD25u,
    0x01A09C0Bu, 0x00245264u, 0x01041E57u, 0x0080D038u, 0x00D29116u, 0x01565F79u,
    0x004D1AEFu, 0x01C9D480u, 0x019B95AEu, 0x001F5BC1u, 0x013F17F2u, 0x00BBD99Du,
    0x00E998B3u, 0x016D56DCu, 0x00EC2694u, 0x0168E8FBu, 0x013AA9D5u, 0x00BE67BAu,
    0x019E2B89u, 0x001AE5E6u, 0x0048A4C8u, 0x01CC6AA7u, 0x00D72F31u, 0x0153E15Eu,
    0x0101A070u, 0x00856E1Fu, 0x01A5222Cu, 0x0021EC43u, 0x0073AD6Du, 0x01F76302u,
    0x009A35DEu, 0x011EFBB1u, 0x014CBA9Fu, 0x00C874F0u, 0x01E838C3u, 0x006CF6ACu,
    0x003EB782u, 0x01BA79EDu, 0x00A13C7Bu, 0x0125F214u, 0x0177B33Au, 0x00F37D55u,
    0x01D33166u, 0x0057FF09u, 0x0005BE27u, 0x01817048u, 0x01D84D28u, 0x005C8347u,
    0x000EC269u, 0x018A0C06u, 0x00AA4035u, 0x012E8E5Au, 0x017CCF74u, 0x00F8011Bu,
    0x01E3448Du, 0x00678AE2u, 0x0035CBCCu, 0x01B105A3u, 0x00914990u, 0x011587FFu,
    0x0147C6D1u, 0x00C308BEu, 0x01AE5E62u, 0x002A900Du, 0x0078D123u, 0x01FC1F4Cu,
    0x00DC537Fu, 0x01589D10u, 0x010ADC3Eu, 0x008E1251u, 0x019557C7u, 0x001199A8u,
    0x0043D886u, 0x01C716E9u, 0x00E75ADAu, 0x016394B5u, 0x0131D59Bu, 0x00B51BF4u,
    0x01346BBCu, 0x00B0A5D3u, 0x00E2E4FDu, 0x01662A92u, 0x004666A1u, 0x01C2A8CEu,
    0x0190E9E0u, 0x0014278Fu, 0x010F6219u, 0x008BAC76u, 0x00D9ED58u, 0x015D2337u,
    0x007D6F04u, 0x01F9A16Bu, 0x01ABE045u, 0x002F2E2Au, 0x014278F6u, 0x00C6B699u,
    0x0094F7B7u, 0x011039D8u, 0x003075EBu, 0x01B4BB84u, 0x01E6FAAAu, 0x006234C5u,
    0x01797153u, 0x00FDBF3Cu, 0x00AFFE12u, 0x012B307Du, 0x000B7C4Eu, 0x018FB221u,
    0x01DDF30Fu, 0x00593D60u, 0x016F89CFu, 0x00EB47A0u, 0x00B9068Eu, 0x013DC8E1u,
    0x001D84D2u, 0x01994ABDu, 0x01CB0B93u, 0x004FC5FCu, 0x0154806Au, 0x00D04E05u,
    0x00820F2Bu, 0x0106C144u, 0x00268D77u, 0x01A24318u, 0x01F00236u, 0x0074CC59u,
    0x01199A85u, 0x009D54EAu, 0x00CF15C4u, 0x014BDBABu, 0x006B9798u, 0x01EF59F7u,
    0x01BD18D9u, 0x0039D6B6u, 0x01229320u, 0x00A65D4Fu, 0x00F41C61u, 0x0170D20Eu,
    0x00509E3Du, 0x01D45052u, 0x0186117Cu, 0x0002DF13u, 0x0183AF5Bu, 0x00076134u,
    0x0055201Au, 0x01D1EE75u, 0x00F1A246u, 0x01756C29u, 0x01272D07u, 0x00A3E368u,
    0x01B8A6FEu, 0x003C6891u, 0x006E29BFu, 0x01EAE7D0u, 0x00CAABE3u, 0x014E658Cu,
    0x011C24A2u, 0x0098EACDu, 0x01F5BC11u, 0x0071727Eu, 0x00233350u, 0x01A7FD3Fu,
    0x0087B10Cu, 0x01037F63u, 0x01513E4Du, 0x00D5F022u, 0x01CEB5B4u, 0x004A7BDBu,
    0x00183AF5u, 0x019CF49Au, 0x00BCB8A9u, 0x013876C6u, 0x016A37E8u, 0x00EEF987u,
    0x00B7C4E7u, 0x01330A88u, 0x01614BA6u, 0x00E585C9u, 0x01C5C9FAu, 0x00410795u,
    0x001346BBu, 0x019788D4u, 0x008CCD42u, 0x0108032Du, 0x015A4203u, 0x00DE8C6Cu,
    0x01FEC05Fu, 0x007A0E30u, 0x00284F1Eu, 0x01AC8171u, 0x00C1D7ADu, 0x014519C2u,
    0x011758ECu, 0x00939683u, 0x01B3DAB0u, 0x003714DFu, 0x006555F1u, 0x01E19B9Eu,
    0x00FADE08u, 0x017E1067u, 0x012C5149u, 0x00A89F26u, 0x0188D315u, 0x000C1D7Au,
    0x005E5C54u, 0x01DA923Bu, 0x005BE273u, 0x01DF2C1Cu, 0x018D6D32u, 0x0009A35Du,
    0x0129EF6Eu, 0x00AD2101u, 0x00FF602Fu, 0x017BAE40u, 0x0060EBD6u, 0x01E425B9u,
    0x01B66497u, 0x0032AAF8u, 0x0112E6CBu, 0x009628A4u, 0x00C4698Au, 0x0140A7E5u,
    0x002DF139u, 0x01A93F56u, 0x01FB7E78u, 0x007FB017u, 0x015FFC24u, 0x00DB324Bu,
    0x00897365u, 0x010DBD0Au, 0x0016F89Cu, 0x019236F3u, 0x01C077DDu, 0x0044B9B2u,
    0x0164F581u, 0x00E03BEEu, 0x00B27AC0u, 0x0136B4AFu,
};
inline uint32_t crcSlotTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class BatchMode : uint16_t {
    Acked = 0,
    Sensor = 4,
    Active = 5,
    Authoritative = 3,
    Late = 6,
    Looping = 7,
    Awake = 8,
    Clean = 14,
    Interpolated = 9,
    Closed = 10,
    Evicted = 40,
    Shared = 11,
    Stalled = 12,
    Queued = 26,
    Visible = 15,
    Resident = 60,
    None = 16,
    Faded = 34,
    Open = 18,
    Duplicate = 19,
    Culled = 80,
    Reliable = 21,
    Sleeping = 22,
    Ducked = 92,
    Predicted = 96
};
inline const char* toString(BatchMode v) {
    switch (v) {
        case BatchMode::Acked: return "Acked";
        case BatchMode::Sensor: return "Sensor";
        case BatchMode::Active: return "Active";
        case BatchMode::Authoritative: return "Authoritative";
        case BatchMode::Late: return "Late";
        case BatchMode::Looping: return "Looping";
        case BatchMode::Awake: return "Awake";
        case BatchMode::Clean: return "Clean";
        case BatchMode::Interpolated: return "Interpolated";
        case BatchMode::Closed: return "Closed";
        case BatchMode::Evicted: return "Evicted";
        case BatchMode::Shared: return "Shared";
        case BatchMode::Stalled: return "Stalled";
        case BatchMode::Queued: return "Queued";
        case BatchMode::Visible: return "Visible";
        case BatchMode::Resident: return "Resident";
        case BatchMode::None: return "None";
        case BatchMode::Faded: return "Faded";
        case BatchMode::Open: return "Open";
        case BatchMode::Duplicate: return "Duplicate";
        case BatchMode::Culled: return "Culled";
        case BatchMode::Reliable: return "Reliable";
        case BatchMode::Sleeping: return "Sleeping";
        case BatchMode::Ducked: return "Ducked";
        case BatchMode::Predicted: return "Predicted";
    }
    return "?";
}

enum class SlotState : uint16_t {
    Dirty = 0,
    Active = 2,
    Static = 8,
    Resolved = 12,
    Muted = 9,
    Trigger = 10,
    Kinematic = 24,
    Visible = 14,
    Queued = 32,
    Ready = 36,
    Unreliable = 11,
    Awake = 44,
    Occluded = 13,
    Open = 15,
    Duplicate = 28,
    Idle = 30,
    Sequenced = 16,
    None = 17,
    Acked = 72,
    Dynamic = 76,
    Streaming = 80,
    OneShot = 84,
    Stalled = 45,
    Predicted = 23,
    Lost = 25,
    Closed = 26,
    Retired = 27,
    Sleeping = 54,
    Faded = 29,
    Culled = 58,
    Clean = 60,
    Looping = 31
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Dirty: return "Dirty";
        case SlotState::Active: return "Active";
        case SlotState::Static: return "Static";
        case SlotState::Resolved: return "Resolved";
        case SlotState::Muted: return "Muted";
        case SlotState::Trigger: return "Trigger";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Visible: return "Visible";
        case SlotState::Queued: return "Queued";
        case SlotState::Ready: return "Ready";
        case SlotState::Unreliable: return "Unreliable";
        case SlotState::Awake: return "Awake";
        case SlotState::Occluded: return "Occluded";
        case SlotState::Open: return "Open";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Idle: return "Idle";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::None: return "None";
        case SlotState::Acked: return "Acked";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Streaming: return "Streaming";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Stalled: return "Stalled";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Lost: return "Lost";
        case SlotState::Closed: return "Closed";
        case SlotState::Retired: return "Retired";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Faded: return "Faded";
        case SlotState::Culled: return "Culled";
        case SlotState::Clean: return "Clean";
        case SlotState::Looping: return "Looping";
    }
    return "?";
}

// EntryRegistryDense: fixed-size block pool with an intrusive free list.
class EntryRegistryDense {
public:
    explicit EntryRegistryDense(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryRegistryDense() { for (void* c : chunks_) std::free(c); }
    EntryRegistryDense(const EntryRegistryDense&) = delete;
    EntryRegistryDense& operator=(const EntryRegistryDense&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

} // namespace ath::core
