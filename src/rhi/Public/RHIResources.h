// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"
#include "HAL/Platform.h"

#include <atomic>

namespace ath
{
	constexpr uint32 RHI_MAX_FRAMES_IN_FLIGHT = 3;
	constexpr uint32 RHI_MAX_RENDER_TARGETS = 8;
	constexpr uint32 RHI_CONSTANT_BUFFER_ALIGNMENT = 256;
	constexpr uint32 RHI_TEXTURE_PITCH_ALIGNMENT = 256;
	constexpr uint32 RHI_PLACEMENT_ALIGNMENT = 65536;

	enum class ERHIFormat : uint8
	{
		Unknown = 0,
		R8G8B8A8_UNORM,
		R8G8B8A8_SRGB,
		B8G8R8A8_UNORM,
		R16G16B16A16_FLOAT,
		R11G11B10_FLOAT,
		R32_FLOAT,
		R32G32B32A32_FLOAT,
		D32_FLOAT,
		D24_UNORM_S8_UINT,
		BC1_UNORM,
		BC5_UNORM,
		BC7_UNORM,
	};

	enum class ERHIResourceState : uint16
	{
		Common = 0,
		VertexBuffer = 1u << 0,
		ConstantBuffer = 1u << 1,
		IndexBuffer = 1u << 2,
		RenderTarget = 1u << 3,
		UnorderedAccess = 1u << 4,
		DepthWrite = 1u << 5,
		ShaderResource = 1u << 6,
		CopyDest = 1u << 7,
		CopySource = 1u << 8,
		Present = 1u << 9,
	};

	enum class ERHIHeapType : uint8
	{
		Default,
		Upload,
		Readback,
	};

	struct FRHITextureDesc
	{
		uint32 Width = 1;
		uint32 Height = 1;
		uint16 DepthOrArraySize = 1;
		uint16 MipLevels = 1;
		ERHIFormat Format = ERHIFormat::Unknown;
		uint8 SampleCount = 1;
		bool bRenderTarget = false;
		bool bUnorderedAccess = false;
		bool bDepthStencil = false;
	};

	struct FRHIBufferDesc
	{
		uint64 SizeBytes = 0;
		uint32 StrideBytes = 0;
		ERHIHeapType HeapType = ERHIHeapType::Default;
		bool bUnorderedAccess = false;
		bool bConstantBuffer = false;
	};

	// Backend-neutral resource base. Native is an ID3D12Resource* / VkBuffer reinterpreted by the owning backend.
	// RefCount starts at 1; the final Release returns the object to the backend's deferred-delete queue, never frees inline.
	class FRHIResource
	{
	public:
		virtual ~FRHIResource() = default;

		void AddRef() { RefCount.fetch_add(1, std::memory_order_relaxed); }
		[[nodiscard]] uint32 Release()
		{
			const uint32 Prev = RefCount.fetch_sub(1, std::memory_order_acq_rel);
			return Prev - 1;
		}
		[[nodiscard]] uint32 GetRefCount() const { return RefCount.load(std::memory_order_relaxed); }

		void* Native = nullptr;
		uint64 DebugId = 0;
		ERHIResourceState CurrentState = ERHIResourceState::Common;

	private:
		std::atomic<uint32> RefCount{1};
	};

	class FRHITexture : public FRHIResource
	{
	public:
		FRHITextureDesc Desc;
		uint32 SubresourceCount() const { return Desc.MipLevels * Desc.DepthOrArraySize; }
	};

	class FRHIBuffer : public FRHIResource
	{
	public:
		FRHIBufferDesc Desc;
		void* MappedPtr = nullptr;
	};

	[[nodiscard]] constexpr uint32 GetFormatBytesPerPixel(ERHIFormat F)
	{
		switch (F)
		{
		case ERHIFormat::R8G8B8A8_UNORM:
		case ERHIFormat::R8G8B8A8_SRGB:
		case ERHIFormat::B8G8R8A8_UNORM:
		case ERHIFormat::R11G11B10_FLOAT:
		case ERHIFormat::R32_FLOAT:
		case ERHIFormat::D32_FLOAT:
		case ERHIFormat::D24_UNORM_S8_UINT:
			return 4;
		case ERHIFormat::R16G16B16A16_FLOAT:
			return 8;
		case ERHIFormat::R32G32B32A32_FLOAT:
			return 16;
		default:
			return 0;
		}
	}

