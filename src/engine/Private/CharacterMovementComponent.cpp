// Copyright (c) 2026 ath engine team
#include "CharacterMovementComponent.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		// Ground probes are cast from the capsule centre; slack keeps the character glued to slopes and stairs.
		constexpr float FLOOR_PROBE_SLACK = 2.4f;
		constexpr float MIN_TICK_SECONDS = 1.0f / 1000.0f;
		constexpr float MAX_TICK_SECONDS = 0.1f;
		constexpr float COYOTE_SECONDS = 0.12f;
		constexpr uint32 MAX_PROBE_HITS = 8;
	}

	void UCharacterMovementComponent::Initialize(AActor* InOwner, IPhysScene* InScene)
	{
		check(InOwner != nullptr);
		Owner = InOwner;
		Scene = InScene;
		Mode = EMovementMode::Falling;
		TimeInAir = 0.f;
		PendingInput = FVec3{};
	}

	void UCharacterMovementComponent::AddInputVector(const FVec3& WorldDirection, float Scale)
	{
		PendingInput = PendingInput + WorldDirection * Scale;
	}

	void UCharacterMovementComponent::Jump()
	{
		// Jump is honoured while grounded or within the coyote window after leaving a ledge.
		if (Mode == EMovementMode::Walking || (Mode == EMovementMode::Falling && TimeInAir < COYOTE_SECONDS && JumpCount == 0))
		{
			bJumpRequested = true;
		}
	}

	void UCharacterMovementComponent::SetMovementMode(EMovementMode NewMode)
	{
		if (NewMode == Mode)
		{
			return;
		}
		UE_LOG(LogWorld, VeryVerbose, "%s movement %d -> %d", Owner != nullptr ? *Owner->GetName() : "<unowned>", static_cast<int>(Mode), static_cast<int>(NewMode));
		Mode = NewMode;
		if (NewMode == EMovementMode::Walking)
		{
			JumpCount = 0;
			TimeInAir = 0.f;
			Owner->Velocity.Y = 0.f;
		}
	}

	float UCharacterMovementComponent::GetSpeed2D() const
	{
		return Owner != nullptr ? std::sqrt(Owner->Velocity.X * Owner->Velocity.X + Owner->Velocity.Z * Owner->Velocity.Z) : 0.f;
	}

	bool UCharacterMovementComponent::FindFloor(float& OutFloorZ, FVec3& OutNormal) const
	{
		if (Scene == nullptr)
		{
			return false;
		}
		const float Reach = Params.CapsuleHalfHeight + FLOOR_PROBE_SLACK + Params.MaxStepHeight;
		FRayHit Hit;
		const FVec3 Origin = Owner->Location;
		if (!Scene->Raycast(Origin, FVec3{0.f, -1.f, 0.f, 0.f}, Reach, 1u << PHYS_LAYER_STATIC, Hit))
		{
			return false;
		}
		const FRigidBody* Body = Scene->GetBody(Hit.BodyIndex);
		if (Body == nullptr)
		{
			return false;
		}
		OutNormal = (Hit.Point - Body->Position).GetSafeNormal();
		if (OutNormal.Y < Params.WalkableFloorCos)
		{
			return false;
		}
		OutFloorZ = Hit.Point.Y;
		return true;
	}

	void UCharacterMovementComponent::ApplyFriction(float Dt, float Friction, float Braking)
	{
		FVec3& V = Owner->Velocity;
		const float Speed = std::sqrt(V.X * V.X + V.Z * V.Z);
		if (Speed < 1e-3f)
		{
			V.X = V.Z = 0.f;
			return;
		}
		const float Control = Speed < Braking ? Braking : Speed;
		const float Drop = Control * Friction * Dt;
		const float NewSpeed = Speed > Drop ? Speed - Drop : 0.f;
		const float Scale = NewSpeed / Speed;
		V.X *= Scale;
		V.Z *= Scale;
	}

	void UCharacterMovementComponent::TickWalking(float Dt)
	{
		FVec3 Input = PendingInput;
		Input.Y = 0.f;
		const float InputLen = Input.Length();
		const FVec3 Wish = InputLen > 1.0f ? Input * (1.0f / InputLen) : Input;

		ApplyFriction(Dt, Params.GroundFriction, Params.BrakingDeceleration / Params.GroundFriction);
		Owner->Velocity = Owner->Velocity + Wish * (Params.MaxAcceleration * Dt);
		const float Speed = GetSpeed2D();
		if (Speed > Params.MaxWalkSpeed)
		{
			const float Scale = Params.MaxWalkSpeed / Speed;
			Owner->Velocity.X *= Scale;
			Owner->Velocity.Z *= Scale;
		}
		Owner->Location = Owner->Location + Owner->Velocity * Dt;

		float FloorZ = 0.f;
		FVec3 Normal;
		if (!FindFloor(FloorZ, Normal))
		{
			SetMovementMode(EMovementMode::Falling);
			return;
		}
		Owner->Location.Y = FloorZ + Params.CapsuleHalfHeight;
		if (bJumpRequested)
		{
			Owner->Velocity.Y = Params.JumpZVelocity;
			bJumpRequested = false;
			++JumpCount;
			SetMovementMode(EMovementMode::Falling);
		}
	}

	void UCharacterMovementComponent::TickFalling(float Dt)
	{
		TimeInAir += Dt;
		if (bJumpRequested)
		{
			Owner->Velocity.Y = Params.JumpZVelocity;
			bJumpRequested = false;
			++JumpCount;
		}
		FVec3 Input = PendingInput;
		Input.Y = 0.f;
		const float InputLen = Input.Length();
		const FVec3 Wish = InputLen > 1.0f ? Input * (1.0f / InputLen) : Input;
		Owner->Velocity = Owner->Velocity + Wish * (Params.MaxAcceleration * Params.AirControl * Dt);

		Owner->Velocity.Y += Params.GravityZ * Dt;
		if (Owner->Velocity.Y < -Params.TerminalVelocity)
		{
			Owner->Velocity.Y = -Params.TerminalVelocity;
		}
		const float PrevY = Owner->Location.Y;
		Owner->Location = Owner->Location + Owner->Velocity * Dt;

		float FloorZ = 0.f;
		FVec3 Normal;
		if (Owner->Velocity.Y <= 0.f && FindFloor(FloorZ, Normal) && Owner->Location.Y - Params.CapsuleHalfHeight <= FloorZ + FLOOR_PROBE_SLACK)
		{
			Owner->Location.Y = FloorZ + Params.CapsuleHalfHeight;
			SetMovementMode(EMovementMode::Walking);
		}
		else if (PrevY < -100000.f)
		{
			UE_LOG(LogWorld, Warning, "%s fell out of the world, zeroing velocity", *Owner->GetName());
			Owner->Velocity = FVec3{};
		}
	}

	void UCharacterMovementComponent::Tick(float DeltaSeconds)
	{
		if (Owner == nullptr)
		{
			return;
		}
		float Dt = DeltaSeconds;
		if (!(Dt > MIN_TICK_SECONDS))
		{
			return;
		}
		if (Dt > MAX_TICK_SECONDS)
		{
			Dt = MAX_TICK_SECONDS;
		}
		switch (Mode)
		{
		case EMovementMode::Walking:
			TickWalking(Dt);
			break;
		case EMovementMode::Falling:
			TickFalling(Dt);
			break;
		case EMovementMode::Flying:
			Owner->Velocity = PendingInput * Params.MaxWalkSpeed;
			Owner->Location = Owner->Location + Owner->Velocity * Dt;
			break;
		case EMovementMode::Swimming:
			ApplyFriction(Dt, Params.GroundFriction * 0.5f, Params.BrakingDeceleration);
			Owner->Velocity = Owner->Velocity + PendingInput * (Params.MaxAcceleration * 0.5f * Dt);
			Owner->Location = Owner->Location + Owner->Velocity * Dt;
			break;
		case EMovementMode::None:
			break;
		}
		PendingInput = FVec3{};
	}
}
