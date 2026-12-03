// Copyright (c) 2026 ath engine team
#pragma once

#include "ChaosSolver.h"
#include "PhysScene.h"

namespace ath
{
	// IPhysScene backed by FChaosSolver. Contact begin/end events are derived by diffing the sorted pair set
	// of consecutive solver steps, so they are stable across the 120 Hz substeps.
	class FChaosScene final : public IPhysScene
	{
	public:
		static constexpr uint32 MAX_EVENTS_PER_FRAME = 2048;
		static constexpr uint32 MAX_TRACKED_PAIRS = 8192;

		ERESULT Spawn(const FRigidBody& Body, uint32& OutIndex) override;
		void Simulate(float DeltaSeconds) override;
		bool Raycast(const FVec3& Origin, const FVec3& Direction, float MaxDistance, uint32 Mask, FRayHit& OutHit) const override;
		uint32 OverlapSphere(const FVec3& Center, float Radius, uint32 Mask, uint32* OutIndices, uint32 MaxResults) const override;
		uint32 GetBodyCount() const override { return Solver.GetBodyCount(); }
		const FRigidBody* GetBody(uint32 Index) const override { return Index < Solver.GetBodyCount() ? &Solver.GetBody(Index) : nullptr; }
		uint32 DrainEvents(FPhysEvent* Out, uint32 MaxEvents) override;

		void ApplyImpulse(uint32 Index, const FVec3& Impulse);
		// Scale 1.0 is the solver's native gravity; 0 gives weightless bodies and negative values invert gravity.
		// The scale is applied as an extra force on the following Simulate call, never to static bodies.
		void SetGravityScale(float Scale) { GravityScale = Scale; }
		[[nodiscard]] bool IsAtRest(float EnergyThreshold = 0.01f) const { return Solver.ComputeKineticEnergy() < EnergyThreshold; }
		[[nodiscard]] uint32 GetContactCount() const { return Solver.GetContactCount(); }
		// Frames the scene has been fully at rest; the world uses this to decide when to stop simulating a chunk.
		[[nodiscard]] uint64 GetStepsSinceMovement() const { return StepsSinceMovement; }
		[[nodiscard]] bool WasActiveLastStep() const { return StepsSinceMovement == 0; }
		[[nodiscard]] FChaosSolver& GetSolverRef() { return Solver; }
		[[nodiscard]] float GetGravityScale() const { return GravityScale; }
		[[nodiscard]] FChaosSolver& GetSolver() { return Solver; }
		[[nodiscard]] uint64 GetStepCount() const { return StepCount; }
		[[nodiscard]] uint32 GetTrackedPairCount() const { return static_cast<uint32>(PreviousPairs.Num()); }
		[[nodiscard]] uint32 GetPendingEventCount() const { return static_cast<uint32>(Events.Num()); }

		// Drops queued events and the pair history; the next Simulate then reports every live contact as new.
		void ResetEventState();

		// Total kinetic energy of the dynamic bodies, forwarded for the physics debug overlay.
		[[nodiscard]] float GetKineticEnergy() const { return Solver.ComputeKineticEnergy(); }

	private:
		static uint64 PairKey(uint32 A, uint32 B) { return A < B ? (static_cast<uint64>(A) << 32) | B : (static_cast<uint64>(B) << 32) | A; }

		void DiffContacts();

		FChaosSolver Solver;
		TArray<uint64> PreviousPairs;
		TArray<uint64> CurrentPairs;
		TArray<FPhysEvent> Events;
		float GravityScale = 1.0f;
		uint64 StepCount = 0;
		uint64 StepsSinceMovement = 0;
	};
}
