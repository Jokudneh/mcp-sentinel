// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

namespace ath
{
	constexpr uint32 LIGHT_TILE_SIZE = 16;
	constexpr uint32 MAX_LIGHTS_PER_TILE = 256;
	constexpr uint32 MAX_LIGHTS = 4096;

	struct FPointLight
	{
		float X, Y, Z;
		float Radius;
		uint32 Color;
	};

	struct FLightGridStats
	{
		uint32 TilesWithLights = 0;
		uint32 MaxLightsInTile = 0;
		uint32 SaturatedTiles = 0;
		uint32 DroppedAssignments = 0;
		float AverageLightsPerLitTile = 0.f;
	};

	// CPU reference of the tiled culling the compute shader performs; used by tests and as the fallback path
	// when wave intrinsics are unavailable. Tile counts round up so partial edge tiles are covered.
	class FLightGrid
	{
	public:
		[[nodiscard]] ERESULT Build(uint32 Width, uint32 Height, const float* ViewProj, std::span<const FPointLight> Lights);
		[[nodiscard]] uint32 GetTilesX() const { return TilesX; }
		[[nodiscard]] uint32 GetTilesY() const { return TilesY; }
		[[nodiscard]] uint32 GetTileCount() const { return TilesX * TilesY; }
		[[nodiscard]] uint32 GetLightCount(uint32 TileX, uint32 TileY) const;
		[[nodiscard]] uint32 GetLightIndex(uint32 TileX, uint32 TileY, uint32 Slot) const;

		// Scans the finished grid; cheap enough to call every frame when ATH_RENDER_DEBUG_VIEWS is on.
		[[nodiscard]] FLightGridStats ComputeStats() const;
		[[nodiscard]] const FLightGridStats& GetLastBuildStats() const { return LastStats; }

		// Flat buffers in the exact layout LightCulling.usf writes, ready for upload or for diffing in tests.
		[[nodiscard]] std::span<const uint32> GetCounts() const { return std::span<const uint32>(Counts.GetData(), Counts.Num()); }
		[[nodiscard]] std::span<const uint32> GetIndices() const { return std::span<const uint32>(Indices.GetData(), Indices.Num()); }

		void Reset();

		// Writes one byte per tile (light count scaled to 0..255 against the per-tile cap) for the debug overlay.
		// Returns the number of tiles written, which is min(GetTileCount(), Capacity).
		[[nodiscard]] uint32 BuildHeatmap(uint8* Out, uint32 Capacity) const;
		[[nodiscard]] bool IsEmpty() const { return Counts.IsEmpty(); }

	private:
		uint32 TilesX = 0;
		uint32 TilesY = 0;
		TArray<uint32> Counts;
		TArray<uint32> Indices;
		FLightGridStats LastStats;
	};
}
