// Copyright (c) 2026 ath engine team
#pragma once

#include "PhysicsTypes.h"

#include <cmath>

namespace ath
{
	// Column-major 4x4, matching the HLSL float4x4 uploads (mul(v, M) with row vectors in the shaders).
	struct FMatrix4
	{
		float M[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

		[[nodiscard]] static FMatrix4 Perspective(float FovYRadians, float Aspect, float NearZ, float FarZ)
		{
			FMatrix4 R;
			const float F = 1.0f / std::tan(FovYRadians * 0.5f);
			for (float& V : R.M) { V = 0.f; }
			R.M[0] = F / Aspect;
			R.M[5] = F;
			R.M[10] = FarZ / (FarZ - NearZ);
			R.M[11] = 1.0f;
			R.M[14] = -NearZ * FarZ / (FarZ - NearZ);
			return R;
		}

		[[nodiscard]] FMatrix4 operator*(const FMatrix4& O) const
		{
			FMatrix4 R;
			for (int32 c = 0; c < 4; ++c)
			{
				for (int32 r = 0; r < 4; ++r)
				{
					float S = 0.f;
					for (int32 k = 0; k < 4; ++k)
					{
						S += M[k * 4 + r] * O.M[c * 4 + k];
					}
					R.M[c * 4 + r] = S;
				}
			}
			return R;
		}

		[[nodiscard]] static FMatrix4 LookAt(const FVec3& Eye, const FVec3& Target, const FVec3& Up);
		[[nodiscard]] FMatrix4 Transposed() const;
		[[nodiscard]] FVec3 TransformVector(const FVec3& V) const;
		[[nodiscard]] FVec3 GetTranslation() const { return FVec3{M[12], M[13], M[14], 0.f}; }
		[[nodiscard]] bool IsAffine() const { return M[3] == 0.f && M[7] == 0.f && M[11] == 0.f && M[15] == 1.0f; }
		// General 4x4 inverse by cofactors; returns false when the determinant is below 1e-12.
		[[nodiscard]] bool TryInverse(FMatrix4& Out) const;

		// Returns clip-space xyz and writes w to OutW so callers can reject points behind the camera.
		[[nodiscard]] FVec3 TransformPoint(const FVec3& P, float& OutW) const
		{
			OutW = P.X * M[3] + P.Y * M[7] + P.Z * M[11] + M[15];
			return FVec3{P.X * M[0] + P.Y * M[4] + P.Z * M[8] + M[12], P.X * M[1] + P.Y * M[5] + P.Z * M[9] + M[13], P.X * M[2] + P.Y * M[6] + P.Z * M[10] + M[14], 0.f};
		}
	};

	struct FPlane
	{
		FVec3 Normal;
		float D = 0.f;
		[[nodiscard]] float SignedDistance(const FVec3& P) const { return Normal.Dot(P) + D; }
	};

	// Six planes extracted from a view-projection matrix (Gribb-Hartmann); normals point inward.
	struct FFrustum
	{
		FPlane Planes[6];

		[[nodiscard]] static FFrustum FromViewProj(const FMatrix4& VP);
		// Box test against the positive vertex of each plane; conservative (may accept boxes outside a corner).
		[[nodiscard]] bool IntersectsAabb(const FAabb& Box) const;
		[[nodiscard]] bool IntersectsSphere(const FVec3& Center, float Radius) const
		{
			for (const FPlane& P : Planes)
			{
				if (P.SignedDistance(Center) < -Radius)
				{
					return false;
				}
			}
			return true;
		}
	};

	// Radius in pixels of a sphere of world radius R at distance Dist for a vertical field of view.
	[[nodiscard]] float ProjectSphereRadiusPixels(float Radius, float Dist, float FovYRadians, uint32 ScreenHeight);
	[[nodiscard]] bool ProjectSphereToScreen(const FMatrix4& VP, const FVec3& Center, float Radius, uint32 Width, uint32 Height, float& OutX, float& OutY, float& OutRadius);

	struct FViewInfo
	{
		FMatrix4 View;
		FMatrix4 Proj;
		FMatrix4 ViewProj;
		FVec3 CameraPosition;
		uint32 Width = 1920;
		uint32 Height = 1080;
		float NearZ = 10.f;
		float FarZ = 100000.f;
		float FovYRadians = 1.0471976f;
		uint64 FrameIndex = 0;
	};
}
