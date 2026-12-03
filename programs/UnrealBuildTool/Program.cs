// Copyright (c) 2026 ath engine team
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace AthBuildTool
{
	enum EExitCode
	{
		Success = 0,
		BadArguments = 2,
		ModuleCycle = 3,
		MissingModule = 4,
		IoFailure = 5,
	}

	// Minimal rules engine: resolves the module graph from *.Build.cs files and emits a topologically
	// ordered build list. Cycles are fatal because the link order would be undefined.
	class ModuleNode
	{
		public string Name = "";
		public string Directory = "";
		public List<string> Dependencies = new();
		public int VisitState; // 0 = unvisited, 1 = on stack, 2 = done
	}

	static class Program
	{
		const int MAX_MODULES = 512;
		const string DEPENDENCY_MARKER = "DependencyModuleNames.AddRange";

		static int Main(string[] args)
		{
			string? root = null;
			bool bListOnly = false;
			for (int i = 0; i < args.Length; ++i)
			{
				if (args[i].StartsWith("-project=", StringComparison.OrdinalIgnoreCase))
				{
					root = Path.GetDirectoryName(Path.GetFullPath(args[i].Substring(9).Trim('"')));
				}
				else if (args[i] == "-list")
				{
					bListOnly = true;
				}
			}
			if (root == null)
			{
				Console.Error.WriteLine("usage: UnrealBuildTool -project=<path>.uproject [-list]");
				return (int)EExitCode.BadArguments;
			}

			Dictionary<string, ModuleNode> graph;
			try
			{
				graph = Scan(Path.Combine(root, "Engine", "Source"));
			}
			catch (IOException ex)
			{
				Console.Error.WriteLine("scan failed: " + ex.Message);
				return (int)EExitCode.IoFailure;
			}

			List<string> order = new();
			foreach (ModuleNode node in graph.Values.OrderBy(n => n.Name, StringComparer.Ordinal))
			{
				int rc = Visit(node, graph, order);
				if (rc != 0) return rc;
			}

			foreach (string name in order)
			{
				Console.WriteLine(bListOnly ? name : "build " + name + " -> " + graph[name].Directory);
			}
			return (int)EExitCode.Success;
		}

		static Dictionary<string, ModuleNode> Scan(string sourceRoot)
		{
			var result = new Dictionary<string, ModuleNode>(StringComparer.Ordinal);
			foreach (string file in Directory.EnumerateFiles(sourceRoot, "*.Build.cs", SearchOption.AllDirectories))
			{
				if (result.Count >= MAX_MODULES) throw new IOException("module count exceeds " + MAX_MODULES);
				string name = Path.GetFileName(file).Replace(".Build.cs", "");
				var node = new ModuleNode { Name = name, Directory = Path.GetDirectoryName(file)! };
				foreach (string line in File.ReadLines(file))
				{
					if (!line.Contains(DEPENDENCY_MARKER)) continue;
					int open = line.IndexOf('{');
					int close = line.IndexOf('}');
					if (open < 0 || close < open) continue;
					foreach (string tok in line.Substring(open + 1, close - open - 1).Split(','))
					{
						string dep = tok.Trim().Trim('"');
						if (dep.Length > 0) node.Dependencies.Add(dep);
					}
				}
				result[name] = node;
			}
			return result;
		}

		static int Visit(ModuleNode node, Dictionary<string, ModuleNode> graph, List<string> order)
		{
			if (node.VisitState == 2) return 0;
			if (node.VisitState == 1)
			{
				Console.Error.WriteLine("module cycle through " + node.Name);
				return (int)EExitCode.ModuleCycle;
			}
			node.VisitState = 1;
			foreach (string dep in node.Dependencies)
			{
				if (!graph.TryGetValue(dep, out ModuleNode? next))
				{
					// ThirdParty and engine-internal modules without a rules file are resolved at link time.
					continue;
				}
				int rc = Visit(next, graph, order);
				if (rc != 0) return rc;
			}
			node.VisitState = 2;
			order.Add(node.Name);
			return 0;
		}
	}
}
