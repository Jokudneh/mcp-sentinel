# Lumen scene

## Structure

The scene keeps a surface cache of 128x128 pages in a 64x64 page atlas. A card of extent E occupies
ceil(E / 256 cm) pages per side, clamped to 1..8. Radiance is captured into pages, then traced against by
`LumenTracing.usf` using a screen-space march with a surface cache fallback.

## Per-frame budget

| Quantity | Default | Scalability group |
|---|---|---|
| Pages captured | 128 | `GlobalIlluminationQuality` |
| Probes traced | 2048 | `GlobalIlluminationQuality` |
| Residency distance | 12000 cm | fixed |
| Eviction age | 600 frames | fixed |

## Constraints

- Probes are visited with a stride of 7919 over a 32^3 grid so a small budget still covers the whole grid in order.
- A card that was not touched for 600 frames is released even when the atlas still has free pages.
- Reverted in 41.30: the card atlas compaction from 41.28, which raised page-in hitches by 2.3 ms at the 99th percentile on 8 GB cards.
