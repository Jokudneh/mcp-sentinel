// Copyright (c) 2026 ath engine team
#include "OnlineSubsystem.h"

#include <cstdio>
#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr uint32 BODY_CAPACITY = 512;
		constexpr uint32 DEFAULT_TOKEN_LIFETIME_S = 3600;

		// Minimal field extractor for flat JSON objects: finds "key":"value" and copies value into Out.
		bool ExtractString(const char* Json, const char* Key, char* Out, uint32 OutSize)
		{
			char Needle[64];
			std::snprintf(Needle, sizeof(Needle), "\"%s\":\"", Key);
			const char* Start = std::strstr(Json, Needle);
			if (Start == nullptr)
			{
				return false;
			}
			Start += std::strlen(Needle);
			const char* End = std::strchr(Start, '"');
			if (End == nullptr || static_cast<uint32>(End - Start) >= OutSize)
			{
				return false;
			}
			std::memcpy(Out, Start, static_cast<SIZE_T>(End - Start));
			Out[End - Start] = '\0';
			return true;
		}

		bool ExtractUInt(const char* Json, const char* Key, uint32& Out)
		{
			char Needle[64];
			std::snprintf(Needle, sizeof(Needle), "\"%s\":", Key);
			const char* Start = std::strstr(Json, Needle);
			if (Start == nullptr)
			{
				return false;
			}
			Start += std::strlen(Needle);
			uint64 V = 0;
			bool bAny = false;
			while (*Start >= '0' && *Start <= '9')
			{
				V = V * 10 + static_cast<uint64>(*Start - '0');
				bAny = true;
				if (V > UINT32_MAX)
				{
					return false;
				}
				++Start;
			}
			Out = static_cast<uint32>(V);
			return bAny;
		}
	}

	ERESULT FOnlineSubsystem::PostWithRetry(const char* Url, const char* Body, FHttpResponse& OutResponse, uint64 NowSeconds)
	{
		(void)NowSeconds;
		if (Url == nullptr || std::strlen(Url) >= MAX_URL_BYTES || Transport == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		FBackoffState Backoff(Policy, Rng);
		const uint32 BodyBytes = Body != nullptr ? static_cast<uint32>(std::strlen(Body)) : 0;
		for (;;)
		{
			++Stats.Requests;
			OutResponse = FHttpResponse{};
			const ERESULT Net = Transport->Post(Url, Body, BodyBytes, Policy.RequestTimeoutMs, OutResponse);
			ERESULT Outcome = Net;
			if (Succeeded(Net))
			{
				Outcome = StatusToResult(OutResponse.Status);
			}
			if (Succeeded(Outcome))
			{
				return ERESULT_OK;
			}
			const bool bRetry = Net == ERESULT_TIMEOUT || (Succeeded(Net) && IsRetryableHttpStatus(OutResponse.Status));
			if (!bRetry)
			{
				++Stats.Failures;
				return Outcome;
			}
			const int32 Delay = Backoff.NextDelayMsWithHint(OutResponse.RetryAfterMs);
			if (Delay < 0)
			{
				++Stats.Failures;
				return ERESULT_TIMEOUT;
			}
			++Stats.Retries;
			UE_LOG(LogOnline, Log, "request to %s failed (%d / http %d), retrying in %d ms", Url, static_cast<int>(Net), OutResponse.Status, Delay);
			Transport->SleepMs(static_cast<uint32>(Delay));
		}
	}

	ERESULT FOnlineSubsystem::Login(const char* Endpoint, const char* DeviceId, uint64 NowSeconds)
	{
		if (Endpoint == nullptr || DeviceId == nullptr || DeviceId[0] == '\0')
		{
			return ERESULT_INVALIDARG;
		}
		std::snprintf(DeviceIdCopy, sizeof(DeviceIdCopy), "%s", DeviceId);
		char Url[MAX_URL_BYTES];
		std::snprintf(Url, sizeof(Url), "%s/v1/token", Endpoint);
		char Body[BODY_CAPACITY];
		std::snprintf(Body, sizeof(Body), "{\"grant\":\"device\",\"device\":\"%s\",\"build\":%u}", DeviceIdCopy, FBuildInfo::Packed());
		FHttpResponse Response;
		const ERESULT R = PostWithRetry(Url, Body, Response, NowSeconds);
		if (Failed(R))
		{
			return R;
		}
		if (!ExtractString(Response.Body, "access_token", Token, sizeof(Token)))
		{
			UE_LOG(LogOnline, Error, "login response had no access_token (%u bytes)", Response.BodyBytes);
			return ERESULT_CORRUPT;
		}
		uint32 Lifetime = DEFAULT_TOKEN_LIFETIME_S;
		(void)ExtractUInt(Response.Body, "expires_in", Lifetime);
		TokenExpiry = NowSeconds + Lifetime;
		return ERESULT_OK;
	}

	ERESULT FOnlineSubsystem::EnsureToken(const char* Endpoint, uint64 NowSeconds)
	{
		if (TokenExpiry > NowSeconds + TOKEN_REFRESH_MARGIN_S)
		{
			return ERESULT_OK;
		}
		if (DeviceIdCopy[0] == '\0')
		{
			return ERESULT_INVALIDARG;
		}
		++Stats.TokenRefreshes;
		return Login(Endpoint, DeviceIdCopy, NowSeconds);
	}

	ERESULT FOnlineSubsystem::CreateSession(const char* Endpoint, uint32 MaxPlayers, FSessionInfo& OutSession, uint64 NowSeconds)
	{
		OutSession = FSessionInfo{};
		if (MaxPlayers == 0 || MaxPlayers > 128)
		{
			return ERESULT_INVALIDARG;
		}
		const ERESULT Auth = EnsureToken(Endpoint, NowSeconds);
		if (Failed(Auth))
		{
			return Auth;
		}
		char Url[MAX_URL_BYTES];
		std::snprintf(Url, sizeof(Url), "%s/v1/sessions", Endpoint);
		char Body[BODY_CAPACITY];
		std::snprintf(Body, sizeof(Body), "{\"token\":\"%s\",\"max_players\":%u,\"build\":%u}", Token, MaxPlayers, FBuildInfo::Packed());
		FHttpResponse Response;
		const ERESULT R = PostWithRetry(Url, Body, Response, NowSeconds);
		if (Failed(R))
		{
			return R;
		}
		if (!ExtractString(Response.Body, "session_id", OutSession.SessionId, sizeof(OutSession.SessionId)))
		{
			return ERESULT_CORRUPT;
		}
		OutSession.MaxPlayers = MaxPlayers;
		OutSession.BuildId = FBuildInfo::Packed();
		(void)ExtractUInt(Response.Body, "players", OutSession.CurrentPlayers);
		return ERESULT_OK;
	}

	ERESULT FOnlineSubsystem::JoinSession(const char* Endpoint, const char* SessionId, uint64 NowSeconds)
	{
		if (SessionId == nullptr || SessionId[0] == '\0')
		{
			return ERESULT_INVALIDARG;
		}
		const ERESULT Auth = EnsureToken(Endpoint, NowSeconds);
		if (Failed(Auth))
		{
			return Auth;
		}
		char Url[MAX_URL_BYTES];
		std::snprintf(Url, sizeof(Url), "%s/v1/sessions/%s/join", Endpoint, SessionId);
		char Body[BODY_CAPACITY];
		std::snprintf(Body, sizeof(Body), "{\"token\":\"%s\"}", Token);
		FHttpResponse Response;
		return PostWithRetry(Url, Body, Response, NowSeconds);
	}
}
