# Contributing

Two kinds of change land here: new shards and corrections to the notes.

## Shards

Drop them into `inbox/` with the pak index in the filename. The gate reads the
manifest entry first, so a shard without one is rejected before the digest runs.

## Notes

Offsets and gap entries live in `notes/`. A correction needs the shard it
refers to in the body, otherwise it cannot be checked.

Keep the pipeline stages in `src/` small and single purpose. The gate, the
digest stage and the index stage must not import each other.
