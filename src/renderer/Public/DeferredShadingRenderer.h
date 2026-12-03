// Copyright (c) 2026 ath engine team
#pragma once

#include "LightGrid.h"
#include "Lumen/LumenScene.h"
#include "Nanite/Nanite.h"
#include "RHIResources.h"
#include "RenderTypes.h"
#include "Shadows/ShadowRendering.h"
#include "World.h"

namespace ath
{
	enum class ERenderPass : uint8
	{
		DepthPrepass,
		ShadowDepth,
		BasePass,
		LightCulling,
		DeferredLighting,
		LumenGather,
		PostProcess,
		Count,
	};

	struct FGBuffer
	{
		FRHITexture* Depth = nullptr;
		FRHITexture* Albedo = nullptr;
		FRHITexture* Normal = nullptr;
		FRHITexture* Material = nullptr;
		FRHITexture* SceneColor = nullptr;
	};

	struct FRenderStats
	{
		uint32 VisibleActors = 0;
		uint32 CulledActors = 0;
		uint32 VisibleLights = 0;
		uint32 ShadowTilesUsed = 0;
		uint32 NaniteClusters = 0;
		uint32 LumenPagesUpdated = 0;
		uint32 BarrierCount = 0;
		double CpuMs = 0.0;
	};

	// Per-frame orchestration on the render thread. Passes run in ERenderPass order; targets are allocated
	// lazily on first use and recreated when the output resolution changes.
	class FDeferredShadingRenderer
	{
	public:
		static constexpr uint32 MAX_VISIBLE_ACTORS = 32768;
		static constexpr uint32 MAX_FRAME_LIGHTS = 1024;
		static constexpr uint32 SHADOW_CASCADES = 4;
		static constexpr uint32 SHADOW_MAP_SIZE = 2048;

		explicit FDeferredShadingRenderer(IRHIBackend* InBackend) : Backend(InBackend) {}
		~FDeferredShadingRenderer();

		[[nodiscard]] ERESULT Initialize(uint32 Width, uint32 Height);
		[[nodiscard]] ERESULT RenderFrame(UWorld* World, const FViewInfo& View, std::span<const FPointLight> Lights);
		void Shutdown();

		[[nodiscard]] const FRenderStats& GetStats() const { return Stats; }
		[[nodiscard]] static const char* GetPassName(ERenderPass Pass);
		void LogFrameStats() const;
		[[nodiscard]] const FGBuffer& GetGBuffer() const { return GBuffer; }
		[[nodiscard]] FLumenScene& GetLumen() { return Lumen; }
		[[nodiscard]] FNaniteBuilder& GetNanite() { return Nanite; }

	private:
		[[nodiscard]] ERESULT CreateTargets(uint32 Width, uint32 Height);
		void ReleaseTargets();
		void Transition(FRHITexture* Texture, ERHIResourceState NewState);
		[[nodiscard]] uint32 CullActors(UWorld* World, const FViewInfo& View, AActor** OutVisible, uint32 MaxVisible);

		IRHIBackend* Backend;
		FGBuffer GBuffer;
		FLightGrid LightGrid;
		FLumenScene Lumen;
		FNaniteBuilder Nanite;
		FShadowAtlas ShadowAtlas;
		FRenderStats Stats;
		uint32 Width = 0;
		uint32 Height = 0;
		bool bInitialized = false;
	};
}
