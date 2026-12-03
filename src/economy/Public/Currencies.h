// Copyright (c) 2026 ath engine team
//
// Currencies in this build.
//
// Loop
//   Soft currency. Earned by playing matches: completion, top 10 placement,
//   squad bonus. Spent in FORGE on cosmetics. Capped at 7500 per week, the cap
//   does not carry over. Leftover Loop can be converted to V-Bucks, 1000 to
//   100, floored. The conversion ships disabled. Loop is never bought.
//
// loop.png
//
// V-Bucks
//   Hard currency. Bought in fixed packs, and the payout target of the Loop
//   conversion. Spent on the same FORGE catalog with no weekly cap. Does not
//   convert back into Loop.
//
// The two differ in three things only: how they enter the account, whether a
// cap applies, and whether the balance can leave the wallet. The wallet code
// around them is shared, which is why the definitions live in one table.
#pragma once

#include <cstdint>

namespace ath::economy
{
    enum class ECurrency : std::uint8_t
    {
        Loop = 0,
        Vbucks = 1,
    };

    struct FCurrencyDef
    {
        ECurrency id;
        const char* key;
        bool bPurchasable;
        bool bCapped;
        bool bConvertible;
        std::int32_t weeklyCap;
    };

    // Index is the enum value. Order is fixed, telemetry reads the index.
    inline constexpr FCurrencyDef kCurrencies[] =
    {
        { ECurrency::Loop,   "loop",   false, true,  true,  7500 },
        { ECurrency::Vbucks, "vbucks", true,  false, false, 0 },
    };

    inline constexpr std::int32_t kConvertThreshold = 1000;
    inline constexpr std::int32_t kConvertPayoutNumerator = 100;
    inline constexpr std::int32_t kConvertPayoutDenominator = 1000;

    const FCurrencyDef& Describe(ECurrency currency);
    bool IsPurchasable(ECurrency currency);
    bool IsCapped(ECurrency currency);
    std::int32_t WeeklyCap(ECurrency currency);

    // Payout of a Loop conversion in V-Bucks, floored, zero under threshold.
    std::int32_t PayoutForLoop(std::int32_t loopAmount);
}
