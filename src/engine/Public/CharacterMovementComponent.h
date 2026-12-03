// Copyright (c) 2026 ath engine team
#pragma once

#include "Level.h"
#include "PhysScene.h"

namespace ath
{
	enum class EMovementMode : uint8
	{
		None,
		Walking,
		Falling,
		Flying,
		Swimming,
	};

	// Tunables in centimetres and seconds. Defaults match BaseGame.ini; designers override per archetype.
	struct FMovementParams
	{
		float MaxWalkSpeed = 600.f;
		float MaxAcceleration = 2048.f;
		float BrakingDeceleration = 2048.f;
		float GroundFriction = 8.f;
		float JumpZVelocity = 420.f;
		float GravityZ = -980.665f;
		float AirControl = 0.35f;
		float MaxStepHeight = 45.f;
		float WalkableFloorCos = 0.7071f;
		float TerminalVelocity = 4000.f;
		float CapsuleRadius = 34.f;
		float CapsuleHalfHeight = 88.f;
	};

	// Owned by exactly one AActor; Tick is driven by the owner. Reads the world only through IPhysScene,
	// so it works unchanged against Chaos and against the reference scene.
	class UCharacterMovementComponent : public UObject
	{
	public:
		void Initialize(AActor* InOwner, IPhysScene* InScene);

		void AddInputVector(const FVec3& WorldDirection, float Scale = 1.0f);
		void Jump();
		void StopJumping() { bJumpRequested = false; }
		void SetMovementMode(EMovementMode Mode);
		void Tick(float DeltaSeconds);

		[[nodiscard]] EMovementMode GetMovementMode() const { return Mode; }
		[[nodiscard]] bool IsMovingOnGround() const { return Mode == EMovementMode::Walking; }
		[[nodiscard]] bool IsFalling() const { return Mode == EMovementMode::Falling; }
		[[nodiscard]] float GetSpeed2D() const;
		[[nodiscard]] const FMovementParams& GetParams() const { return Params; }
		[[nodiscard]] FMovementParams& GetMutableParams() { return Params; }
		[[nodiscard]] uint32 GetJumpCount() const { return JumpCount; }

	private:
		void TickWalking(float Dt);
		void TickFalling(float Dt);
		[[nodiscard]] bool FindFloor(float& OutFloorZ, FVec3& OutNormal) const;
		void ApplyFriction(float Dt, float Friction, float Braking);

		AActor* Owner = nullptr;
		IPhysScene* Scene = nullptr;
		FMovementParams Params;
		FVec3 PendingInput;
		EMovementMode Mode = EMovementMode::Falling;
		bool bJumpRequested = false;
		uint32 JumpCount = 0;
		float TimeInAir = 0.f;
	};
}
