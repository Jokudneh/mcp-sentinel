// Copyright (c) 2026 ath engine team
#pragma once

#include "RenderTypes.h"
#include "Containers/Array.h"

namespace ath
{
	constexpr uint32 NANITE_CLUSTER_TRIANGLES = 128;
	constexpr uint32 NANITE_GROUP_CLUSTERS = 4;
	constexpr uint32 NANITE_MAX_LEVELS = 24;
	constexpr uint32 NANITE_MAX_CLUSTERS = 1u << 22;

	struct FNaniteCluster
	{
		FVec3 BoundsCenter;
		float BoundsRadius = 0.f;
		float LodError = 0.f;
		float ParentError = 0.f;
		uint32 FirstTriangle = 0;
		uint32 TriangleCount = 0;
		uint32 Level = 0;
		uint32 ParentGroup = 0xFFFFFFFFu;
	};

	struct FNaniteBuildStats
	{
		uint32 LeafClusters = 0;
		uint32 TotalClusters = 0;
		uint32 Levels = 0;
		uint32 PaddedTriangles = 0;
	};

	// Builds the cluster DAG from a triangle soup described only by per-triangle centres and radii; the real
	// geometry stays on the GPU. Leaves hold up to 128 triangles; every NANITE_GROUP_CLUSTERS siblings are
	// merged into a parent whose error is the maximum child error plus the merged bound growth.
	class FNaniteBuilder
	{
	public:
		[[nodiscard]] ERESULT Build(const FVec3* TriCenters, const float* TriRadii, uint32 TriangleCount, FNaniteBuildStats& OutStats);
		[[nodiscard]] const TArray<FNaniteCluster>& GetClusters() const { return Clusters; }
		[[nodiscard]] uint32 GetClusterCount() const { return static_cast<uint32>(Clusters.Num()); }

		// Longest parent chain from any leaf to a root; a healthy build keeps this under NANITE_MAX_LEVELS.
		[[nodiscard]] uint32 ComputeMaxDepth() const;
		// Counts clusters that would be drawn at a given camera distance, used by the LOD budget tool.
		[[nodiscard]] uint32 CountSelectedAtDistance(const FViewInfo& View, float Distance, float ThresholdPixels) const;
		[[nodiscard]] bool IsBuilt() const { return !Clusters.IsEmpty(); }
		// Leaves are the clusters at level zero; they are always the first LeafCount entries after Build.
		[[nodiscard]] uint32 GetLeafCount() const { return LeafCount; }
		// Verifies parent errors never decrease up the DAG and every parent bound contains its children.
		// Returns the number of violating clusters, so zero means the build is usable.
		[[nodiscard]] uint32 Validate() const;
		[[nodiscard]] float GetRootError() const { return Clusters.IsEmpty() ? 0.f : Clusters[Clusters.Num() - 1].LodError; }

		// Selects the cut of the DAG whose projected error is below ThresholdPixels. Returns clusters written.
		[[nodiscard]] uint32 SelectClusters(const FViewInfo& View, float ThresholdPixels, uint32* OutClusters, uint32 MaxOutput) const;

	private:
		[[nodiscard]] float ProjectedError(const FViewInfo& View, const FNaniteCluster& C, float Error) const;
		TArray<FNaniteCluster> Clusters;
		uint32 LeafCount = 0;
	};
}