	[[nodiscard]] constexpr bool IsBlockCompressed(ERHIFormat F)
	{
		return F == ERHIFormat::BC1_UNORM || F == ERHIFormat::BC5_UNORM || F == ERHIFormat::BC7_UNORM;
	}

	[[nodiscard]] constexpr uint32 GetBlockBytes(ERHIFormat F)
	{
		return F == ERHIFormat::BC1_UNORM ? 8u : (IsBlockCompressed(F) ? 16u : 0u);
	}

	struct FRHICommandContextDesc
	{
		uint32 CommandAllocatorCount = RHI_MAX_FRAMES_IN_FLIGHT;
		uint32 ConstantBufferRingBytes = 4u * 1024u * 1024u;
		bool bAsyncCompute = false;
	};

	class IRHIBackend
	{
	public:
		virtual ~IRHIBackend() = default;
		[[nodiscard]] virtual ERESULT Initialize(uint32 AdapterIndex) = 0;
		virtual void Shutdown() = 0;
		[[nodiscard]] virtual ERESULT CreateTexture(const FRHITextureDesc& Desc, FRHITexture*& OutTexture) = 0;
		[[nodiscard]] virtual ERESULT CreateBuffer(const FRHIBufferDesc& Desc, FRHIBuffer*& OutBuffer) = 0;
		virtual void DeferRelease(FRHIResource* Resource, uint64 FenceValue) = 0;
		virtual void BeginFrame(uint64 FrameIndex) = 0;
		virtual void EndFrame() = 0;
		[[nodiscard]] virtual const char* GetName() const = 0;
	};

	struct FRHITextureFootprint
	{
		uint64 TotalBytes = 0;
		uint32 RowPitchMip0 = 0;
		uint32 MipCount = 0;
		uint32 SubresourceCount = 0;
	};

	// Footprint follows the placement rules shared by D3D12 and Vulkan: rows padded to 256 bytes, each
	// subresource start aligned to 512 bytes, whole resource rounded up to RHI_PLACEMENT_ALIGNMENT.
	[[nodiscard]] FRHITextureFootprint ComputeTextureFootprint(const FRHITextureDesc& Desc);
	[[nodiscard]] ERESULT ValidateTextureDesc(const FRHITextureDesc& Desc);
	[[nodiscard]] ERESULT ValidateBufferDesc(const FRHIBufferDesc& Desc);
	[[nodiscard]] bool IsValidStateTransition(ERHIResourceState From, ERHIResourceState To, bool bIsDepthResource);
	[[nodiscard]] const char* GetFormatName(ERHIFormat Format);
	[[nodiscard]] uint32 CalcSubresourceIndex(uint32 Mip, uint32 ArraySlice, uint32 MipLevels);

	struct FRHIMemoryStats
	{
		uint64 TextureBytes = 0;
		uint64 BufferBytes = 0;
		uint32 TextureCount = 0;
		uint32 BufferCount = 0;
		uint64 PeakBytes = 0;
	};

	// Counts live resources and bytes; backends call OnCreate/OnDestroy from their create and deferred-delete paths.
	// Updates are relaxed atomics: the numbers are diagnostics and never gate allocation.
	class FRHIResourceTracker
	{
	public:
		void OnCreate(bool bIsTexture, uint64 Bytes);
		void OnDestroy(bool bIsTexture, uint64 Bytes);
		[[nodiscard]] FRHIMemoryStats Snapshot() const;

	private:
		std::atomic<uint64> TextureBytes{0};
		std::atomic<uint64> BufferBytes{0};
		std::atomic<uint32> TextureCount{0};
		std::atomic<uint32> BufferCount{0};
		std::atomic<uint64> PeakBytes{0};
	};

	// Fence-ordered release queue shared by every backend. Entries are appended in fence order per producer,
	// but producers interleave, so Flush scans the whole list rather than stopping at the first pending entry.
	class FRHIDeferredQueue
	{
	public:
		[[nodiscard]] ERESULT Enqueue(FRHIResource* Resource, uint64 FenceValue);
		uint32 Flush(uint64 CompletedFence, void (*Destroy)(FRHIResource*));
		[[nodiscard]] uint32 Num() const { return static_cast<uint32>(Entries.Num()); }

	private:
		struct FEntry
		{
			FRHIResource* Resource;
			uint64 FenceValue;
		};
		TArray<FEntry> Entries;
	};
}
