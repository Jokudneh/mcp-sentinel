// Copyright (c) 2026 ath engine team
#include "LightGrid.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		struct FScreenCircle
		{
			float Cx, Cy, R;
			bool bVisible;
		};

		FScreenCircle Project(const FPointLight& L, const float* M, float W, float H)
		{
			const float Cx = L.X * M[0] + L.Y * M[4] + L.Z * M[8] + M[12];
			const float Cy = L.X * M[1] + L.Y * M[5] + L.Z * M[9] + M[13];
			const float Cw = L.X * M[3] + L.Y * M[7] + L.Z * M[11] + M[15];
			if (Cw <= 1e-4f)
			{
				return {0.f, 0.f, 0.f, false};
			}
			const float Inv = 1.0f / Cw;
			const float Px = (Cx * Inv * 0.5f + 0.5f) * W;
			const float Py = (0.5f - Cy * Inv * 0.5f) * H;
			const float Pr = (L.Radius * M[0] * Inv) * 0.5f * W;
			return {Px, Py, std::fabs(Pr), true};
		}

		// Overflow guard shared by Build: the index buffer holds TileCount * MAX_LIGHTS_PER_TILE entries.
		bool IndexCountFits(uint64 TileCount)
		{
			return TileCount * MAX_LIGHTS_PER_TILE <= static_cast<uint64>(INT32_MAX);
		}
	}

	void FLightGrid::Reset()
	{
		TilesX = 0;
		TilesY = 0;
		Counts.Reset();
		Indices.Reset();
		LastStats = FLightGridStats{};
	}

	ERESULT FLightGrid::Build(uint32 Width, uint32 Height, const float* ViewProj, std::span<const FPointLight> Lights)
	{
		if (Width == 0 || Height == 0 || ViewProj == nullptr || Lights.size() > MAX_LIGHTS)
		{
			return ERESULT_INVALIDARG;
		}
		TilesX = (Width + LIGHT_TILE_SIZE - 1) / LIGHT_TILE_SIZE;
		TilesY = (Height + LIGHT_TILE_SIZE - 1) / LIGHT_TILE_SIZE;
		const uint64 TileCount = static_cast<uint64>(TilesX) * TilesY;
		if (!IndexCountFits(TileCount))
		{
			return ERESULT_OVERFLOW;
		}
		Counts.Empty();
		Indices.Empty();
		for (uint64 t = 0; t < TileCount; ++t)
		{
			Counts.Add(0);
		}
		for (uint64 i = 0; i < TileCount * MAX_LIGHTS_PER_TILE; ++i)
		{
			Indices.Add(0);
		}

		uint32 Dropped = 0;
		for (uint32 li = 0; li < Lights.size(); ++li)
		{
			const FScreenCircle C = Project(Lights[li], ViewProj, static_cast<float>(Width), static_cast<float>(Height));
			if (!C.bVisible)
			{
				continue;
			}
			const float TileF = static_cast<float>(LIGHT_TILE_SIZE);
			const int32 X0 = static_cast<int32>(std::floor((C.Cx - C.R) / TileF));
			const int32 X1 = static_cast<int32>(std::floor((C.Cx + C.R) / TileF));
			const int32 Y0 = static_cast<int32>(std::floor((C.Cy - C.R) / TileF));
			const int32 Y1 = static_cast<int32>(std::floor((C.Cy + C.R) / TileF));
			for (int32 ty = (Y0 < 0 ? 0 : Y0); ty <= Y1 && ty < static_cast<int32>(TilesY); ++ty)
			{
				for (int32 tx = (X0 < 0 ? 0 : X0); tx <= X1 && tx < static_cast<int32>(TilesX); ++tx)
				{
					const uint32 Tile = static_cast<uint32>(ty) * TilesX + static_cast<uint32>(tx);
					uint32& Count = Counts[static_cast<int32>(Tile)];
					if (Count >= MAX_LIGHTS_PER_TILE)
					{
						++Dropped;
						continue;
					}
					Indices[static_cast<int32>(Tile * MAX_LIGHTS_PER_TILE + Count)] = li;
					++Count;
				}
			}
		}
		LastStats = ComputeStats();
		LastStats.DroppedAssignments = Dropped;
		if (Dropped != 0)
		{
			UE_LOG(LogRenderer, Verbose, "light grid dropped %u assignments above the %u per tile cap", Dropped, MAX_LIGHTS_PER_TILE);
		}
		return ERESULT_OK;
	}

	FLightGridStats FLightGrid::ComputeStats() const
	{
		FLightGridStats S;
		uint64 Total = 0;
		for (const uint32 Count : Counts)
		{
			if (Count == 0)
			{
				continue;
			}
			++S.TilesWithLights;
			Total += Count;
			S.MaxLightsInTile = Count > S.MaxLightsInTile ? Count : S.MaxLightsInTile;
			S.SaturatedTiles += Count >= MAX_LIGHTS_PER_TILE ? 1u : 0u;
		}
		S.AverageLightsPerLitTile = S.TilesWithLights != 0 ? static_cast<float>(Total) / static_cast<float>(S.TilesWithLights) : 0.f;
		return S;
	}

	uint32 FLightGrid::BuildHeatmap(uint8* Out, uint32 Capacity) const
	{
		const uint32 N = GetTileCount() < Capacity ? GetTileCount() : Capacity;
		for (uint32 i = 0; i < N; ++i)
		{
			const uint32 Count = Counts[static_cast<int32>(i)];
			const uint32 Scaled = (Count * 255u + MAX_LIGHTS_PER_TILE - 1) / MAX_LIGHTS_PER_TILE;
			Out[i] = static_cast<uint8>(Scaled > 255u ? 255u : Scaled);
		}
		return N;
	}

	uint32 FLightGrid::GetLightCount(uint32 TileX, uint32 TileY) const
	{
		check(TileX < TilesX && TileY < TilesY);
		return Counts[static_cast<int32>(TileY * TilesX + TileX)];
	}

	uint32 FLightGrid::GetLightIndex(uint32 TileX, uint32 TileY, uint32 Slot) const
	{
		check(TileX < TilesX && TileY < TilesY && Slot < MAX_LIGHTS_PER_TILE);
		return Indices[static_cast<int32>((TileY * TilesX + TileX) * MAX_LIGHTS_PER_TILE + Slot)];
	}
}
