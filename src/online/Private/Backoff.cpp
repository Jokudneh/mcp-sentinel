// Copyright (c) 2026 ath engine team
#include "Backoff.h"

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MAX_SHIFT = 16;
		constexpr uint64 RNG_MULTIPLIER = 0x2545F4914F6CDD1Dull;

		// Statuses that mean the request may succeed unchanged if repeated later.
		constexpr int32 RETRYABLE[] = {408, 425, 429, 500, 502, 503, 504};
		constexpr int32 AUTH_FAILURES[] = {401, 403, 407};
	}

	// xorshift64*; deterministic per seed so retry schedules can be reproduced from a log line.
	uint32 FBackoffState::NextRandom()
	{
		Rng ^= Rng >> 12;
		Rng ^= Rng << 25;
		Rng ^= Rng >> 27;
		return static_cast<uint32>((Rng * RNG_MULTIPLIER) >> 32);
	}

	int32 FBackoffState::NextDelayMs()
	{
		if (Attempt >= Policy.MaxAttempts)
		{
			UE_LOG(LogOnline, Warning, "retry budget of %u attempts exhausted", Policy.MaxAttempts);
			return ERESULT_TIMEOUT;
		}
		const uint32 Shift = Attempt < MAX_SHIFT ? Attempt : MAX_SHIFT;
		uint64 Ceiling = static_cast<uint64>(Policy.BaseDelayMs) << Shift;
		if (Ceiling > Policy.MaxDelayMs)
		{
			Ceiling = Policy.MaxDelayMs;
		}
		const uint32 Delay = Ceiling == 0 ? 0u : NextRandom() % static_cast<uint32>(Ceiling + 1);
		++Attempt;
		UE_LOG(LogOnline, Verbose, "backoff attempt %u of %u: %u ms (ceiling %llu)", Attempt, Policy.MaxAttempts, Delay, Ceiling);
		return static_cast<int32>(Delay);
	}

	int32 FBackoffState::NextDelayMsWithHint(uint32 RetryAfterMs)
	{
		const int32 Base = NextDelayMs();
		if (Base < 0)
		{
			return Base;
		}
		const uint32 Hint = RetryAfterMs > Policy.MaxDelayMs ? Policy.MaxDelayMs : RetryAfterMs;
		return static_cast<uint32>(Base) < Hint ? static_cast<int32>(Hint) : Base;
	}

	bool IsRetryableHttpStatus(int32 Status)
	{
		for (const int32 S : RETRYABLE)
		{
			if (S == Status)
			{
				return true;
			}
		}
		return false;
	}

	bool IsAuthFailureStatus(int32 Status)
	{
		for (const int32 S : AUTH_FAILURES)
		{
			if (S == Status)
			{
				return true;
			}
		}
		return false;
	}

	// Total worst-case wall time of one full retry sequence, used by callers to size their own deadlines.
	uint64 ComputeWorstCaseRetryMs(const FBackoffPolicy& Policy)
	{
		uint64 Total = 0;
		for (uint32 a = 0; a < Policy.MaxAttempts; ++a)
		{
			uint64 Ceiling = static_cast<uint64>(Policy.BaseDelayMs) << (a < MAX_SHIFT ? a : MAX_SHIFT);
			Ceiling = Ceiling > Policy.MaxDelayMs ? Policy.MaxDelayMs : Ceiling;
			Total += Ceiling + Policy.RequestTimeoutMs;
		}
		return Total;
	}

	bool FTokenBucket::TryTake(uint32 Count, uint64 NowMs)
	{
		if (NowMs > LastRefillMs)
		{
			const uint64 Added = (NowMs - LastRefillMs) * RefillPerSecond / 1000u;
			if (Added > 0)
			{
				const uint64 Total = static_cast<uint64>(Tokens) + Added;
				Tokens = Total > Capacity ? Capacity : static_cast<uint32>(Total);
				// Advance only by the time that produced whole tokens so fractional refill is not lost.
				LastRefillMs += Added * 1000u / (RefillPerSecond != 0 ? RefillPerSecond : 1u);
			}
		}
		if (Count > Tokens)
		{
			return false;
		}
		Tokens -= Count;
		return true;
	}

	uint32 FTokenBucket::GetWaitMs(uint32 Count) const
	{
		if (Count <= Tokens || RefillPerSecond == 0)
		{
			return 0;
		}
		const uint64 Missing = Count - Tokens;
		return static_cast<uint32>((Missing * 1000u + RefillPerSecond - 1) / RefillPerSecond);
	}

	// Maps an HTTP status to the ERESULT the online layer reports upward.
	ERESULT StatusToResult(int32 Status)
	{
		if (Status >= 200 && Status < 300)
		{
			return ERESULT_OK;
		}
		if (Status == 404)
		{
			return ERESULT_NOTFOUND;
		}
		if (Status == 409)
		{
			return ERESULT_BUSY;
		}
		if (Status == 413 || Status == 414)
		{
			return ERESULT_OVERFLOW;
		}
		if (IsRetryableHttpStatus(Status))
		{
			return ERESULT_TIMEOUT;
		}
		return IsAuthFailureStatus(Status) ? ERESULT_INVALIDARG : ERESULT_FAIL;
	}
}
