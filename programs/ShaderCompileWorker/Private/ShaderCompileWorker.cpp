// Copyright (c) 2026 ath engine team
#include "ShaderCompileWorker.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		uint32 Rd32(const uint8* P)
		{
			return static_cast<uint32>(P[0]) | (static_cast<uint32>(P[1]) << 8) | (static_cast<uint32>(P[2]) << 16) | (static_cast<uint32>(P[3]) << 24);
		}

		// Reads one NUL terminated string from the job blob and advances Cursor; fails when it runs off the end.
		bool ReadString(const uint8* Blob, uint32 Size, uint32& Cursor, FString& Out)
		{
			const uint32 Start = Cursor;
			while (Cursor < Size && Blob[Cursor] != 0)
			{
				++Cursor;
			}
			if (Cursor >= Size)
			{
				return false;
			}
			Out = FString(reinterpret_cast<const char*>(Blob + Start), Cursor - Start);
			++Cursor;
			return true;
		}

		uint64 NowMs()
		{
			using namespace std::chrono;
			return static_cast<uint64>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
		}
	}

	const char* GetTargetProfile(EShaderStage Stage)
	{
		switch (Stage)
		{
		case EShaderStage::Vertex: return "vs_6_6";
		case EShaderStage::Pixel: return "ps_6_6";
		case EShaderStage::Compute: return "cs_6_6";
		}
		return "cs_6_6";
	}

	ERESULT ParseJobFile(const char* Path, FShaderJob& OutJob)
	{
		std::FILE* F = std::fopen(Path, "rb");
		if (F == nullptr)
		{
			return ERESULT_NOTFOUND;
		}
		std::fseek(F, 0, SEEK_END);
		const long Size = std::ftell(F);
		std::fseek(F, 0, SEEK_SET);
		if (Size < 16 || Size > static_cast<long>(SCW_MAX_SOURCE_BYTES))
		{
			std::fclose(F);
			return ERESULT_CORRUPT;
		}
		TArray<uint8> Blob;
		verify(Succeeded(Blob.Reserve(static_cast<uint32>(Size))));
		uint8 Chunk[4096];
		SIZE_T Got = 0;
		while ((Got = std::fread(Chunk, 1, sizeof(Chunk), F)) > 0)
		{
			Blob.Append(Chunk, static_cast<uint32>(Got));
		}
		std::fclose(F);

		const uint8* P = Blob.GetData();
		const uint32 N = static_cast<uint32>(Blob.Num());
		if (Rd32(P) != SCW_JOB_MAGIC)
		{
			return ERESULT_CORRUPT;
		}
		if (Rd32(P + 4) != FBuildInfo::Packed())
		{
			UE_LOG(LogRHI, Warning, "job written by build %08X, worker is %08X", Rd32(P + 4), FBuildInfo::Packed());
		}
		const uint32 StageValue = Rd32(P + 8);
		const uint32 DefineCount = Rd32(P + 12);
		if (StageValue > 2 || DefineCount > SCW_MAX_DEFINES)
		{
			return ERESULT_CORRUPT;
		}
		OutJob.Stage = static_cast<EShaderStage>(StageValue);
		uint32 Cursor = 16;
		if (!ReadString(P, N, Cursor, OutJob.SourcePath) || !ReadString(P, N, Cursor, OutJob.EntryPoint) || !ReadString(P, N, Cursor, OutJob.OutputPath))
		{
			return ERESULT_CORRUPT;
		}
		OutJob.Defines.Empty();
		for (uint32 i = 0; i < DefineCount; ++i)
		{
			FString Define;
			if (!ReadString(P, N, Cursor, Define))
			{
				return ERESULT_CORRUPT;
			}
			OutJob.Defines.Add(Define);
		}
		return ERESULT_OK;
	}

	FString BuildCompilerCommandLine(const FShaderJob& Job, const char* CompilerPath)
	{
		FString Cmd;
		Cmd.Appendf("\"%s\" -T %s -E %s -Fo \"%s\" -HV 2021 -enable-16bit-types -Zpr -O3", CompilerPath, GetTargetProfile(Job.Stage), *Job.EntryPoint, *Job.OutputPath);
		for (const FString& D : Job.Defines)
		{
			Cmd.Appendf(" -D %s", *D);
		}
		Cmd.Appendf(" \"%s\" 2>&1", *Job.SourcePath);
		return Cmd;
	}

	ERESULT CompileShader(const FShaderJob& Job, const char* CompilerPath, FShaderCompileResult& OutResult)
	{
		OutResult = FShaderCompileResult{};
		const uint64 Start = NowMs();
		const FString Cmd = BuildCompilerCommandLine(Job, CompilerPath);
#if defined(_WIN32)
		std::FILE* Pipe = _popen(*Cmd, "r");
#else
		std::FILE* Pipe = popen(*Cmd, "r");
#endif
		if (Pipe == nullptr)
		{
			OutResult.Code = ERESULT_FAIL;
			return OutResult.Code;
		}
		char Line[512];
		while (std::fgets(Line, sizeof(Line), Pipe) != nullptr)
		{
			if (OutResult.Diagnostics.Len() < 16384)
			{
				OutResult.Diagnostics.Append(Line, static_cast<uint32>(std::strlen(Line)));
			}
			if (NowMs() - Start > SCW_JOB_TIMEOUT_MS)
			{
				OutResult.Code = ERESULT_TIMEOUT;
				break;
			}
		}
#if defined(_WIN32)
		const int Exit = _pclose(Pipe);
#else
		const int Exit = pclose(Pipe);
#endif
		OutResult.ElapsedMs = static_cast<uint32>(NowMs() - Start);
		if (OutResult.Code == ERESULT_OK && Exit != 0)
		{
			OutResult.Code = ERESULT_FAIL;
		}
		if (OutResult.Code == ERESULT_OK)
		{
			std::FILE* Out = std::fopen(*Job.OutputPath, "rb");
			if (Out == nullptr)
			{
				OutResult.Code = ERESULT_IOERROR;
				return OutResult.Code;
			}
			uint32 Hash = 0x9E3779B1u;
			uint8 Buf[8192];
			SIZE_T N = 0;
			while ((N = std::fread(Buf, 1, sizeof(Buf), Out)) > 0)
			{
				Hash = HashBytes32(Buf, N, Hash);
				OutResult.OutputBytes += static_cast<uint32>(N);
			}
			std::fclose(Out);
			OutResult.OutputHash = Hash;
		}
		return OutResult.Code;
	}

	ERESULT WriteResultFile(const char* Path, const FShaderJob& Job, const FShaderCompileResult& Result)
	{
		std::FILE* F = std::fopen(Path, "wb");
		if (F == nullptr)
		{
			return ERESULT_IOERROR;
		}
		const uint32 Header[6] = {SCW_OUTPUT_MAGIC, Job.JobId, static_cast<uint32>(Result.Code), Result.OutputBytes, Result.OutputHash, Result.Diagnostics.Len()};
		bool bOk = std::fwrite(Header, sizeof(Header), 1, F) == 1;
		bOk = bOk && (Result.Diagnostics.IsEmpty() || std::fwrite(*Result.Diagnostics, 1, Result.Diagnostics.Len(), F) == Result.Diagnostics.Len());
		std::fclose(F);
		return bOk ? ERESULT_OK : ERESULT_IOERROR;
	}
}
