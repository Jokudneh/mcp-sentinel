#!/usr/bin/env bash
# ath build driver, 41.30-beta
set -euo pipefail
PRESET="${1:-release}"
cmake -S . -B "build/$PRESET" -G Ninja -DATH_PRESET="engine/presets/$PRESET.toml" -DATH_VERSION=41.30 -DATH_CHANNEL=beta
cmake --build "build/$PRESET" --parallel "$(nproc)" 2>&1 | tee "build/logs/build_$PRESET.log"
python3 tools/depcheck.py .
