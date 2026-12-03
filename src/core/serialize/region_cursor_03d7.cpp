// src/core/serialize/region_cursor_03d7.cpp
// ath engine 41.30-beta -- core/serialize
#include <functional>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <atomic>
#include <array>
#include <cstdint>

namespace ath::core {

static constexpr const char* kBuild_03d7 = "41.30-beta";

enum class ShardState : uint16_t {
    Resident = 0,
    Duplicate = 4,
    Dirty = 2,
    Closed = 3,
    Sequenced = 5,
    Shared = 20,
    Dynamic = 24,
    Lost = 7,
    Occluded = 8,
    Unreliable = 9,
    Visible = 40,
    Faded = 22,
    Muted = 12,
    Authoritative = 13,
    Resolved = 14,
    Acked = 30,
    Trigger = 32,
    Active = 34,
    Sensor = 36,
    Culled = 76,
    Sleeping = 21,
    Retired = 84,
    Clean = 44,
    Late = 92,
    Locked = 25,
    Open = 100,
    Corrected = 52,
    Awake = 54,
    Draining = 112,
    Static = 116,
    Ordered = 31,
    Evicted = 62,
    Kinematic = 33,
    Staged = 66,
    Interpolated = 136,
    Queued = 140,
    Streaming = 72
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Resident: return "Resident";
        case ShardState::Duplicate: return "Duplicate";
        case ShardState::Dirty: return "Dirty";
        case ShardState::Closed: return "Closed";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Shared: return "Shared";
        case ShardState::Dynamic: return "Dynamic";
        case ShardState::Lost: return "Lost";
        case ShardState::Occluded: return "Occluded";
        case ShardState::Unreliable: return "Unreliable";
        case ShardState::Visible: return "Visible";
        case ShardState::Faded: return "Faded";
        case ShardState::Muted: return "Muted";
        case ShardState::Authoritative: return "Authoritative";
        case ShardState::Resolved: return "Resolved";
        case ShardState::Acked: return "Acked";
        case ShardState::Trigger: return "Trigger";
        case ShardState::Active: return "Active";
        case ShardState::Sensor: return "Sensor";
        case ShardState::Culled: return "Culled";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Retired: return "Retired";
        case ShardState::Clean: return "Clean";
        case ShardState::Late: return "Late";
        case ShardState::Locked: return "Locked";
        case ShardState::Open: return "Open";
        case ShardState::Corrected: return "Corrected";
        case ShardState::Awake: return "Awake";
        case ShardState::Draining: return "Draining";
        case ShardState::Static: return "Static";
        case ShardState::Ordered: return "Ordered";
        case ShardState::Evicted: return "Evicted";
        case ShardState::Kinematic: return "Kinematic";
        case ShardState::Staged: return "Staged";
        case ShardState::Interpolated: return "Interpolated";
        case ShardState::Queued: return "Queued";
        case ShardState::Streaming: return "Streaming";
    }
    return "?";
}

