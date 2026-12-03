// Copyright (c) 2026 ath engine team
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;

namespace AthAutomation
{
	enum EExitCode
	{
		Success = 0,
		BadArguments = 2,
		StepFailed = 3,
		MissingTool = 4,
	}

	// One build/cook/package step. Steps run strictly in order and the first failure aborts the run, because
	// later steps consume the previous step's output directory.
	class BuildStep
	{
		public string Name = "";
		public string Executable = "";
		public string Arguments = "";
		public int TimeoutMinutes = 120;
	}

	static class Program
	{
		const string DEFAULT_PLATFORM = "Win64";
		const string DEFAULT_CONFIG = "Shipping";

		static int Main(string[] args)
		{
			Dictionary<string, string> opts = ParseOptions(args);
			if (args.Length == 0 || args[0] != "BuildCookRun")
			{
				Console.Error.WriteLine("usage: AutomationTool BuildCookRun -project=<uproject> [-platform=Win64] [-clientconfig=Shipping] [-archivedirectory=<dir>]");
				return (int)EExitCode.BadArguments;
			}
			if (!opts.TryGetValue("project", out string? project) || !File.Exists(project))
			{
				Console.Error.WriteLine("missing or unreadable -project");
				return (int)EExitCode.BadArguments;
			}
			string platform = opts.GetValueOrDefault("platform", DEFAULT_PLATFORM);
			string config = opts.GetValueOrDefault("clientconfig", DEFAULT_CONFIG);
			string archive = opts.GetValueOrDefault("archivedirectory", Path.Combine(Path.GetDirectoryName(project)!, "out", "package"));
			string root = Path.GetDirectoryName(Path.GetFullPath(project))!;

			List<BuildStep> steps = new();
			if (!opts.ContainsKey("skipbuild"))
			{
				steps.Add(new BuildStep { Name = "Build", Executable = Path.Combine(root, "Engine", "Build", "BatchFiles", "Build.bat"), Arguments = $"AthGame {platform} {config} -project=\"{project}\" -j 32 -NoHotReload", TimeoutMinutes = 240 });
			}
			if (!opts.ContainsKey("skipcook"))
			{
				steps.Add(new BuildStep { Name = "Cook", Executable = Path.Combine(root, "Engine", "Binaries", platform, "AthEditor-Cmd.exe"), Arguments = $"\"{project}\" -run=Cook -targetplatform=Windows -iterate -unversioned -compressed", TimeoutMinutes = 180 });
			}
			if (opts.ContainsKey("pak"))
			{
				steps.Add(new BuildStep { Name = "Pak", Executable = Path.Combine(root, "Engine", "Binaries", platform, "UnrealPak.exe"), Arguments = $"create \"{Path.Combine(archive, "pakchunk0-" + platform + ".pak")}\" \"{Path.Combine(root, "Saved", "Cooked")}\"", TimeoutMinutes = 60 });
			}

			foreach (BuildStep step in steps)
			{
				if (!File.Exists(step.Executable))
				{
					Console.Error.WriteLine($"[{step.Name}] tool not found: {step.Executable}");
					return (int)EExitCode.MissingTool;
				}
				int code = Run(step);
				if (code != 0)
				{
					Console.Error.WriteLine($"[{step.Name}] failed with exit code {code}");
					return (int)EExitCode.StepFailed;
				}
			}
			Console.WriteLine($"BuildCookRun finished: {steps.Count} steps, platform={platform}, config={config}");
			return (int)EExitCode.Success;
		}

		static Dictionary<string, string> ParseOptions(string[] args)
		{
			var result = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
			foreach (string a in args.Skip(1))
			{
				if (!a.StartsWith("-")) continue;
				int eq = a.IndexOf('=');
				result[eq < 0 ? a.Substring(1) : a.Substring(1, eq - 1)] = eq < 0 ? "1" : a.Substring(eq + 1).Trim('"');
			}
			return result;
		}

		static int Run(BuildStep step)
		{
			Console.WriteLine($"[{step.Name}] {step.Executable} {step.Arguments}");
			var psi = new ProcessStartInfo(step.Executable, step.Arguments) { UseShellExecute = false };
			using Process? p = Process.Start(psi);
			if (p == null) return -1;
			if (!p.WaitForExit(step.TimeoutMinutes * 60 * 1000))
			{
				p.Kill(true);
				Console.Error.WriteLine($"[{step.Name}] timed out after {step.TimeoutMinutes} minutes");
				return -2;
			}
			return p.ExitCode;
		}
	}
}
