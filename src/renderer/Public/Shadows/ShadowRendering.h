// Copyright (c) 2026 ath engine team
#pragma once

#include "RenderTypes.h"
#include "Containers/Array.h"

namespace ath
{
	constexpr uint32 SHADOW_MAX_CASCADES = 4;
	constexpr uint32 SHADOW_ATLAS_SIZE = 8192;
	constexpr uint32 SHADOW_MIN_TILE = 128;

	struct FCascade
	{
		float NearSplit = 0.f;
		float FarSplit = 0.f;
		float Radius = 0.f;
		FVec3 Center;
		FMatrix4 ViewProj;
		float TexelWorldSize = 0.f;
	};

	struct FShadowTile
	{
		uint32 X = 0;
		uint32 Y = 0;
		uint32 Size = 0;
		uint32 LightIndex = 0;
		bool bInUse = false;
	};

	// Quad-tree free list over the shadow atlas: tiles are power-of-two squares between SHADOW_MIN_TILE and
	// SHADOW_ATLAS_SIZE. Allocate splits the smallest free block that fits; Release merges buddies.
	class FShadowAtlas
	{
	public:
		FShadowAtlas();
		[[nodiscard]] ERESULT Allocate(uint32 Size, uint32 LightIndex, FShadowTile& OutTile);
		void Release(const FShadowTile& Tile);
		[[nodiscard]] uint32 GetFreeTexels() const { return FreeTexels; }
		[[nodiscard]] uint32 GetAllocatedTiles() const { return Allocated; }
		void Reset();

	private:
		struct FFree
		{
			uint32 X;
			uint32 Y;
			uint32 Size;
		};

		TArray<FFree> FreeList;
		uint32 FreeTexels = 0;
		uint32 Allocated = 0;
	};

	// Practical split scheme: blend of logarithmic and uniform splits with lambda 0.85, snapped per cascade
	// to whole shadow texels so the shadow map does not shimmer when the camera translates.
	[[nodiscard]] uint32 ComputeCascades(const FViewInfo& View, const FVec3& LightDirection, uint32 CascadeCount, uint32 ShadowMapSize, float MaxShadowDistance, FCascade* Out);
	[[nodiscard]] uint32 CullShadowCasters(const FCascade& Cascade, const FVec3* Centers, const float* Radii, uint32 Count, uint32* OutVisible, uint32 MaxVisible);
}
