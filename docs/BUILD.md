# Building ath 41.30-beta

Requirements are pinned in `engine/toolchain.lock`.

    engine/build.sh release        # Linux/macOS
    engine/build.ps1 -Preset release   # Windows

Presets live in `engine/presets/*.toml`. After a build run `tools/depcheck.py .`; a handful of
dangling includes are expected in this beta channel and are tracked in CHANGELOG.md.

Packing: `tools/pack.py engine_core out.zip`. Archives in the root are `core`, `content`,
`shaders_audio`, `net` and `symbols_tools`.
