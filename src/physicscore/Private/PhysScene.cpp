// Copyright (c) 2026 ath engine team
#include "PhysScene.h"

#include <cmath>
#include <cstring>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr float GRAVITY_Y = -9.80665f;
		constexpr uint32 MAX_STEPS_PER_CALL = 6;
		constexpr uint32 GRID_BUCKETS = 4096;

		ATH_FORCEINLINE uint32 CellHash(int32 X, int32 Y, int32 Z)
		{
			const uint32 H = static_cast<uint32>(X) * 73856093u ^ static_cast<uint32>(Y) * 19349663u ^ static_cast<uint32>(Z) * 83492791u;
			return H & (GRID_BUCKETS - 1);
		}

		ATH_FORCEINLINE int32 CellOf(float V)
		{
			return static_cast<int32>(std::floor(V / FPhysScene::GRID_CELL));
		}
	}

	FPhysScene::FPhysScene()
	{
		// Default matrix: everything collides except trigger-vs-trigger and debris-vs-debris.
		for (uint32 a = 0; a < PHYS_LAYER_COUNT; ++a)
		{
			CollisionMatrix[a] = (1u << PHYS_LAYER_COUNT) - 1u;
		}
		SetLayerCollision(PHYS_LAYER_TRIGGER, PHYS_LAYER_TRIGGER, false);
		SetLayerCollision(PHYS_LAYER_DEBRIS, PHYS_LAYER_DEBRIS, false);
		verify(Succeeded(Bodies.Reserve(256)));
	}

	void FPhysScene::SetLayerCollision(EPhysLayer A, EPhysLayer B, bool bCollide)
	{
		check(A < PHYS_LAYER_COUNT && B < PHYS_LAYER_COUNT);
		if (bCollide)
		{
			CollisionMatrix[A] |= 1u << B;
			CollisionMatrix[B] |= 1u << A;
		}
		else
		{
			CollisionMatrix[A] &= ~(1u << B);
			CollisionMatrix[B] &= ~(1u << A);
		}
	}

	bool FPhysScene::DoLayersCollide(uint8 A, uint8 B) const
	{
		return A < PHYS_LAYER_COUNT && B < PHYS_LAYER_COUNT && ((CollisionMatrix[A] >> B) & 1u) != 0;
	}

	ERESULT FPhysScene::Spawn(const FRigidBody& Body, uint32& OutIndex)
	{
		if (Bodies.Num() >= static_cast<int32>(MAX_BODIES))
		{
			UE_LOG(LogPhysics, Warning, "scene body cap %u reached", MAX_BODIES);
			return ERESULT_OVERFLOW;
		}
		if (!(Body.Radius > 0.f) || Body.Layer >= PHYS_LAYER_COUNT)
		{
			return ERESULT_INVALIDARG;
		}
		if (!std::isfinite(Body.Position.X) || !std::isfinite(Body.Position.Y) || !std::isfinite(Body.Position.Z))
		{
			return ERESULT_INVALIDARG;
		}
		FRigidBody Copy = Body;
		Copy.InvMass = Copy.bStatic ? 0.f : Copy.InvMass;
		OutIndex = static_cast<uint32>(Bodies.Add(Copy));
		SleepFrames.Add(0);
		return ERESULT_OK;
	}

	void FPhysScene::PushEvent(EPhysEventType Type, uint32 A, uint32 B)
	{
		if (Events.Num() >= static_cast<int32>(MAX_EVENTS))
		{
			return;
		}
		Events.Add(FPhysEvent{Type, A, B});
	}

	uint32 FPhysScene::DrainEvents(FPhysEvent* Out, uint32 MaxEvents)
	{
		const uint32 N = static_cast<uint32>(Events.Num()) < MaxEvents ? static_cast<uint32>(Events.Num()) : MaxEvents;
		for (uint32 i = 0; i < N; ++i)
		{
			Out[i] = Events[static_cast<int32>(i)];
		}
		Events.Empty();
		return N;
	}

	void FPhysScene::Step(float Dt)
	{
		// Integrate; a body whose speed stays under SLEEP_SPEED for SLEEP_FRAMES steps is put to sleep.
		for (int32 i = 0; i < Bodies.Num(); ++i)
		{
			FRigidBody& B = Bodies[i];
			if (B.bStatic)
			{
				continue;
			}
			uint32& Idle = SleepFrames[i];
			if (Idle >= SLEEP_FRAMES && B.Force.LengthSquared() == 0.f)
			{
				continue;
			}
			B.Velocity.X += B.Force.X * B.InvMass * Dt;
			B.Velocity.Y += (B.Force.Y * B.InvMass + GRAVITY_Y) * Dt;
			B.Velocity.Z += B.Force.Z * B.InvMass * Dt;
			B.Position = B.Position + B.Velocity * Dt;
			B.Force = FVec3{};
			if (B.Velocity.LengthSquared() < SLEEP_SPEED * SLEEP_SPEED)
			{
				if (++Idle == SLEEP_FRAMES)
				{
					B.Velocity = FVec3{};
					PushEvent(EPhysEventType::Sleep, static_cast<uint32>(i), static_cast<uint32>(i));
				}
			}
			else
			{
				if (Idle >= SLEEP_FRAMES)
				{
					PushEvent(EPhysEventType::Wake, static_cast<uint32>(i), static_cast<uint32>(i));
				}
				Idle = 0;
			}
		}

		// Broadphase: hash every body into a coarse grid, then test pairs that share a bucket.
		TArray<uint32> Head;
		TArray<uint32> Next;
		verify(Succeeded(Head.Reserve(GRID_BUCKETS)));
		for (uint32 b = 0; b < GRID_BUCKETS; ++b)
		{
			Head.Add(0xFFFFFFFFu);
		}
		for (int32 i = 0; i < Bodies.Num(); ++i)
		{
			const FRigidBody& B = Bodies[i];
			const uint32 Bucket = CellHash(CellOf(B.Position.X), CellOf(B.Position.Y), CellOf(B.Position.Z));
			Next.Add(Head[static_cast<int32>(Bucket)]);
			Head[static_cast<int32>(Bucket)] = static_cast<uint32>(i);
		}
		SleepingCount = 0;
		for (int32 i = 0; i < Bodies.Num(); ++i)
		{
			SleepingCount += SleepFrames[i] >= SLEEP_FRAMES ? 1u : 0u;
			FRigidBody& A = Bodies[i];
			const int32 Cx = CellOf(A.Position.X);
			const int32 Cy = CellOf(A.Position.Y);
			const int32 Cz = CellOf(A.Position.Z);
			for (int32 dx = -1; dx <= 1; ++dx)
			{
				for (int32 dy = -1; dy <= 1; ++dy)
				{
					for (int32 dz = -1; dz <= 1; ++dz)
					{
						uint32 J = Head[static_cast<int32>(CellHash(Cx + dx, Cy + dy, Cz + dz))];
						while (J != 0xFFFFFFFFu)
						{
							FRigidBody& B = Bodies[static_cast<int32>(J)];
							const uint32 Jn = Next[static_cast<int32>(J)];
							if (J > static_cast<uint32>(i) && DoLayersCollide(A.Layer, B.Layer))
							{
								const FVec3 D = B.Position - A.Position;
								const float R = A.Radius + B.Radius;
								const float DistSq = D.LengthSquared();
								if (DistSq < R * R && A.InvMass + B.InvMass > 0.f)
								{
									const float Dist = std::sqrt(DistSq);
									const FVec3 N = Dist > 1e-6f ? D * (1.0f / Dist) : FVec3{0.f, 1.f, 0.f, 0.f};
									const float Corr = (R - Dist) / (A.InvMass + B.InvMass);
									A.Position = A.Position - N * (Corr * A.InvMass);
									B.Position = B.Position + N * (Corr * B.InvMass);
									const float VN = (B.Velocity - A.Velocity).Dot(N);
									if (VN < 0.f)
									{
										const float E = A.Restitution < B.Restitution ? A.Restitution : B.Restitution;
										const FVec3 Impulse = N * (-(1.0f + E) * VN / (A.InvMass + B.InvMass));
										A.Velocity = A.Velocity - Impulse * A.InvMass;
										B.Velocity = B.Velocity + Impulse * B.InvMass;
										PushEvent(EPhysEventType::ContactBegin, static_cast<uint32>(i), J);
									}
								}
							}
							J = Jn;
						}
					}
				}
			}
		}
	}

	void FPhysScene::Simulate(float DeltaSeconds)
	{
		if (!(DeltaSeconds > 0.f) || !std::isfinite(DeltaSeconds))
		{
			ensure(false);
			return;
		}
		Accumulator += DeltaSeconds;
		uint32 Steps = 0;
		while (Accumulator >= FIXED_STEP && Steps < MAX_STEPS_PER_CALL)
		{
			Step(FIXED_STEP);
			Accumulator -= FIXED_STEP;
			++Steps;
		}
		if (Steps == MAX_STEPS_PER_CALL)
		{
			Accumulator = 0.f;
		}
	}

	bool FPhysScene::Raycast(const FVec3& Origin, const FVec3& Direction, float MaxDistance, uint32 Mask, FRayHit& OutHit) const
	{
		const FVec3 Dir = Direction.GetSafeNormal();
		if (Dir.LengthSquared() == 0.f || !(MaxDistance > 0.f))
		{
			return false;
		}
		float Best = MaxDistance;
		bool bHit = false;
		for (int32 i = 0; i < Bodies.Num(); ++i)
		{
			const FRigidBody& B = Bodies[i];
			if ((B.QueryMask & Mask) == 0)
			{
				continue;
			}
			float T = 0.f;
			if (RaycastSphere(Origin, Dir, B, Best, T) && T < Best)
			{
				Best = T;
				OutHit.BodyIndex = static_cast<uint32>(i);
				OutHit.Distance = T;
				OutHit.Point = Origin + Dir * T;
				bHit = true;
			}
		}
		return bHit;
	}

	uint32 FPhysScene::OverlapSphere(const FVec3& Center, float Radius, uint32 Mask, uint32* OutIndices, uint32 MaxResults) const
	{
		uint32 N = 0;
		for (int32 i = 0; i < Bodies.Num() && N < MaxResults; ++i)
		{
			const FRigidBody& B = Bodies[i];
			if ((B.QueryMask & Mask) == 0)
			{
				continue;
			}
			const float R = Radius + B.Radius;
			if ((B.Position - Center).LengthSquared() <= R * R)
			{
				OutIndices[N++] = static_cast<uint32>(i);
			}
		}
		return N;
	}
}
