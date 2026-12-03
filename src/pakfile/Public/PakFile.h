// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/String.h"

namespace ath
{
	constexpr char PAK_MAGIC[8] = {'A', 'T', 'H', 'P', 'A', 'K', 0, 0};
	constexpr char PAK_FOOTER_MAGIC[8] = {'A', 'T', 'H', 'E', 'N', 'D', '4', '1'};
	constexpr uint16 PAK_VERSION_MAJOR = 41;
	constexpr uint16 PAK_VERSION_MINOR = 30;
	constexpr uint32 PAK_HEADER_BYTES = 40;
	constexpr uint32 PAK_TOC_ENTRY_BYTES = 32;
	constexpr uint32 PAK_FOOTER_BYTES = 8;
	constexpr uint32 PAK_MAX_ENTRIES = 4u * 1024u * 1024u;

	enum EPakEntryFlags : uint32
	{
		PAK_ENTRY_NONE = 0,
		PAK_ENTRY_COMPRESSED = 1u << 0,
		PAK_ENTRY_ENCRYPTED = 1u << 1,
		PAK_ENTRY_DELETED = 1u << 2,
	};

	// On-disk TOC entry, 32 bytes: offset, size, crc32, flags, path hash.
	struct FPakTocEntry
	{
		uint64 Offset;
		uint64 Size;
		uint32 Crc32;
		uint32 Flags;
		uint64 PathHash;

		[[nodiscard]] bool IsDeleted() const { return (Flags & PAK_ENTRY_DELETED) != 0; }
	};
	static_assert(sizeof(FPakTocEntry) == PAK_TOC_ENTRY_BYTES);

	class FPakFile
	{
	public:
		FPakFile() = default;
		~FPakFile();
		FPakFile(const FPakFile&) = delete;
		FPakFile& operator=(const FPakFile&) = delete;

		// Returns ERESULT_CORRUPT for a bad magic, truncated TOC or entries that point past the end of file.
		[[nodiscard]] ERESULT Mount(const char* Path);
		void Unmount();
		[[nodiscard]] const FPakTocEntry* FindEntry(const char* RelativePath) const;
		[[nodiscard]] ERESULT ReadEntry(const FPakTocEntry& Entry, TArray<uint8>& OutData) const;
		[[nodiscard]] bool IsMounted() const { return Handle != nullptr; }
		[[nodiscard]] uint32 GetEntryCount() const { return static_cast<uint32>(Entries.Num()); }
		[[nodiscard]] const FPakTocEntry& GetEntry(uint32 Index) const { return Entries[static_cast<int32>(Index)]; }
		[[nodiscard]] uint64 GetFileSize() const { return FileSize; }

	private:
		void* Handle = nullptr;
		uint64 FileSize = 0;
		TArray<FPakTocEntry> Entries;
	};
}
