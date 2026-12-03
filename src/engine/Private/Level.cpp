// Copyright (c) 2026 ath engine team
#include "Level.h"

#include <cmath>
#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	ERESULT ULevel::AddActor(AActor* Actor)
	{
		if (Actor == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Actor->OwningLevel != nullptr)
		{
			UE_LOG(LogWorld, Warning, "actor %s already belongs to level %s", *Actor->GetName(), *PackageName);
			return ERESULT_BUSY;
		}
		if (Actors.Num() >= static_cast<int32>(MAX_ACTORS))
		{
			return ERESULT_OVERFLOW;
		}
		Actor->OwningLevel = this;
		Actors.Add(Actor);
		// Actors added to a level that is already visible start playing on the next TickActors slice.
		if (State == ELevelState::Visible)
		{
			++PendingBeginPlay;
		}
		return ERESULT_OK;
	}

	ERESULT ULevel::RemoveActor(AActor* Actor)
	{
		if (Actor == nullptr || Actor->OwningLevel != this)
		{
			return ERESULT_NOTFOUND;
		}
		for (int32 i = 0; i < Actors.Num(); ++i)
		{
			if (Actors[i] != Actor)
			{
				continue;
			}
			if (Actor->bBegunPlay)
			{
				Actor->EndPlay();
				Actor->bBegunPlay = false;
			}
			Actor->OwningLevel = nullptr;
			Actors.RemoveAtSwap(i);
			// Keep the tick cursor valid after the swap moved the last actor into slot i.
			if (TickCursor > static_cast<uint32>(Actors.Num()))
			{
				TickCursor = 0;
			}
			return ERESULT_OK;
		}
		return ERESULT_NOTFOUND;
	}

	AActor* ULevel::FindActorByName(const char* Name) const
	{
		if (Name == nullptr)
		{
			return nullptr;
		}
		for (AActor* Actor : Actors)
		{
			if (std::strcmp(*Actor->GetName(), Name) == 0)
			{
				return Actor;
			}
		}
		return nullptr;
	}

	uint32 ULevel::GetActorsInRadius(const FVec3& Center, float Radius, AActor** Out, uint32 MaxResults) const
	{
		const float RadiusSq = Radius * Radius;
		uint32 N = 0;
		for (AActor* Actor : Actors)
		{
			if (N == MaxResults)
			{
				break;
			}
			if (Actor->DistanceSquaredTo(Center) <= RadiusSq)
			{
				Out[N++] = Actor;
			}
		}
		return N;
	}

	ERESULT ULevel::SetState(ELevelState NewState)
	{
		if (NewState == State)
		{
			return ERESULT_OK;
		}
		const int32 From = static_cast<int32>(State);
		const int32 To = static_cast<int32>(NewState);
		if (To - From != 1 && From - To != 1)
		{
			UE_LOG(LogWorld, Error, "level %s: illegal state jump %d -> %d", *PackageName, From, To);
			return ERESULT_INVALIDARG;
		}
		if (NewState == ELevelState::Visible)
		{
			PendingBeginPlay = static_cast<uint32>(Actors.Num());
		}
		else if (State == ELevelState::Visible)
		{
			for (AActor* Actor : Actors)
			{
				if (Actor->bBegunPlay)
				{
					Actor->EndPlay();
					Actor->bBegunPlay = false;
				}
			}
			PendingBeginPlay = 0;
		}
		State = NewState;
		UE_LOG(LogWorld, Verbose, "level %s -> state %d with %d actors", *PackageName, To, Actors.Num());
		return ERESULT_OK;
	}

	void ULevel::TickActors(float DeltaSeconds)
	{
		if (State != ELevelState::Visible || Actors.IsEmpty())
		{
			return;
		}
		// Round-robin slices: at most TICK_ACTORS_PER_SLICE actors per call so a 65536 actor level cannot
		// blow the frame budget; skipped actors get a proportionally larger delta on their turn.
		const uint32 Count = static_cast<uint32>(Actors.Num());
		const uint32 Slice = Count < TICK_ACTORS_PER_SLICE ? Count : TICK_ACTORS_PER_SLICE;
		const float SliceDelta = Count > Slice ? DeltaSeconds * static_cast<float>(Count) / static_cast<float>(Slice) : DeltaSeconds;
		if (TickCursor >= Count)
		{
			TickCursor = 0;
		}
		for (uint32 n = 0; n < Slice; ++n)
		{
			AActor* Actor = Actors[static_cast<int32>(TickCursor)];
			TickCursor = (TickCursor + 1) % Count;
			if (!Actor->bBegunPlay)
			{
				Actor->bBegunPlay = true;
				Actor->BeginPlay();
				if (PendingBeginPlay > 0)
				{
					--PendingBeginPlay;
				}
			}
			if (Actor->bTickEnabled && !Actor->HasAnyFlags(RF_PendingKill))
			{
				Actor->Tick(SliceDelta);
			}
		}
	}

	FAabb ULevel::ComputeBounds() const
	{
		FAabb Box;
		if (Actors.IsEmpty())
		{
			return Box;
		}
		Box.Min = Box.Max = Actors[0]->Location;
		for (AActor* Actor : Actors)
		{
			const FVec3& P = Actor->Location;
			Box.Min.X = P.X < Box.Min.X ? P.X : Box.Min.X;
			Box.Min.Y = P.Y < Box.Min.Y ? P.Y : Box.Min.Y;
			Box.Min.Z = P.Z < Box.Min.Z ? P.Z : Box.Min.Z;
			Box.Max.X = P.X > Box.Max.X ? P.X : Box.Max.X;
			Box.Max.Y = P.Y > Box.Max.Y ? P.Y : Box.Max.Y;
			Box.Max.Z = P.Z > Box.Max.Z ? P.Z : Box.Max.Z;
		}
		return Box;
	}

	void ULevel::AddReferencedObjects(TArray<UObject*>& OutRefs) const
	{
		for (AActor* Actor : Actors)
		{
			OutRefs.Add(Actor);
		}
	}

	void ULevel::BeginDestroy()
	{
		for (AActor* Actor : Actors)
		{
			if (Actor->bBegunPlay)
			{
				Actor->EndPlay();
				Actor->bBegunPlay = false;
			}
			Actor->OwningLevel = nullptr;
		}
		Actors.Reset();
		State = ELevelState::Unloaded;
	}
}
