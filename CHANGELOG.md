# Changelog

## 41.29 -> 41.30 (beta)

### Fixes
- NaniteBuilder: cluster DAG build dropped the last partial group when the triangle count was not a multiple of 128, leaving a 1-3 triangle hole at LOD transitions. Groups are now padded with degenerate triangles that the rasterizer rejects.
- NaniteBuilder: parent error was computed from the child's bounds instead of the merged group bounds, which caused popping at distances above 400 m.
- FNetChannel: ack bits were shifted by 32 on a gap of exactly 32 sequences, which is undefined behaviour; the shift is now clamped.
- FPakFile: TOC entries pointing past the data region were accepted when the footer was valid; mount now fails with `ERESULT_CORRUPT`.

### Reverts
- LumenScene: reverted the card atlas compaction from 41.28 (commit range 8c41..a02f). It increased page-in hitches by 2.3 ms at the 99th percentile on 8 GB cards.

### Changes
- Shader permutation cache: key now includes the compiler version and `-enable-16bit-types`; entries 16384 -> 24576, disk budget 512 MB -> 768 MB. Existing caches are invalidated once.
- Light culling tile size fixed at 16x16; `r.TileLightCulling.MaxLightsPerTile` default 256.
- Audio mixer soft clip knee moved from 0.92 to 0.89 to remove audible overs on dense mixes.

## 41.28 -> 41.29 (beta)

- Asset registry version 6 -> 7: sorted by 64-bit path hash; loaders for version 6 removed.
- D3D12 adapter: descriptor heap 32768 -> 65536 entries; fence wait timeout 3000 -> 5000 ms.
- FMallocBinned: pool count 32 -> 36 to reduce internal fragmentation between 4 KiB and 32 KiB.
