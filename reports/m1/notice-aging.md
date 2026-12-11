# Notice aging and active queue order

Status: complete native `00469DBA..00469E90` captured and implemented as
`Notices.cpp::AgeNotices`. Advisory selection and the conditional unlock scan
after this call in00458959 remain open; phase21 is still unsupported as a whole.

## Native contract

The routine first checks raw resource-unavailable flag004B6B74. Any nonzero value
bypasses every lookup, mutation and sort. It does not consult the separate notice
insertion-suppression flag004B3914. A future caller must not use insertion
suppression to skip aging.

Otherwise visit exactly seven8-byte records at004B2DC0, slots0..6. For each:

1. Read word0 as a signed16 ID and index the decay table behind004B6220.
2. Load the decay as **unsigned16** and the current word1 priority as **signed16**.
3. If decay is less than signed priority, subtract it. Otherwise write priority0.

Even zero-priority/empty records perform the lookup. Do not replace missing
resources with zero decay or skip ID validation merely because priority is zero.
Negative saved priorities become zero regardless of the unsigned decay value.
The subtraction branch has positive signed priority greater than decay, so the
stored result lies0..32767.

Then run the literal nested swaps: for positions0..5, compare every later
position through6; if the later signed priority is larger, swap the entire
8-byte records. This yields descending priorities but can reorder ties. For
example priorities `[10a,10b,20c]` become `[20c,10b,10a]`, unlike a stable sort.
Do not substitute an insertion-sort or stable-sort tie policy.

Saved slots7/8 remain byte-for-byte unchanged, including arbitrary IDs and
negative priorities. Articles are untouched. The routine has no callees and
consumes no game, CRT or feedback randomness.

The implementation receives explicit optional rates and the raw resource flag.
When enabled, it rejects signed IDs outside0..79 transactionally, including a
bad ID encountered after earlier records would have been aged natively. The
original unchecked access outside the verified resource is not a supported
extra table entry. Disabled mode succeeds even with absent rates and invalid
IDs, preserving the original branch order. No resource flag is inferred from
the presence or absence of the optional data.

## Resource1005 provenance

Loader0046954D requests resource03ED (1005), assigns its allocation to004B6220
through004B6458 and passes it through the word-endian converter00422EDC. The
same loader assigns resource1004 priorities to004B621C.

Original DATA_USA.IDX has1005 as its final record: offset160387 through the DAT
file's EOF160547,160 bytes. The80 original big-endian words are interpreted
unsigned by the aging consumer. Their source SHA-256 is
`442d87b6de11bfd49c6f85a4279e958c70dec088e7a5a99b3643ae221b41d12f`;
the runtime little-endian SHA-256 is
`716769a5bfe9cfd25a1b9628e347aa9f53c7d5c3e961cd966b42b29db087872b`.
The full compiled provider bytes have FNV1a `F9E2923C`.

The original-data generator now shares the verified notice-resource decoder
between1004 (signed16) and1005 (unsigned16), retaining1004's original metadata
and provider API. Both complete IDX/DAT identities are pinned before reading
either resource; final index entries use EOF rather than requiring another
record. Both missing files produce explicit optional absence, while partial or
changed supplied files reject generation and preserve prior outputs. Generated
original values remain ignored and are not committed.

`OriginalNoticeDecayRates` returns the data only for a successfully generated
current configuration. Missing assets remain unavailable even if a stale header
exists. Executable-only extraction emits optional absence for both notice tables
while retaining PE-backed simulation tables.

## Native oracle and C++ checks

```powershell
python tools/probe_win32_notice_aging.py --exe work/win95/simdemo.exe --out work/m1/notice-aging-native
```

The probe executes the complete original function through RET with no adapted
instructions or callees. It pins the image, verifies returned stack and saved
EBP/EBX/ESI/EDI, checks seven lookups in enabled mode and zero in disabled mode,
and guards code entries and writes. Only active queue bytes and stack are
writable; the final16 saved-queue bytes are additionally checked explicitly.
The reached table-index hook rejects signed IDs outside the80-word interval.
Other reads are not allowlisted; instruction boundaries use the established
linear decoder through the return.

Thirty-three cases run twice:32 synthetic profiles and one actual resource1005
profile. Together they execute68 distinct original instructions. Inputs cover
negative priorities, zero and maximum unsigned decay, signed boundary values,
equal-priority swaps, preserved inactive records, disabled bypass with invalid
IDs and deterministic varied IDs/priorities/decays. Output is all nine native
notice records,72 bytes per case.

| Fixture | Native FNV1a | Coverage |
| --- | --- | --- |
|0 |B56FDD96 |ordinary unsigned decay |
|1 |503E34B2 |negative/signed-limit priorities |
|2 |FE110DB5 |zero decay |
|3 |AA92ACE6 |unsigned65535 decay |
|6 |D27FFF6A |nonstable equal-priority order |
|7 |F376C27A |all equal priorities |
|9 |4E4DDBDB |rawFFFFFFFF disabled, invalid IDs bypassed |
|10 |8A576824 |active IDs through79; inactive invalid IDs preserved |
|32 |AAADD3E9 |actual original decay provider |

`test_notices.cpp` compares all synthetic native fingerprints and the original
profile whenever original notice data is supplied. It tests transactional
failure for late active IDs80/FFFF/8000 and absent rates, plus disabled success
with missing data and invalid IDs. Article records survive each normal case.
Asset-free builds still execute all32 synthetic comparisons; provider absence
is checked separately in SimulationState. Python tests verify the emitted80-word
hash, conversion metadata and executable-only optional absence. Existing1004,
partial/corrupt asset and source-protection tests remain passing.

Negative probe controls reject outside-root output, source alias, changed image
while preserving existing references, and three signed-ID cases. Probe Python
compilation and diff checks pass. Independent read-only review found no
actionable issue in native arithmetic/order, bypass semantics, transaction,
resource1004 compatibility or1005 publication.
All34 CTests pass in Debug and Release,40 Python extractor checks pass, and the
asset-free Notices/SimulationState checks pass with a stale header retained.

## Remaining work

Reuse the original notice insertion contract for the unconditional notice1 and
subsequent probabilistic advisories in00458959. Preserve their conditional CRT
draw counts and signed/unsigned comparisons before the unlock scan and weather
transition. The full tail also needs terrain/rubble changes and complete-boundary
captures. This isolated aging callee does not complete M1-30 or enable phase21.
