// Copyright (c) 2026 ath engine team
#include "../Public/Currencies.h"

#include <cstddef>

namespace ath::economy
{
    namespace
    {
        constexpr std::size_t kCurrencyCount = sizeof(kCurrencies) / sizeof(kCurrencies[0]);

        const FCurrencyDef& Fallback()
        {
            return kCurrencies[0];
        }
    }

    const FCurrencyDef& Describe(ECurrency currency)
    {
        const std::size_t index = static_cast<std::size_t>(currency);
        if (index >= kCurrencyCount)
        {
            return Fallback();
        }
        return kCurrencies[index];
    }

    bool IsPurchasable(ECurrency currency)
    {
        return Describe(currency).bPurchasable;
    }

    bool IsCapped(ECurrency currency)
    {
        return Describe(currency).bCapped;
    }

    std::int32_t WeeklyCap(ECurrency currency)
    {
        return Describe(currency).weeklyCap;
    }

    std::int32_t PayoutForLoop(std::int32_t loopAmount)
    {
        if (loopAmount < kConvertThreshold)
        {
            return 0;
        }
        return loopAmount * kConvertPayoutNumerator / kConvertPayoutDenominator;
    }
}
