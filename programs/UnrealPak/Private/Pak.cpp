// Copyright (c) 2026 ath engine team
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CoreMinimal.h"
#include "PakFile.h"

// Command line pak tool: `UnrealPak create <out.pak> <manifest.txt>`, `UnrealPak list <pak>`, `UnrealPak verify <pak>`.
// A manifest line is "<relative/path>|<absolute source file>". Returns 0 on success, 2 on usage errors,
// 3 on I/O or format errors so build scripts can tell them apart.

namespace ath
{
	namespace
	{
		constexpr int EXIT_USAGE = 2;
		constexpr int EXIT_FAILURE_IO = 3;
		constexpr uint32 COPY_BUFFER_BYTES = 1u << 20;
		constexpr uint32 MAX_MANIFEST_LINE = 2048;

		uint32 Crc32Update(uint32 Crc, const uint8* Data, SIZE_T Size)
		{
			uint32 C = ~Crc;
			for (SIZE_T i = 0; i < Size; ++i)
			{
				C ^= Data[i];
				for (int k = 0; k < 8; ++k)
				{
					C = (C & 1) ? (0xEDB88320u ^ (C >> 1)) : (C >> 1);
				}
			}
			return ~C;
		}

		void Put16(uint8* P, uint16 V) { P[0] = static_cast<uint8>(V); P[1] = static_cast<uint8>(V >> 8); }
		void Put32(uint8* P, uint32 V) { Put16(P, static_cast<uint16>(V)); Put16(P + 2, static_cast<uint16>(V >> 16)); }
		void Put64(uint8* P, uint64 V) { Put32(P, static_cast<uint32>(V)); Put32(P + 4, static_cast<uint32>(V >> 32)); }

		bool WriteAll(std::FILE* F, const void* Data, SIZE_T Size)
		{
			return std::fwrite(Data, 1, Size, F) == Size;
		}

		// Copies one source file into the pak, computing its CRC on the fly. Returns false on any I/O error.
		bool AppendFile(std::FILE* Out, const char* SourcePath, uint64& OutSize, uint32& OutCrc)
		{
			std::FILE* In = std::fopen(SourcePath, "rb");
			if (In == nullptr)
			{
				std::fprintf(stderr, "cannot open %s\n", SourcePath);
				return false;
			}
			static uint8 Buffer[COPY_BUFFER_BYTES];
			uint64 Total = 0;
			uint32 Crc = 0;
			for (;;)
			{
				const SIZE_T N = std::fread(Buffer, 1, sizeof(Buffer), In);
				if (N == 0)
				{
					break;
				}
				if (!WriteAll(Out, Buffer, N))
				{
					std::fclose(In);
					return false;
				}
				Crc = Crc32Update(Crc, Buffer, N);
				Total += N;
			}
			std::fclose(In);
			OutSize = Total;
			OutCrc = Crc;
			return true;
		}

