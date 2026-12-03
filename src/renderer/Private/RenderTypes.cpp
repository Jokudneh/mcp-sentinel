// Copyright (c) 2026 ath engine team
#include "RenderTypes.h"

#include <cmath>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		FPlane NormalizePlane(float A, float B, float C, float D)
		{
			const float L = std::sqrt(A * A + B * B + C * C);
			const float Inv = L > 1e-8f ? 1.0f / L : 0.f;
			FPlane P;
			P.Normal = FVec3{A * Inv, B * Inv, C * Inv, 0.f};
			P.D = D * Inv;
			return P;
		}

		// Row r of a column-major matrix lives at M[r], M[r + 4], M[r + 8], M[r + 12].
		float Row(const FMatrix4& VP, int32 Row, int32 Col)
		{
			return VP.M[Col * 4 + Row];
		}
	}

	FMatrix4 FMatrix4::Transposed() const
	{
		FMatrix4 R;
		for (int32 c = 0; c < 4; ++c)
		{
			for (int32 r = 0; r < 4; ++r)
			{
				R.M[c * 4 + r] = M[r * 4 + c];
			}
		}
		return R;
	}

	FMatrix4 FMatrix4::LookAt(const FVec3& Eye, const FVec3& Target, const FVec3& Up)
	{
		const FVec3 F = (Target - Eye).GetSafeNormal();
		FVec3 R{Up.Y * F.Z - Up.Z * F.Y, Up.Z * F.X - Up.X * F.Z, Up.X * F.Y - Up.Y * F.X, 0.f};
		R = R.GetSafeNormal();
		const FVec3 U{F.Y * R.Z - F.Z * R.Y, F.Z * R.X - F.X * R.Z, F.X * R.Y - F.Y * R.X, 0.f};
		FMatrix4 V;
		V.M[0] = R.X; V.M[4] = R.Y; V.M[8] = R.Z;  V.M[12] = -R.Dot(Eye);
		V.M[1] = U.X; V.M[5] = U.Y; V.M[9] = U.Z;  V.M[13] = -U.Dot(Eye);
		V.M[2] = F.X; V.M[6] = F.Y; V.M[10] = F.Z; V.M[14] = -F.Dot(Eye);
		return V;
	}

	bool FMatrix4::TryInverse(FMatrix4& Out) const
	{
		// Cofactor expansion on the flat column-major array; Inv holds the adjugate until scaled by 1/det.
		float Inv[16];
		Inv[0] = M[5] * M[10] * M[15] - M[5] * M[11] * M[14] - M[9] * M[6] * M[15] + M[9] * M[7] * M[14] + M[13] * M[6] * M[11] - M[13] * M[7] * M[10];
		Inv[4] = -M[4] * M[10] * M[15] + M[4] * M[11] * M[14] + M[8] * M[6] * M[15] - M[8] * M[7] * M[14] - M[12] * M[6] * M[11] + M[12] * M[7] * M[10];
		Inv[8] = M[4] * M[9] * M[15] - M[4] * M[11] * M[13] - M[8] * M[5] * M[15] + M[8] * M[7] * M[13] + M[12] * M[5] * M[11] - M[12] * M[7] * M[9];
		Inv[12] = -M[4] * M[9] * M[14] + M[4] * M[10] * M[13] + M[8] * M[5] * M[14] - M[8] * M[6] * M[13] - M[12] * M[5] * M[10] + M[12] * M[6] * M[9];
		Inv[1] = -M[1] * M[10] * M[15] + M[1] * M[11] * M[14] + M[9] * M[2] * M[15] - M[9] * M[3] * M[14] - M[13] * M[2] * M[11] + M[13] * M[3] * M[10];
		Inv[5] = M[0] * M[10] * M[15] - M[0] * M[11] * M[14] - M[8] * M[2] * M[15] + M[8] * M[3] * M[14] + M[12] * M[2] * M[11] - M[12] * M[3] * M[10];
		Inv[9] = -M[0] * M[9] * M[15] + M[0] * M[11] * M[13] + M[8] * M[1] * M[15] - M[8] * M[3] * M[13] - M[12] * M[1] * M[11] + M[12] * M[3] * M[9];
		Inv[13] = M[0] * M[9] * M[14] - M[0] * M[10] * M[13] - M[8] * M[1] * M[14] + M[8] * M[2] * M[13] + M[12] * M[1] * M[10] - M[12] * M[2] * M[9];
		Inv[2] = M[1] * M[6] * M[15] - M[1] * M[7] * M[14] - M[5] * M[2] * M[15] + M[5] * M[3] * M[14] + M[13] * M[2] * M[7] - M[13] * M[3] * M[6];
		Inv[6] = -M[0] * M[6] * M[15] + M[0] * M[7] * M[14] + M[4] * M[2] * M[15] - M[4] * M[3] * M[14] - M[12] * M[2] * M[7] + M[12] * M[3] * M[6];
		Inv[10] = M[0] * M[5] * M[15] - M[0] * M[7] * M[13] - M[4] * M[1] * M[15] + M[4] * M[3] * M[13] + M[12] * M[1] * M[7] - M[12] * M[3] * M[5];
		Inv[14] = -M[0] * M[5] * M[14] + M[0] * M[6] * M[13] + M[4] * M[1] * M[14] - M[4] * M[2] * M[13] - M[12] * M[1] * M[6] + M[12] * M[2] * M[5];
		Inv[3] = -M[1] * M[6] * M[11] + M[1] * M[7] * M[10] + M[5] * M[2] * M[11] - M[5] * M[3] * M[10] - M[9] * M[2] * M[7] + M[9] * M[3] * M[6];
		Inv[7] = M[0] * M[6] * M[11] - M[0] * M[7] * M[10] - M[4] * M[2] * M[11] + M[4] * M[3] * M[10] + M[8] * M[2] * M[7] - M[8] * M[3] * M[6];
		Inv[11] = -M[0] * M[5] * M[11] + M[0] * M[7] * M[9] + M[4] * M[1] * M[11] - M[4] * M[3] * M[9] - M[8] * M[1] * M[7] + M[8] * M[3] * M[5];
		Inv[15] = M[0] * M[5] * M[10] - M[0] * M[6] * M[9] - M[4] * M[1] * M[10] + M[4] * M[2] * M[9] + M[8] * M[1] * M[6] - M[8] * M[2] * M[5];
		const float Det = M[0] * Inv[0] + M[1] * Inv[4] + M[2] * Inv[8] + M[3] * Inv[12];
		if (std::fabs(Det) < 1.0e-12f)
		{
			return false;
		}
		const float InvDet = 1.0f / Det;
		for (int32 i = 0; i < 16; ++i)
		{
			Out.M[i] = Inv[i] * InvDet;
		}
		return true;
	}

	// Debug helper: true when a matrix is orthonormal enough to be treated as a rigid transform.
	bool IsRigid(const FMatrix4& A)
	{
		const FVec3 X = A.TransformVector(FVec3{1.f, 0.f, 0.f, 0.f});
		const FVec3 Y = A.TransformVector(FVec3{0.f, 1.f, 0.f, 0.f});
		const FVec3 Z = A.TransformVector(FVec3{0.f, 0.f, 1.f, 0.f});
		const auto Near = [](float V, float T) { return std::fabs(V - T) < 1.0e-3f; };
		return A.IsAffine() && Near(X.Length(), 1.f) && Near(Y.Length(), 1.f) && Near(Z.Length(), 1.f) && Near(X.Dot(Y), 0.f);
	}

	FVec3 FMatrix4::TransformVector(const FVec3& V) const
	{
		return FVec3{V.X * M[0] + V.Y * M[4] + V.Z * M[8], V.X * M[1] + V.Y * M[5] + V.Z * M[9], V.X * M[2] + V.Y * M[6] + V.Z * M[10], 0.f};
	}

	bool FFrustum::IntersectsAabb(const FAabb& Box) const
	{
		for (const FPlane& P : Planes)
		{
			const FVec3 Positive{P.Normal.X >= 0.f ? Box.Max.X : Box.Min.X, P.Normal.Y >= 0.f ? Box.Max.Y : Box.Min.Y, P.Normal.Z >= 0.f ? Box.Max.Z : Box.Min.Z, 0.f};
			if (P.SignedDistance(Positive) < 0.f)
			{
				return false;
			}
		}
		return true;
	}

	// Screen-space bounds of a world sphere: centre in pixels plus pixel radius; returns false behind the camera.
	bool ProjectSphereToScreen(const FMatrix4& VP, const FVec3& Center, float Radius, uint32 Width, uint32 Height, float& OutX, float& OutY, float& OutRadius)
	{
		float W = 0.f;
		const FVec3 Clip = VP.TransformPoint(Center, W);
		if (W <= 1.0e-4f)
		{
			return false;
		}
		const float Inv = 1.0f / W;
		OutX = (Clip.X * Inv * 0.5f + 0.5f) * static_cast<float>(Width);
		OutY = (0.5f - Clip.Y * Inv * 0.5f) * static_cast<float>(Height);
		OutRadius = std::fabs(Radius * VP.M[0] * Inv) * 0.5f * static_cast<float>(Width);
		return true;
	}

	float ProjectSphereRadiusPixels(float Radius, float Dist, float FovYRadians, uint32 ScreenHeight)
	{
		if (!(Dist > 1.0e-4f) || !(FovYRadians > 0.f))
		{
			return 0.f;
		}
		return Radius * static_cast<float>(ScreenHeight) / (2.0f * std::tan(FovYRadians * 0.5f) * Dist);
	}

	FFrustum FFrustum::FromViewProj(const FMatrix4& VP)
	{
		FFrustum F;
		const float R0[4] = {Row(VP, 0, 0), Row(VP, 0, 1), Row(VP, 0, 2), Row(VP, 0, 3)};
		const float R1[4] = {Row(VP, 1, 0), Row(VP, 1, 1), Row(VP, 1, 2), Row(VP, 1, 3)};
		const float R2[4] = {Row(VP, 2, 0), Row(VP, 2, 1), Row(VP, 2, 2), Row(VP, 2, 3)};
		const float R3[4] = {Row(VP, 3, 0), Row(VP, 3, 1), Row(VP, 3, 2), Row(VP, 3, 3)};
		F.Planes[0] = NormalizePlane(R3[0] + R0[0], R3[1] + R0[1], R3[2] + R0[2], R3[3] + R0[3]);
		F.Planes[1] = NormalizePlane(R3[0] - R0[0], R3[1] - R0[1], R3[2] - R0[2], R3[3] - R0[3]);
		F.Planes[2] = NormalizePlane(R3[0] + R1[0], R3[1] + R1[1], R3[2] + R1[2], R3[3] + R1[3]);
		F.Planes[3] = NormalizePlane(R3[0] - R1[0], R3[1] - R1[1], R3[2] - R1[2], R3[3] - R1[3]);
		// Depth range is [0, 1], so the near plane is row 2 alone rather than row 3 + row 2.
		F.Planes[4] = NormalizePlane(R2[0], R2[1], R2[2], R2[3]);
		F.Planes[5] = NormalizePlane(R3[0] - R2[0], R3[1] - R2[1], R3[2] - R2[2], R3[3] - R2[3]);
		return F;
	}
}
