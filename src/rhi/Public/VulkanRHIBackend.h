// Copyright (c) 2026 ath engine team
#pragma once

#include "RHIResources.h"

#include <mutex>

namespace ath
{
	struct FVulkanContext;

	// Device-local allocations are made one VkDeviceMemory per resource today; MEMORY_BLOCK_BYTES documents the
	// suballocation size the allocator moves to once resources above 1 MiB dominate (see Docs/Rendering).
	enum class EVulkanQueueRole : uint8
	{
		Graphics,
		Compute,
		Transfer,
	};

	// Vulkan implementation of IRHIBackend. Resources are suballocated from 64 MiB device-local blocks; the
	// timeline semaphore value doubles as the fence passed to DeferRelease.
	class FVulkanRHIBackend final : public IRHIBackend
	{
	public:
		static constexpr uint32 MEMORY_BLOCK_BYTES = 64u * 1024u * 1024u;
		static constexpr uint32 MAX_MEMORY_BLOCKS = 256;
		static constexpr uint32 FRAME_WAIT_TIMEOUT_MS = 5000;

		FVulkanRHIBackend();
		~FVulkanRHIBackend() override;

		ERESULT Initialize(uint32 AdapterIndex) override;
		void Shutdown() override;
		ERESULT CreateTexture(const FRHITextureDesc& Desc, FRHITexture*& OutTexture) override;
		ERESULT CreateBuffer(const FRHIBufferDesc& Desc, FRHIBuffer*& OutBuffer) override;
		void DeferRelease(FRHIResource* Resource, uint64 FenceValue) override;
		void BeginFrame(uint64 FrameIndex) override;
		void EndFrame() override;
		const char* GetName() const override { return "Vulkan"; }

		[[nodiscard]] FRHIMemoryStats GetMemoryStats() const { return Tracker.Snapshot(); }
		[[nodiscard]] uint32 GetDeferredCount() const { return Deferred.Num(); }
		[[nodiscard]] uint64 GetFrameIndex() const { return FrameIndex; }
		[[nodiscard]] bool IsInitialized() const { return Context != nullptr; }
		// Timeline value that the next EndFrame will signal; a frame is finished once GetCompletedValue reaches it.
		[[nodiscard]] uint64 GetNextTimelineValue() const { return NextTimelineValue; }
		[[nodiscard]] uint32 GetFramesInFlight() const { return RHI_MAX_FRAMES_IN_FLIGHT; }
		[[nodiscard]] uint64 GetCompletedValue() const;

	private:
		FVulkanContext* Context = nullptr;
		FRHIResourceTracker Tracker;
		FRHIDeferredQueue Deferred;
		// DeferredLock is held by producers calling DeferRelease and by the render thread inside BeginFrame.
		std::mutex DeferredLock;
		uint64 NextTimelineValue = 1;
		uint64 FrameIndex = 0;
	};
}
