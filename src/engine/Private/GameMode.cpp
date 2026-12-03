// Copyright (c) 2026 ath engine team
#include "GameMode.h"

#include <cmath>

#include "CoreMinimal.h"
#include "PlayerController.h"

namespace ath
{
	ERESULT AGameMode::RegisterPlayer(APlayerController* Controller)
	{
		if (Controller == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Players.Num() >= static_cast<int32>(Rules.MaxPlayers))
		{
			UE_LOG(LogWorld, Warning, "match full at %u players", Rules.MaxPlayers);
			return ERESULT_OVERFLOW;
		}
		for (APlayerController* P : Players)
		{
			if (P == Controller)
			{
				return ERESULT_BUSY;
			}
		}
		Controller->SetPlayerId(static_cast<uint32>(Players.Num()) + 1u);
		Players.Add(Controller);
		return ERESULT_OK;
	}

	void AGameMode::UnregisterPlayer(APlayerController* Controller)
	{
		for (int32 i = 0; i < Players.Num(); ++i)
		{
			if (Players[i] == Controller)
			{
				Players.RemoveAtSwap(i);
				break;
			}
		}
		for (int32 i = Respawns.Num() - 1; i >= 0; --i)
		{
			if (Respawns[i].Controller == Controller)
			{
				Respawns.RemoveAtSwap(i);
			}
		}
	}

	ERESULT AGameMode::AddSpawnPoint(const FSpawnPoint& Point)
	{
		if (SpawnPoints.Num() >= 256)
		{
			return ERESULT_OVERFLOW;
		}
		SpawnPoints.Add(Point);
		return ERESULT_OK;
	}

	void AGameMode::BeginPlay()
	{
		StateTimer = Rules.WarmupSeconds;
		State = EMatchState::WaitingToStart;
		UE_LOG(LogWorld, Log, "game mode begin: warmup %.1f s, %u spawn points", Rules.WarmupSeconds, GetSpawnPointCount());
	}

	void AGameMode::EnterState(EMatchState NewState)
	{
		State = NewState;
		switch (NewState)
		{
		case EMatchState::WaitingToStart: StateTimer = Rules.WarmupSeconds; break;
		case EMatchState::Countdown: StateTimer = Rules.CountdownSeconds; break;
		case EMatchState::InProgress: StateTimer = Rules.MatchLengthSeconds; break;
		case EMatchState::Overtime: StateTimer = Rules.OvertimeSeconds; break;
		case EMatchState::Ended: StateTimer = 0.f; break;
		}
		UE_LOG(LogWorld, Log, "match state -> %d (%.1f s)", static_cast<int>(NewState), StateTimer);
	}

	int32 AGameMode::ChooseSpawnPoint(uint32 TeamId, double NowSeconds) const
	{
		int32 Best = -1;
		double BestScore = -1.0e30;
		for (int32 i = 0; i < SpawnPoints.Num(); ++i)
		{
			const FSpawnPoint& P = SpawnPoints[i];
			if (P.TeamId != 0xFFu && P.TeamId != TeamId)
			{
				continue;
			}
			const double Idle = NowSeconds - static_cast<double>(P.LastUsedSeconds);
			if (Idle < Rules.SpawnCooldownSeconds)
			{
				continue;
			}
			// Prefer the point farthest from every living player; the score is the nearest-player distance.
			double Nearest = 1.0e9;
			for (APlayerController* C : Players)
			{
				if (C->GetPawn() != nullptr)
				{
					const double D = static_cast<double>(C->GetPawn()->DistanceSquaredTo(P.Location));
					Nearest = D < Nearest ? D : Nearest;
				}
			}
			if (Nearest > BestScore)
			{
				BestScore = Nearest;
				Best = i;
			}
		}
		return Best;
	}

	void AGameMode::RequestRespawn(APlayerController* Controller, double NowSeconds)
	{
		if (Controller == nullptr || State == EMatchState::Ended)
		{
			return;
		}
		for (const FRespawnEntry& E : Respawns)
		{
			if (E.Controller == Controller)
			{
				return;
			}
		}
		Respawns.Add(FRespawnEntry{Controller, NowSeconds + Rules.RespawnDelaySeconds});
	}

	void AGameMode::ProcessRespawns(double NowSeconds)
	{
		for (int32 i = Respawns.Num() - 1; i >= 0; --i)
		{
			if (Respawns[i].ReadyAt > NowSeconds)
			{
				continue;
			}
			APlayerController* C = Respawns[i].Controller;
			const int32 Point = ChooseSpawnPoint(C->TeamId, NowSeconds);
			if (Point < 0)
			{
				// Every point is cooling down; retry on the next tick rather than dropping the request.
				continue;
			}
			FSpawnPoint& P = SpawnPoints[Point];
			P.LastUsedSeconds = static_cast<float>(NowSeconds);
			if (C->GetPawn() != nullptr)
			{
				C->GetPawn()->Location = P.Location;
				C->GetPawn()->YawDegrees = P.YawDegrees;
				C->GetPawn()->Velocity = FVec3{};
			}
			Respawns.RemoveAtSwap(i);
		}
	}

	void AGameMode::Tick(float DeltaSeconds)
	{
		WorldSeconds += DeltaSeconds;
		ProcessRespawns(WorldSeconds);
		switch (State)
		{
		case EMatchState::WaitingToStart:
			StateTimer -= DeltaSeconds;
			if (GetPlayerCount() >= Rules.MinPlayersToStart && StateTimer <= 0.f)
			{
				EnterState(EMatchState::Countdown);
			}
			else if (StateTimer < 0.f)
			{
				StateTimer = 0.f;
			}
			break;
		case EMatchState::Countdown:
			StateTimer -= DeltaSeconds;
			if (GetPlayerCount() < Rules.MinPlayersToStart)
			{
				EnterState(EMatchState::WaitingToStart);
			}
			else if (StateTimer <= 0.f)
			{
				EnterState(EMatchState::InProgress);
			}
			break;
		case EMatchState::InProgress:
			StateTimer -= DeltaSeconds;
			if (StateTimer <= 0.f)
			{
				EnterState(Rules.OvertimeSeconds > 0.f ? EMatchState::Overtime : EMatchState::Ended);
			}
			break;
		case EMatchState::Overtime:
			StateTimer -= DeltaSeconds;
			if (StateTimer <= 0.f)
			{
				EnterState(EMatchState::Ended);
			}
			break;
		case EMatchState::Ended:
			break;
		}
	}
}
