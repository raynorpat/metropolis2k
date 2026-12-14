# Canonical headless report format

This documents the report/compare portion of M1-12 Task2. Protected file output
is implemented by [ReportFiles](headless-report-publication.md); the actual
CLI/host remain later work. The in-memory codec never saves a city or touches
any output file.

## Record and JSON

`sc2k-report-v1` is a canonical JSON representation, not a general-purpose JSON
interchange parser. Its field order, spacing, escapes, lowercase hex and trailing
newline are fixed by the writer. Reformatting or reordering a document makes it
noncanonical and is rejected. The file remains ordinary valid UTF-8 JSON for
standard tools to inspect. Integers are decimal and emitted without host locale.
Text is valid UTF-8; control bytes are escaped, never copied as invalid JSON.

`record_hex` embeds a `sc2k-report-record-v1` binary envelope using the existing
explicit-width canonical codec. It carries contract/build/policy, sorted unique
artifact and configuration maps, start calendar and initial streams, requested
and committed counts, outcome/reason, optional attempt, the length-delimited
complete `sc2k-gameplay-v1` payload, metadata and bounded trace. Its SHA-256 is
`record_sha256`. The gameplay bytes are not duplicated elsewhere in the record;
`gameplay_sha256` identifies them independently. No pointers or raw object memory
are serialized. The record is capped at128MiB, map/trace counts at1,000,000, and
trace limit follows the approved option bound. Exceeding a supported bound is
an explicit report error, never successful truncation of gameplay or config.

The parser reads the fixed schema/digest/hex prefix, validates record SHA-256,
strictly decodes the envelope and gameplay, rejects trailing/truncated bytes,
unknown tags, wrong fixed-array lengths and noncanonical Boolean/presence tags,
then regenerates the entire JSON and requires byte equality. Consequently every
readable field, hash and summary must agree with the embedded record. It does
not trust displayed calendar/RNG, a stored digest alone, or an opaque unvalidated
payload. Encoder and decoder share the gameplay field layout; the frozen v1
fixture length/hash and distinct prefix retain the prior wire contract.

## Identities and equality

City and compiled-table-manifest artifact SHA-256 values are mandatory and use
lowercase64-digit hashes. The recorded table identity is not replaced with the
comparing binary's identity. The canonical headless policy additionally requires
`sprites-special`, `sprites-large` and `sprites-smallmed` artifact roles; the
actual host/runner must provide their real hashes. Optional script/file identities
are additional unique roles. Source paths belong to metadata rather than hashes.

The configuration hash is canonical encoding of domain tag
`sc2k-report-configuration-v1`, policy, the complete sorted named numerical input
map and initial game/CRT/feedback bits. Recording the actual complete host inputs
is the upcoming host/runner's responsibility; a format codec cannot infer them.

Equality compares contract, build identity, policy, all artifact hashes, full
numerical configuration, initial calendar/streams, requested/committed counts,
outcome/reason and complete attempt, and the exact committed gameplay payload.
Metadata (paths, live speed, pacing) and diagnostic trace are excluded from this
equality. They remain inside the validated record and are visible in JSON. Thus
changed configuration/outcomes/provenance cannot silently compare equal, while
pacing/trace-only differences may. Different is distinct from invalid input;
both reports are fully validated before returning equal or different.

## Counts and outcome consistency

The start/end calendar uses the native25-step month and300-step year; phase,
month, season and base year must agree with elapsed steps. Start plus completed
count equals end steps, with signed32 clock limits. Requested completion requires
exact count and no pending attempt. Other outcomes require an attempt and reason.

A normal incomplete Session tick is end.steps+1, with matching phase, an unspent
requested tick, and completed=false. A phase22 decision requires a nonzero ID,
the special-area-offer kind and committed phase22 owner; it cannot simultaneously
be a phase0/growth callback. A clock-limit attempt stays at INT_MAX with no tick
completed. A stopping terminal tick is already committed at phase22, code0 or2,
with the terminal runtime's cleared scenario/city/modal and requested app7/change1
flags. Code1 scenario success does not stop the city in the recovered callback.
Terminal remains a distinct outcome even at exactly the requested count.

`host_boundary=true` explicitly identifies a host failure at the last committed
calendar rather than a numerical attempted tick. It permits failed/missing-input
outcomes only, completed=false, no callback/choice/stop IDs. This covers a host
failure before work or an unused script entry detected after the requested ticks;
it cannot disguise a pending decision, terminal stop or clock saturation.

Trace entries equal min(total,limit); truncation is derived as total>entries.
Trace limits and contents cannot alter the gameplay payload or equality.

## Summaries and tests

Summaries derive from decoded owners: end calendar and final streams, population,
signed treasury, optional capacity/metric utility values, all4 statistics totals,
and all17 gameplay layer arrays. A present layer reports element count, unsigned
sum and SHA-256 of its canonical length plus elements; absence is JSON null.
These are diagnostic lookup values, not reconstructed expected simulation trends.

C++ tests cover round trips, corruption, invalid outcomes/counts/calendars,
mandatory identities, metadata/trace equivalence, provenance/config/outcome
inequality, valid pending decision/terminal/saturation examples and field/hash
summary tampering. A separate Python standard-library test parses actual emitted
UTF-8 JSON, independently decodes the synthetic envelope and uses struct/hashlib
to verify the record, gameplay, configuration and known XPOP1024/sum91 hash.
Fixtures contain synthetic data only. Separate ReportFiles tests cover publication; no real demo trajectory, process
relocation or live-render acceptance is claimed by these codec tests.
