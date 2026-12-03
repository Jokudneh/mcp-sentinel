// Copyright (c) 2026 ath engine team
#include "VulkanRHIBackend.h"

#include <cstring>

#if ATH_RHI_VULKAN
#include <vulkan/vulkan.h>
#endif

#include "CoreMinimal.h"

namespace ath
{
#if ATH_RHI_VULKAN
	struct FVulkanContext
	{
		VkInstance Instance = VK_NULL_HANDLE;
		VkPhysicalDevice Physical = VK_NULL_HANDLE;
		VkDevice Device = VK_NULL_HANDLE;
		VkQueue GraphicsQueue = VK_NULL_HANDLE;
		VkSemaphore Timeline = VK_NULL_HANDLE;
		VkPhysicalDeviceMemoryProperties MemoryProps{};
		uint32 GraphicsFamily = 0;
	};

	namespace
	{
		ERESULT FromVk(VkResult R)
		{
			switch (R)
			{
			case VK_SUCCESS: return ERESULT_OK;
			case VK_ERROR_OUT_OF_HOST_MEMORY:
			case VK_ERROR_OUT_OF_DEVICE_MEMORY: return ERESULT_OUTOFMEMORY;
			case VK_TIMEOUT: return ERESULT_TIMEOUT;
			case VK_ERROR_DEVICE_LOST: return ERESULT_FAIL;
			case VK_NOT_READY: return ERESULT_BUSY;
			default: return ERESULT_FAIL;
			}
		}

		VkFormat ToVkFormat(ERHIFormat F)
		{
			switch (F)
			{
			case ERHIFormat::R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
			case ERHIFormat::R8G8B8A8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
			case ERHIFormat::B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
			case ERHIFormat::R16G16B16A16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
			case ERHIFormat::R11G11B10_FLOAT: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
			case ERHIFormat::R32_FLOAT: return VK_FORMAT_R32_SFLOAT;
			case ERHIFormat::R32G32B32A32_FLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
			case ERHIFormat::D32_FLOAT: return VK_FORMAT_D32_SFLOAT;
			case ERHIFormat::D24_UNORM_S8_UINT: return VK_FORMAT_D24_UNORM_S8_UINT;
			case ERHIFormat::BC1_UNORM: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
			case ERHIFormat::BC5_UNORM: return VK_FORMAT_BC5_UNORM_BLOCK;
			case ERHIFormat::BC7_UNORM: return VK_FORMAT_BC7_UNORM_BLOCK;
			default: return VK_FORMAT_UNDEFINED;
			}
		}

		int32 FindMemoryType(const VkPhysicalDeviceMemoryProperties& Props, uint32 TypeBits, VkMemoryPropertyFlags Wanted)
		{
			for (uint32 i = 0; i < Props.memoryTypeCount; ++i)
			{
				if ((TypeBits & (1u << i)) && (Props.memoryTypes[i].propertyFlags & Wanted) == Wanted)
				{
					return static_cast<int32>(i);
				}
			}
			return -1;
		}

		VkMemoryPropertyFlags ToMemoryFlags(ERHIHeapType T)
		{
			switch (T)
			{
			case ERHIHeapType::Upload: return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
			case ERHIHeapType::Readback: return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
			default: return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			}
		}

		struct FVulkanNative
		{
			VkImage Image = VK_NULL_HANDLE;
			VkBuffer Buffer = VK_NULL_HANDLE;
			VkDeviceMemory Memory = VK_NULL_HANDLE;
			uint64 Bytes = 0;
			bool bIsTexture = false;
		};
	}
#else
	struct FVulkanContext
	{
		uint32 Unused = 0;
	};
#endif

	FVulkanRHIBackend::FVulkanRHIBackend() = default;

	FVulkanRHIBackend::~FVulkanRHIBackend()
	{
		Shutdown();
	}

