// Copyright (c) 2026 ath engine team
#pragma once

#include "RHIResources.h"

#include <mutex>

struct ID3D12Device;
struct ID3D12CommandQueue;
struct ID3D12Fence;
struct IDXGIAdapter1;
struct ID3D12DescriptorHeap;

namespace ath
{
	// Ring of CBV/SRV/UAV descriptors. Slots [0, StaticCount) are persistent; the rest recycle per frame.
	struct FD3D12DescriptorRing
	{
		ID3D12DescriptorHeap* Heap = nullptr;
		uint32 Capacity = 0;
		uint32 StaticCount = 0;
		uint32 Head = 0;
		uint32 IncrementSize = 0;
	};

	struct FD3D12DeferredRelease
	{
		FRHIResource* Resource;
		uint64 FenceValue;
	};

	class FD3D12Adapter final : public IRHIBackend
	{
	public:
		static constexpr uint32 DESCRIPTOR_HEAP_SIZE = 65536;
		static constexpr uint32 STATIC_DESCRIPTORS = 4096;
		static constexpr uint32 MAX_DEFERRED_PER_FRAME = 8192;
		static constexpr uint32 FENCE_WAIT_TIMEOUT_MS = 5000;

		FD3D12Adapter() = default;
		~FD3D12Adapter() override;

		ERESULT Initialize(uint32 AdapterIndex) override;
		void Shutdown() override;
		ERESULT CreateTexture(const FRHITextureDesc& Desc, FRHITexture*& OutTexture) override;
		ERESULT CreateBuffer(const FRHIBufferDesc& Desc, FRHIBuffer*& OutBuffer) override;
		void DeferRelease(FRHIResource* Resource, uint64 FenceValue) override;
		void BeginFrame(uint64 FrameIndex) override;
		void EndFrame() override;
		const char* GetName() const override { return "D3D12"; }

		[[nodiscard]] uint64 GetCompletedFence() const;
		[[nodiscard]] ERESULT WaitForFence(uint64 Value, uint32 TimeoutMs);

	private:
		void FlushDeferred(uint64 CompletedFence);

		ID3D12Device* Device = nullptr;
		ID3D12CommandQueue* DirectQueue = nullptr;
		ID3D12Fence* Fence = nullptr;
		IDXGIAdapter1* Adapter = nullptr;
		FD3D12DescriptorRing SrvRing;
		uint64 NextFence = 1;
		uint64 FrameIndex = 0;
		void* FenceEvent = nullptr;

		// DeferredLock is held by any thread calling DeferRelease and by the render thread during FlushDeferred.
		std::mutex DeferredLock;
		TArray<FD3D12DeferredRelease> Deferred;
	};
}
