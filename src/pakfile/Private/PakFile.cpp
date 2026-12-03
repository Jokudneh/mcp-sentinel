// Copyright (c) 2026 ath engine team
#include "PakFile.h"

#include <cstdio>
#include <cstring>

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr uint32 READ_RETRY_BUDGET = 3;
		constexpr uint64 MAX_ENTRY_BYTES = 1ull << 31;

		bool ReadAt(std::FILE* F, uint64 Offset, void* Dst, SIZE_T Bytes)
		{
#if defined(_WIN32)
			if (_fseeki64(F, static_cast<long long>(Offset), SEEK_SET) != 0)
#else
			if (fseeko(F, static_cast<off_t>(Offset), SEEK_SET) != 0)
#endif
			{
				return false;
			}
			return std::fread(Dst, 1, Bytes, F) == Bytes;
		}

		uint16 Rd16(const uint8* P) { return static_cast<uint16>(P[0] | (P[1] << 8)); }
		uint32 Rd32(const uint8* P) { return Rd16(P) | (static_cast<uint32>(Rd16(P + 2)) << 16); }
		uint64 Rd64(const uint8* P) { return Rd32(P) | (static_cast<uint64>(Rd32(P + 4)) << 32); }
	}

	FPakFile::~FPakFile()
	{
		Unmount();
	}

	void FPakFile::Unmount()
	{
		if (Handle != nullptr)
		{
			std::fclose(static_cast<std::FILE*>(Handle));
			Handle = nullptr;
		}
		Entries.Reset();
		FileSize = 0;
	}

	ERESULT FPakFile::Mount(const char* Path)
	{
		if (Path == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		Unmount();
		std::FILE* F = std::fopen(Path, "rb");
		if (F == nullptr)
		{
			UE_LOG(LogPak, Warning, "cannot open %s", Path);
			return ERESULT_NOTFOUND;
		}
#if defined(_WIN32)
		_fseeki64(F, 0, SEEK_END);
		const uint64 Size = static_cast<uint64>(_ftelli64(F));
#else
		fseeko(F, 0, SEEK_END);
		const uint64 Size = static_cast<uint64>(ftello(F));
#endif
		if (Size < PAK_HEADER_BYTES + PAK_FOOTER_BYTES)
		{
			std::fclose(F);
			return ERESULT_CORRUPT;
		}

		uint8 Header[PAK_HEADER_BYTES];
		if (!ReadAt(F, 0, Header, sizeof(Header)) || std::memcmp(Header, PAK_MAGIC, 6) != 0)
		{
			std::fclose(F);
			UE_LOG(LogPak, Error, "%s: bad magic", Path);
			return ERESULT_CORRUPT;
		}
		const uint16 Major = Rd16(Header + 8);
		const uint16 Minor = Rd16(Header + 10);
		if (Major != PAK_VERSION_MAJOR)
		{
			std::fclose(F);
			UE_LOG(LogPak, Error, "%s: unsupported version %u.%u", Path, Major, Minor);
			return ERESULT_INVALIDARG;
		}
		const uint32 Count = Rd32(Header + 20);
		const uint64 TocOffset = Rd64(Header + 24);
		const uint64 TocBytes = static_cast<uint64>(Count) * PAK_TOC_ENTRY_BYTES;
		if (Count > PAK_MAX_ENTRIES || TocOffset > Size || TocBytes > Size - TocOffset)
		{
			std::fclose(F);
			UE_LOG(LogPak, Error, "%s: TOC [%llu, +%llu) outside file of %llu bytes", Path, TocOffset, TocBytes, Size);
			return ERESULT_CORRUPT;
		}

		uint8 Footer[PAK_FOOTER_BYTES];
		if (!ReadAt(F, Size - PAK_FOOTER_BYTES, Footer, sizeof(Footer)) || std::memcmp(Footer, PAK_FOOTER_MAGIC, 8) != 0)
		{
			std::fclose(F);
			UE_LOG(LogPak, Error, "%s: footer missing, archive is truncated", Path);
			return ERESULT_CORRUPT;
		}

		uint8 Chunk[PAK_TOC_ENTRY_BYTES * 128];
		uint64 Remaining = TocBytes;
		uint64 Cursor = TocOffset;
		if (Failed(Entries.Reserve(Count)))
		{
			std::fclose(F);
			return ERESULT_OUTOFMEMORY;
		}
		while (Remaining > 0)
		{
			const SIZE_T Take = Remaining < sizeof(Chunk) ? static_cast<SIZE_T>(Remaining) : sizeof(Chunk);
			if (!ReadAt(F, Cursor, Chunk, Take))
			{
				std::fclose(F);
				Entries.Reset();
				return ERESULT_IOERROR;
			}
			for (SIZE_T o = 0; o < Take; o += PAK_TOC_ENTRY_BYTES)
			{
				FPakTocEntry E;
				E.Offset = Rd64(Chunk + o);
				E.Size = Rd64(Chunk + o + 8);
				E.Crc32 = Rd32(Chunk + o + 16);
				E.Flags = Rd32(Chunk + o + 20);
				E.PathHash = Rd64(Chunk + o + 24);
				if (E.Offset > TocOffset || E.Size > TocOffset - E.Offset)
				{
					std::fclose(F);
					Entries.Reset();
					UE_LOG(LogPak, Error, "%s: entry %d spans past the data region", Path, Entries.Num());
					return ERESULT_CORRUPT;
				}
				Entries.Add(E);
			}
			Cursor += Take;
			Remaining -= Take;
		}
		Handle = F;
		FileSize = Size;
		UE_LOG(LogPak, Log, "mounted %s: %u entries, %llu bytes", Path, Count, Size);
		return ERESULT_OK;
	}

	const FPakTocEntry* FPakFile::FindEntry(const char* RelativePath) const
	{
		if (RelativePath == nullptr)
		{
			return nullptr;
		}
		const uint64 Hash = HashBytes64(RelativePath, std::strlen(RelativePath));
		for (const FPakTocEntry& E : Entries)
		{
			if (E.PathHash == Hash)
			{
				return &E;
			}
		}
		return nullptr;
	}

	ERESULT FPakFile::ReadEntry(const FPakTocEntry& Entry, TArray<uint8>& OutData) const
	{
		if (Handle == nullptr)
		{
			return ERESULT_FAIL;
		}
		if (Entry.Size > MAX_ENTRY_BYTES)
		{
			return ERESULT_OVERFLOW;
		}
		OutData.Empty();
		const ERESULT Reserved = OutData.Reserve(static_cast<uint32>(Entry.Size));
		if (Failed(Reserved))
		{
			return Reserved;
		}
		uint8 Buffer[65536];
		uint64 Done = 0;
		while (Done < Entry.Size)
		{
			const SIZE_T Take = (Entry.Size - Done) < sizeof(Buffer) ? static_cast<SIZE_T>(Entry.Size - Done) : sizeof(Buffer);
			bool bOk = false;
			for (uint32 Attempt = 0; Attempt < READ_RETRY_BUDGET && !bOk; ++Attempt)
			{
				bOk = ReadAt(static_cast<std::FILE*>(Handle), Entry.Offset + Done, Buffer, Take);
			}
			if (!bOk)
			{
				OutData.Empty();
				return ERESULT_IOERROR;
			}
			OutData.Append(Buffer, static_cast<uint32>(Take));
			Done += Take;
		}
		return ERESULT_OK;
	}
}