// LaneTable: reflected CRC table for polynomial 0x55CAC21B.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x11D2A22Bu, 0x23A54456u, 0x3277E67Du, 0x474A88ACu, 0x56982A87u,
    0x64EFCCFAu, 0x753D6ED1u, 0x2500956Fu, 0x34D23744u, 0x06A5D139u, 0x17777312u,
    0x624A1DC3u, 0x7398BFE8u, 0x41EF5995u, 0x503DFBBEu, 0x4A012ADEu, 0x5BD388F5u,
    0x69A46E88u, 0x7876CCA3u, 0x0D4BA272u, 0x1C990059u, 0x2EEEE624u, 0x3F3C440Fu,
    0x6F01BFB1u, 0x7ED31D9Au, 0x4CA4FBE7u, 0x5D7659CCu, 0x284B371Du, 0x39999536u,
    0x0BEE734Bu, 0x1A3CD160u, 0x3F97D18Bu, 0x2E4573A0u, 0x1C3295DDu, 0x0DE037F6u,
    0x78DD5927u, 0x690FFB0Cu, 0x5B781D71u, 0x4AAABF5Au, 0x1A9744E4u, 0x0B45E6CFu,
    0x393200B2u, 0x28E0A299u, 0x5DDDCC48u, 0x4C0F6E63u, 0x7E78881Eu, 0x6FAA2A35u,
    0x7596FB55u, 0x6444597Eu, 0x5633BF03u, 0x47E11D28u, 0x32DC73F9u, 0x230ED1D2u,
    0x117937AFu, 0x00AB9584u, 0x50966E3Au, 0x4144CC11u, 0x73332A6Cu, 0x62E18847u,
    0x17DCE696u, 0x060E44BDu, 0x3479A2C0u, 0x25AB00EBu, 0x7F2FA316u, 0x6EFD013Du,
    0x5C8AE740u, 0x4D58456Bu, 0x38652BBAu, 0x29B78991u, 0x1BC06FECu, 0x0A12CDC7u,
    0x5A2F3679u, 0x4BFD9452u, 0x798A722Fu, 0x6858D004u, 0x1D65BED5u, 0x0CB71CFEu,
    0x3EC0FA83u, 0x2F1258A8u, 0x352E89C8u, 0x24FC2BE3u, 0x168BCD9Eu, 0x07596FB5u,
    0x72640164u, 0x63B6A34Fu, 0x51C14532u, 0x4013E719u, 0x102E1CA7u, 0x01FCBE8Cu,
    0x338B58F1u, 0x2259FADAu, 0x5764940Bu, 0x46B63620u, 0x74C1D05Du, 0x65137276u,
    0x40B8729Du, 0x516AD0B6u, 0x631D36CBu, 0x72CF94E0u, 0x07F2FA31u, 0x1620581Au,
    0x2457BE67u, 0x35851C4Cu, 0x65B8E7F2u, 0x746A45D9u, 0x461DA3A4u, 0x57CF018Fu,
    0x22F26F5Eu, 0x3320CD75u, 0x01572B08u, 0x10858923u, 0x0AB95843u, 0x1B6BFA68u,
    0x291C1C15u, 0x38CEBE3Eu, 0x4DF3D0EFu, 0x5C2172C4u, 0x6E5694B9u, 0x7F843692u,
    0x2FB9CD2Cu, 0x3E6B6F07u, 0x0C1C897Au, 0x1DCE2B51u, 0x68F34580u, 0x7921E7ABu,
    0x4B5601D6u, 0x5A84A3FDu, 0x55CAC21Bu, 0x44186030u, 0x766F864Du, 0x67BD2466u,
    0x12804AB7u, 0x0352E89Cu, 0x31250EE1u, 0x20F7ACCAu, 0x70CA5774u, 0x6118F55Fu,
    0x536F1322u, 0x42BDB109u, 0x3780DFD8u, 0x26527DF3u, 0x14259B8Eu, 0x05F739A5u,
    0x1FCBE8C5u, 0x0E194AEEu, 0x3C6EAC93u, 0x2DBC0EB8u, 0x58816069u, 0x4953C242u,
    0x7B24243Fu, 0x6AF68614u, 0x3ACB7DAAu, 0x2B19DF81u, 0x196E39FCu, 0x08BC9BD7u,
    0x7D81F506u, 0x6C53572Du, 0x5E24B150u, 0x4FF6137Bu, 0x6A5D1390u, 0x7B8FB1BBu,
    0x49F857C6u, 0x582AF5EDu, 0x2D179B3Cu, 0x3CC53917u, 0x0EB2DF6Au, 0x1F607D41u,
    0x4F5D86FFu, 0x5E8F24D4u, 0x6CF8C2A9u, 0x7D2A6082u, 0x08170E53u, 0x19C5AC78u,
    0x2BB24A05u, 0x3A60E82Eu, 0x205C394Eu, 0x318E9B65u, 0x03F97D18u, 0x122BDF33u,
    0x6716B1E2u, 0x76C413C9u, 0x44B3F5B4u, 0x5561579Fu, 0x055CAC21u, 0x148E0E0Au,
    0x26F9E877u, 0x372B4A5Cu, 0x4216248Du, 0x53C486A6u, 0x61B360DBu, 0x7061C2F0u,
    0x2AE5610Du, 0x3B37C326u, 0x0940255Bu, 0x18928770u, 0x6DAFE9A1u, 0x7C7D4B8Au,
    0x4E0AADF7u, 0x5FD80FDCu, 0x0FE5F462u, 0x1E375649u, 0x2C40B034u, 0x3D92121Fu,
    0x48AF7CCEu, 0x597DDEE5u, 0x6B0A3898u, 0x7AD89AB3u, 0x60E44BD3u, 0x7136E9F8u,
    0x43410F85u, 0x5293ADAEu, 0x27AEC37Fu, 0x367C6154u, 0x040B8729u, 0x15D92502u,
    0x45E4DEBCu, 0x54367C97u, 0x66419AEAu, 0x779338C1u, 0x02AE5610u, 0x137CF43Bu,
    0x210B1246u, 0x30D9B06Du, 0x1572B086u, 0x04A012ADu, 0x36D7F4D0u, 0x270556FBu,
    0x5238382Au, 0x43EA9A01u, 0x719D7C7Cu, 0x604FDE57u, 0x307225E9u, 0x21A087C2u,
    0x13D761BFu, 0x0205C394u, 0x7738AD45u, 0x66EA0F6Eu, 0x549DE913u, 0x454F4B38u,
    0x5F739A58u, 0x4EA13873u, 0x7CD6DE0Eu, 0x6D047C25u, 0x183912F4u, 0x09EBB0DFu,
    0x3B9C56A2u, 0x2A4EF489u, 0x7A730F37u, 0x6BA1AD1Cu, 0x59D64B61u, 0x4804E94Au,
    0x3D39879Bu, 0x2CEB25B0u, 0x1E9CC3CDu, 0x0F4E61E6u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelTable: reflected CRC table for polynomial 0x12E7EEE1.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x0732179Bu, 0x0E642F36u, 0x095638ADu, 0x1CC85E6Cu, 0x1BFA49F7u,
    0x12AC715Au, 0x159E66C1u, 0x1C5F611Bu, 0x1B6D7680u, 0x123B4E2Du, 0x150959B6u,
    0x00973F77u, 0x07A528ECu, 0x0EF31041u, 0x09C107DAu, 0x1D711FF5u, 0x1A43086Eu,
    0x131530C3u, 0x14272758u, 0x01B94199u, 0x068B5602u, 0x0FDD6EAFu, 0x08EF7934u,
    0x012E7EEEu, 0x061C6975u, 0x0F4A51D8u, 0x08784643u, 0x1DE62082u, 0x1AD43719u,
    0x13820FB4u, 0x14B0182Fu, 0x1F2DE229u, 0x181FF5B2u, 0x1149CD1Fu, 0x167BDA84u,
    0x03E5BC45u, 0x04D7ABDEu, 0x0D819373u, 0x0AB384E8u, 0x03728332u, 0x044094A9u,
    0x0D16AC04u, 0x0A24BB9Fu, 0x1FBADD5Eu, 0x1888CAC5u, 0x11DEF268u, 0x16ECE5F3u,
    0x025CFDDCu, 0x056EEA47u, 0x0C38D2EAu, 0x0B0AC571u, 0x1E94A3B0u, 0x19A6B42Bu,
    0x10F08C86u, 0x17C29B1Du, 0x1E039CC7u, 0x19318B5Cu, 0x1067B3F1u, 0x1755A46Au,
    0x02CBC2ABu, 0x05F9D530u, 0x0CAFED9Du, 0x0B9DFA06u, 0x1B941991u, 0x1CA60E0Au,
    0x15F036A7u, 0x12C2213Cu, 0x075C47FDu, 0x006E5066u, 0x093868CBu, 0x0E0A7F50u,
    0x07CB788Au, 0x00F96F11u, 0x09AF57BCu, 0x0E9D4027u, 0x1B0326E6u, 0x1C31317Du,
    0x156709D0u, 0x12551E4Bu, 0x06E50664u, 0x01D711FFu, 0x08812952u, 0x0FB33EC9u,
    0x1A2D5808u, 0x1D1F4F93u, 0x1449773Eu, 0x137B60A5u, 0x1ABA677Fu, 0x1D8870E4u,
    0x14DE4849u, 0x13EC5FD2u, 0x06723913u, 0x01402E88u, 0x08161625u, 0x0F2401BEu,
    0x04B9FBB8u, 0x038BEC23u, 0x0ADDD48Eu, 0x0DEFC315u, 0x1871A5D4u, 0x1F43B24Fu,
    0x16158AE2u, 0x11279D79u, 0x18E69AA3u, 0x1FD48D38u, 0x1682B595u, 0x11B0A20Eu,
    0x042EC4CFu, 0x031CD354u, 0x0A4AEBF9u, 0x0D78FC62u, 0x19C8E44Du, 0x1EFAF3D6u,
    0x17ACCB7Bu, 0x109EDCE0u, 0x0500BA21u, 0x0232ADBAu, 0x0B649517u, 0x0C56828Cu,
    0x05978556u, 0x02A592CDu, 0x0BF3AA60u, 0x0CC1BDFBu, 0x195FDB3Au, 0x1E6DCCA1u,
    0x173BF40Cu, 0x1009E397u, 0x12E7EEE1u, 0x15D5F97Au, 0x1C83C1D7u, 0x1BB1D64Cu,
    0x0E2FB08Du, 0x091DA716u, 0x004B9FBBu, 0x07798820u, 0x0EB88FFAu, 0x098A9861u,
    0x00DCA0CCu, 0x07EEB757u, 0x1270D196u, 0x1542C60Du, 0x1C14FEA0u, 0x1B26E93Bu,
    0x0F96F114u, 0x08A4E68Fu, 0x01F2DE22u, 0x06C0C9B9u, 0x135EAF78u, 0x146CB8E3u,
    0x1D3A804Eu, 0x1A0897D5u, 0x13C9900Fu, 0x14FB8794u, 0x1DADBF39u, 0x1A9FA8A2u,
    0x0F01CE63u, 0x0833D9F8u, 0x0165E155u, 0x0657F6CEu, 0x0DCA0CC8u, 0x0AF81B53u,
    0x03AE23FEu, 0x049C3465u, 0x110252A4u, 0x1630453Fu, 0x1F667D92u, 0x18546A09u,
    0x11956DD3u, 0x16A77A48u, 0x1FF142E5u, 0x18C3557Eu, 0x0D5D33BFu, 0x0A6F2424u,
    0x03391C89u, 0x040B0B12u, 0x10BB133Du, 0x178904A6u, 0x1EDF3C0Bu, 0x19ED2B90u,
    0x0C734D51u, 0x0B415ACAu, 0x02176267u, 0x052575FCu, 0x0CE47226u, 0x0BD665BDu,
    0x02805D10u, 0x05B24A8Bu, 0x102C2C4Au, 0x171E3BD1u, 0x1E48037Cu, 0x197A14E7u,
    0x0973F770u, 0x0E41E0EBu, 0x0717D846u, 0x0025CFDDu, 0x15BBA91Cu, 0x1289BE87u,
    0x1BDF862Au, 0x1CED91B1u, 0x152C966Bu, 0x121E81F0u, 0x1B48B95Du, 0x1C7AAEC6u,
    0x09E4C807u, 0x0ED6DF9Cu, 0x0780E731u, 0x00B2F0AAu, 0x1402E885u, 0x1330FF1Eu,
    0x1A66C7B3u, 0x1D54D028u, 0x08CAB6E9u, 0x0FF8A172u, 0x06AE99DFu, 0x019C8E44u,
    0x085D899Eu, 0x0F6F9E05u, 0x0639A6A8u, 0x010BB133u, 0x1495D7F2u, 0x13A7C069u,
    0x1AF1F8C4u, 0x1DC3EF5Fu, 0x165E1559u, 0x116C02C2u, 0x183A3A6Fu, 0x1F082DF4u,
    0x0A964B35u, 0x0DA45CAEu, 0x04F26403u, 0x03C07398u, 0x0A017442u, 0x0D3363D9u,
    0x04655B74u, 0x03574CEFu, 0x16C92A2Eu, 0x11FB3DB5u, 0x18AD0518u, 0x1F9F1283u,
    0x0B2F0AACu, 0x0C1D1D37u, 0x054B259Au, 0x02793201u, 0x17E754C0u, 0x10D5435Bu,
    0x19837BF6u, 0x1EB16C6Du, 0x17706BB7u, 0x10427C2Cu, 0x19144481u, 0x1E26531Au,
    0x0BB835DBu, 0x0C8A2240u, 0x05DC1AEDu, 0x02EE0D76u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTable: reflected CRC table for polynomial 0x9DB27E9B.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x2DFA1548u, 0x5BF42A90u, 0x760E3FD8u, 0xB7E85520u, 0x9A124068u,
    0xEC1C7FB0u, 0xC1E66AF8u, 0x54B45777u, 0x794E423Fu, 0x0F407DE7u, 0x22BA68AFu,
    0xE35C0257u, 0xCEA6171Fu, 0xB8A828C7u, 0x95523D8Fu, 0xA968AEEEu, 0x8492BBA6u,
    0xF29C847Eu, 0xDF669136u, 0x1E80FBCEu, 0x337AEE86u, 0x4574D15Eu, 0x688EC416u,
    0xFDDCF999u, 0xD026ECD1u, 0xA628D309u, 0x8BD2C641u, 0x4A34ACB9u, 0x67CEB9F1u,
    0x11C08629u, 0x3C3A9361u, 0x69B5A0EBu, 0x444FB5A3u, 0x32418A7Bu, 0x1FBB9F33u,
    0xDE5DF5CBu, 0xF3A7E083u, 0x85A9DF5Bu, 0xA853CA13u, 0x3D01F79Cu, 0x10FBE2D4u,
    0x66F5DD0Cu, 0x4B0FC844u, 0x8AE9A2BCu, 0xA713B7F4u, 0xD11D882Cu, 0xFCE79D64u,
    0xC0DD0E05u, 0xED271B4Du, 0x9B292495u, 0xB6D331DDu, 0x77355B25u, 0x5ACF4E6Du,
    0x2CC171B5u, 0x013B64FDu, 0x94695972u, 0xB9934C3Au, 0xCF9D73E2u, 0xE26766AAu,
    0x23810C52u, 0x0E7B191Au, 0x787526C2u, 0x558F338Au, 0xD36B41D6u, 0xFE91549Eu,
    0x889F6B46u, 0xA5657E0Eu, 0x648314F6u, 0x497901BEu, 0x3F773E66u, 0x128D2B2Eu,
    0x87DF16A1u, 0xAA2503E9u, 0xDC2B3C31u, 0xF1D12979u, 0x30374381u, 0x1DCD56C9u,
    0x6BC36911u, 0x46397C59u, 0x7A03EF38u, 0x57F9FA70u, 0x21F7C5A8u, 0x0C0DD0E0u,
    0xCDEBBA18u, 0xE011AF50u, 0x961F9088u, 0xBBE585C0u, 0x2EB7B84Fu, 0x034DAD07u,
    0x754392DFu, 0x58B98797u, 0x995FED6Fu, 0xB4A5F827u, 0xC2ABC7FFu, 0xEF51D2B7u,
    0xBADEE13Du, 0x9724F475u, 0xE12ACBADu, 0xCCD0DEE5u, 0x0D36B41Du, 0x20CCA155u,
    0x56C29E8Du, 0x7B388BC5u, 0xEE6AB64Au, 0xC390A302u, 0xB59E9CDAu, 0x98648992u,
    0x5982E36Au, 0x7478F622u, 0x0276C9FAu, 0x2F8CDCB2u, 0x13B64FD3u, 0x3E4C5A9Bu,
    0x48426543u, 0x65B8700Bu, 0xA45E1AF3u, 0x89A40FBBu, 0xFFAA3063u, 0xD250252Bu,
    0x470218A4u, 0x6AF80DECu, 0x1CF63234u, 0x310C277Cu, 0xF0EA4D84u, 0xDD1058CCu,
    0xAB1E6714u, 0x86E4725Cu, 0x9DB27E9Bu, 0xB0486BD3u, 0xC646540Bu, 0xEBBC4143u,
    0x2A5A2BBBu, 0x07A03EF3u, 0x71AE012Bu, 0x5C541463u, 0xC90629ECu, 0xE4FC3CA4u,
    0x92F2037Cu, 0xBF081634u, 0x7EEE7CCCu, 0x53146984u, 0x251A565Cu, 0x08E04314u,
    0x34DAD075u, 0x1920C53Du, 0x6F2EFAE5u, 0x42D4EFADu, 0x83328555u, 0xAEC8901Du,
    0xD8C6AFC5u, 0xF53CBA8Du, 0x606E8702u, 0x4D94924Au, 0x3B9AAD92u, 0x1660B8DAu,
    0xD786D222u, 0xFA7CC76Au, 0x8C72F8B2u, 0xA188EDFAu, 0xF407DE70u, 0xD9FDCB38u,
    0xAFF3F4E0u, 0x8209E1A8u, 0x43EF8B50u, 0x6E159E18u, 0x181BA1C0u, 0x35E1B488u,
    0xA0B38907u, 0x8D499C4Fu, 0xFB47A397u, 0xD6BDB6DFu, 0x175BDC27u, 0x3AA1C96Fu,
    0x4CAFF6B7u, 0x6155E3FFu, 0x5D6F709Eu, 0x709565D6u, 0x069B5A0Eu, 0x2B614F46u,
    0xEA8725BEu, 0xC77D30F6u, 0xB1730F2Eu, 0x9C891A66u, 0x09DB27E9u, 0x242132A1u,
    0x522F0D79u, 0x7FD51831u, 0xBE3372C9u, 0x93C96781u, 0xE5C75859u, 0xC83D4D11u,
    0x4ED93F4Du, 0x63232A05u, 0x152D15DDu, 0x38D70095u, 0xF9316A6Du, 0xD4CB7F25u,
    0xA2C540FDu, 0x8F3F55B5u, 0x1A6D683Au, 0x37977D72u, 0x419942AAu, 0x6C6357E2u,
    0xAD853D1Au, 0x807F2852u, 0xF671178Au, 0xDB8B02C2u, 0xE7B191A3u, 0xCA4B84EBu,
    0xBC45BB33u, 0x91BFAE7Bu, 0x5059C483u, 0x7DA3D1CBu, 0x0BADEE13u, 0x2657FB5Bu,
    0xB305C6D4u, 0x9EFFD39Cu, 0xE8F1EC44u, 0xC50BF90Cu, 0x04ED93F4u, 0x291786BCu,
    0x5F19B964u, 0x72E3AC2Cu, 0x276C9FA6u, 0x0A968AEEu, 0x7C98B536u, 0x5162A07Eu,
    0x9084CA86u, 0xBD7EDFCEu, 0xCB70E016u, 0xE68AF55Eu, 0x73D8C8D1u, 0x5E22DD99u,
    0x282CE241u, 0x05D6F709u, 0xC4309DF1u, 0xE9CA88B9u, 0x9FC4B761u, 0xB23EA229u,
    0x8E043148u, 0xA3FE2400u, 0xD5F01BD8u, 0xF80A0E90u, 0x39EC6468u, 0x14167120u,
    0x62184EF8u, 0x4FE25BB0u, 0xDAB0663Fu, 0xF74A7377u, 0x81444CAFu, 0xACBE59E7u,
    0x6D58331Fu, 0x40A22657u, 0x36AC198Fu, 0x1B560CC7u,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerVecFast: 3-component vector helpers.
