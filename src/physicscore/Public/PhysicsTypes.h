// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

#include <cmath>

namespace ath
{
	struct alignas(16) FVec3
	{
		float X = 0.f, Y = 0.f, Z = 0.f, W = 0.f;

		[[nodiscard]] FVec3 operator+(const FVec3& O) const { return {X + O.X, Y + O.Y, Z + O.Z, 0.f}; }
		[[nodiscard]] FVec3 operator-(const FVec3& O) const { return {X - O.X, Y - O.Y, Z - O.Z, 0.f}; }
		[[nodiscard]] FVec3 operator*(float S) const { return {X * S, Y * S, Z * S, 0.f}; }
		[[nodiscard]] float Dot(const FVec3& O) const { return X * O.X + Y * O.Y + Z * O.Z; }
		[[nodiscard]] float LengthSquared() const { return Dot(*this); }
		[[nodiscard]] float Length() const { return std::sqrt(LengthSquared()); }

		// Returns the zero vector for inputs shorter than 1e-6 so callers never divide by a denormal.
		[[nodiscard]] FVec3 GetSafeNormal() const
		{
			const float L = Length();
			return L > 1e-6f ? (*this) * (1.0f / L) : FVec3{};
		}
	};

	struct FAabb
	{
		FVec3 Min;
		FVec3 Max;

		[[nodiscard]] bool Overlaps(const FAabb& O) const
		{
			return Min.X <= O.Max.X && Max.X >= O.Min.X && Min.Y <= O.Max.Y && Max.Y >= O.Min.Y && Min.Z <= O.Max.Z && Max.Z >= O.Min.Z;
		}
	};

	// Layer indices are bit positions in FRigidBody::QueryMask and in the per-scene collision matrix.
	enum EPhysLayer : uint8
	{
		PHYS_LAYER_STATIC = 0,
		PHYS_LAYER_DYNAMIC = 1,
		PHYS_LAYER_CHARACTER = 2,
		PHYS_LAYER_PROJECTILE = 3,
		PHYS_LAYER_TRIGGER = 4,
		PHYS_LAYER_DEBRIS = 5,
		PHYS_LAYER_COUNT = 6,
	};

	struct FRigidBody
	{
		FVec3 Position;
		FVec3 Velocity;
		FVec3 Force;
		float InvMass = 1.f;
		float Radius = 0.5f;
		float Restitution = 0.3f;
		uint32 Id = 0;
		uint32 QueryMask = 0xFFFFFFFFu;
		uint8 Layer = PHYS_LAYER_DYNAMIC;
		bool bStatic = false;
	};

	struct FContact
	{
		uint32 A;
		uint32 B;
		FVec3 Normal;
		float Penetration;
	};

	struct FRayHit
	{
		uint32 BodyIndex = 0;
		float Distance = 0.f;
		FVec3 Point;
	};

	// Ray against a sphere body. Dir must be normalized. Rays that start inside the sphere are ignored so that
	// a body never reports a hit against itself when the origin is its own centre.
	[[nodiscard]] inline bool RaycastSphere(const FVec3& Origin, const FVec3& Dir, const FRigidBody& Body, float MaxDistance, float& OutT)
	{
		const FVec3 ToCenter = Body.Position - Origin;
		const float Along = ToCenter.Dot(Dir);
		const float CenterDistSq = ToCenter.LengthSquared();
		const float RadSq = Body.Radius * Body.Radius;
		if (CenterDistSq < RadSq || Along < 0.f)
		{
			return false;
		}
		const float PerpSq = CenterDistSq - Along * Along;
		if (PerpSq > RadSq)
		{
			return false;
		}
		const float T = Along - std::sqrt(RadSq - PerpSq);
		if (T < 0.f || T > MaxDistance)
		{
			return false;
		}
		OutT = T;
		return true;
	}
}
