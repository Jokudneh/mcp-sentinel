# Building on Linux

## Requirements

- Clang 18 and LLD 18, CMake 3.26, Ninja 1.11.
- `libvulkan-dev` 1.3.250 or newer; the Vulkan RHI is the only graphics backend on Linux.
- .NET SDK 8.0.
- 64 GB RAM and 300 GB free disk.

## Steps

1. `git lfs install && git lfs pull`.
2. `./GenerateProjectFiles.sh` creates `out/linux` with the Ninja generator.
3. `cmake --build out/linux -j 32`.
4. `ctest --test-dir out/linux --output-on-failure`.

## Constraints

- The D3D12 RHI and the Editor are Windows only; Linux builds the Game and server targets.
- Set `ulimit -n 65536`; the pak mounter opens one descriptor per mounted pak and the linker opens thousands of objects.
- Link with `-fuse-ld=lld`; the default BFD linker needs more than 40 GB on the Game target.
- `ATH_RHI_VULKAN=1` is defined by `RHI.Build.cs` on Linux; do not set it manually.
