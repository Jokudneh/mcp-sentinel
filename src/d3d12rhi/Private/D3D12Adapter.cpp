// Copyright (c) 2026 ath engine team
#include "D3D12Adapter.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#include <dxgi1_6.h>
#include <windows.h>
#endif

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		// The E_* HRESULTs map onto ERESULT so backend-neutral callers never see Win32 codes.
#if defined(_WIN32)
		ERESULT FromHResult(HRESULT Hr)
		{
			if (SUCCEEDED(Hr))
			{
				return ERESULT_OK;
			}
			switch (Hr)
			{
			case E_OUTOFMEMORY: return ERESULT_OUTOFMEMORY;
			case E_INVALIDARG: return ERESULT_INVALIDARG;
			case DXGI_ERROR_DEVICE_REMOVED:
			case DXGI_ERROR_DEVICE_RESET: return ERESULT_FAIL;
			case DXGI_ERROR_WAS_STILL_DRAWING: return ERESULT_BUSY;
			default: return ERESULT_FAIL;
			}
		}

		DXGI_FORMAT ToDxgi(ERHIFormat F)
		{
			switch (F)
			{
			case ERHIFormat::R8G8B8A8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
			case ERHIFormat::R8G8B8A8_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			case ERHIFormat::B8G8R8A8_UNORM: return DXGI_FORMAT_B8G8R8A8_UNORM;
			case ERHIFormat::R16G16B16A16_FLOAT: return DXGI_FORMAT_R16G16B16A16_FLOAT;
			case ERHIFormat::R11G11B10_FLOAT: return DXGI_FORMAT_R11G11B10_FLOAT;
			case ERHIFormat::R32_FLOAT: return DXGI_FORMAT_R32_FLOAT;
			case ERHIFormat::R32G32B32A32_FLOAT: return DXGI_FORMAT_R32G32B32A32_FLOAT;
			case ERHIFormat::D32_FLOAT: return DXGI_FORMAT_D32_FLOAT;
			case ERHIFormat::D24_UNORM_S8_UINT: return DXGI_FORMAT_D24_UNORM_S8_UINT;
			case ERHIFormat::BC1_UNORM: return DXGI_FORMAT_BC1_UNORM;
			case ERHIFormat::BC5_UNORM: return DXGI_FORMAT_BC5_UNORM;
			case ERHIFormat::BC7_UNORM: return DXGI_FORMAT_BC7_UNORM;
			default: return DXGI_FORMAT_UNKNOWN;
			}
		}

		D3D12_HEAP_TYPE ToHeap(ERHIHeapType T)
		{
			return T == ERHIHeapType::Upload ? D3D12_HEAP_TYPE_UPLOAD : (T == ERHIHeapType::Readback ? D3D12_HEAP_TYPE_READBACK : D3D12_HEAP_TYPE_DEFAULT);
		}
#endif
	}

	FD3D12Adapter::~FD3D12Adapter()
	{
		Shutdown();
	}

	ERESULT FD3D12Adapter::Initialize(uint32 AdapterIndex)
	{
#if defined(_WIN32)
		IDXGIFactory6* Factory = nullptr;
		HRESULT Hr = CreateDXGIFactory2(0, __uuidof(IDXGIFactory6), reinterpret_cast<void**>(&Factory));
		if (FAILED(Hr))
		{
			UE_LOG(LogRHI, Error, "CreateDXGIFactory2 failed 0x%08X", static_cast<uint32>(Hr));
			return FromHResult(Hr);
		}
		Hr = Factory->EnumAdapterByGpuPreference(AdapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, __uuidof(IDXGIAdapter1), reinterpret_cast<void**>(&Adapter));
		Factory->Release();
		if (FAILED(Hr))
		{
			return ERESULT_NOTFOUND;
		}

		// Feature level 12_1 is the floor: SM6 wave intrinsics and conservative rasterization are used by the renderer.
		Hr = D3D12CreateDevice(Adapter, D3D_FEATURE_LEVEL_12_1, __uuidof(ID3D12Device), reinterpret_cast<void**>(&Device));
		if (FAILED(Hr))
		{
			UE_LOG(LogRHI, Error, "adapter %u cannot create a 12_1 device (0x%08X)", AdapterIndex, static_cast<uint32>(Hr));
			return FromHResult(Hr);
		}

		D3D12_COMMAND_QUEUE_DESC QueueDesc{};
		QueueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		QueueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_HIGH;
		Hr = Device->CreateCommandQueue(&QueueDesc, __uuidof(ID3D12CommandQueue), reinterpret_cast<void**>(&DirectQueue));
		if (FAILED(Hr))
		{
			Shutdown();
			return FromHResult(Hr);
		}
		Hr = Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), reinterpret_cast<void**>(&Fence));
		if (FAILED(Hr))
		{
			Shutdown();
			return FromHResult(Hr);
		}
		FenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
		if (FenceEvent == nullptr)
		{
			Shutdown();
			return ERESULT_FAIL;
		}

		D3D12_DESCRIPTOR_HEAP_DESC HeapDesc{};
		HeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		HeapDesc.NumDescriptors = DESCRIPTOR_HEAP_SIZE;
		HeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		Hr = Device->CreateDescriptorHeap(&HeapDesc, __uuidof(ID3D12DescriptorHeap), reinterpret_cast<void**>(&SrvRing.Heap));
		if (FAILED(Hr))
		{
			Shutdown();
			return FromHResult(Hr);
		}
		SrvRing.Capacity = DESCRIPTOR_HEAP_SIZE;
		SrvRing.StaticCount = STATIC_DESCRIPTORS;
		SrvRing.Head = STATIC_DESCRIPTORS;
		SrvRing.IncrementSize = Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		Deferred.Reserve(MAX_DEFERRED_PER_FRAME);
		UE_LOG(LogRHI, Log, "D3D12 adapter %u ready, descriptor increment %u", AdapterIndex, SrvRing.IncrementSize);
		return ERESULT_OK;
