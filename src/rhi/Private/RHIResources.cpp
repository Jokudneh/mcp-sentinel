// Copyright (c) 2026 ath engine team
#include "RHIResources.h"

#include <algorithm>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MAX_TEXTURE_DIMENSION = 16384;
		constexpr uint32 MAX_ARRAY_SIZE = 2048;
		constexpr uint32 MAX_MIPS = 15;
		constexpr uint64 MAX_BUFFER_BYTES = 1ull << 32;
		constexpr uint64 SUBRESOURCE_ALIGNMENT = 512;

		uint32 MipDimension(uint32 Base, uint32 Mip)
		{
			const uint32 D = Base >> Mip;
			return D == 0 ? 1u : D;
		}

		// Row pitch of one mip in bytes, before alignment. Block compressed formats count 4x4 blocks.
		uint64 RowBytes(ERHIFormat Format, uint32 Width)
		{
			if (IsBlockCompressed(Format))
			{
				const uint32 Blocks = (Width + 3) / 4;
				return static_cast<uint64>(Blocks) * GetBlockBytes(Format);
			}
			return static_cast<uint64>(Width) * GetFormatBytesPerPixel(Format);
		}

		uint32 RowCount(ERHIFormat Format, uint32 Height)
		{
			return IsBlockCompressed(Format) ? (Height + 3) / 4 : Height;
		}

		constexpr uint16 StateBits(ERHIResourceState S) { return static_cast<uint16>(S); }
	}

	const char* GetFormatName(ERHIFormat Format)
	{
		switch (Format)
		{
		case ERHIFormat::R8G8B8A8_UNORM: return "R8G8B8A8_UNORM";
		case ERHIFormat::R8G8B8A8_SRGB: return "R8G8B8A8_SRGB";
		case ERHIFormat::B8G8R8A8_UNORM: return "B8G8R8A8_UNORM";
		case ERHIFormat::R16G16B16A16_FLOAT: return "R16G16B16A16_FLOAT";
		case ERHIFormat::R11G11B10_FLOAT: return "R11G11B10_FLOAT";
		case ERHIFormat::R32_FLOAT: return "R32_FLOAT";
		case ERHIFormat::R32G32B32A32_FLOAT: return "R32G32B32A32_FLOAT";
		case ERHIFormat::D32_FLOAT: return "D32_FLOAT";
		case ERHIFormat::D24_UNORM_S8_UINT: return "D24_UNORM_S8_UINT";
		case ERHIFormat::BC1_UNORM: return "BC1_UNORM";
		case ERHIFormat::BC5_UNORM: return "BC5_UNORM";
		case ERHIFormat::BC7_UNORM: return "BC7_UNORM";
		case ERHIFormat::Unknown: break;
		}
		return "Unknown";
	}

	uint32 CalcSubresourceIndex(uint32 Mip, uint32 ArraySlice, uint32 MipLevels)
	{
		return Mip + ArraySlice * MipLevels;
	}

	FRHITextureFootprint ComputeTextureFootprint(const FRHITextureDesc& Desc)
	{
		FRHITextureFootprint Out;
		Out.MipCount = Desc.MipLevels;
		Out.SubresourceCount = static_cast<uint32>(Desc.MipLevels) * Desc.DepthOrArraySize;
		uint64 Offset = 0;
		for (uint32 Slice = 0; Slice < Desc.DepthOrArraySize; ++Slice)
		{
			for (uint32 Mip = 0; Mip < Desc.MipLevels; ++Mip)
			{
				const uint32 W = MipDimension(Desc.Width, Mip);
				const uint32 H = MipDimension(Desc.Height, Mip);
				const uint64 Pitch = AlignUp(RowBytes(Desc.Format, W), RHI_TEXTURE_PITCH_ALIGNMENT);
				if (Slice == 0 && Mip == 0)
				{
					Out.RowPitchMip0 = static_cast<uint32>(Pitch);
				}
				Offset = AlignUp(Offset, SUBRESOURCE_ALIGNMENT);
				Offset += Pitch * RowCount(Desc.Format, H) * Desc.SampleCount;
			}
		}
		Out.TotalBytes = AlignUp(Offset, RHI_PLACEMENT_ALIGNMENT);
		return Out;
	}

	ERESULT ValidateTextureDesc(const FRHITextureDesc& Desc)
	{
		if (Desc.Format == ERHIFormat::Unknown)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.Width == 0 || Desc.Height == 0 || Desc.Width > MAX_TEXTURE_DIMENSION || Desc.Height > MAX_TEXTURE_DIMENSION)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.DepthOrArraySize == 0 || Desc.DepthOrArraySize > MAX_ARRAY_SIZE)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.MipLevels == 0 || Desc.MipLevels > MAX_MIPS)
		{
			return ERESULT_INVALIDARG;
		}
		// A full chain needs floor(log2(max(w, h))) + 1 levels; more would reach 0x0.
		uint32 Largest = Desc.Width > Desc.Height ? Desc.Width : Desc.Height;
		uint32 MaxMips = 1;
		while (Largest > 1)
		{
			Largest >>= 1;
			++MaxMips;
		}
		if (Desc.MipLevels > MaxMips)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.SampleCount != 1 && Desc.SampleCount != 2 && Desc.SampleCount != 4 && Desc.SampleCount != 8)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.bDepthStencil && Desc.Format != ERHIFormat::D32_FLOAT && Desc.Format != ERHIFormat::D24_UNORM_S8_UINT)
		{
			return ERESULT_INVALIDARG;
		}
		if (IsBlockCompressed(Desc.Format) && (Desc.bRenderTarget || Desc.bUnorderedAccess || Desc.SampleCount != 1))
		{
			return ERESULT_INVALIDARG;
		}
		return ERESULT_OK;
	}

	ERESULT ValidateBufferDesc(const FRHIBufferDesc& Desc)
	{
		if (Desc.SizeBytes == 0)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.SizeBytes > MAX_BUFFER_BYTES)
		{
			return ERESULT_OVERFLOW;
		}
		if (Desc.bConstantBuffer && (Desc.bUnorderedAccess || Desc.SizeBytes > 65536))
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.HeapType != ERHIHeapType::Default && Desc.bUnorderedAccess)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.StrideBytes != 0 && (Desc.SizeBytes % Desc.StrideBytes) != 0)
		{
			return ERESULT_INVALIDARG;
		}
		return ERESULT_OK;
	}

	bool IsValidStateTransition(ERHIResourceState From, ERHIResourceState To, bool bIsDepthResource)
	{
		if (From == To)
		{
			return true;
		}
		const uint16 ToBits = StateBits(To);
		const uint16 DepthWrite = StateBits(ERHIResourceState::DepthWrite);
		const uint16 RenderTarget = StateBits(ERHIResourceState::RenderTarget);
		// Depth resources may never be render targets and colour resources may never be depth-written.
		if (bIsDepthResource && (ToBits & RenderTarget) != 0)
		{
			return false;
		}
		if (!bIsDepthResource && (ToBits & DepthWrite) != 0)
		{
			return false;
		}
		// Present is only reachable from RenderTarget or Common.
		if (To == ERHIResourceState::Present)
		{
			return From == ERHIResourceState::RenderTarget || From == ERHIResourceState::Common;
		}
		// Write states are exclusive: combining RenderTarget, UnorderedAccess and CopyDest in one state is illegal.
		const uint16 WriteMask = RenderTarget | StateBits(ERHIResourceState::UnorderedAccess) | StateBits(ERHIResourceState::CopyDest) | DepthWrite;
		const uint16 WriteBits = ToBits & WriteMask;
		return (WriteBits & (WriteBits - 1)) == 0;
	}

	void FRHIResourceTracker::OnCreate(bool bIsTexture, uint64 Bytes)
	{
		(bIsTexture ? TextureBytes : BufferBytes).fetch_add(Bytes, std::memory_order_relaxed);
		(bIsTexture ? TextureCount : BufferCount).fetch_add(1, std::memory_order_relaxed);
		const uint64 Now = TextureBytes.load(std::memory_order_relaxed) + BufferBytes.load(std::memory_order_relaxed);
		uint64 Peak = PeakBytes.load(std::memory_order_relaxed);
		while (Now > Peak && !PeakBytes.compare_exchange_weak(Peak, Now, std::memory_order_relaxed))
		{
		}
	}

	void FRHIResourceTracker::OnDestroy(bool bIsTexture, uint64 Bytes)
	{
		(bIsTexture ? TextureBytes : BufferBytes).fetch_sub(Bytes, std::memory_order_relaxed);
		(bIsTexture ? TextureCount : BufferCount).fetch_sub(1, std::memory_order_relaxed);
	}

	FRHIMemoryStats FRHIResourceTracker::Snapshot() const
	{
		FRHIMemoryStats S;
		S.TextureBytes = TextureBytes.load(std::memory_order_relaxed);
		S.BufferBytes = BufferBytes.load(std::memory_order_relaxed);
		S.TextureCount = TextureCount.load(std::memory_order_relaxed);
		S.BufferCount = BufferCount.load(std::memory_order_relaxed);
		S.PeakBytes = PeakBytes.load(std::memory_order_relaxed);
		return S;
	}

	ERESULT FRHIDeferredQueue::Enqueue(FRHIResource* Resource, uint64 FenceValue)
	{
		if (Resource == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Entries.Num() >= (1 << 20))
		{
			UE_LOG(LogRHI, Error, "deferred queue exceeded %d entries; a fence is not advancing", 1 << 20);
			return ERESULT_OVERFLOW;
		}
		Entries.Add(FEntry{Resource, FenceValue});
		return ERESULT_OK;
	}

	uint32 FRHIDeferredQueue::Flush(uint64 CompletedFence, void (*Destroy)(FRHIResource*))
	{
		check(Destroy != nullptr);
		uint32 Released = 0;
		for (int32 i = Entries.Num() - 1; i >= 0; --i)
		{
			if (Entries[i].FenceValue > CompletedFence)
			{
				continue;
			}
			FRHIResource* R = Entries[i].Resource;
			Entries.RemoveAtSwap(i);
			// A resource can be re-referenced between Release and the fence; only the last owner destroys it.
			if (R->Release() == 0)
			{
				Destroy(R);
				++Released;
			}
		}
		return Released;
	}
}
