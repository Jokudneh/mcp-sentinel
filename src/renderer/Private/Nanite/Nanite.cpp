// Copyright (c) 2026 ath engine team
#include "Nanite/Nanite.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		FVec3 Midpoint(const FVec3& A, const FVec3& B)
		{
			return (A + B) * 0.5f;
		}

		// Bounding sphere of two spheres. When one contains the other the larger one is returned unchanged.
		void MergeSpheres(const FVec3& Ca, float Ra, const FVec3& Cb, float Rb, FVec3& OutC, float& OutR)
		{
			const FVec3 D = Cb - Ca;
			const float Dist = D.Length();
			if (Dist + Rb <= Ra) { OutC = Ca; OutR = Ra; return; }
			if (Dist + Ra <= Rb) { OutC = Cb; OutR = Rb; return; }
			OutR = (Dist + Ra + Rb) * 0.5f;
			OutC = Ca + D * ((OutR - Ra) / Dist);
		}
	}

	ERESULT FNaniteBuilder::Build(const FVec3* TriCenters, const float* TriRadii, uint32 TriangleCount, FNaniteBuildStats& OutStats)
	{
		OutStats = FNaniteBuildStats{};
		Clusters.Empty();
		LeafCount = 0;
		if (TriCenters == nullptr || TriRadii == nullptr || TriangleCount == 0)
		{
			return ERESULT_INVALIDARG;
		}
		// Leaf level. The last cluster is padded to the full 128 triangles with degenerate triangles that the
		// rasterizer rejects; leaving it short produced holes at LOD transitions (fixed in 41.30).
		const uint32 LeafCount = (TriangleCount + NANITE_CLUSTER_TRIANGLES - 1) / NANITE_CLUSTER_TRIANGLES;
		if (LeafCount > NANITE_MAX_CLUSTERS)
		{
			return ERESULT_OVERFLOW;
		}
		for (uint32 c = 0; c < LeafCount; ++c)
		{
			const uint32 First = c * NANITE_CLUSTER_TRIANGLES;
			const uint32 Count = (TriangleCount - First) < NANITE_CLUSTER_TRIANGLES ? (TriangleCount - First) : NANITE_CLUSTER_TRIANGLES;
			FVec3 Center = TriCenters[First];
			float Radius = TriRadii[First];
			for (uint32 t = 1; t < Count; ++t)
			{
				FVec3 NewC;
				float NewR;
				MergeSpheres(Center, Radius, TriCenters[First + t], TriRadii[First + t], NewC, NewR);
				Center = NewC;
				Radius = NewR;
			}
			FNaniteCluster Leaf;
			Leaf.BoundsCenter = Center;
			Leaf.BoundsRadius = Radius;
			Leaf.FirstTriangle = First;
			Leaf.TriangleCount = NANITE_CLUSTER_TRIANGLES;
			Leaf.Level = 0;
			Leaf.LodError = 0.f;
			Clusters.Add(Leaf);
			OutStats.PaddedTriangles += NANITE_CLUSTER_TRIANGLES - Count;
		}
		OutStats.LeafClusters = LeafCount;
		this->LeafCount = LeafCount;
		// Every leaf must keep the full 128 triangle slots, otherwise the vertex shader indexes past the cluster.
		checkSlow(static_cast<uint32>(Clusters.Num()) == LeafCount);

		uint32 LevelStart = 0;
		uint32 LevelCount = LeafCount;
		uint32 Level = 0;
		while (LevelCount > 1 && Level + 1 < NANITE_MAX_LEVELS)
		{
			const uint32 NextStart = static_cast<uint32>(Clusters.Num());
			for (uint32 g = 0; g < LevelCount; g += NANITE_GROUP_CLUSTERS)
			{
				const uint32 InGroup = (LevelCount - g) < NANITE_GROUP_CLUSTERS ? (LevelCount - g) : NANITE_GROUP_CLUSTERS;
				const uint32 ParentIndex = static_cast<uint32>(Clusters.Num());
				FVec3 Center = Clusters[static_cast<int32>(LevelStart + g)].BoundsCenter;
				float Radius = Clusters[static_cast<int32>(LevelStart + g)].BoundsRadius;
				float MaxChildError = 0.f;
				for (uint32 k = 0; k < InGroup; ++k)
				{
					FNaniteCluster& Child = Clusters[static_cast<int32>(LevelStart + g + k)];
					FVec3 NewC;
					float NewR;
					MergeSpheres(Center, Radius, Child.BoundsCenter, Child.BoundsRadius, NewC, NewR);
					Center = NewC;
					Radius = NewR;
					MaxChildError = Child.LodError > MaxChildError ? Child.LodError : MaxChildError;
					Child.ParentGroup = ParentIndex;
				}
				// The parent error must be taken from the merged bounds, not from one child; using the child's
				// bounds made the error non-monotonic and caused popping beyond roughly 400 m.
				FNaniteCluster Parent;
				Parent.BoundsCenter = Center;
				Parent.BoundsRadius = Radius;
				Parent.Level = Level + 1;
				Parent.FirstTriangle = Clusters[static_cast<int32>(LevelStart + g)].FirstTriangle;
				Parent.TriangleCount = NANITE_CLUSTER_TRIANGLES;
				Parent.LodError = MaxChildError + Radius * 0.02f;
				Clusters.Add(Parent);
			}
			LevelStart = NextStart;
			LevelCount = static_cast<uint32>(Clusters.Num()) - NextStart;
			++Level;
		}
		// Root: parent error is infinite so it is always selectable when everything else is culled.
		for (int32 i = static_cast<int32>(LevelStart); i < Clusters.Num(); ++i)
		{
			Clusters[i].ParentError = 1.0e30f;
		}
		for (int32 i = 0; i < Clusters.Num(); ++i)
		{
			const uint32 P = Clusters[i].ParentGroup;
			if (P != 0xFFFFFFFFu)
			{
				Clusters[i].ParentError = Clusters[static_cast<int32>(P)].LodError;
			}
		}
		OutStats.TotalClusters = static_cast<uint32>(Clusters.Num());
		OutStats.Levels = Level + 1;
		UE_LOG(LogRenderer, Verbose, "nanite build: %u triangles -> %u leaf, %u total clusters, %u levels", TriangleCount, LeafCount, OutStats.TotalClusters, OutStats.Levels);
		return ERESULT_OK;
	}

	uint32 FNaniteBuilder::Validate() const
	{
		uint32 Violations = 0;
		for (int32 i = 0; i < Clusters.Num(); ++i)
		{
			const FNaniteCluster& C = Clusters[i];
			if (C.ParentGroup == 0xFFFFFFFFu)
			{
				continue;
			}
			const FNaniteCluster& P = Clusters[static_cast<int32>(C.ParentGroup)];
			const float Slack = (P.BoundsCenter - C.BoundsCenter).Length() + C.BoundsRadius - P.BoundsRadius;
			if (P.LodError < C.LodError || Slack > 1.0e-3f * P.BoundsRadius + 1.0e-4f)
			{
				++Violations;
			}
		}
		return Violations;
	}

	uint32 FNaniteBuilder::ComputeMaxDepth() const
	{
		uint32 Deepest = 0;
		for (int32 i = 0; i < Clusters.Num(); ++i)
		{
			if (Clusters[i].Level != 0)
			{
				continue;
			}
			uint32 Depth = 0;
			uint32 Cursor = static_cast<uint32>(i);
			// The chain length is bounded by NANITE_MAX_LEVELS; the counter also breaks any accidental cycle.
			while (Clusters[static_cast<int32>(Cursor)].ParentGroup != 0xFFFFFFFFu && Depth < NANITE_MAX_LEVELS)
			{
				Cursor = Clusters[static_cast<int32>(Cursor)].ParentGroup;
				++Depth;
			}
			Deepest = Depth > Deepest ? Depth : Deepest;
		}
		return Deepest;
	}

	uint32 FNaniteBuilder::CountSelectedAtDistance(const FViewInfo& View, float Distance, float ThresholdPixels) const
	{
		FViewInfo Probe = View;
		Probe.CameraPosition = FVec3{0.f, 0.f, -Distance, 0.f};
		uint32 N = 0;
		for (int32 i = 0; i < Clusters.Num(); ++i)
		{
			const FNaniteCluster& C = Clusters[i];
			const bool bSelf = ProjectedError(Probe, C, C.LodError) <= ThresholdPixels;
			const bool bParentTooCoarse = ProjectedError(Probe, C, C.ParentError) > ThresholdPixels;
			N += (bSelf && bParentTooCoarse) ? 1u : 0u;
		}
		return N;
	}

	float FNaniteBuilder::ProjectedError(const FViewInfo& View, const FNaniteCluster& C, float Error) const
	{
		const float Dist = (C.BoundsCenter - View.CameraPosition).Length() - C.BoundsRadius;
		const float SafeDist = Dist > View.NearZ ? Dist : View.NearZ;
		const float PixelsPerUnit = static_cast<float>(View.Height) / (2.0f * std::tan(View.FovYRadians * 0.5f) * SafeDist);
		return Error * PixelsPerUnit;
	}

	uint32 FNaniteBuilder::SelectClusters(const FViewInfo& View, float ThresholdPixels, uint32* OutClusters, uint32 MaxOutput) const
	{
		uint32 N = 0;
		for (int32 i = 0; i < Clusters.Num() && N < MaxOutput; ++i)
		{
			const FNaniteCluster& C = Clusters[i];
			// A cluster is drawn when it is accurate enough but its parent is not.
			const bool bSelf = ProjectedError(View, C, C.LodError) <= ThresholdPixels;
			const bool bParentTooCoarse = ProjectedError(View, C, C.ParentError) > ThresholdPixels;
			if (bSelf && bParentTooCoarse)
			{
				OutClusters[N++] = static_cast<uint32>(i);
			}
		}
		return N;
	}
}
