# Changelog

## 0.2.0

- gate rejects shards missing a manifest entry before the digest stage runs
- digest stage reports the expected and the actual value on mismatch
- index stage appends to `index.jsonl` instead of rewriting it
- shard stream reader skips the payload using the declared length

## 0.1.0

- initial gate, digest and index stages
- manifest loader and digest root rebuild