	ERESULT FVulkanRHIBackend::Initialize(uint32 AdapterIndex)
	{
#if ATH_RHI_VULKAN
		Context = new FVulkanContext();
		VkApplicationInfo App{VK_STRUCTURE_TYPE_APPLICATION_INFO};
		App.pApplicationName = "ath";
		App.applicationVersion = FBuildInfo::Packed();
		App.apiVersion = VK_API_VERSION_1_3;
		VkInstanceCreateInfo InstanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
		InstanceInfo.pApplicationInfo = &App;
		VkResult R = vkCreateInstance(&InstanceInfo, nullptr, &Context->Instance);
		if (R != VK_SUCCESS)
		{
			UE_LOG(LogRHI, Error, "vkCreateInstance failed (%d)", static_cast<int>(R));
			Shutdown();
			return FromVk(R);
		}

		uint32 DeviceCount = 0;
		vkEnumeratePhysicalDevices(Context->Instance, &DeviceCount, nullptr);
		if (AdapterIndex >= DeviceCount)
		{
			Shutdown();
			return ERESULT_NOTFOUND;
		}
		TArray<VkPhysicalDevice> Devices;
		for (uint32 i = 0; i < DeviceCount; ++i)
		{
			Devices.Add(VK_NULL_HANDLE);
		}
		vkEnumeratePhysicalDevices(Context->Instance, &DeviceCount, Devices.GetData());
		Context->Physical = Devices[static_cast<int32>(AdapterIndex)];
		vkGetPhysicalDeviceMemoryProperties(Context->Physical, &Context->MemoryProps);

		uint32 FamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(Context->Physical, &FamilyCount, nullptr);
		TArray<VkQueueFamilyProperties> Families;
		for (uint32 i = 0; i < FamilyCount; ++i)
		{
			Families.Add(VkQueueFamilyProperties{});
		}
		vkGetPhysicalDeviceQueueFamilyProperties(Context->Physical, &FamilyCount, Families.GetData());
		bool bFound = false;
		for (uint32 i = 0; i < FamilyCount && !bFound; ++i)
		{
			if (Families[static_cast<int32>(i)].queueFlags & VK_QUEUE_GRAPHICS_BIT)
			{
				Context->GraphicsFamily = i;
				bFound = true;
			}
		}
		if (!bFound)
		{
			Shutdown();
			return ERESULT_NOTFOUND;
		}

		const float Priority = 1.0f;
		VkDeviceQueueCreateInfo QueueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
		QueueInfo.queueFamilyIndex = Context->GraphicsFamily;
		QueueInfo.queueCount = 1;
		QueueInfo.pQueuePriorities = &Priority;
		VkPhysicalDeviceVulkan12Features Features12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
		Features12.timelineSemaphore = VK_TRUE;
		Features12.descriptorIndexing = VK_TRUE;
		VkDeviceCreateInfo DeviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
		DeviceInfo.pNext = &Features12;
		DeviceInfo.queueCreateInfoCount = 1;
		DeviceInfo.pQueueCreateInfos = &QueueInfo;
		R = vkCreateDevice(Context->Physical, &DeviceInfo, nullptr, &Context->Device);
		if (R != VK_SUCCESS)
		{
			Shutdown();
			return FromVk(R);
		}
		vkGetDeviceQueue(Context->Device, Context->GraphicsFamily, 0, &Context->GraphicsQueue);

		VkSemaphoreTypeCreateInfo TimelineInfo{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
		TimelineInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		VkSemaphoreCreateInfo SemInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
		SemInfo.pNext = &TimelineInfo;
		R = vkCreateSemaphore(Context->Device, &SemInfo, nullptr, &Context->Timeline);
		if (R != VK_SUCCESS)
		{
			Shutdown();
			return FromVk(R);
		}
		UE_LOG(LogRHI, Log, "Vulkan adapter %u ready, queue family %u", AdapterIndex, Context->GraphicsFamily);
		return ERESULT_OK;
#else
		(void)AdapterIndex;
		return ERESULT_FAIL;
#endif
	}

	uint64 FVulkanRHIBackend::GetCompletedValue() const
	{
#if ATH_RHI_VULKAN
		uint64 Value = 0;
		if (Context != nullptr && Context->Timeline != VK_NULL_HANDLE)
		{
			vkGetSemaphoreCounterValue(Context->Device, Context->Timeline, &Value);
		}
		return Value;
#else
		return 0;
#endif
	}

	void FVulkanRHIBackend::Shutdown()
	{
		if (Context == nullptr)
		{
			return;
		}
#if ATH_RHI_VULKAN
		if (Context->Device != VK_NULL_HANDLE)
		{
			vkDeviceWaitIdle(Context->Device);
		}
		{
			std::lock_guard<std::mutex> Guard(DeferredLock);
			Deferred.Flush(UINT64_MAX, [](FRHIResource* R)
			{
				FVulkanNative* N = static_cast<FVulkanNative*>(R->Native);
				delete N;
				delete R;
			});
		}
		if (Context->Timeline != VK_NULL_HANDLE) { vkDestroySemaphore(Context->Device, Context->Timeline, nullptr); }
		if (Context->Device != VK_NULL_HANDLE) { vkDestroyDevice(Context->Device, nullptr); }
		if (Context->Instance != VK_NULL_HANDLE) { vkDestroyInstance(Context->Instance, nullptr); }
#endif
		delete Context;
		Context = nullptr;
	}

	ERESULT FVulkanRHIBackend::CreateTexture(const FRHITextureDesc& Desc, FRHITexture*& OutTexture)
	{
		OutTexture = nullptr;
		const ERESULT Valid = ValidateTextureDesc(Desc);
		if (Failed(Valid))
		{
			return Valid;
		}
#if ATH_RHI_VULKAN
		if (Context == nullptr)
		{
			return ERESULT_FAIL;
		}
		VkImageCreateInfo Info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		Info.imageType = VK_IMAGE_TYPE_2D;
		Info.format = ToVkFormat(Desc.Format);
		Info.extent = {Desc.Width, Desc.Height, 1};
		Info.mipLevels = Desc.MipLevels;
		Info.arrayLayers = Desc.DepthOrArraySize;
		Info.samples = static_cast<VkSampleCountFlagBits>(Desc.SampleCount);
		Info.tiling = VK_IMAGE_TILING_OPTIMAL;
		Info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
		if (Desc.bRenderTarget) Info.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		if (Desc.bUnorderedAccess) Info.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
		if (Desc.bDepthStencil) Info.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		Info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		Info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		FVulkanNative* Native = new FVulkanNative();
		VkResult R = vkCreateImage(Context->Device, &Info, nullptr, &Native->Image);
		if (R != VK_SUCCESS)
		{
			delete Native;
			return FromVk(R);
		}
		VkMemoryRequirements Req;
		vkGetImageMemoryRequirements(Context->Device, Native->Image, &Req);
		const int32 Type = FindMemoryType(Context->MemoryProps, Req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (Type < 0)
		{
			vkDestroyImage(Context->Device, Native->Image, nullptr);
			delete Native;
			return ERESULT_NOTFOUND;
		}
		VkMemoryAllocateInfo Alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
		Alloc.allocationSize = Req.size;
		Alloc.memoryTypeIndex = static_cast<uint32>(Type);
		R = vkAllocateMemory(Context->Device, &Alloc, nullptr, &Native->Memory);
		if (R == VK_SUCCESS)
		{
			R = vkBindImageMemory(Context->Device, Native->Image, Native->Memory, 0);
		}
		if (R != VK_SUCCESS)
		{
			if (Native->Memory != VK_NULL_HANDLE) { vkFreeMemory(Context->Device, Native->Memory, nullptr); }
			vkDestroyImage(Context->Device, Native->Image, nullptr);
			delete Native;
			return FromVk(R);
		}
		Native->Bytes = Req.size;
		Native->bIsTexture = true;
		FRHITexture* Tex = new FRHITexture();
		Tex->Desc = Desc;
		Tex->Native = Native;
		Tracker.OnCreate(true, Req.size);
		OutTexture = Tex;
		return ERESULT_OK;
#else
		return ERESULT_FAIL;
#endif
	}

	ERESULT FVulkanRHIBackend::CreateBuffer(const FRHIBufferDesc& Desc, FRHIBuffer*& OutBuffer)
	{
		OutBuffer = nullptr;
		const ERESULT Valid = ValidateBufferDesc(Desc);
		if (Failed(Valid))
		{
			return Valid;
		}
#if ATH_RHI_VULKAN
		if (Context == nullptr)
		{
			return ERESULT_FAIL;
		}
		VkBufferCreateInfo Info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		Info.size = Desc.SizeBytes;
		Info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
		if (Desc.bConstantBuffer) Info.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		if (Desc.bUnorderedAccess) Info.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		Info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		FVulkanNative* Native = new FVulkanNative();
		VkResult R = vkCreateBuffer(Context->Device, &Info, nullptr, &Native->Buffer);
		if (R != VK_SUCCESS)
		{
			delete Native;
			return FromVk(R);
		}
		VkMemoryRequirements Req;
		vkGetBufferMemoryRequirements(Context->Device, Native->Buffer, &Req);
		const int32 Type = FindMemoryType(Context->MemoryProps, Req.memoryTypeBits, ToMemoryFlags(Desc.HeapType));
		if (Type < 0)
		{
			vkDestroyBuffer(Context->Device, Native->Buffer, nullptr);
			delete Native;
			return ERESULT_NOTFOUND;
		}
		VkMemoryAllocateInfo Alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
		Alloc.allocationSize = Req.size;
		Alloc.memoryTypeIndex = static_cast<uint32>(Type);
		R = vkAllocateMemory(Context->Device, &Alloc, nullptr, &Native->Memory);
		void* Mapped = nullptr;
		if (R == VK_SUCCESS)
		{
			R = vkBindBufferMemory(Context->Device, Native->Buffer, Native->Memory, 0);
		}
		if (R == VK_SUCCESS && Desc.HeapType == ERHIHeapType::Upload)
		{
			R = vkMapMemory(Context->Device, Native->Memory, 0, VK_WHOLE_SIZE, 0, &Mapped);
		}
		if (R != VK_SUCCESS)
		{
			if (Native->Memory != VK_NULL_HANDLE) { vkFreeMemory(Context->Device, Native->Memory, nullptr); }
			vkDestroyBuffer(Context->Device, Native->Buffer, nullptr);
			delete Native;
			return FromVk(R);
		}
		Native->Bytes = Req.size;
		FRHIBuffer* Buf = new FRHIBuffer();
		Buf->Desc = Desc;
		Buf->Native = Native;
		Buf->MappedPtr = Mapped;
		Tracker.OnCreate(false, Req.size);
		OutBuffer = Buf;
		return ERESULT_OK;
#else
		return ERESULT_FAIL;
#endif
	}

	void FVulkanRHIBackend::DeferRelease(FRHIResource* Resource, uint64 FenceValue)
	{
		std::lock_guard<std::mutex> Guard(DeferredLock);
		if (Failed(Deferred.Enqueue(Resource, FenceValue)))
		{
			UE_LOG(LogRHI, Error, "dropping deferred release for resource %llu", Resource != nullptr ? Resource->DebugId : 0ull);
		}
	}

	void FVulkanRHIBackend::BeginFrame(uint64 InFrameIndex)
	{
		FrameIndex = InFrameIndex;
#if ATH_RHI_VULKAN
		if (Context == nullptr)
		{
			return;
		}
		if (FrameIndex >= RHI_MAX_FRAMES_IN_FLIGHT)
		{
			uint64 Wanted = FrameIndex - RHI_MAX_FRAMES_IN_FLIGHT + 1;
			VkSemaphoreWaitInfo Wait{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
			Wait.semaphoreCount = 1;
			Wait.pSemaphores = &Context->Timeline;
			Wait.pValues = &Wanted;
			const VkResult R = vkWaitSemaphores(Context->Device, &Wait, static_cast<uint64>(FRAME_WAIT_TIMEOUT_MS) * 1000000ull);
			if (R == VK_TIMEOUT)
			{
				UE_LOG(LogRHI, Error, "frame %llu stalled: timeline %llu not reached in %u ms", FrameIndex, Wanted, FRAME_WAIT_TIMEOUT_MS);
			}
		}
		std::lock_guard<std::mutex> Guard(DeferredLock);
		const uint32 Freed = Deferred.Flush(GetCompletedValue(), [](FRHIResource* R)
		{
			FVulkanNative* N = static_cast<FVulkanNative*>(R->Native);
			delete N;
			delete R;
		});
		if (Freed != 0)
		{
			UE_LOG(LogRHI, VeryVerbose, "released %u deferred resources at frame %llu", Freed, FrameIndex);
		}
#endif
	}

	void FVulkanRHIBackend::EndFrame()
	{
#if ATH_RHI_VULKAN
		if (Context == nullptr)
		{
			return;
		}
		VkTimelineSemaphoreSubmitInfo Timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
		const uint64 Signal = NextTimelineValue++;
		Timeline.signalSemaphoreValueCount = 1;
		Timeline.pSignalSemaphoreValues = &Signal;
		VkSubmitInfo Submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		Submit.pNext = &Timeline;
		Submit.signalSemaphoreCount = 1;
		Submit.pSignalSemaphores = &Context->Timeline;
		if (vkQueueSubmit(Context->GraphicsQueue, 1, &Submit, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			UE_LOG(LogRHI, Error, "vkQueueSubmit failed at frame %llu", FrameIndex);
		}
#endif
	}
}
