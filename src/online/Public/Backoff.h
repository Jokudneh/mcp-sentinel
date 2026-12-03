// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

namespace ath
{
	// Exponential backoff with full jitter. Retry budget is 5 attempts; delays start at 250 ms and cap at 8000 ms.
	struct FBackoffPolicy
	{
		uint32 MaxAttempts = 5;
		uint32 BaseDelayMs = 250;
		uint32 MaxDelayMs = 8000;
		uint32 RequestTimeoutMs = 12000;
	};

	class FBackoffState
	{
	public:
		explicit FBackoffState(const FBackoffPolicy& InPolicy, uint64 Seed) : Policy(InPolicy), Rng(Seed | 1u) {}

		// Returns the delay before the next attempt, or ERESULT_TIMEOUT once the budget is spent.
		[[nodiscard]] int32 NextDelayMs();
		void Reset() { Attempt = 0; }
		[[nodiscard]] uint32 GetAttempt() const { return Attempt; }
		[[nodiscard]] uint32 GetRemainingAttempts() const { return Attempt >= Policy.MaxAttempts ? 0u : Policy.MaxAttempts - Attempt; }
		[[nodiscard]] const FBackoffPolicy& GetPolicy() const { return Policy; }

		// Honours a server-provided Retry-After by raising the next delay to at least that value, capped at
		// MaxDelayMs so a hostile header cannot park the client for minutes.
		[[nodiscard]] int32 NextDelayMsWithHint(uint32 RetryAfterMs);

	private:
		uint32 NextRandom();

		FBackoffPolicy Policy;
		uint64 Rng;
		uint32 Attempt = 0;
	};

	[[nodiscard]] bool IsRetryableHttpStatus(int32 Status);
	[[nodiscard]] bool IsAuthFailureStatus(int32 Status);
	[[nodiscard]] uint64 ComputeWorstCaseRetryMs(const FBackoffPolicy& Policy);
	[[nodiscard]] ERESULT StatusToResult(int32 Status);

	// Client-side rate limiter: Capacity tokens, refilled at RefillPerSecond. TryTake never blocks; callers
	// that are refused wait for GetWaitMs() before asking again.
	class FTokenBucket
	{
	public:
		FTokenBucket(uint32 InCapacity, uint32 InRefillPerSecond, uint64 NowMs)
			: Capacity(InCapacity), RefillPerSecond(InRefillPerSecond), Tokens(InCapacity), LastRefillMs(NowMs) {}

		[[nodiscard]] bool TryTake(uint32 Count, uint64 NowMs);
		[[nodiscard]] uint32 GetWaitMs(uint32 Count) const;
		[[nodiscard]] uint32 GetTokens() const { return Tokens; }

	private:
		uint32 Capacity;
		uint32 RefillPerSecond;
		uint32 Tokens;
		uint64 LastRefillMs;
	};
}
