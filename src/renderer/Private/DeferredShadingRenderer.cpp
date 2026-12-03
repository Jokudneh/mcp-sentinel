// Copyright (c) 2026 ath engine team
#include "DeferredShadingRenderer.h"

#include <chrono>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MIN_TARGET_DIM = 64;
		constexpr uint32 MAX_TARGET_DIM = 16384;
		constexpr float ACTOR_CULL_RADIUS = 150.f;
		constexpr uint32 LUMEN_PAGE_BUDGET_PER_FRAME = 128;

		double NowMs()
		{
			using namespace std::chrono;
			return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
		}

		FRHITextureDesc MakeTarget(uint32 W, uint32 H, ERHIFormat Format, bool bDepth)
		{
			FRHITextureDesc D;
			D.Width = W;
			D.Height = H;
			D.Format = Format;
			D.bRenderTarget = !bDepth;
			D.bDepthStencil = bDepth;
			D.bUnorderedAccess = !bDepth;
			return D;
		}
	}

	FDeferredShadingRenderer::~FDeferredShadingRenderer()
	{
		Shutdown();
	}

	ERESULT FDeferredShadingRenderer::Initialize(uint32 InWidth, uint32 InHeight)
	{
		check(Backend != nullptr);
		if (InWidth < MIN_TARGET_DIM || InHeight < MIN_TARGET_DIM || InWidth > MAX_TARGET_DIM || InHeight > MAX_TARGET_DIM)
		{
			return ERESULT_INVALIDARG;
		}
		const ERESULT R = CreateTargets(InWidth, InHeight);
		if (Failed(R))
		{
			return R;
		}
		bInitialized = true;
		UE_LOG(LogRenderer, Log, "deferred renderer ready at %ux%u on %s", InWidth, InHeight, Backend->GetName());
		return ERESULT_OK;
	}

	ERESULT FDeferredShadingRenderer::CreateTargets(uint32 InWidth, uint32 InHeight)
	{
		ReleaseTargets();
		struct FSlot { FRHITexture** Target; ERHIFormat Format; bool bDepth; };
		const FSlot Slots[] = {
			{&GBuffer.Depth, ERHIFormat::D32_FLOAT, true},
			{&GBuffer.Albedo, ERHIFormat::R8G8B8A8_SRGB, false},
			{&GBuffer.Normal, ERHIFormat::R16G16B16A16_FLOAT, false},
			{&GBuffer.Material, ERHIFormat::R8G8B8A8_UNORM, false},
			{&GBuffer.SceneColor, ERHIFormat::R11G11B10_FLOAT, false},
		};
		for (const FSlot& S : Slots)
		{
			const ERESULT R = Backend->CreateTexture(MakeTarget(InWidth, InHeight, S.Format, S.bDepth), *S.Target);
			if (Failed(R))
			{
				UE_LOG(LogRenderer, Error, "target %s %ux%u failed with %d", GetFormatName(S.Format), InWidth, InHeight, static_cast<int>(R));
				ReleaseTargets();
				return R;
			}
		}
		Width = InWidth;
		Height = InHeight;
		return ERESULT_OK;
	}

	void FDeferredShadingRenderer::ReleaseTargets()
	{
		FRHITexture** All[] = {&GBuffer.Depth, &GBuffer.Albedo, &GBuffer.Normal, &GBuffer.Material, &GBuffer.SceneColor};
		for (FRHITexture** T : All)
		{
			if (*T != nullptr)
			{
				// The GPU may still be reading last frame's targets, so release on the next fence rather than now.
				Backend->DeferRelease(*T, 0);
				*T = nullptr;
			}
		}
	}

	void FDeferredShadingRenderer::Shutdown()
	{
		if (!bInitialized)
		{
			return;
		}
		ReleaseTargets();
		LightGrid.Reset();
		bInitialized = false;
	}

	const char* FDeferredShadingRenderer::GetPassName(ERenderPass Pass)
	{
		switch (Pass)
		{
		case ERenderPass::DepthPrepass: return "DepthPrepass";
		case ERenderPass::ShadowDepth: return "ShadowDepth";
		case ERenderPass::BasePass: return "BasePass";
		case ERenderPass::LightCulling: return "LightCulling";
		case ERenderPass::DeferredLighting: return "DeferredLighting";
		case ERenderPass::LumenGather: return "LumenGather";
		case ERenderPass::PostProcess: return "PostProcess";
		case ERenderPass::Count: break;
		}
		return "Unknown";
	}

	void FDeferredShadingRenderer::LogFrameStats() const
	{
		UE_LOG(LogRenderer, Verbose, "frame: %u visible / %u culled actors, %u lit tiles, %u shadow tiles, %u lumen pages, %u barriers, %.2f ms cpu",
			Stats.VisibleActors, Stats.CulledActors, Stats.VisibleLights, Stats.ShadowTilesUsed, Stats.LumenPagesUpdated, Stats.BarrierCount, Stats.CpuMs);
	}

	void FDeferredShadingRenderer::Transition(FRHITexture* Texture, ERHIResourceState NewState)
	{
		if (Texture == nullptr || Texture->CurrentState == NewState)
		{
			return;
		}
		const bool bDepth = Texture->Desc.bDepthStencil;
		if (!ensureMsgf(IsValidStateTransition(Texture->CurrentState, NewState, bDepth), "illegal transition %d -> %d on %s",
				static_cast<int>(Texture->CurrentState), static_cast<int>(NewState), GetFormatName(Texture->Desc.Format)))
		{
			return;
		}
		Texture->CurrentState = NewState;
		++Stats.BarrierCount;
	}

	uint32 FDeferredShadingRenderer::CullActors(UWorld* World, const FViewInfo& View, AActor** OutVisible, uint32 MaxVisible)
	{
		const FFrustum Frustum = FFrustum::FromViewProj(View.ViewProj);
		ULevel* Level = World->GetPersistentLevel();
		if (Level == nullptr)
		{
			return 0;
		}
		uint32 N = 0;
		for (uint32 i = 0; i < Level->GetActorCount(); ++i)
		{
			AActor* Actor = Level->GetActor(i);
			if (Actor->HasAnyFlags(RF_PendingKill))
			{
				continue;
			}
			if (N < MaxVisible && Frustum.IntersectsSphere(Actor->Location, ACTOR_CULL_RADIUS))
			{
				OutVisible[N++] = Actor;
			}
			else
			{
				++Stats.CulledActors;
			}
		}
		return N;
	}

	ERESULT FDeferredShadingRenderer::RenderFrame(UWorld* World, const FViewInfo& View, std::span<const FPointLight> Lights)
	{
		if (!bInitialized || World == nullptr)
		{
			return ERESULT_FAIL;
		}
		const double Start = NowMs();
		Stats = FRenderStats{};
		checkSlow(View.Width != 0 && View.Height != 0);
		if (View.Width != Width || View.Height != Height)
		{
			const ERESULT R = CreateTargets(View.Width, View.Height);
			if (Failed(R))
			{
				return R;
			}
		}
		Backend->BeginFrame(View.FrameIndex);

		static AActor* Visible[MAX_VISIBLE_ACTORS];
		Stats.VisibleActors = CullActors(World, View, Visible, MAX_VISIBLE_ACTORS);

		Transition(GBuffer.Depth, ERHIResourceState::DepthWrite);
		Transition(GBuffer.Albedo, ERHIResourceState::RenderTarget);
		Transition(GBuffer.Normal, ERHIResourceState::RenderTarget);
		Transition(GBuffer.Material, ERHIResourceState::RenderTarget);

		FCascade Cascades[SHADOW_CASCADES];
		const uint32 CascadeCount = ComputeCascades(View, FVec3{0.3f, -0.9f, 0.3f, 0.f}, SHADOW_CASCADES, SHADOW_MAP_SIZE, 20000.f, Cascades);
		ShadowAtlas.Reset();
		for (uint32 c = 0; c < CascadeCount; ++c)
		{
			FShadowTile Tile;
			if (Succeeded(ShadowAtlas.Allocate(SHADOW_MAP_SIZE >> (c > 1 ? c - 1 : 0), c, Tile)))
			{
				++Stats.ShadowTilesUsed;
			}
		}

		const uint32 LightCount = static_cast<uint32>(Lights.size()) < MAX_FRAME_LIGHTS ? static_cast<uint32>(Lights.size()) : MAX_FRAME_LIGHTS;
		const ERESULT GridResult = LightGrid.Build(View.Width, View.Height, View.ViewProj.M, Lights.first(LightCount));
		if (Failed(GridResult))
		{
			UE_LOG(LogRenderer, Warning, "light grid build failed (%d); lighting this frame uses no tiles", static_cast<int>(GridResult));
		}
		Stats.VisibleLights = LightGrid.GetLastBuildStats().TilesWithLights;

		Transition(GBuffer.Depth, ERHIResourceState::ShaderResource);
		Transition(GBuffer.SceneColor, ERHIResourceState::UnorderedAccess);

		static uint32 Pages[LUMEN_PAGE_BUDGET_PER_FRAME * 4];
		FLumenFrameBudget Budget;
		Budget.MaxPagesToUpdate = LUMEN_PAGE_BUDGET_PER_FRAME;
		Stats.LumenPagesUpdated = Lumen.UpdateResidency(View, Budget, Pages, LUMEN_PAGE_BUDGET_PER_FRAME * 4);

		Transition(GBuffer.SceneColor, ERHIResourceState::ShaderResource);
		Backend->EndFrame();
		Stats.CpuMs = NowMs() - Start;
		if (Stats.CpuMs > 8.0)
		{
			// More than half of the 60 Hz budget spent on the CPU side of the frame is worth a line in the log.
			LogFrameStats();
		}
		return ERESULT_OK;
	}
}
