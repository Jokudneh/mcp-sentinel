// Copyright (c) 2026 ath engine team
#pragma once

#include "PhysicsTypes.h"
#include "Containers/Array.h"

namespace ath
{
	// Sweep-and-prune broadphase on the X axis followed by a sequential-impulse solver.
	// Bodies are stored by value; indices stay stable until RemoveBody, which swaps with the last element.
	class FChaosSolver
	{
	public:
		static constexpr uint32 MAX_BODIES = 32768;
		static constexpr uint32 SOLVER_ITERATIONS = 8;
		static constexpr float FIXED_STEP = 1.0f / 120.0f;
		static constexpr float MAX_LINEAR_SPEED = 400.0f;
		static constexpr float BAUMGARTE = 0.2f;
		static constexpr float PENETRATION_SLOP = 0.005f;

		[[nodiscard]] ERESULT AddBody(const FRigidBody& Body, uint32& OutIndex);
		[[nodiscard]] ERESULT RemoveBody(uint32 Index);
		void Step(float DeltaSeconds);

		[[nodiscard]] uint32 GetBodyCount() const { return static_cast<uint32>(Bodies.Num()); }
		[[nodiscard]] uint32 GetContactCount() const { return static_cast<uint32>(Contacts.Num()); }
		[[nodiscard]] const FRigidBody& GetBody(uint32 Index) const { return Bodies[static_cast<int32>(Index)]; }
		[[nodiscard]] FRigidBody& GetMutableBody(uint32 Index) { return Bodies[static_cast<int32>(Index)]; }
		[[nodiscard]] const FContact& GetContact(uint32 Index) const { return Contacts[static_cast<int32>(Index)]; }

		// Instantaneous change of momentum; ignored for static bodies. Applied on the next Step.
		void AddImpulse(uint32 Index, const FVec3& Impulse)
		{
			FRigidBody& B = Bodies[static_cast<int32>(Index)];
			if (!B.bStatic)
			{
				B.Velocity = B.Velocity + Impulse * B.InvMass;
			}
		}

		[[nodiscard]] float GetAccumulator() const { return Accumulator; }

		// Sum of 0.5 * m * v^2 over dynamic bodies; the solver tests assert this never grows across a step
		// without external impulses (restitution above 1.0 is rejected for that reason).
		[[nodiscard]] float ComputeKineticEnergy() const
		{
			float Energy = 0.f;
			for (const FRigidBody& B : Bodies)
			{
				if (!B.bStatic && B.InvMass > 0.f)
				{
					Energy += 0.5f * B.Velocity.LengthSquared() / B.InvMass;
				}
			}
			return Energy;
		}

	private:
		void Integrate(float Dt);
		void BuildContacts();
		void SolveContacts(float Dt);

		TArray<FRigidBody> Bodies;
		TArray<FContact> Contacts;
		TArray<uint32> SortedByX;
		float Accumulator = 0.f;
	};
}
