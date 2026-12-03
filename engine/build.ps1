# ath build driver, 41.30-beta
param([string]$Preset = "release")
$ErrorActionPreference = "Stop"
cmake -S . -B "build/$Preset" -G Ninja -DATH_PRESET="engine/presets/$Preset.toml" -DATH_VERSION=41.30 -DATH_CHANNEL=beta
cmake --build "build/$Preset" --parallel $env:NUMBER_OF_PROCESSORS 2>&1 | Tee-Object "build/logs/build_$Preset.log"
python tools/depcheck.py .
