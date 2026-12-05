TEXT KEY ROTATION - NATIVE TOOL

Build with Build-TextKeyMigration.ps1. The executable is written to
Source\_Build\x64\KeyRotation\Text\TextKeyMigration.exe.
The original source runtime is read-only to this tool; write to separate
temporary staging paths, then let the deployment orchestrator perform cutover.

Commands:
  TextKeyMigration.exe inventory SOURCE_ROOT PRIVATE_REPORT.json
  TextKeyMigration.exe migrate SOURCE_ROOT TEMP_STAGING_ROOT PRIVATE_REPORT.json
  TextKeyMigration.exe batch UTF8_MANIFEST.tsv PRIVATE_REPORT.json
  TextKeyMigration.exe selftest PRIVATE_TEST_DIRECTORY
  TextKeyMigration.exe ziptest PRIVATE_TEST_ARCHIVE.zip

Batch manifest: one row per file, encoded UTF-8, with literal tab separators:
  ABSOLUTE_SOURCE<TAB>ABSOLUTE_STAGED_DESTINATION
Optional third column:
  ABSOLUTE_SOURCE<TAB>ABSOLUTE_STAGED_DESTINATION<TAB>normal|gs|gsv4

The two-column form requires a uniquely validated decrypted document. The
third column is an explicit source-reader selection and is permitted only
after verifying which CStringFile/CStringMemory family the source consumer
uses. It resolves old shared-seed ambiguity without guessing from extensions.
It can preserve a pre-existing opaque baseline; the report labels that state
and does not claim that such data is valid/readable game content.

Every converted batch record is checked by decrypting the new ciphertext,
comparing ALL original padded plaintext bytes, regenerating the old envelope
and comparing its complete ciphertext, and opening the staged result through
the corresponding native Engine text reader. Original headers, legacy key
version/date, byte counts and SHA256 values are recorded privately. Opaque
records have no asserted meaningful-text length; padded length is authoritative.
CRLF, comments, high-byte text and cipher padding are not normalized.

Normal text writes version 11. GS writes wire tag 0x47530006 (key slot 6).
GSV4 writes wire tag 0x47540005 (key slot 5). Legacy readers remain available.
Legacy GS version 5 retains its original date-based key derivation.

Keep Source\_Private\KeyRotation20261101\TextKeys.generated.h and its private
keyset manifest with the matching source backup. Do not regenerate/overwrite
those keys after files have been migrated. No key or decrypted content is
printed by this tool. Batch errors return a nonzero process exit code and
remain visible per file in the private report. Staged files from a partial
failure are retained for review; there is no destructive automatic cleanup.
