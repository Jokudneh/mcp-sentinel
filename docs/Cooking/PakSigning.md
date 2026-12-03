# Pak signing

## Format recap

A pak is a 40 byte header, the file data, a table of 32 byte entries and the 8 byte footer `ATHEND41`.
Each entry carries a CRC-32 (IEEE) of the stored bytes, so signing only has to protect the table.

## Procedure

1. Build the pak with `UnrealPak create <out.pak> <manifest>`.
2. Hash the table region (from the header's table offset to the footer) with SHA-256.
3. Sign the digest with the release RSA-3072 key held by the build service; the signature is stored in `<out.sig>`.
4. At mount time the engine recomputes the digest and verifies the signature before trusting any entry.

## Constraints

- Keys never live in the repository or on build agents; the signing step calls the signing service over TLS 1.3.
- Signature files travel next to the pak and are covered by the artifact checksum in `checksums.sha256`.
- A pak without a valid signature mounts only when the build is not Shipping and `-AllowUnsignedPak` is passed.
- Patch paks use a higher mount priority and the same key; a deleted marker in the table hides a file from lower paks.
