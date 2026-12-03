// Copyright (c) 2026 ath engine team
#include "ChaosScene.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		// Insertion sort of 64-bit keys; the pair list is nearly sorted between substeps so this stays O(n).
		void SortKeys(TArray<uint64>& Keys)
		{
			for (int32 i = 1; i < Keys.Num(); ++i)
			{
				const uint64 K = Keys[i];
				int32 j = i - 1;
				while (j >= 0 && Keys[j] > K)
				{
					Keys[j + 1] = Keys[j];
					--j;
				}
				Keys[j + 1] = K;
			}
		}

		bool ContainsSorted(const TArray<uint64>& Sorted, uint64 Key)
		{
			int32 Lo = 0;
			int32 Hi = Sorted.Num() - 1;
			while (Lo <= Hi)
			{
				const int32 Mid = Lo + (Hi - Lo) / 2;
				if (Sorted[Mid] == Key)
				{
					return true;
				}
				if (Sorted[Mid] < Key)
				{
					Lo = Mid + 1;
				}
				else
				{
					Hi = Mid - 1;
				}
			}
			return false;
		}
	}

	ERESULT FChaosScene::Spawn(const FRigidBody& Body, uint32& OutIndex)
	{
		if (Body.Layer >= PHYS_LAYER_COUNT)
		{
			return ERESULT_INVALIDARG;
		}
		return Solver.AddBody(Body, OutIndex);
	}

	void FChaosScene::ApplyImpulse(uint32 Index, const FVec3& Impulse)
	{
		if (!ensureMsgf(Index < Solver.GetBodyCount(), "impulse on body %u of %u", Index, Solver.GetBodyCount()))
		{
			return;
		}
		Solver.AddImpulse(Index, Impulse);
	}

	void FChaosScene::Simulate(float DeltaSeconds)
	{
		if (!(DeltaSeconds > 0.f) || !std::isfinite(DeltaSeconds))
		{
			return;
		}
		// Gravity scale is applied as a per-frame force so that the solver's own gravity constant stays fixed.
		if (GravityScale != 1.0f)
		{
			for (uint32 i = 0; i < Solver.GetBodyCount(); ++i)
			{
				FRigidBody& B = Solver.GetMutableBody(i);
				if (!B.bStatic && B.InvMass > 0.f)
				{
					B.Force.Y += (GravityScale - 1.0f) * -9.80665f / B.InvMass;
				}
			}
		}
		Solver.Step(DeltaSeconds);
		++StepCount;
		StepsSinceMovement = IsAtRest() ? StepsSinceMovement + 1 : 0;
		DiffContacts();
	}

	void FChaosScene::DiffContacts()
	{
		CurrentPairs.Empty();
		const uint32 N = Solver.GetContactCount();
		for (uint32 i = 0; i < N && CurrentPairs.Num() < static_cast<int32>(MAX_TRACKED_PAIRS); ++i)
		{
			const FContact& C = Solver.GetContact(i);
			CurrentPairs.Add(PairKey(C.A, C.B));
		}
		SortKeys(CurrentPairs);

		for (int32 i = 0; i < CurrentPairs.Num(); ++i)
		{
			if (!ContainsSorted(PreviousPairs, CurrentPairs[i]) && Events.Num() < static_cast<int32>(MAX_EVENTS_PER_FRAME))
			{
				Events.Add(FPhysEvent{EPhysEventType::ContactBegin, static_cast<uint32>(CurrentPairs[i] >> 32), static_cast<uint32>(CurrentPairs[i])});
			}
		}
		for (int32 i = 0; i < PreviousPairs.Num(); ++i)
		{
			if (!ContainsSorted(CurrentPairs, PreviousPairs[i]) && Events.Num() < static_cast<int32>(MAX_EVENTS_PER_FRAME))
			{
				Events.Add(FPhysEvent{EPhysEventType::ContactEnd, static_cast<uint32>(PreviousPairs[i] >> 32), static_cast<uint32>(PreviousPairs[i])});
			}
		}
		PreviousPairs = CurrentPairs;
	}

	void FChaosScene::ResetEventState()
	{
		Events.Empty();
		PreviousPairs.Empty();
		CurrentPairs.Empty();
	}

	uint32 FChaosScene::DrainEvents(FPhysEvent* Out, uint32 MaxEvents)
	{
		const uint32 N = static_cast<uint32>(Events.Num()) < MaxEvents ? static_cast<uint32>(Events.Num()) : MaxEvents;
		for (uint32 i = 0; i < N; ++i)
		{
			Out[i] = Events[static_cast<int32>(i)];
		}
		Events.Empty();
		return N;
	}

	bool FChaosScene::Raycast(const FVec3& Origin, const FVec3& Direction, float MaxDistance, uint32 Mask, FRayHit& OutHit) const
	{
		const FVec3 Dir = Direction.GetSafeNormal();
		if (Dir.LengthSquared() == 0.f || !(MaxDistance > 0.f))
		{
			return false;
		}
		float Best = MaxDistance;
		bool bHit = false;
		for (uint32 i = 0; i < Solver.GetBodyCount(); ++i)
		{
			const FRigidBody& Body = Solver.GetBody(i);
			if ((Body.QueryMask & Mask) == 0)
			{
				continue;
			}
			float T = 0.f;
			if (RaycastSphere(Origin, Dir, Body, Best, T) && T < Best)
			{
				Best = T;
				OutHit.BodyIndex = i;
				OutHit.Distance = T;
				OutHit.Point = Origin + Dir * T;
				bHit = true;
			}
		}
		return bHit;
	}

	uint32 FChaosScene::OverlapSphere(const FVec3& Center, float Radius, uint32 Mask, uint32* OutIndices, uint32 MaxResults) const
	{
		uint32 Found = 0;
		for (uint32 i = 0; i < Solver.GetBodyCount() && Found < MaxResults; ++i)
		{
			const FRigidBody& Body = Solver.GetBody(i);
			if ((Body.QueryMask & Mask) == 0)
			{
				continue;
			}
			const float R = Radius + Body.Radius;
			if ((Body.Position - Center).LengthSquared() <= R * R)
			{
				OutIndices[Found++] = i;
			}
		}
		return Found;
	}
}