#else
		(void)AdapterIndex;
		return ERESULT_FAIL;
#endif
	}

	void FD3D12Adapter::Shutdown()
	{
#if defined(_WIN32)
		if (Fence != nullptr && DirectQueue != nullptr)
		{
			const uint64 Last = NextFence - 1;
			if (Failed(WaitForFence(Last, FENCE_WAIT_TIMEOUT_MS)))
			{
				UE_LOG(LogRHI, Warning, "shutdown fence %llu not reached within %u ms", Last, FENCE_WAIT_TIMEOUT_MS);
			}
		}
		FlushDeferred(UINT64_MAX);
		if (SrvRing.Heap != nullptr) { SrvRing.Heap->Release(); SrvRing.Heap = nullptr; }
		if (FenceEvent != nullptr) { CloseHandle(static_cast<HANDLE>(FenceEvent)); FenceEvent = nullptr; }
		if (Fence != nullptr) { Fence->Release(); Fence = nullptr; }
		if (DirectQueue != nullptr) { DirectQueue->Release(); DirectQueue = nullptr; }
		if (Device != nullptr) { Device->Release(); Device = nullptr; }
		if (Adapter != nullptr) { Adapter->Release(); Adapter = nullptr; }
#endif
	}

	uint64 FD3D12Adapter::GetCompletedFence() const
	{
#if defined(_WIN32)
		return Fence != nullptr ? Fence->GetCompletedValue() : 0;
#else
		return 0;
#endif
	}

	ERESULT FD3D12Adapter::WaitForFence(uint64 Value, uint32 TimeoutMs)
	{
#if defined(_WIN32)
		if (Fence == nullptr || GetCompletedFence() >= Value)
		{
			return ERESULT_OK;
		}
		const HRESULT Hr = Fence->SetEventOnCompletion(Value, static_cast<HANDLE>(FenceEvent));
		if (FAILED(Hr))
		{
			return FromHResult(Hr);
		}
		const DWORD Wait = WaitForSingleObject(static_cast<HANDLE>(FenceEvent), TimeoutMs);
		return Wait == WAIT_OBJECT_0 ? ERESULT_OK : ERESULT_TIMEOUT;
#else
		(void)Value; (void)TimeoutMs;
		return ERESULT_FAIL;
#endif
	}

	ERESULT FD3D12Adapter::CreateTexture(const FRHITextureDesc& Desc, FRHITexture*& OutTexture)
	{
		OutTexture = nullptr;
		if (Desc.Width == 0 || Desc.Height == 0 || Desc.Format == ERHIFormat::Unknown || Desc.SampleCount == 0)
		{
			return ERESULT_INVALIDARG;
		}
		if (Desc.Width > 16384 || Desc.Height > 16384)
		{
			return ERESULT_INVALIDARG;
		}
#if defined(_WIN32)
		D3D12_RESOURCE_DESC Rd{};
		Rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		Rd.Alignment = 0;
		Rd.Width = Desc.Width;
		Rd.Height = Desc.Height;
		Rd.DepthOrArraySize = Desc.DepthOrArraySize;
		Rd.MipLevels = Desc.MipLevels;
		Rd.Format = ToDxgi(Desc.Format);
		Rd.SampleDesc.Count = Desc.SampleCount;
		Rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		Rd.Flags = D3D12_RESOURCE_FLAG_NONE;
		if (Desc.bRenderTarget) Rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
		if (Desc.bUnorderedAccess) Rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		if (Desc.bDepthStencil) Rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		D3D12_HEAP_PROPERTIES Heap{};
		Heap.Type = D3D12_HEAP_TYPE_DEFAULT;
		ID3D12Resource* Native = nullptr;
		const HRESULT Hr = Device->CreateCommittedResource(&Heap, D3D12_HEAP_FLAG_NONE, &Rd, D3D12_RESOURCE_STATE_COMMON, nullptr, __uuidof(ID3D12Resource), reinterpret_cast<void**>(&Native));
		if (FAILED(Hr))
		{
			UE_LOG(LogRHI, Error, "CreateCommittedResource texture %ux%u failed 0x%08X", Desc.Width, Desc.Height, static_cast<uint32>(Hr));
			return FromHResult(Hr);
		}
		FRHITexture* Tex = new FRHITexture();
		Tex->Desc = Desc;
		Tex->Native = Native;
		OutTexture = Tex;
		return ERESULT_OK;
#else
		return ERESULT_FAIL;
#endif
	}

	ERESULT FD3D12Adapter::CreateBuffer(const FRHIBufferDesc& Desc, FRHIBuffer*& OutBuffer)
	{
		OutBuffer = nullptr;
		if (Desc.SizeBytes == 0)
		{
			return ERESULT_INVALIDARG;
		}
		uint64 Aligned = 0;
		const uint64 Align = Desc.bConstantBuffer ? RHI_CONSTANT_BUFFER_ALIGNMENT : 16u;
		if (!AlignUpChecked(Desc.SizeBytes, Align, Aligned))
		{
			return ERESULT_OVERFLOW;
		}
#if defined(_WIN32)
		D3D12_RESOURCE_DESC Rd{};
		Rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		Rd.Width = Aligned;
		Rd.Height = 1;
		Rd.DepthOrArraySize = 1;
		Rd.MipLevels = 1;
		Rd.Format = DXGI_FORMAT_UNKNOWN;
		Rd.SampleDesc.Count = 1;
		Rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		Rd.Flags = Desc.bUnorderedAccess ? D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS : D3D12_RESOURCE_FLAG_NONE;
		D3D12_HEAP_PROPERTIES Heap{};
		Heap.Type = ToHeap(Desc.HeapType);
		const D3D12_RESOURCE_STATES Initial = Desc.HeapType == ERHIHeapType::Upload ? D3D12_RESOURCE_STATE_GENERIC_READ
			: (Desc.HeapType == ERHIHeapType::Readback ? D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_COMMON);
		ID3D12Resource* Native = nullptr;
		HRESULT Hr = Device->CreateCommittedResource(&Heap, D3D12_HEAP_FLAG_NONE, &Rd, Initial, nullptr, __uuidof(ID3D12Resource), reinterpret_cast<void**>(&Native));
		if (FAILED(Hr))
		{
			return FromHResult(Hr);
		}
		FRHIBuffer* Buf = new FRHIBuffer();
		Buf->Desc = Desc;
		Buf->Native = Native;
		if (Desc.HeapType == ERHIHeapType::Upload)
		{
			D3D12_RANGE NoRead{0, 0};
			Hr = Native->Map(0, &NoRead, &Buf->MappedPtr);
			if (FAILED(Hr))
			{
				Native->Release();
				delete Buf;
				return FromHResult(Hr);
			}
		}
		OutBuffer = Buf;
		return ERESULT_OK;
#else
		return ERESULT_FAIL;
#endif
	}

	void FD3D12Adapter::DeferRelease(FRHIResource* Resource, uint64 FenceValue)
	{
		if (Resource == nullptr)
		{
			return;
		}
		std::lock_guard<std::mutex> Guard(DeferredLock);
		if (Deferred.Num() >= static_cast<int32>(MAX_DEFERRED_PER_FRAME) * static_cast<int32>(RHI_MAX_FRAMES_IN_FLIGHT))
		{
			UE_LOG(LogRHI, Warning, "deferred release queue is saturated at %d entries", Deferred.Num());
		}
		Deferred.Add(FD3D12DeferredRelease{Resource, FenceValue});
	}

	void FD3D12Adapter::FlushDeferred(uint64 CompletedFence)
	{
		std::lock_guard<std::mutex> Guard(DeferredLock);
		for (int32 i = Deferred.Num() - 1; i >= 0; --i)
		{
			if (Deferred[i].FenceValue > CompletedFence)
			{
				continue;
			}
			FRHIResource* R = Deferred[i].Resource;
#if defined(_WIN32)
			if (R->Native != nullptr)
			{
				static_cast<ID3D12Resource*>(R->Native)->Release();
			}
#endif
			delete R;
			Deferred.RemoveAtSwap(i);
		}
	}

	void FD3D12Adapter::BeginFrame(uint64 InFrameIndex)
	{
		FrameIndex = InFrameIndex;
		// Frame N reuses the ring slice of frame N - RHI_MAX_FRAMES_IN_FLIGHT, so that frame's fence must have signalled.
		if (FrameIndex >= RHI_MAX_FRAMES_IN_FLIGHT)
		{
			const uint64 Required = FrameIndex - RHI_MAX_FRAMES_IN_FLIGHT + 1;
			if (Failed(WaitForFence(Required, FENCE_WAIT_TIMEOUT_MS)))
			{
				UE_LOG(LogRHI, Error, "GPU hang suspected: fence %llu not signalled after %u ms", Required, FENCE_WAIT_TIMEOUT_MS);
			}
		}
		SrvRing.Head = SrvRing.StaticCount;
		FlushDeferred(GetCompletedFence());
	}

	void FD3D12Adapter::EndFrame()
	{
#if defined(_WIN32)
		if (DirectQueue != nullptr && Fence != nullptr)
		{
			DirectQueue->Signal(Fence, NextFence++);
		}
#endif
	}
}
