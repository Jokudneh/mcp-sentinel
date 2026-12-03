// Copyright (c) 2026 ath engine team
#include "ChaosSolver.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr float GRAVITY_Y = -9.80665f;
		constexpr uint32 MAX_STEPS_PER_FRAME = 8;

		ATH_FORCEINLINE float Clamp(float V, float Lo, float Hi) { return V < Lo ? Lo : (V > Hi ? Hi : V); }

		ATH_FORCEINLINE FAabb BoundsOf(const FRigidBody& B)
		{
			const FVec3 R{B.Radius, B.Radius, B.Radius, 0.f};
			return FAabb{B.Position - R, B.Position + R};
		}
	}

	ERESULT FChaosSolver::AddBody(const FRigidBody& Body, uint32& OutIndex)
	{
		if (Bodies.Num() >= static_cast<int32>(MAX_BODIES))
		{
			return ERESULT_OVERFLOW;
		}
		if (!(Body.Radius > 0.f) || !std::isfinite(Body.Position.X) || !std::isfinite(Body.Position.Y) || !std::isfinite(Body.Position.Z))
		{
			return ERESULT_INVALIDARG;
		}
		FRigidBody Copy = Body;
		if (Copy.bStatic)
		{
			Copy.InvMass = 0.f;
		}
		OutIndex = static_cast<uint32>(Bodies.Add(Copy));
		SortedByX.Add(OutIndex);
		return ERESULT_OK;
	}

	ERESULT FChaosSolver::RemoveBody(uint32 Index)
	{
		if (Index >= static_cast<uint32>(Bodies.Num()))
		{
			return ERESULT_NOTFOUND;
		}
		const uint32 Last = static_cast<uint32>(Bodies.Num()) - 1;
		Bodies.RemoveAtSwap(static_cast<int32>(Index));
		// SortedByX holds indices; drop the removed index and rename the moved one.
		for (int32 i = SortedByX.Num() - 1; i >= 0; --i)
		{
			if (SortedByX[i] == Index)
			{
				SortedByX.RemoveAtSwap(i);
			}
		}
		if (Index != Last)
		{
			for (uint32& S : SortedByX)
			{
				if (S == Last)
				{
					S = Index;
				}
			}
		}
		return ERESULT_OK;
	}

	void FChaosSolver::Integrate(float Dt)
	{
		for (FRigidBody& B : Bodies)
		{
			if (B.bStatic)
			{
				continue;
			}
			B.Velocity.X += B.Force.X * B.InvMass * Dt;
			B.Velocity.Y += (B.Force.Y * B.InvMass + GRAVITY_Y) * Dt;
			B.Velocity.Z += B.Force.Z * B.InvMass * Dt;
			const float Speed = std::sqrt(B.Velocity.Dot(B.Velocity));
			if (Speed > MAX_LINEAR_SPEED)
			{
				B.Velocity = B.Velocity * (MAX_LINEAR_SPEED / Speed);
			}
			B.Position = B.Position + B.Velocity * Dt;
			B.Force = FVec3{};
		}
	}

	void FChaosSolver::BuildContacts()
	{
		Contacts.Empty();
		// Insertion sort: the order is nearly sorted frame to frame, so this is O(n) in the common case.
		for (int32 i = 1; i < SortedByX.Num(); ++i)
		{
			const uint32 Key = SortedByX[i];
			const float KeyX = Bodies[static_cast<int32>(Key)].Position.X - Bodies[static_cast<int32>(Key)].Radius;
			int32 j = i - 1;
			while (j >= 0)
			{
				const FRigidBody& Other = Bodies[static_cast<int32>(SortedByX[j])];
				if (Other.Position.X - Other.Radius <= KeyX)
				{
					break;
				}
				SortedByX[j + 1] = SortedByX[j];
				--j;
			}
			SortedByX[j + 1] = Key;
		}

		for (int32 i = 0; i < SortedByX.Num(); ++i)
		{
			const FRigidBody& A = Bodies[static_cast<int32>(SortedByX[i])];
			const FAabb BoxA = BoundsOf(A);
			for (int32 j = i + 1; j < SortedByX.Num(); ++j)
			{
				const FRigidBody& B = Bodies[static_cast<int32>(SortedByX[j])];
				if (B.Position.X - B.Radius > BoxA.Max.X)
				{
					break;
				}
				if (A.bStatic && B.bStatic)
				{
					continue;
				}
				if (!BoxA.Overlaps(BoundsOf(B)))
				{
					continue;
				}
				const FVec3 D = B.Position - A.Position;
				const float DistSq = D.Dot(D);
				const float RadSum = A.Radius + B.Radius;
				if (DistSq >= RadSum * RadSum)
				{
					continue;
				}
				const float Dist = std::sqrt(DistSq);
				FContact C;
				C.A = SortedByX[i];
				C.B = SortedByX[j];
				C.Normal = Dist > 1e-6f ? D * (1.0f / Dist) : FVec3{0.f, 1.f, 0.f, 0.f};
				C.Penetration = RadSum - Dist;
				Contacts.Add(C);
			}
		}
	}

	void FChaosSolver::SolveContacts(float Dt)
	{
		for (uint32 Iter = 0; Iter < SOLVER_ITERATIONS; ++Iter)
		{
			for (const FContact& C : Contacts)
			{
				FRigidBody& A = Bodies[static_cast<int32>(C.A)];
				FRigidBody& B = Bodies[static_cast<int32>(C.B)];
				const float InvSum = A.InvMass + B.InvMass;
				if (InvSum <= 0.f)
				{
					continue;
				}
				const FVec3 Rel = B.Velocity - A.Velocity;
				const float VN = Rel.Dot(C.Normal);
				const float E = A.Restitution < B.Restitution ? A.Restitution : B.Restitution;
				const float Bias = (BAUMGARTE / Dt) * Clamp(C.Penetration - PENETRATION_SLOP, 0.f, 0.5f);
				float J = -((1.0f + E) * VN) + Bias;
				J /= InvSum;
				if (J < 0.f)
				{
					continue;
				}
				const FVec3 Impulse = C.Normal * J;
				A.Velocity = A.Velocity - Impulse * A.InvMass;
				B.Velocity = B.Velocity + Impulse * B.InvMass;
			}
		}
	}

	void FChaosSolver::Step(float DeltaSeconds)
	{
		if (!(DeltaSeconds > 0.f) || !std::isfinite(DeltaSeconds))
		{
			ensure(false);
			return;
		}
		Accumulator += DeltaSeconds;
		uint32 Steps = 0;
		while (Accumulator >= FIXED_STEP && Steps < MAX_STEPS_PER_FRAME)
		{
			Integrate(FIXED_STEP);
			BuildContacts();
			SolveContacts(FIXED_STEP);
			Accumulator -= FIXED_STEP;
			++Steps;
		}
		if (Steps == MAX_STEPS_PER_FRAME)
		{
			// Spiral-of-death guard: drop the remaining debt instead of chasing it next frame.
			UE_LOG(LogTemp, Verbose, "physics dropped %.3f ms of simulation time", Accumulator * 1000.f);
			Accumulator = 0.f;
		}
	}
}