		int CommandCreate(const char* OutPath, const char* ManifestPath)
		{
			std::FILE* Manifest = std::fopen(ManifestPath, "r");
			if (Manifest == nullptr)
			{
				std::fprintf(stderr, "cannot open manifest %s\n", ManifestPath);
				return EXIT_FAILURE_IO;
			}
			std::FILE* Out = std::fopen(OutPath, "wb");
			if (Out == nullptr)
			{
				std::fclose(Manifest);
				return EXIT_FAILURE_IO;
			}
			uint8 Header[PAK_HEADER_BYTES] = {};
			if (!WriteAll(Out, Header, sizeof(Header)))
			{
				std::fclose(Manifest);
				std::fclose(Out);
				return EXIT_FAILURE_IO;
			}

			TArray<FPakTocEntry> Toc;
			uint64 Cursor = PAK_HEADER_BYTES;
			char Line[MAX_MANIFEST_LINE];
			int Result = 0;
			while (std::fgets(Line, sizeof(Line), Manifest) != nullptr)
			{
				char* Newline = std::strpbrk(Line, "\r\n");
				if (Newline != nullptr)
				{
					*Newline = '\0';
				}
				char* Bar = std::strchr(Line, '|');
				if (Bar == nullptr || Line[0] == '#')
				{
					continue;
				}
				*Bar = '\0';
				FString Relative(Line);
				Relative.ToLowerInline();
				FPakTocEntry Entry{};
				if (!AppendFile(Out, Bar + 1, Entry.Size, Entry.Crc32))
				{
					Result = EXIT_FAILURE_IO;
					break;
				}
				Entry.Offset = Cursor;
				Entry.PathHash = HashBytes64(*Relative, Relative.Len());
				Cursor += Entry.Size;
				Toc.Add(Entry);
				if (Toc.Num() > static_cast<int32>(PAK_MAX_ENTRIES))
				{
					Result = EXIT_FAILURE_IO;
					break;
				}
			}
			std::fclose(Manifest);

			const uint64 TocOffset = Cursor;
			for (const FPakTocEntry& E : Toc)
			{
				if (Result != 0)
				{
					break;
				}
				uint8 Raw[PAK_TOC_ENTRY_BYTES];
				Put64(Raw, E.Offset);
				Put64(Raw + 8, E.Size);
				Put32(Raw + 16, E.Crc32);
				Put32(Raw + 20, E.Flags);
				Put64(Raw + 24, E.PathHash);
				Result = WriteAll(Out, Raw, sizeof(Raw)) ? 0 : EXIT_FAILURE_IO;
			}
			if (Result == 0)
			{
				Result = WriteAll(Out, PAK_FOOTER_MAGIC, PAK_FOOTER_BYTES) ? 0 : EXIT_FAILURE_IO;
			}
			if (Result == 0)
			{
				std::memcpy(Header, PAK_MAGIC, 8);
				Put16(Header + 8, PAK_VERSION_MAJOR);
				Put16(Header + 10, PAK_VERSION_MINOR);
				std::memcpy(Header + 12, "beta", 4);
				Put32(Header + 20, static_cast<uint32>(Toc.Num()));
				Put64(Header + 24, TocOffset);
				std::fseek(Out, 0, SEEK_SET);
				Result = WriteAll(Out, Header, sizeof(Header)) ? 0 : EXIT_FAILURE_IO;
			}
			std::fclose(Out);
			if (Result == 0)
			{
				std::printf("wrote %s: %d entries, %llu bytes of data\n", OutPath, Toc.Num(), static_cast<unsigned long long>(TocOffset - PAK_HEADER_BYTES));
			}
			return Result;
		}

		int CommandList(const char* PakPath, bool bVerify)
		{
			FPakFile Pak;
			const ERESULT R = Pak.Mount(PakPath);
			if (Failed(R))
			{
				std::fprintf(stderr, "mount failed with %d\n", static_cast<int>(R));
				return EXIT_FAILURE_IO;
			}
			uint32 Bad = 0;
			for (uint32 i = 0; i < Pak.GetEntryCount(); ++i)
			{
				const FPakTocEntry& E = Pak.GetEntry(i);
				if (!bVerify)
				{
					std::printf("%016llx %12llu %08x\n", static_cast<unsigned long long>(E.PathHash), static_cast<unsigned long long>(E.Size), E.Crc32);
					continue;
				}
				TArray<uint8> Data;
				if (Failed(Pak.ReadEntry(E, Data)) || Crc32Update(0, Data.GetData(), static_cast<SIZE_T>(Data.Num())) != E.Crc32)
				{
					++Bad;
					std::fprintf(stderr, "entry %u (%016llx) failed verification\n", i, static_cast<unsigned long long>(E.PathHash));
				}
			}
			if (bVerify)
			{
				std::printf("%u entries checked, %u bad\n", Pak.GetEntryCount(), Bad);
			}
			return Bad == 0 ? 0 : EXIT_FAILURE_IO;
		}
	}
}

int main(int argc, char** argv)
{
	if (argc >= 4 && std::strcmp(argv[1], "create") == 0)
	{
		return ath::CommandCreate(argv[2], argv[3]);
	}
	if (argc >= 3 && std::strcmp(argv[1], "list") == 0)
	{
		return ath::CommandList(argv[2], false);
	}
	if (argc >= 3 && std::strcmp(argv[1], "verify") == 0)
	{
		return ath::CommandList(argv[2], true);
	}
	std::fprintf(stderr, "usage: UnrealPak create <out.pak> <manifest> | list <pak> | verify <pak>\n");
	return ath::EXIT_USAGE;
}
