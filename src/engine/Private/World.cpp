// Copyright (c) 2026 ath engine team
#include "World.h"

#include <chrono>
#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr float MAX_WORLD_DELTA = 0.1f;
		constexpr uint32 MAX_PENDING_DESTROY = 4096;
		constexpr uint32 SPAWN_NAME_BYTES = 96;

		double SteadyMillis()
		{
			using namespace std::chrono;
			return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
		}
	}

	UWorld::UWorld()
	{
		Physics = new FPhysScene();
		verify(Succeeded(Streaming.Reserve(MAX_STREAMING_LEVELS)));
	}

	UWorld::~UWorld()
	{
		delete Physics;
		Physics = nullptr;
	}

	void UWorld::SetPhysicsScene(IPhysScene* Scene)
	{
		check(!bTicking);
		if (Scene == Physics)
		{
			return;
		}
		delete Physics;
		Physics = Scene;
	}

	ERESULT UWorld::SetPersistentLevel(ULevel* Level)
	{
		if (Level == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Persistent != nullptr)
		{
			return ERESULT_BUSY;
		}
		Persistent = Level;
		const ERESULT R = Level->SetState(ELevelState::Loading);
		if (Failed(R))
		{
			Persistent = nullptr;
			return R;
		}
		verify(Succeeded(Level->SetState(ELevelState::Loaded)));
		verify(Succeeded(Level->SetState(ELevelState::Visible)));
		++Stats.LevelsLoaded;
		return ERESULT_OK;
	}

	ERESULT UWorld::AddStreamingLevel(ULevel* Level)
	{
		if (Level == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Streaming.Num() >= static_cast<int32>(MAX_STREAMING_LEVELS))
		{
			UE_LOG(LogWorld, Error, "streaming level cap %u reached", MAX_STREAMING_LEVELS);
			return ERESULT_OVERFLOW;
		}
		for (ULevel* Existing : Streaming)
		{
			if (Existing == Level)
			{
				return ERESULT_BUSY;
			}
		}
		Streaming.Add(Level);
		++Stats.LevelsLoaded;
		return ERESULT_OK;
	}

	ERESULT UWorld::SpawnActor(const char* Name, const FVec3& Location, AActor*& OutActor)
	{
		OutActor = nullptr;
		if (Persistent == nullptr)
		{
			return ERESULT_NOTFOUND;
		}
		if (Name == nullptr || Name[0] == '\0')
		{
			return ERESULT_INVALIDARG;
		}
		AActor* Actor = NewObject<AActor>(Name);
		if (Actor == nullptr)
		{
			return ERESULT_OUTOFMEMORY;
		}
		Actor->Location = Location;
		const ERESULT R = Persistent->AddActor(Actor);
		if (Failed(R))
		{
			Actor->SetFlags(RF_PendingKill);
			return R;
		}
		OutActor = Actor;
		++Stats.ActorsSpawned;
		return ERESULT_OK;
	}

	void UWorld::DestroyActor(AActor* Actor)
	{
		if (Actor == nullptr || Actor->HasAnyFlags(RF_PendingKill))
		{
			return;
		}
		Actor->SetFlags(RF_PendingKill);
		if (PendingDestroy.Num() >= static_cast<int32>(MAX_PENDING_DESTROY))
		{
			// The queue is only drained between frames; at the cap the actor is detached immediately instead.
			ULevel* Level = Actor->GetLevel();
			if (Level != nullptr)
			{
				(void)Level->RemoveActor(Actor);
			}
			return;
		}
		PendingDestroy.Add(Actor);
	}

	void UWorld::FlushPendingDestroys()
	{
		for (AActor* Actor : PendingDestroy)
		{
			ULevel* Level = Actor->GetLevel();
			if (Level != nullptr)
			{
				(void)Level->RemoveActor(Actor);
			}
			++Stats.ActorsDestroyed;
		}
		PendingDestroy.Empty();
	}

	void UWorld::SetTimeDilation(float Dilation)
	{
		if (!std::isfinite(Dilation))
		{
			return;
		}
		TimeDilation = Dilation < MIN_TIME_DILATION ? MIN_TIME_DILATION : (Dilation > MAX_TIME_DILATION ? MAX_TIME_DILATION : Dilation);
	}

	void UWorld::TickLevels(float Dt)
	{
		if (Persistent != nullptr)
		{
			Persistent->TickActors(Dt);
		}
		for (ULevel* Level : Streaming)
		{
			Level->TickActors(Dt);
		}
	}

	void UWorld::Tick(float DeltaSeconds)
	{
		check(!bTicking);
		const double Start = SteadyMillis();
		bTicking = true;
		float Dt = DeltaSeconds > MAX_WORLD_DELTA ? MAX_WORLD_DELTA : (DeltaSeconds < 0.f ? 0.f : DeltaSeconds);
		UnpausedSeconds += Dt;
		if (!bPaused)
		{
			Dt *= TimeDilation;
			TimeSeconds += Dt;
			// PrePhysics: actors apply input and forces. DuringPhysics: scene steps. PostPhysics: actors read results.
			TickLevels(Dt);
			if (Physics != nullptr)
			{
				Physics->Simulate(Dt);
				FPhysEvent Events[64];
				const uint32 N = Physics->DrainEvents(Events, 64);
				for (uint32 i = 0; i < N; ++i)
				{
					UE_LOG(LogPhysics, VeryVerbose, "phys event %d between %u and %u", static_cast<int>(Events[i].Type), Events[i].BodyA, Events[i].BodyB);
				}
			}
		}
		bTicking = false;
		FlushPendingDestroys();
		++Stats.FramesTicked;
		Stats.LastTickMs = SteadyMillis() - Start;
	}

	void UWorld::AddReferencedObjects(TArray<UObject*>& OutRefs) const
	{
		if (Persistent != nullptr)
		{
			OutRefs.Add(Persistent);
		}
		for (ULevel* Level : Streaming)
		{
			OutRefs.Add(Level);
		}
		for (AActor* Actor : PendingDestroy)
		{
			OutRefs.Add(Actor);
		}
	}
}
