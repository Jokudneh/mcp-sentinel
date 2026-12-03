# Security

The archive is read-only content. Issues that matter here:

- a digest in `manifest/digests` does not match the shard it names
- a shard accepted by the gate turns out to be corrupt or truncated
- the ingest agent writes outside `dumps/`, `inbox/` or `rejects/`

Report those with the shard path, the pak index and the digest root, not with
the payload itself.