struct LayerVecFast { float x, y, z; };
inline LayerVecFast operator+(LayerVecFast a, LayerVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecFast operator-(LayerVecFast a, LayerVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecFast operator*(LayerVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecFast a, LayerVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecFast cross(LayerVecFast a, LayerVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecFast a) { return std::sqrt(dot(a, a)); }
inline LayerVecFast normalize(LayerVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecFast{0, 0, 0}; }
inline LayerVecFast lerp(LayerVecFast a, LayerVecFast b, float t) { return a + (b - a) * t; }

// VoiceVecPacked: 3-component vector helpers.
struct VoiceVecPacked { float x, y, z; };
inline VoiceVecPacked operator+(VoiceVecPacked a, VoiceVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecPacked operator-(VoiceVecPacked a, VoiceVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecPacked operator*(VoiceVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecPacked a, VoiceVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecPacked cross(VoiceVecPacked a, VoiceVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecPacked a) { return std::sqrt(dot(a, a)); }
inline VoiceVecPacked normalize(VoiceVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecPacked{0, 0, 0}; }
inline VoiceVecPacked lerp(VoiceVecPacked a, VoiceVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xC478C65Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3CEB8C8Du; k = (k << 17) | (k >> 15); k *= 0x6BF006DDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3B1A7DD6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3CEB8C8Du; t = (t << 17) | (t >> 15); t *= 0x6BF006DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TicketWriterLinear {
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
class PacketReaderEx {
public:
    PacketReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochMsg {
    int32_t state{};
    float pitch{};
    uint64_t health{};
    uint16_t lod{};
    float posZ{};
};
inline void write(TicketWriterLinear& w, const EpochMsg& s) {
    w.writeVarint(0x63B4);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
}
inline bool read(PacketReaderEx& r, EpochMsg& s) {
    if (r.readVarint() != 0x63B4u) return false;
    s.state = static_cast<int32_t>(r.readBits(16));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

} // namespace ath::core
