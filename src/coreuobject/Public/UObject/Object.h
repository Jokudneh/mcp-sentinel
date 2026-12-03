// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"
#include "Containers/String.h"

#include <atomic>
#include <span>
#include <type_traits>

namespace ath
{
	class UObject;

	// Handle = 24-bit table index + 8-bit serial. The serial is bumped on slot reuse so stale handles fail Resolve().
	struct FObjectHandle
	{
		uint32 Packed = 0;

		static constexpr uint32 INDEX_BITS = 24;
		static constexpr uint32 INDEX_MASK = (1u << INDEX_BITS) - 1u;

		[[nodiscard]] uint32 Index() const { return Packed & INDEX_MASK; }
		[[nodiscard]] uint32 Serial() const { return Packed >> INDEX_BITS; }
		[[nodiscard]] bool IsNull() const { return Packed == 0; }
		friend bool operator==(FObjectHandle A, FObjectHandle B) { return A.Packed == B.Packed; }
	};

	enum EObjectFlags : uint32
	{
		RF_NoFlags = 0,
		RF_Transient = 1u << 0,
		RF_PendingKill = 1u << 1,
		RF_Public = 1u << 2,
		RF_NeedsLoad = 1u << 3,
		RF_RootSet = 1u << 4,
		RF_MarkedReachable = 1u << 5,
	};

	// Owned by the global object table. Never constructed on the stack; use NewObject.
	// Reference counting is external (GC reachability), so the destructor only runs from FObjectTable::CollectGarbage.
	class UObject
	{
	public:
		UObject() = default;
		virtual ~UObject() = default;
		UObject(const UObject&) = delete;
		UObject& operator=(const UObject&) = delete;

		[[nodiscard]] FObjectHandle GetHandle() const { return Handle; }
		[[nodiscard]] const FString& GetName() const { return Name; }
		[[nodiscard]] bool HasAnyFlags(uint32 Flags) const { return (ObjectFlags.load(std::memory_order_relaxed) & Flags) != 0; }
		void SetFlags(uint32 Flags) { ObjectFlags.fetch_or(Flags, std::memory_order_relaxed); }
		void ClearFlags(uint32 Flags) { ObjectFlags.fetch_and(~Flags, std::memory_order_relaxed); }

		// Called on the game thread before the object becomes unreachable. Must not resurrect references.
		virtual void BeginDestroy() {}
		virtual void AddReferencedObjects(TArray<UObject*>& OutRefs) const { (void)OutRefs; }

	private:
		friend class FObjectTable;
		FObjectHandle Handle;
		FString Name;
		std::atomic<uint32> ObjectFlags{RF_NoFlags};
	};

	// Slot table in 64Ki-entry chunks. All mutation happens on the game thread; Resolve is lock-free for readers
	// because chunks are never freed or moved once published.
	class FObjectTable
	{
	public:
		static constexpr uint32 CHUNK_ENTRIES = 65536;
		static constexpr uint32 MAX_CHUNKS = 256;

		FObjectTable();
		~FObjectTable();

		[[nodiscard]] ERESULT Register(UObject* Object, const char* Name, FObjectHandle& OutHandle);
		[[nodiscard]] UObject* Resolve(FObjectHandle Handle) const;
		[[nodiscard]] uint32 CollectGarbage(std::span<UObject* const> Roots);
		[[nodiscard]] uint32 GetLiveCount() const { return LiveCount.load(std::memory_order_relaxed); }

	private:
		struct FSlot
		{
			UObject* Object;
			uint8 Serial;
			bool bUsed;
		};

		FSlot* Chunks[MAX_CHUNKS] = {};
		uint32 ChunkCount = 0;
		TArray<uint32> FreeIndices;
		std::atomic<uint32> LiveCount{0};
	};

	extern FObjectTable GObjectTable;

	// Constructs T, registers it in GObjectTable and returns it; nullptr when the table is exhausted.
	// Ownership stays with the table, so callers must never delete the result.
	template <typename T>
	[[nodiscard]] T* NewObject(const char* Name)
	{
		static_assert(std::is_base_of_v<UObject, T>, "NewObject requires a UObject-derived type");
		T* Object = new T();
		FObjectHandle Handle;
		if (Failed(GObjectTable.Register(Object, Name, Handle)))
		{
			delete Object;
			return nullptr;
		}
		return Object;
	}
}
