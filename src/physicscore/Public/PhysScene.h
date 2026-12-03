// Copyright (c) 2026 ath engine team
#pragma once

#include "PhysicsTypes.h"
#include "Containers/Array.h"

namespace ath
{
	enum class EPhysEventType : uint8
	{
		ContactBegin,
		ContactEnd,
		Wake,
		Sleep,
	};

	struct FPhysEvent
	{
		EPhysEventType Type;
		uint32 BodyA;
		uint32 BodyB;
	};

	// Backend-neutral scene. Chaos implements it for gameplay; FPhysScene below is the dependency-free
	// reference used by tools, the editor viewport and unit tests.
	class IPhysScene
	{
	public:
		virtual ~IPhysScene() = default;
		[[nodiscard]] virtual ERESULT Spawn(const FRigidBody& Body, uint32& OutIndex) = 0;
		virtual void Simulate(float DeltaSeconds) = 0;
		[[nodiscard]] virtual bool Raycast(const FVec3& Origin, const FVec3& Direction, float MaxDistance, uint32 Mask, FRayHit& OutHit) const = 0;
		[[nodiscard]] virtual uint32 OverlapSphere(const FVec3& Center, float Radius, uint32 Mask, uint32* OutIndices, uint32 MaxResults) const = 0;
		[[nodiscard]] virtual uint32 GetBodyCount() const = 0;
		[[nodiscard]] virtual const FRigidBody* GetBody(uint32 Index) const = 0;
		[[nodiscard]] virtual uint32 DrainEvents(FPhysEvent* Out, uint32 MaxEvents) = 0;
	};

	// Reference scene: semi-implicit Euler, sphere-sphere contacts found with a uniform grid, sleeping bodies.
	// Not thread safe; the owning world calls it from the game thread only.
	class FPhysScene : public IPhysScene
	{
	public:
		static constexpr uint32 MAX_BODIES = 16384;
		static constexpr float FIXED_STEP = 1.0f / 60.0f;
		static constexpr float SLEEP_SPEED = 0.05f;
		static constexpr uint32 SLEEP_FRAMES = 30;
		static constexpr float GRID_CELL = 4.0f;
		static constexpr uint32 MAX_EVENTS = 1024;

		FPhysScene();

		ERESULT Spawn(const FRigidBody& Body, uint32& OutIndex) override;
		void Simulate(float DeltaSeconds) override;
		bool Raycast(const FVec3& Origin, const FVec3& Direction, float MaxDistance, uint32 Mask, FRayHit& OutHit) const override;
		uint32 OverlapSphere(const FVec3& Center, float Radius, uint32 Mask, uint32* OutIndices, uint32 MaxResults) const override;
		uint32 GetBodyCount() const override { return static_cast<uint32>(Bodies.Num()); }
		const FRigidBody* GetBody(uint32 Index) const override { return Index < GetBodyCount() ? &Bodies[static_cast<int32>(Index)] : nullptr; }
		uint32 DrainEvents(FPhysEvent* Out, uint32 MaxEvents) override;

		// Bit L of CollisionMatrix[K] set means layer K collides with layer L. Symmetric by construction.
		void SetLayerCollision(EPhysLayer A, EPhysLayer B, bool bCollide);
		[[nodiscard]] bool DoLayersCollide(uint8 A, uint8 B) const;
		[[nodiscard]] uint32 GetSleepingCount() const { return SleepingCount; }

	private:
		void Step(float Dt);
		void PushEvent(EPhysEventType Type, uint32 A, uint32 B);

		TArray<FRigidBody> Bodies;
		TArray<uint32> SleepFrames;
		TArray<FPhysEvent> Events;
		uint32 CollisionMatrix[PHYS_LAYER_COUNT] = {};
		uint32 SleepingCount = 0;
		float Accumulator = 0.f;
	};
}
