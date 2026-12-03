# fortnite-build-41.30

Dump index and ingest tooling for Fortnite build **41.30**. The repo tracks the
chunked dump of the build, the manifest that describes it, and the pipeline an
ingest agent runs to validate and register new chunks.

41.30 is a UE5 client build pulled from the release branch. The dump is stored
as content chunks plus a digest manifest, so any copy of the archive can be
verified without pulling the whole set again.

## Build facts

| field | value |
| --- | --- |
| build | 41.30 |
| engine | UE5 |
| branch | ++Fortnite+Release-41.30 |
| platform | Win64 |
| dump opened | 2026-11-27 |
| chunks seen | 3812 |
| manifest | `manifest/41.30.manifest` |
| digest root | `sha256:6f3a...c91d` |

## Layout

| path | contents |
| --- | --- |
| `src/` | ingest stages: gate, digest, index |
| `manifest/` | build manifest and per-chunk digests |
| `dumps/` | chunk payloads, sharded by pak index |
| `notes/` | offsets, extraction notes, known gaps |
| `scripts/` | agent entrypoints |

## Ingest flow

1. the agent drops a shard into `inbox/`
2. `src/gate` matches it against the manifest entry, size and pak index must agree
3. `src/digest` recomputes the shard digest and compares to `manifest/digests`
4. accepted shards move to `dumps/<pak>/`
5. `src/index` appends the record to `index.jsonl`

A shard that fails any stage goes to `rejects/` together with the rule that
tripped it, so the next pass can retry it or the note can be corrected.

## Shard status

| pak | shards | accepted | rejected | note |
| --- | --- | --- | --- | --- |
| pakchunk0 | 1204 | 1204 | 0 | complete |
| pakchunk1 | 986 | 986 | 0 | complete |
| pakchunk2 | 731 | 728 | 3 | digest mismatch, re-pull queued |
| pakchunk3 | 512 | 512 | 0 | complete |
| pakchunk4 | 379 | 361 | 18 | truncated on the source side |

## Notes

- shard order follows the pak index, not the filesystem
- the digest root is rebuilt only when the manifest changes
- `notes/offsets-41.30.txt` carries the section offsets used during extraction
- chunk 2 and 4 rejects are source-side, not archive-side
- the pipeline is TypeScript because the agent already runs on Node

## Gaps

- pakchunk4 tail is incomplete
- no audio payloads below pakchunk2
- build config for the dedicated server variant not dumped
