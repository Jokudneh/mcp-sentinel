// Copyright (c) 2026 ath engine team
#pragma once

#include "Level.h"

namespace ath
{
	class APlayerController;

	enum class EMatchState : uint8
	{
		WaitingToStart,
		Countdown,
		InProgress,
		Overtime,
		Ended,
	};

	struct FSpawnPoint
	{
		FVec3 Location;
		float YawDegrees = 0.f;
		uint32 TeamId = 0xFFu;
		float LastUsedSeconds = -1000.f;
	};

	struct FMatchRules
	{
		uint32 MinPlayersToStart = 2;
		uint32 MaxPlayers = 64;
		float WarmupSeconds = 15.f;
		float CountdownSeconds = 5.f;
		float MatchLengthSeconds = 900.f;
		float OvertimeSeconds = 120.f;
		float RespawnDelaySeconds = 4.f;
		float SpawnCooldownSeconds = 8.f;
	};

	// Server-authoritative rules object; clients only ever see its replicated state through FMatchRules snapshots.
	// All timing is in world seconds (dilated), never wall clock.
	class AGameMode : public AActor
	{
	public:
		explicit AGameMode(const FMatchRules& InRules = FMatchRules()) : Rules(InRules) {}

		[[nodiscard]] ERESULT RegisterPlayer(APlayerController* Controller);
		void UnregisterPlayer(APlayerController* Controller);
		[[nodiscard]] ERESULT AddSpawnPoint(const FSpawnPoint& Point);
		void RequestRespawn(APlayerController* Controller, double NowSeconds);

		void Tick(float DeltaSeconds) override;
		void BeginPlay() override;

		[[nodiscard]] EMatchState GetState() const { return State; }
		[[nodiscard]] uint32 GetPlayerCount() const { return static_cast<uint32>(Players.Num()); }
		[[nodiscard]] float GetRemainingSeconds() const { return StateTimer; }
		[[nodiscard]] const FMatchRules& GetRules() const { return Rules; }
		[[nodiscard]] uint32 GetSpawnPointCount() const { return static_cast<uint32>(SpawnPoints.Num()); }

	private:
		struct FRespawnEntry
		{
			APlayerController* Controller;
			double ReadyAt;
		};

		void EnterState(EMatchState NewState);
		[[nodiscard]] int32 ChooseSpawnPoint(uint32 TeamId, double NowSeconds) const;
		void ProcessRespawns(double NowSeconds);

		FMatchRules Rules;
		TArray<APlayerController*> Players;
		TArray<FSpawnPoint> SpawnPoints;
		TArray<FRespawnEntry> Respawns;
		EMatchState State = EMatchState::WaitingToStart;
		float StateTimer = 0.f;
		double WorldSeconds = 0.0;
	};
}
