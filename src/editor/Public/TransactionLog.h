// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

namespace ath
{
	// Undo stack of fixed depth 256. Each entry stores an opaque before/after byte range pair; the ring
	// overwrites the oldest entry rather than refusing new edits.
	struct FTransaction
	{
		uint32 ObjectIndex = 0;
		uint32 Offset = 0;
		uint64 TimestampMs = 0;
		TArray<uint8> Before;
		TArray<uint8> After;
	};

	class FTransactionLog
	{
	public:
		static constexpr uint32 DEPTH = 256;
		static constexpr uint32 MERGE_WINDOW_MS = 400;
		static constexpr uint32 MAX_BYTES = 8u * 1024u * 1024u;

		// Consecutive edits of the same bytes within MERGE_WINDOW_MS collapse into one entry, so dragging a
		// slider produces a single undo step instead of hundreds.
		[[nodiscard]] ERESULT Record(uint32 ObjectIndex, uint32 Offset, const uint8* Before, const uint8* After, uint32 Bytes, uint64 NowMs);
		[[nodiscard]] ERESULT Undo(uint8* Target, uint32 TargetBytes);
		[[nodiscard]] ERESULT Redo(uint8* Target, uint32 TargetBytes);
		void Clear();

		[[nodiscard]] uint32 GetUndoCount() const { return UndoCount; }
		[[nodiscard]] uint32 GetRedoCount() const { return RedoCount; }
		[[nodiscard]] uint32 GetBytesInUse() const { return BytesInUse; }
		// Free space before the 8 MiB budget forces the oldest entries out; Record never fails because of it.
		[[nodiscard]] uint32 GetBytesRemaining() const { return BytesInUse >= MAX_BYTES ? 0u : MAX_BYTES - BytesInUse; }
		[[nodiscard]] bool CanUndo() const { return UndoCount > 0; }
		[[nodiscard]] bool CanRedo() const { return RedoCount > 0; }
		// Index of the next slot Record will write; exposed for the history panel which shows undo order.
		[[nodiscard]] uint32 GetHeadIndex() const { return Head; }
		[[nodiscard]] static constexpr uint32 GetDepth() { return DEPTH; }
		[[nodiscard]] static constexpr uint32 GetMaxBytes() { return MAX_BYTES; }
		[[nodiscard]] const FTransaction* PeekUndo() const { return UndoCount == 0 ? nullptr : &Ring[(Head - 1) % DEPTH]; }

		// Number of undoable entries that touch the object, and removal of all of them when the object is deleted.
		// Removal compacts the ring in place and keeps the redo history empty, since indices would no longer match.
		[[nodiscard]] uint32 CountForObject(uint32 ObjectIndex) const;
		uint32 ForgetObject(uint32 ObjectIndex);

	private:
		void DropOldest();

		FTransaction Ring[DEPTH];
		uint32 Head = 0;
		uint32 UndoCount = 0;
		uint32 RedoCount = 0;
		uint32 BytesInUse = 0;
	};
}
