// Copyright (c) 2026 ath engine team
#include "TransactionLog.h"

#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr uint32 MAX_EDIT_BYTES = 1u << 20;

		uint32 EntryBytes(const FTransaction& T)
		{
			return static_cast<uint32>(T.Before.Num() + T.After.Num());
		}
	}

	void FTransactionLog::Clear()
	{
		for (FTransaction& T : Ring)
		{
			T.Before.Reset();
			T.After.Reset();
		}
		Head = 0;
		UndoCount = 0;
		RedoCount = 0;
		BytesInUse = 0;
	}

	void FTransactionLog::DropOldest()
	{
		if (UndoCount == 0)
		{
			return;
		}
		FTransaction& Oldest = Ring[(Head - UndoCount) % DEPTH];
		BytesInUse -= EntryBytes(Oldest);
		Oldest.Before.Reset();
		Oldest.After.Reset();
		--UndoCount;
	}

	ERESULT FTransactionLog::Record(uint32 ObjectIndex, uint32 Offset, const uint8* Before, const uint8* After, uint32 Bytes, uint64 NowMs)
	{
		if (Before == nullptr || After == nullptr || Bytes == 0 || Bytes > MAX_EDIT_BYTES)
		{
			return ERESULT_INVALIDARG;
		}
		// Merge into the previous entry when it touched exactly the same range of the same object just now.
		if (UndoCount > 0)
		{
			FTransaction& Prev = Ring[(Head - 1) % DEPTH];
			if (Prev.ObjectIndex == ObjectIndex && Prev.Offset == Offset && static_cast<uint32>(Prev.After.Num()) == Bytes
				&& NowMs - Prev.TimestampMs <= MERGE_WINDOW_MS && RedoCount == 0)
			{
				std::memcpy(Prev.After.GetData(), After, Bytes);
				Prev.TimestampMs = NowMs;
				return ERESULT_OK;
			}
		}
		while (BytesInUse + Bytes * 2 > MAX_BYTES && UndoCount > 0)
		{
			DropOldest();
		}
		FTransaction& T = Ring[Head % DEPTH];
		if (UndoCount == DEPTH)
		{
			BytesInUse -= EntryBytes(T);
			--UndoCount;
		}
		T.ObjectIndex = ObjectIndex;
		T.Offset = Offset;
		T.TimestampMs = NowMs;
		T.Before.Empty();
		T.After.Empty();
		T.Before.Append(Before, Bytes);
		T.After.Append(After, Bytes);
		BytesInUse += Bytes * 2;
		++Head;
		// A new edit invalidates anything that could have been redone.
		RedoCount = 0;
		++UndoCount;
		return ERESULT_OK;
	}

	uint32 FTransactionLog::CountForObject(uint32 ObjectIndex) const
	{
		uint32 N = 0;
		for (uint32 i = 0; i < UndoCount; ++i)
		{
			N += Ring[(Head - UndoCount + i) % DEPTH].ObjectIndex == ObjectIndex ? 1u : 0u;
		}
		return N;
	}

	uint32 FTransactionLog::ForgetObject(uint32 ObjectIndex)
	{
		TArray<FTransaction> Kept;
		uint32 Dropped = 0;
		for (uint32 i = 0; i < UndoCount; ++i)
		{
			FTransaction& T = Ring[(Head - UndoCount + i) % DEPTH];
			if (T.ObjectIndex == ObjectIndex)
			{
				BytesInUse -= EntryBytes(T);
				++Dropped;
			}
			else
			{
				Kept.Add(T);
			}
		}
		if (Dropped == 0)
		{
			return 0;
		}
		for (FTransaction& T : Ring)
		{
			T.Before.Reset();
			T.After.Reset();
		}
		Head = 0;
		UndoCount = 0;
		RedoCount = 0;
		for (const FTransaction& T : Kept)
		{
			Ring[Head % DEPTH] = T;
			++Head;
			++UndoCount;
		}
		return Dropped;
	}

	ERESULT FTransactionLog::Undo(uint8* Target, uint32 TargetBytes)
	{
		if (UndoCount == 0)
		{
			return ERESULT_NOTFOUND;
		}
		const FTransaction& T = Ring[(Head - 1) % DEPTH];
		const uint32 N = static_cast<uint32>(T.Before.Num());
		if (T.Offset > TargetBytes || N > TargetBytes - T.Offset)
		{
			return ERESULT_OVERFLOW;
		}
		std::memcpy(Target + T.Offset, T.Before.GetData(), N);
		--Head;
		--UndoCount;
		if (RedoCount < DEPTH)
		{
			++RedoCount;
		}
		return ERESULT_OK;
	}

	ERESULT FTransactionLog::Redo(uint8* Target, uint32 TargetBytes)
	{
		if (RedoCount == 0)
		{
			return ERESULT_NOTFOUND;
		}
		const FTransaction& T = Ring[Head % DEPTH];
		const uint32 N = static_cast<uint32>(T.After.Num());
		if (T.Offset > TargetBytes || N > TargetBytes - T.Offset)
		{
			return ERESULT_OVERFLOW;
		}
		std::memcpy(Target + T.Offset, T.After.GetData(), N);
		++Head;
		++UndoCount;
		--RedoCount;
		return ERESULT_OK;
	}
}
