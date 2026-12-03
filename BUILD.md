# Building

## Toolchain floor

| Requirement | Minimum |
|---|---|
| MSVC | 14.38 (VS 2022 17.8) |
| Windows SDK | 10.0.22621 |
| Clang (Linux/CI) | 18 |
| RAM | 64 GB |
| Free disk | 400 GB |
| CMake | 3.26 |
| .NET SDK | 8.0 |

## Steps

1. `git lfs install` then clone with `git lfs pull`; `.ubulk`, `.uasset`, `.uexp`, `.pak`, `.wav`, `.exr` are LFS objects.
2. Run `GenerateProjectFiles.bat` (Windows) or `./GenerateProjectFiles.sh`.
3. `cmake --build out/win64 --config Development -j 32`.
4. Cook and package with `RunUAT.bat BuildCookRun ... -platform=Win64 -clientconfig=Shipping`.

## Constraints

- `-j 32` needs roughly 2 GB RAM per job; drop to `-j 16` on 32 GB machines.
- Unity builds are off for the Editor target to keep incremental link times under four minutes.
- `Intermediate/`, `Saved/` and `DerivedDataCache/` are never committed.
