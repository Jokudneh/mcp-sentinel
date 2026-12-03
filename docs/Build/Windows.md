# Building on Windows

## Requirements

- Visual Studio 2022 17.8 with the MSVC 14.38 toolset and the C++ CMake tools.
- Windows SDK 10.0.22621 (the D3D12 headers and `dxc` come from this SDK).
- .NET SDK 8.0 for UnrealBuildTool and AutomationTool.
- 64 GB RAM and 400 GB free disk; a full Development build of the Editor target writes about 180 GB to `Intermediate/`.

## Steps

1. `git lfs install`, clone, then `git lfs pull` so `.uasset`, `.uexp`, `.ubulk`, `.pak`, `.wav` and `.exr` resolve to real files.
2. Run `GenerateProjectFiles.bat`. It builds `UnrealBuildTool` on first use and then emits the CMake project in `out\win64`.
3. Build: `cmake --build out\win64 --config Development -j 32`.
4. Run the unit tests: `ctest --test-dir out\win64 -C Development --output-on-failure`.

## Constraints

- `-j 32` needs about 2 GB per job. On a 32 GB machine use `-j 16` or the link step will page.
- Antivirus real-time scanning of `Intermediate\` roughly doubles build time; exclude it.
- Long paths must be enabled (`LongPathsEnabled=1`); some cooked asset paths exceed 260 characters.
- The Editor target disables unity builds, the Game target enables them with `MinGameModuleSourceFilesForUnityBuild=8`.
