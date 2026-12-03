// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"
#include "Misc/AssertionMacros.h"

#include <new>
#include <span>
#include <type_traits>
#include <utility>

namespace ath
{
	void* AthMalloc(SIZE_T Size, uint32 Alignment = MIN_ALIGNMENT);
	void* AthRealloc(void* Ptr, SIZE_T OldSize, SIZE_T NewSize, uint32 Alignment = MIN_ALIGNMENT);
	void AthFree(void* Ptr);

	// Contiguous growable array. Invariants: Count_ <= Cap_, Data == nullptr iff Cap_ == 0,
	// growth factor is 1.5x rounded up to a 16-element boundary to keep reallocations rare on small arrays.
	template <typename T>
	class TArray
	{
		static_assert(alignof(T) <= 64, "over-aligned element types need a dedicated allocator");

	public:
		TArray() = default;
		TArray(const TArray& Other) { Append(Other.Data, Other.Count_); }
		TArray(TArray&& Other) noexcept : Data(Other.Data), Count_(Other.Count_), Cap_(Other.Cap_)
		{
			Other.Data = nullptr;
			Other.Count_ = 0;
			Other.Cap_ = 0;
		}
		~TArray() { Reset(); }

		TArray& operator=(const TArray& Other)
		{
			if (this != &Other)
			{
				Empty();
				Append(Other.Data, Other.Count_);
			}
			return *this;
		}

		TArray& operator=(TArray&& Other) noexcept
		{
			if (this != &Other)
			{
				Reset();
				Data = Other.Data;
				Count_ = Other.Count_;
				Cap_ = Other.Cap_;
				Other.Data = nullptr;
				Other.Count_ = 0;
				Other.Cap_ = 0;
			}
			return *this;
		}

		[[nodiscard]] int32 Num() const { return NumValue(); }
		[[nodiscard]] int32 GetSlack() const { return static_cast<int32>(Cap_ - Count_); }
		[[nodiscard]] bool IsEmpty() const { return Count_ == 0; }
		[[nodiscard]] T* GetData() { return Data; }
		[[nodiscard]] const T* GetData() const { return Data; }
		[[nodiscard]] std::span<T> AsSpan() { return std::span<T>(Data, Count_); }
		[[nodiscard]] std::span<const T> AsSpan() const { return std::span<const T>(Data, Count_); }

		T& operator[](int32 Index)
		{
			checkf(Index >= 0 && static_cast<uint32>(Index) < Count_, "TArray index %d out of range %u", Index, Count_);
			return Data[Index];
		}
		const T& operator[](int32 Index) const
		{
			checkf(Index >= 0 && static_cast<uint32>(Index) < Count_, "TArray index %d out of range %u", Index, Count_);
			return Data[Index];
		}

		T* begin() { return Data; }
		T* end() { return Data + Count_; }
		const T* begin() const { return Data; }
		const T* end() const { return Data + Count_; }

		[[nodiscard]] ERESULT Reserve(uint32 NewMax)
		{
			if (NewMax <= Cap_)
			{
				return ERESULT_OK;
			}
			if (NewMax > static_cast<uint32>(INT32_MAX) / sizeof(T))
			{
				return ERESULT_OVERFLOW;
			}
			T* NewData = static_cast<T*>(AthMalloc(static_cast<SIZE_T>(NewMax) * sizeof(T), alignof(T) < MIN_ALIGNMENT ? MIN_ALIGNMENT : alignof(T)));
			if (NewData == nullptr)
			{
				return ERESULT_OUTOFMEMORY;
			}
			for (uint32 i = 0; i < Count_; ++i)
			{
				::new (NewData + i) T(std::move(Data[i]));
				Data[i].~T();
			}
			AthFree(Data);
			Data = NewData;
			Cap_ = NewMax;
			return ERESULT_OK;
		}

		int32 Add(T Item)
		{
			if (Count_ == Cap_)
			{
				const uint32 Grow = Cap_ + (Cap_ >> 1) + 8;
				const uint32 NewMax = static_cast<uint32>(AlignUp(Grow, 16));
				verify(Succeeded(Reserve(NewMax)));
			}
			::new (Data + Count_) T(std::move(Item));
			return static_cast<int32>(Count_++);
		}

		void Append(const T* Src, uint32 Count)
		{
			if (Count == 0)
			{
				return;
			}
			checkf(Count_ <= UINT32_MAX - Count, "TArray::Append overflow");
			verify(Succeeded(Reserve(Count_ + Count)));
			for (uint32 i = 0; i < Count; ++i)
			{
				::new (Data + Count_ + i) T(Src[i]);
			}
			Count_ += Count;
		}

		// Order-preserving removal; O(n). Use RemoveAtSwap when order does not matter.
		void RemoveAt(int32 Index)
		{
			check(Index >= 0 && static_cast<uint32>(Index) < Count_);
			Data[Index].~T();
			for (uint32 i = static_cast<uint32>(Index); i + 1 < Count_; ++i)
			{
				::new (Data + i) T(std::move(Data[i + 1]));
				Data[i + 1].~T();
			}
			--Count_;
		}

		void RemoveAtSwap(int32 Index)
		{
			check(Index >= 0 && static_cast<uint32>(Index) < Count_);
			Data[Index].~T();
			if (static_cast<uint32>(Index) != Count_ - 1)
			{
				::new (Data + Index) T(std::move(Data[Count_ - 1]));
				Data[Count_ - 1].~T();
			}
			--Count_;
		}

		void Empty()
		{
			for (uint32 i = 0; i < Count_; ++i)
			{
				Data[i].~T();
			}
			Count_ = 0;
		}

		void Reset()
		{
			Empty();
			AthFree(Data);
			Data = nullptr;
			Cap_ = 0;
		}

	private:
		int32 NumValue() const { return static_cast<int32>(Count_); }

		T* Data = nullptr;
		uint32 Count_ = 0;
		uint32 Cap_ = 0;
	};
}
