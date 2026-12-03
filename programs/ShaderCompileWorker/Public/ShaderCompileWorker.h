// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/String.h"

namespace ath
{
	constexpr uint32 SCW_JOB_MAGIC = 0x4A435341u;
	constexpr uint32 SCW_OUTPUT_MAGIC = 0x4F435341u;
	constexpr uint32 SCW_MAX_SOURCE_BYTES = 4u * 1024u * 1024u;
	constexpr uint32 SCW_JOB_TIMEOUT_MS = 60000;
	constexpr uint32 SCW_MAX_DEFINES = 64;

	enum class EShaderStage : uint8
	{
		Vertex,
		Pixel,
		Compute,
	};

	// A compile job as written by the cooker. The file layout is little endian: magic, version, stage, define
	// count, then NUL separated strings for source path, entry point and each define.
	struct FShaderJob
	{
		FString SourcePath;
		FString EntryPoint;
		FString OutputPath;
		TArray<FString> Defines;
		EShaderStage Stage = EShaderStage::Compute;
		uint32 JobId = 0;
	};

	struct FShaderCompileResult
	{
		ERESULT Code = ERESULT_OK;
		uint32 OutputBytes = 0;
		uint32 OutputHash = 0;
		uint32 ElapsedMs = 0;
		FString Diagnostics;
	};

	// Exit codes shared by the worker and the cooker that launches it.
	constexpr int SCW_EXIT_OK = 0;
	constexpr int SCW_EXIT_COMPILE_FAILED = 1;
	constexpr int SCW_EXIT_BAD_INVOCATION = 2;

	struct FWorkerStats
	{
		uint32 JobsRun = 0;
		uint32 JobsFailed = 0;
		uint64 TotalOutputBytes = 0;
		uint64 TotalElapsedMs = 0;

		void Add(const FShaderCompileResult& R)
		{
			++JobsRun;
			JobsFailed += Failed(R.Code) ? 1u : 0u;
			TotalOutputBytes += R.OutputBytes;
			TotalElapsedMs += R.ElapsedMs;
		}
		[[nodiscard]] uint32 AverageMs() const { return JobsRun != 0 ? static_cast<uint32>(TotalElapsedMs / JobsRun) : 0u; }
	};

	[[nodiscard]] ERESULT ParseJobFile(const char* Path, FShaderJob& OutJob);
	[[nodiscard]] const char* GetTargetProfile(EShaderStage Stage);
	[[nodiscard]] FString BuildCompilerCommandLine(const FShaderJob& Job, const char* CompilerPath);
	[[nodiscard]] ERESULT CompileShader(const FShaderJob& Job, const char* CompilerPath, FShaderCompileResult& OutResult);
	[[nodiscard]] ERESULT WriteResultFile(const char* Path, const FShaderJob& Job, const FShaderCompileResult& Result);
}
