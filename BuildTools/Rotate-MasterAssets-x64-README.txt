Offline in-place key rotation for D:\Juver2010\jv2026

Entry point: Rotate-MasterAssets-x64.cjs (Node.js; no VS required to run).
Default --preview writes metadata under Source\_Build\x64\KeyRotation\Migration.
It does not write into the game runtime. No application, service, SQL connection,
HTTP request or upload is started by this coordinator.

Modes:
  node Rotate-MasterAssets-x64.cjs --preview
  node Rotate-MasterAssets-x64.cjs --stage-preview --all-rcc --limit 16
  node Rotate-MasterAssets-x64.cjs --apply --deployment-manifest FULL-PATH.json

The staged preview invokes genuine native converters and keeps its proof outputs
under Source. It never replaces original runtime files. Use it before --apply.

Apply requires the matching final deployment JSON:
  { "keySetId": "8d22dffd-9166-4cc3-8de6-e7a46ac5aae3",
    "runtimeRoot": "D:\\Juver2010\\jv2026",
    "binaries": [ { "relativePath": "GameClient.exe", "sha256": "..." } ] }
There must be exactly 39 expected project EXEs and the four required DLLs. Every image is checked for
AMD64 and SHA256 before any data replacement. The parent build/staging process
creates this manifest after deployment; this script does not deploy binaries.

The reviewed input metadata and source-consumer allowlists are under
Source\_Build\x64\KeyRotation. The binary preserve classification must have one
successful native proof per row. --binary-manifest can select its exact TSV.
The seven ambiguous/opaque text sources explicitly use their source-proven
normal reader; the old padded decoded bytes and original cipher are verified.
Serial files are wrapped whole without changing header padding, legacy crypt,
layout or numeric versions. Nonstandard headers require an exact enumerated
source-consumer path. Opaque baseline files remain opaque; this is not a data
repair and makes no claim that an existing unsupported file becomes parseable.

Each RCC expanded entry is protected as an entire original raw byte sequence by
the distinct RccEntry family. Its existing inner/affine layer is preserved.
New CUnzipper removes only this authenticated envelope, exposing the identical
bytes that the legacy unzipper exposed. No inverse legacy transform is applied.
ZIP names, order, DOS timestamps, comments, logical entry count and unencrypted
outer ZIP flags are preserved; every new ZIP entry CRC and SHA is checked.

Plain image/model/CSV/XML inputs are retained as-is. cFileList.bin is an unrelated
legacy unencrypted fixed CAB-record format and is deliberately retained as-is.
Backups, logs, caches, RAR/XLSX/ZIP documents, old EXEs and DLLs are excluded.

Apply stages at most 256MiB of converted loose assets per chunk on the same
runtime volume. It checks the original SHA before and after conversion, fsyncs
the proven output and a prepared journal record, then atomically renames that
output over the original and verifies the installed SHA. No second runtime or
hard links are created. New archives are staged one at a time. A failure stops
further replacements and leaves only explicitly named stage-GUID directories.

The append-only migration-journal.private.jsonl records old/new SHA, family,
original byte length, the first up-to-160 original header bytes in Base64,
header metadata and native byte proof for every replacement. These header bytes
are confined to private reports and are never printed. A resumed apply
skips a file only if its SHA is the journal's prepared new SHA; a file matching
neither old nor new SHA stops the run. Do not delete the journal. Successful
owned stage directories are removed after their proof reports are persisted.
An interrupted final journal append is quarantined before truncating only that
unterminated invalid tail. Complete/interior corruption always stops the run.
--apply includes every planned loose file and all eight RCC archives regardless
of --limit/--all-rcc; those switches select staged-preview coverage only.

Keep the game and editors closed throughout an apply. Start no old executable
against migrated files; the matching new x64 build reads both legacy and new
formats. Private reports contain paths/hashes, never plaintext or key values.
