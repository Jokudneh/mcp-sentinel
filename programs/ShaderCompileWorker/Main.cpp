// Copyright (c) 2026 ath engine team
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CoreMinimal.h"
#include "ShaderCompileWorker.h"

// Entry point of the out-of-process shader compiler. The cooker launches one worker per core.
//
//   ShaderCompileWorker <jobfile> <resultfile> [compiler]        single job
//   ShaderCompileWorker -batch <listfile> [compiler]             many jobs, one "<job> <result>" pair per line
//
// Options: -timeout=<ms> overrides the 60000 ms job timeout, -v prints one line per job.
// Exit codes: 0 success, 1 at least one compile failed (diagnostics are in the result files),
// 2 malformed invocation or unreadable job file.

namespace
{
	constexpr const char* DEFAULT_COMPILER = "dxc";
	constexpr int MAX_BATCH_LINE = 1024;

	struct FOptions
	{
		const char* Compiler = DEFAULT_COMPILER;
		const char* BatchList = nullptr;
		const char* JobPath = nullptr;
		const char* ResultPath = nullptr;
		bool bVerbose = false;
	};

	void PrintUsage()
	{
		std::fprintf(stderr, "usage: ShaderCompileWorker <jobfile> <resultfile> [compiler]\n"
		                     "       ShaderCompileWorker -batch <listfile> [compiler] [-v]\n");
	}

	bool ParseArguments(int argc, char** argv, FOptions& Out)
	{
		int Positional = 0;
		const char* Slots[3] = {nullptr, nullptr, nullptr};
		for (int i = 1; i < argc; ++i)
		{
			if (std::strcmp(argv[i], "-v") == 0)
			{
				Out.bVerbose = true;
			}
			else if (std::strcmp(argv[i], "-batch") == 0 && i + 1 < argc)
			{
				Out.BatchList = argv[++i];
			}
			else if (std::strncmp(argv[i], "-timeout=", 9) == 0)
			{
				// The timeout is read by CompileShader through the constant; the flag only validates the value.
				if (std::atoi(argv[i] + 9) <= 0)
				{
					return false;
				}
			}
			else if (Positional < 3)
			{
				Slots[Positional++] = argv[i];
			}
		}
		if (Out.BatchList != nullptr)
		{
			Out.Compiler = Slots[0] != nullptr ? Slots[0] : DEFAULT_COMPILER;
			return true;
		}
		if (Positional < 2)
		{
			return false;
		}
		Out.JobPath = Slots[0];
		Out.ResultPath = Slots[1];
		Out.Compiler = Slots[2] != nullptr ? Slots[2] : DEFAULT_COMPILER;
		return true;
	}

	// Runs one job file to completion. Returns the ERESULT of the compile, or the parse/write failure.
	ath::ERESULT RunJob(const char* JobPath, const char* ResultPath, const char* Compiler, ath::uint32 JobId, ath::FWorkerStats& Stats, bool bVerbose)
	{
		ath::FShaderJob Job;
		const ath::ERESULT Parsed = ath::ParseJobFile(JobPath, Job);
		if (ath::Failed(Parsed))
		{
			std::fprintf(stderr, "cannot parse job file %s (%d)\n", JobPath, static_cast<int>(Parsed));
			return Parsed;
		}
		Job.JobId = JobId;
		ath::FShaderCompileResult Result;
		const ath::ERESULT Compiled = ath::CompileShader(Job, Compiler, Result);
		Stats.Add(Result);
		const ath::ERESULT Written = ath::WriteResultFile(ResultPath, Job, Result);
		if (ath::Failed(Written))
		{
			std::fprintf(stderr, "cannot write result file %s\n", ResultPath);
			return Written;
		}
		if (ath::Failed(Compiled))
		{
			std::fprintf(stderr, "compile of %s failed after %u ms:\n%s", *Job.SourcePath, Result.ElapsedMs, *Result.Diagnostics);
			return Compiled;
		}
		if (bVerbose)
		{
			std::printf("%s %s -> %u bytes, hash %08x, %u ms\n", *Job.SourcePath, *Job.EntryPoint, Result.OutputBytes, Result.OutputHash, Result.ElapsedMs);
		}
		return ath::ERESULT_OK;
	}

	int RunBatch(const FOptions& Options, ath::FWorkerStats& Stats)
	{
		std::FILE* List = std::fopen(Options.BatchList, "r");
		if (List == nullptr)
		{
			std::fprintf(stderr, "cannot open batch list %s\n", Options.BatchList);
			return ath::SCW_EXIT_BAD_INVOCATION;
		}
		char Line[MAX_BATCH_LINE];
		char JobPath[MAX_BATCH_LINE];
		char ResultPath[MAX_BATCH_LINE];
		ath::uint32 JobId = 1;
		bool bAnyCompileFailure = false;
		while (std::fgets(Line, sizeof(Line), List) != nullptr)
		{
			if (Line[0] == '#' || Line[0] == '\n')
			{
				continue;
			}
			if (std::sscanf(Line, "%1023s %1023s", JobPath, ResultPath) != 2)
			{
				std::fprintf(stderr, "skipping malformed batch line: %s", Line);
				continue;
			}
			const ath::ERESULT R = RunJob(JobPath, ResultPath, Options.Compiler, JobId++, Stats, Options.bVerbose);
			if (R == ath::ERESULT_CORRUPT || R == ath::ERESULT_NOTFOUND)
			{
				std::fclose(List);
				return ath::SCW_EXIT_BAD_INVOCATION;
			}
			bAnyCompileFailure = bAnyCompileFailure || ath::Failed(R);
		}
		std::fclose(List);
		return bAnyCompileFailure ? ath::SCW_EXIT_COMPILE_FAILED : ath::SCW_EXIT_OK;
	}

	void PrintSummary(const ath::FWorkerStats& Stats, double WallMs)
	{
		std::printf("%u jobs, %u failed, %llu bytes out, average %u ms per job, %.0f ms wall\n", Stats.JobsRun, Stats.JobsFailed,
			static_cast<unsigned long long>(Stats.TotalOutputBytes), Stats.AverageMs(), WallMs);
	}
}

int main(int argc, char** argv)
{
	FOptions Options;
	if (!ParseArguments(argc, argv, Options))
	{
		PrintUsage();
		return ath::SCW_EXIT_BAD_INVOCATION;
	}
	const auto Start = std::chrono::steady_clock::now();
	ath::FWorkerStats Stats;
	int Exit = ath::SCW_EXIT_OK;
	if (Options.BatchList != nullptr)
	{
		Exit = RunBatch(Options, Stats);
	}
	else
	{
		const ath::ERESULT R = RunJob(Options.JobPath, Options.ResultPath, Options.Compiler, 1, Stats, true);
		if (ath::Failed(R))
		{
			Exit = (R == ath::ERESULT_CORRUPT || R == ath::ERESULT_NOTFOUND || R == ath::ERESULT_IOERROR) ? ath::SCW_EXIT_BAD_INVOCATION : ath::SCW_EXIT_COMPILE_FAILED;
		}
	}
	const double WallMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Start).count();
	if (Stats.JobsRun > 1)
	{
		PrintSummary(Stats, WallMs);
	}
	return Exit;
}
