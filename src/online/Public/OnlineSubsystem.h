// Copyright (c) 2026 ath engine team
#pragma once

#include "Backoff.h"
#include "Containers/String.h"

namespace ath
{
	struct FHttpResponse
	{
		int32 Status = 0;
		uint32 BodyBytes = 0;
		uint32 RetryAfterMs = 0;
		char Body[4096] = {};
	};

	// Blocking HTTP transport supplied by the platform layer; tests inject a scripted one.
	class IHttpTransport
	{
	public:
		virtual ~IHttpTransport() = default;
		[[nodiscard]] virtual ERESULT Post(const char* Url, const char* Body, uint32 BodyBytes, uint32 TimeoutMs, FHttpResponse& OutResponse) = 0;
		virtual void SleepMs(uint32 Ms) = 0;
	};

	struct FSessionInfo
	{
		char SessionId[48] = {};
		uint32 MaxPlayers = 0;
		uint32 CurrentPlayers = 0;
		uint32 BuildId = 0;
	};

	struct FOnlineStats
	{
		uint32 Requests = 0;
		uint32 Retries = 0;
		uint32 TokenRefreshes = 0;
		uint32 Failures = 0;
	};

	class FOnlineSubsystem
	{
	public:
		static constexpr uint32 TOKEN_REFRESH_MARGIN_S = 120;
		static constexpr uint32 MAX_URL_BYTES = 256;

		FOnlineSubsystem(IHttpTransport* InTransport, const FBackoffPolicy& InPolicy, uint64 Seed)
			: Transport(InTransport), Policy(InPolicy), Rng(Seed) {}

		[[nodiscard]] ERESULT Login(const char* Endpoint, const char* DeviceId, uint64 NowSeconds);
		[[nodiscard]] ERESULT CreateSession(const char* Endpoint, uint32 MaxPlayers, FSessionInfo& OutSession, uint64 NowSeconds);
		[[nodiscard]] ERESULT JoinSession(const char* Endpoint, const char* SessionId, uint64 NowSeconds);
		[[nodiscard]] bool IsLoggedIn(uint64 NowSeconds) const { return TokenExpiry > NowSeconds; }
		[[nodiscard]] const FOnlineStats& GetStats() const { return Stats; }

	private:
		[[nodiscard]] ERESULT PostWithRetry(const char* Url, const char* Body, FHttpResponse& OutResponse, uint64 NowSeconds);
		[[nodiscard]] ERESULT EnsureToken(const char* Endpoint, uint64 NowSeconds);

		IHttpTransport* Transport;
		FBackoffPolicy Policy;
		uint64 Rng;
		FOnlineStats Stats;
		char Token[128] = {};
		char DeviceIdCopy[64] = {};
		uint64 TokenExpiry = 0;
	};
}
