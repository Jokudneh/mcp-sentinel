#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
UBT="$ROOT/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll"

if [[ ! -f "$UBT" ]]; then
  dotnet build "$ROOT/Engine/Source/Programs/UnrealBuildTool/UnrealBuildTool.csproj" \
    -c Development -o "$(dirname "$UBT")"
fi

dotnet "$UBT" -projectfiles -project="$ROOT/Engine.uproject" -game -engine -progress -vscode
cmake -S "$ROOT" -B "$ROOT/out/linux" -G Ninja -DCMAKE_BUILD_TYPE=Development -DATH_RELEASE_CHANNEL=beta
echo "project files generated, build with: cmake --build out/linux -j 32"
