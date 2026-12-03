// Copyright (c) 2026 ath engine team
#include "Shadows/ShadowRendering.h"

#include <cmath>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr float SPLIT_LAMBDA = 0.85f;
		constexpr float MIN_CASCADE_RADIUS = 50.f;

		FMatrix4 OrthoLightMatrix(const FVec3& Center, const FVec3& Dir, float Radius)
		{
			// Light basis: forward = Dir, pick the least-aligned world axis for the up reference.
			const FVec3 F = Dir.GetSafeNormal();
			const FVec3 UpRef = std::fabs(F.Y) < 0.99f ? FVec3{0.f, 1.f, 0.f, 0.f} : FVec3{1.f, 0.f, 0.f, 0.f};
			FVec3 R{UpRef.Y * F.Z - UpRef.Z * F.Y, UpRef.Z * F.X - UpRef.X * F.Z, UpRef.X * F.Y - UpRef.Y * F.X, 0.f};
			R = R.GetSafeNormal();
			const FVec3 U{F.Y * R.Z - F.Z * R.Y, F.Z * R.X - F.X * R.Z, F.X * R.Y - F.Y * R.X, 0.f};
			FMatrix4 V;
			V.M[0] = R.X; V.M[4] = R.Y; V.M[8] = R.Z;  V.M[12] = -R.Dot(Center);
			V.M[1] = U.X; V.M[5] = U.Y; V.M[9] = U.Z;  V.M[13] = -U.Dot(Center);
			V.M[2] = F.X; V.M[6] = F.Y; V.M[10] = F.Z; V.M[14] = -F.Dot(Center);
			FMatrix4 P;
			const float InvR = 1.0f / Radius;
			const float Depth = Radius * 8.0f;
			P.M[0] = InvR;
			P.M[5] = InvR;
			P.M[10] = 1.0f / Depth;
			P.M[14] = 0.5f;
			return P * V;
		}
	}

	FShadowAtlas::FShadowAtlas()
	{
		Reset();
	}

	void FShadowAtlas::Reset()
	{
		FreeList.Empty();
		FreeList.Add(FFree{0, 0, SHADOW_ATLAS_SIZE});
		FreeTexels = SHADOW_ATLAS_SIZE * SHADOW_ATLAS_SIZE;
		Allocated = 0;
	}

	ERESULT FShadowAtlas::Allocate(uint32 Size, uint32 LightIndex, FShadowTile& OutTile)
	{
		if (!IsPowerOfTwo(Size) || Size < SHADOW_MIN_TILE || Size > SHADOW_ATLAS_SIZE)
		{
			return ERESULT_INVALIDARG;
		}
		int32 Best = -1;
		for (int32 i = 0; i < FreeList.Num(); ++i)
		{
			if (FreeList[i].Size >= Size && (Best < 0 || FreeList[i].Size < FreeList[Best].Size))
			{
				Best = i;
			}
		}
		if (Best < 0)
		{
			return ERESULT_OUTOFMEMORY;
		}
		FFree Block = FreeList[Best];
		FreeList.RemoveAtSwap(Best);
		while (Block.Size > Size)
		{
			const uint32 Half = Block.Size / 2;
			FreeList.Add(FFree{Block.X + Half, Block.Y, Half});
			FreeList.Add(FFree{Block.X, Block.Y + Half, Half});
			FreeList.Add(FFree{Block.X + Half, Block.Y + Half, Half});
			Block.Size = Half;
		}
		OutTile = FShadowTile{Block.X, Block.Y, Size, LightIndex, true};
		FreeTexels -= Size * Size;
		++Allocated;
		return ERESULT_OK;
	}

	void FShadowAtlas::Release(const FShadowTile& Tile)
	{
		if (!Tile.bInUse)
		{
			return;
		}
		FFree Block{Tile.X, Tile.Y, Tile.Size};
		FreeTexels += Tile.Size * Tile.Size;
		--Allocated;
		// Merge with the three siblings when all four quadrants of the parent are free.
		for (;;)
		{
			if (Block.Size >= SHADOW_ATLAS_SIZE)
			{
				break;
			}
			const uint32 ParentSize = Block.Size * 2;
			const uint32 Px = Block.X & ~(ParentSize - 1);
			const uint32 Py = Block.Y & ~(ParentSize - 1);
			int32 Found[3] = {-1, -1, -1};
			uint32 FoundCount = 0;
			for (int32 i = 0; i < FreeList.Num() && FoundCount < 3; ++i)
			{
				const FFree& F = FreeList[i];
				const bool bSibling = F.Size == Block.Size && F.X >= Px && F.X < Px + ParentSize && F.Y >= Py && F.Y < Py + ParentSize && !(F.X == Block.X && F.Y == Block.Y);
				if (bSibling)
				{
					Found[FoundCount++] = i;
				}
			}
			if (FoundCount < 3)
			{
				break;
			}
			// Remove from the highest index down so earlier indices stay valid across RemoveAtSwap.
			for (int32 a = 0; a < 3; ++a)
			{
				for (int32 b = a + 1; b < 3; ++b)
				{
					if (Found[b] > Found[a])
					{
						const int32 T = Found[a];
						Found[a] = Found[b];
						Found[b] = T;
					}
				}
			}
			for (int32 a = 0; a < 3; ++a)
			{
				FreeList.RemoveAtSwap(Found[a]);
			}
			Block = FFree{Px, Py, ParentSize};
		}
		FreeList.Add(Block);
	}

	uint32 ComputeCascades(const FViewInfo& View, const FVec3& LightDirection, uint32 CascadeCount, uint32 ShadowMapSize, float MaxShadowDistance, FCascade* Out)
	{
		if (Out == nullptr || CascadeCount == 0 || CascadeCount > SHADOW_MAX_CASCADES || ShadowMapSize == 0)
		{
			return 0;
		}
		const float NearZ = View.NearZ;
		const float FarZ = MaxShadowDistance < View.FarZ ? MaxShadowDistance : View.FarZ;
		if (!(FarZ > NearZ))
		{
			return 0;
		}
		float Prev = NearZ;
		for (uint32 i = 0; i < CascadeCount; ++i)
		{
			const float P = static_cast<float>(i + 1) / static_cast<float>(CascadeCount);
			const float Log = NearZ * std::pow(FarZ / NearZ, P);
			const float Uni = NearZ + (FarZ - NearZ) * P;
			const float Split = SPLIT_LAMBDA * Log + (1.0f - SPLIT_LAMBDA) * Uni;

			FCascade& C = Out[i];
			C.NearSplit = Prev;
			C.FarSplit = Split;
			const float TanHalf = std::tan(View.FovYRadians * 0.5f);
			const float Aspect = static_cast<float>(View.Width) / static_cast<float>(View.Height);
			const float Mid = (Prev + Split) * 0.5f;
			const float HalfH = TanHalf * Split;
			const float HalfW = HalfH * Aspect;
			// Bounding sphere of the slice; its radius is rounded up to 16 cm so the matrix is stable frame to frame.
			float Radius = std::sqrt(HalfW * HalfW + HalfH * HalfH + (Split - Mid) * (Split - Mid));
			Radius = std::ceil(Radius * 16.0f) / 16.0f;
			Radius = Radius < MIN_CASCADE_RADIUS ? MIN_CASCADE_RADIUS : Radius;
			C.Radius = Radius;
			C.TexelWorldSize = (2.0f * Radius) / static_cast<float>(ShadowMapSize);

			FVec3 Center = View.CameraPosition + FVec3{0.f, 0.f, 1.f, 0.f} * Mid;
			Center.X = std::floor(Center.X / C.TexelWorldSize) * C.TexelWorldSize;
			Center.Y = std::floor(Center.Y / C.TexelWorldSize) * C.TexelWorldSize;
			Center.Z = std::floor(Center.Z / C.TexelWorldSize) * C.TexelWorldSize;
			C.Center = Center;
			C.ViewProj = OrthoLightMatrix(Center, LightDirection, Radius);
			Prev = Split;
		}
		return CascadeCount;
	}

	uint32 CullShadowCasters(const FCascade& Cascade, const FVec3* Centers, const float* Radii, uint32 Count, uint32* OutVisible, uint32 MaxVisible)
	{
		uint32 N = 0;
		for (uint32 i = 0; i < Count && N < MaxVisible; ++i)
		{
			const FVec3 D = Centers[i] - Cascade.Center;
			// Casters can sit far behind the slice along the light direction, so only the lateral extent is tested.
			const float R = Cascade.Radius + Radii[i];
			if (D.LengthSquared() <= R * R * 64.0f)
			{
				OutVisible[N++] = i;
			}
		}
		return N;
	}
}
