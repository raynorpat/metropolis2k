# Protected headless report publication

`tools/ReportFiles` completes the file-publication part of M1-12 Task2. It is an
MFC-free runner component; no simulation numerical pass or SC2 saving is added.
The real CLI and host remain later tasks.

## Input lifetime and output boundary

`ProtectedReportInputs::Open` requires a nonempty complete caller-supplied input
set. It opens city/sprite/script files for reading, shares reading only, and
retains128-bit file IDs plus volume identities and handles. Write and delete
sharing are denied until destruction. This also prevents replacing a protected
file through a hard link. `Read(index)` reads those original handles under a
mutex, not the original path again; use the returned buffers for both decoding
and hashing. A retargeted junction cannot change the leased source. The runner
must acquire the lease before loading and retain it through publication.

The write API first validates/serializes the complete canonical report, then
resolves an ordinary output filename and opens/holds its parent directory without
delete sharing. It rejects embedded NUL, stream-suffix/device filenames, missing
parents, directory/reparse-point destinations, and every case-insensitive `.sc2`
leaf suffix, including the dotfile `.SC2`. Existing output file identity is
compared with all protected identities. No output file is opened for content
writing, and no SC2 write/back-save path is present.

The parent is resolved through its open handle; the complete output is written
with checked partial-write progress to a CREATE_NEW temporary file in that same
resolved directory. Temporary leaves are legal ASCII8.3 names, to avoid distinct
DOS short-name aliases. The requested leaf is excluded case-insensitively before
creation. PID/counter values select candidates; CREATE_NEW arbitrates collisions.
No simulation random stream is touched. Only the created handle is owned; there
is no directory-wide temporary cleanup and no test-only injection interface.

After a checked FlushFileBuffers, destination checks run again and a single
SetFileInformationByHandle/FileRenameInfo replaces the destination from the still-
open temporary handle. There is no cross-volume copy/delete fallback, no unlink
of the old report first, and no destructive ReplaceFile recovery sequence.
Failure unwinds the private temporary via FileDispositionInfo and CloseHandle.
A failed rename leaves the old destination bytes intact. The publication
contract is one namespace replacement of a complete flushed file; the tests do
not certify hardware power-loss persistence or arbitrary remote-server behavior.
Checked read/write/flush/rename failures have explicit failure results. Report JSON/input buffers
have a1GiB supported size bound; the existing canonical record limit is128MiB.

Read/compare use read-only leased handles for their full duration. Comparison
never reopens a symlink path between protection and reading, or writes either
report. Parse/compare still validate every canonical field and payload hash.

## Verification

The tests exercise new/replace publication with Unicode/spaced paths; direct,
lexical, asset and hard-link aliases; real directory-junction/reparse destinations;
retargeting a junction after acquiring a read lease; read-only and sharing-locked
old reports with different candidate bytes; invalid reports/paths/SC2 suffixes;
cleanup after failed replacement; concurrent distinct outputs; lease release;
and read-only equal/different/invalid comparison.

A separate fresh-process test deliberately requests the first temporary candidate
with a case variant. Real ReadDirectoryChangesW notifications must show the final
leaf first appearing as RENAMED_NEW_NAME, never ADDED. This detects premature
creation of the destination without sampling races or production hooks. Both
this regression and unrelated SC2 preservation failed before their fixes. The
`.sC2` dotfile regression also failed before its suffix correction. The pinned
read API first failed at its absent method; the real junction is retargeted and
read normally to prove its new target differs before checking the old handle.
The junction fixture initially used forward slashes in an NT substitute name;
normalizing that fixture to backslashes fixed its ERROR_PATH_NOT_FOUND.

This Windows token cannot create a file symbolic link: CreateSymbolicLinkW reports
unavailable privilege, so that optional case logs SKIP. The mandatory junction
reparse rejection and retargeted-read cases execute and pass; the generic output
reparse-point guard is not specific to a junction tag. Do not describe the file-
symlink creation case itself as executed. No privileged Windows setting is changed.

## Official API sources

- [CreateFileW sharing and CREATE_NEW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew)
- [FILE_ID_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_id_info)
- [GetFinalPathNameByHandleW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfinalpathnamebyhandlew)
- [FILE_RENAME_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_rename_info)
- [SetFileInformationByHandle](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfileinformationbyhandle)
- [FlushFileBuffers](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers)
- [Windows names and8.3 aliases](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file)
- [Test junction data layout](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntifs/ns-ntifs-_reparse_data_buffer)

Final focused Debug7/7 (80.78s), Release7/7 (2.00s) and separate asset-free
Debug7/7 (25.51s) pass after successful builds. Fresh review is clear. One
initial Release build exited1 without a compiler diagnostic; a logged retry
succeeded with0 warnings/errors before the Release tests.
