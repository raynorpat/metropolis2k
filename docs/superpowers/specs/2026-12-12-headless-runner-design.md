# Headless simulation runner design

This details M1-12 within the user-approved M1 architecture and continued
complete-M1 authorization. It does not add a second simulation implementation.
The completed growth Session plan supplies the numerical scheduler and exclusive
callback driver. The command line drives that same Session in Swallow mode.

## Design choice

| Approach | Effect |
| --- | --- |
| MFC-free runner component plus thin CLI (selected) | Shares Session/driver semantics; reusable by replay tests; explicit host inputs and deterministic reports. |
| Process-only command implementation | Smaller initial API, but makes callback/report tests depend on process setup and duplicates future replay orchestration. |
| Automate the MFC executable for batch runs | Exercises real UI, but couples exact-step runs to message timing and windows; retain it for live acceptance. |

No new approval checkpoint is introduced for these implementation details of the
already approved runner. Changes to milestone scope still require explicit review.

## S1: Command and owned inputs

Run mode accepts `--city`, `--ticks`, `--seed-game`, `--seed-crt`,
`--seed-feedback`, `--report`, optional `--assets`, `--decision-script`,
`--growth-root-cost` and `--trace-limit`. City, tick count, all three seeds and
report path are required. Ticks is0..INT_MAX; game/CRT seeds are raw unsigned32;
feedback is raw unsigned16; zero seeds are valid original inputs. Root cost is
an optional explicitly supplied byte0..255. Trace limit is0..1,000,000 with
recorded default1,024. Assets default to the city's directory. Numeric tokens accept decimal digits
only, without signs, whitespace, hex notation or overflow. Paths may contain
spaces and Unicode. Duplicate and unknown options are rejected. Paths are owned and must be nonempty, without embedded NUL. A path operand
starting with `--` is rejected; use `./--help` or `.\--help` for a literal
option-looking filename. A bare city filename defaults the asset directory to `.`.

`--compare left.json right.json` is an exclusive mode. `--help` is also exclusive.
The compare mode accepts only this runner's versioned canonical report format;
it verifies embedded semantic payload hashes before comparing. Output path,
wall time and operational pacing are not gameplay identity. Contract version,
committed semantic state, completed count and outcome remain visible.

## S2: One declared host policy

The initial profile `canonical-headless-v1` is documented and serialized into the
configuration digest. It has no registered phase23 windows, logical removal
receiver1 at zoom0, explicit failed raster-resource initialization, no message-
pump mutations during Present/Wait, and a logical bitmap-binding stack. It uses
actual sprite dimensions from SPECIAL/LARGE/SMALLMED via BuildSpriteMetrics,
original table providers, explicit zero statistics scratch and initial frame/
annual/event runtime values. Playback state1 suppresses the phase21 speed-dependent music draw only.
Phase0 budget music still consumes feedback and emits NeedsBudgetMusic; the
host must consume that callback, with a budget-open regression. Equal-step
speed tests use this same explicitly recorded policy.
These are reproducible headless environment inputs, not a claim about desktop
startup defaults or painted/timer parity. Every value must appear in the report.

The host explicitly handles each supported phase0/growth request. It consumes
ordered effects, keys bitmap ownership by operation/invocation/leaf, retires
children before their parents and releases once on cancellation. It does not
silently acknowledge an unknown callback or invent a repair resource. Budget
and newspaper requests follow a recorded unchanged-budget/no-pump policy;
actual milestone choices require a matching script entry. New unsupported
callback routes fail with a precise pending/attempt record.

The current strict coordinate scratch sequence remains available. A separately
configured constant root-cost policy is copied at growth-attempt entry, used
only at actually reached searches, and conflicts with a nonempty coordinate
sequence. No implicit byte is added. If the byte is absent and reached, the
existing rollback/error contract remains. No arbitrary callback is invoked from
inside numerical growth to fetch it. Configuration and source kind are recorded.

## S3: Exact-step orchestration and choices

The runner loads through CityFile and Session.Load, initializes the declared
host inputs, and drives the exclusive callback driver and TryAdvance. Successful
completed ticks alone increment its count. Pending callbacks/decisions belong
to the same tick and cannot increment the count or heartbeat it twice. Swallow
pacing supplies due work; the loop stops at the requested count, including zero.
Clock saturation, unsupported inputs, failed ticks, original terminal outcomes,
missing/mismatched decisions and host errors are distinct outcomes with attempted
phase/step and last committed calendar. None is mislabeled requested completion.

The decision file is a strict UTF-8 text format headed `sc2k-decisions-v1`, then
`step<TAB>answer` decimal records in increasing order. Each describes the actual
milestone decision at that elapsed step. Duplicates, stale entries, missing
answers and unused entries are reported rather than silently ignored. Answers
retain unsigned32 bits. The raw file hash and consumed entries are recorded.
The text grammar accepts LF or CRLF per line (including mixed endings) and an
optional final newline. Header alone is a valid empty script. Empty files, BOM,
blank records, comments, bare CR and non-ASCII protocol text are rejected. Both
fields require decimal digits only; leading zeros are accepted and ordering is
numeric. Steps are0..INT_MAX and answers0..UINT32_MAX. Step0 can be parsed but
cannot match a newly advanced tick, so run-time consumption must report it stale.
No default yes/no answer is supplied. Future decision types require a versioned
extension rather than reinterpreting old records.

## S4: Canonical reports and comparison

The versioned JSON report includes input file and asset SHA-256 hashes, table
artifact identity, configuration/hash, contract/build identity, seeds and final
RNG streams, requested/completed ticks, start/end calendar, outcome/stop reason,
attempted tick/pending choice, scalar and layer summaries, bounded diagnostic
trace and a canonical semantic-state SHA-256 digest. Trace truncation and total
observations are explicit; truncation cannot alter numerical work.

Semantic bytes are encoded field by field with fixed widths, byte order,
lengths and optional-presence tags. Never hash raw C++ object memory, padding,
pointers or addresses. The inventory covers all CityModel data, typed
SimulationState (including histories, labels and optional owners), scratch,
neighbor names, RNG, calendar and persistent phase0/growth/22/23/24 runtimes.
Pacing speed/tick counters and host-only resources are operational metadata,
kept outside the gameplay digest so equal-step comparison is meaningful under
the same declared callback policy. The inventory and schema are reviewed against
headers; new semantic fields require a schema update. The report embeds its
canonical semantic payload so compare can recompute and validate the digest.
Human summaries are derived from those same committed owners.

## S5: Files and outcomes

Validate all arguments and load inputs before publishing output. Reject report
paths aliasing any input city/asset/script, including existing hard links and
symlinks. Write a unique temporary file then replace the destination atomically;
failed writes must not destroy a preexisting report. Report writing failure is a
nonzero exit even after a numerically successful run. Do not save or overwrite
SC2 files. Compare never modifies either report.

Exit0 means requested-count completion, or equal valid reports/help. Distinct
nonzero exits identify usage/input failure, incomplete decision/input, original
terminal stop, numerical/host failure, report IO failure, and unequal comparison.
Exact values are documented with the CLI and tested. Original terminal outcomes
are always reported as terminal, even when the requested count happens to meet
that step; stress acceptance must declare its expectation independently.

## S6: Acceptance and limits

Unit/integration tests cover strict inputs, exact counts, zero ticks, malformed
city, asset absence, output failure/aliasing, blocked and consumed decisions,
callbacks, terminal/error counting, canonical determinism and comparison. The
CLI completes an asset-backed demo month and year with explicit root/host inputs,
then repeats and compares. Failed or early-blocked runs are never accepted as
those full trajectories. Multiyear runs, invariants and live equivalence remain
M1-42/43 acceptance work, not waived by a green runner test.

The current monthly Session coverage does not complete entity movement, actual
Win32 callback hosts or document/view publication. Reports identify the engine
contract and host policy; this runner must not claim those missing capabilities
or ordinary-desktop parity. Existing original-pass references remain the oracle
for each numerical pass. No baseline is regenerated to excuse divergence.

## Review refinements

Gameplay equality, provenance and diagnostics have separate versioned encodings.
Loader-only chunkCount, remembered raw MISC speed, display-only viewport fields
and host-only bitmap bookkeeping are diagnostics, not gameplay. Numerical
viewport centre and any redraw inputs read by later numeric work are gameplay.
The inventory must classify each field and test UI-only invariance and meaningful
state sensitivity. Comparison validates outcome, completed count, contract and
configuration identity as well as payload; human summaries must agree with the
validated payload, including calendar and RNG.

Compile table identity from the configure-time generated table manifest into
the binary, independently of runtime sprite file hashes. Test relocated binaries,
alternate runtime assets and asset-free builds. Do not infer table identity from
a runtime path. Freeze and enumerate annual locale/query word, scenario/terminal
gates, notice settings, growth/redraw/bitmap values when implementing the host;
zero-valued policy inputs are declared choices, never inferred native defaults.
Hash the full declared numeric host profile as configuration.

Asset-backed acceptance must demonstrably execute with assets and verify an
independently expected non-calendar gameplay field or layer change at25/300, or
an independently driven Session witness. Repeated identical reports and exact
counts alone cannot prove simulation. Executable tests include quoted Windows
paths containing spaces and Unicode.

## Canonical-headless-v1 numeric initialization

This freezes the S2 experiment inputs, not recovered desktop startup defaults.
All optional phase0/growth/22/23/24 input owners are present. Statistics scratch
is 16384 signed zero words. Annual query word is0 and locale is `USA`. All nine
vehicle runtime fields, all dirty/redraw rectangles/words/diagonal bounds and
bitmap presence, scenario countdown/goals, and event coordinates are0. Terminal
cityActive is1; its other four raw flags are0. Supplied seeds remain raw bits.
Metrics are copied exactly from the leased SPECIAL/LARGE/SMALLMED importer.

Environment playbackState is1. Notice resourcesUnavailable/suppressed are0;
original priority/decay tables retain their actual optional availability. Phase23
documentUpdatesBlocked and overlay flags are0, with no registered windows.
Phase0 minimized is explicitly false, annual receiver is token1/main=false,
and primary removal is token1/zoom0/main=false, with no additional receivers.
Growth receiver is token1/main=false, registered removal list contains that same
one receiver, strict scratch sequence is empty, and optional root cost is copied
exactly from the supplied option. Its source is `absent` or `constant` explicitly.
Every removal environment uses activeViewToken1. Tile/overlay origins, zooms,
clips, rotation, mode/label/statistics/automatic-invalidate flags and aliasing are0.
Backing store, bitmap and initialization success are explicitly false; client
and view clips are empty zero rectangles.

The profile owns immutable SimulationInputs and SimulationEnvironment. Its
configuration map is generated from those exact values, including optional
presence, every runtime/environment member, complete ordered receiver lists,
notice tables, and sprite dimensions/presence. Homogeneous arrays may use a
recorded run-length decimal representation (`count*value`), calculated from the
actual array; sprite metrics use ordered `present:height:width` entries. Nothing
is serialized by raw object memory, nor are arbitrary native scratch bytes
inferred. Path hashes and compiled-table identity remain report artifact fields.
The callback contract additionally records unchanged-budget, no physical
viewport edit, no message pump/sleep, logical bitmap and no fabricated repair
policies. Trace limits remain diagnostic report fields, outside numeric identity.

## In-memory run orchestration and decision ledger

RunSimulation is the reusable no-IO core of Task4. It takes a decoded CityModel,
the immutable numeric profile and owned request/provenance values. The file
workflow must bind caller-supplied city/sprite/script hashes to the exact leased
buffers; in-memory test identities are synthetic fixtures, not file provenance
acceptance. The runner verifies/inserts the compiled table manifest and refuses
a conflicting caller identity. CLI build identity is still a Task5 responsibility.
Invalid requests and failed initial loads return no report; reached failures
return a validated canonical report of the last committed owners.

Equality-bearing configuration records `decisions.present`, ordered compact
`decisions.planned`/`decisions.consumed` strings (`step:answer,...`) and their
counts, plus remaining count. The raw script artifact must be present exactly
when a script is supplied, including a header-only script. Public aggregate
records are revalidated before use. Consumption means Session accepted the
actual matching choice, even if its numeric continuation then rolls back.
That failure attempt retains the accepted choice's ID/kind until commit; a
successful commit clears the transient identity. Missing/future answers preserve
the actual suspended choice and never choose a default.

Stale entries are rejected at the committed boundary before the next tick,
including startup and zero-tick runs. Any unused entries at ordinary requested
completion are a host-boundary failure, preserving all already completed ticks.
Original terminal and clock-limit outcomes take precedence over remaining
entries, which remain visible in the ledger. A committed terminal tick counts
once and remains Terminal even if it reaches the requested count exactly.

Only completed Session results increment counts. The loop sets Swallow pacing,
issues one initial heartbeat for positive requests and none for zero requests,
and resumes callbacks/choices without another heartbeat. Initial RNG identity
comes from the profile before Load, because utility initialization can draw.
Callback IDs/routes are captured before dispatch can reject and clear them.
Reached missing transport-root input has a typed transient SimulationInput
marker set by its exact synchronous provider, rather than error-string parsing;
this does not change committed state/schema or any numeric decision.

After counting publication, the host consumes ordered unlock/milestone/terminal
and phase23/24 panel/advice/status intents once without numeric replay. The
canonical profile has no registered views, so unexpected view intents fail
explicitly. Post-commit host failure is a boundary failure and never rolls back
an already counted tick. Terminal remains primary if its logical presentation
also fails, with the host reason retained. Global trace combines callback/tick
observations and host intents chronologically, retaining only the configured
prefix while counting all observations. Trace/pacing/resource diagnostics do
not alter gameplay identity.

## Captured file-to-run boundary

RunSimulationFromFiles accepts validated run options and a caller build identity.
It opens one ProtectedReportInputs set for city, SPECIAL, LARGE, SMALLMED and
optional decision script before loading or hashing. Each original-handle buffer
is used for both its decoder and SHA-256; no source pathname is reopened. The
city uses CityFile::LoadBytes, metrics use the reviewed leased bank importer and
the script uses the strict owned codec. The function constructs the immutable
numeric profile and delegates all numeric work to RunSimulation.

PreparedSimulationRun owns both the canonical report and complete input lease.
It performs no output write or city save. The caller retains it through
WriteSimulationReportFile's protected atomic publication, so alias checks use
the same live input identities and original sources remain write/delete-denied.
Failure during preparation returns no report and leaves preexisting output
unchanged. Source/output paths are UTF-8 operational metadata. The CLI still
must supply its authoritative compiled build identity and distinguish preparation,
incomplete run and publication exit results. A real demo zero-tick load proves
this input boundary only; it cannot satisfy month/year/stress acceptance.

## Console entry point and compiled build identity

`simcity2000_simulate` is an MFC-free console executable. Its wide argument
entry point delegates parsing, comparison, simulation and protected publication
to the shared components. It retains PreparedSimulationRun through publication.
The explicit root byte is optional; omitting it preserves reached missing-input
behavior. No city is saved. Help and comparison work without original assets.

Exit codes are0 for requested completion/equal reports/help,1 for usage,2 when
a valid report cannot be prepared,3 for missing numeric input or decision,4 for
an original terminal tick,5 for a published simulation/host failure,6 for report
publication failure,7 for different valid reports,8 for invalid/unreadable compare
inputs, and9 for clock saturation. Publication failure takes precedence over
the run's numeric outcome. Preparation failure leaves an old output untouched.

Build identity is an embedded `sc2k-build-v1:` SHA-256 of a canonical LF manifest.
The build-time CMake generator hashes the finished core and runner libraries,
compiled CLI frontend objects, identity accessor source/header, project build
rules and generator. Compiler/configuration/SDK/architecture and configured
compile/link flag fingerprints are also recorded. Metadata values are UTF-8 hex;
file roles have a fixed order and contain content hashes, never runtime paths.
The accessor compiles after generation, avoiding a self-hashing dependency cycle.
This identifies compiled build inputs, not the final PE checksum or a promise
of reproducible binaries: archive/object timestamps and debug records may differ
between builds. Moving or renaming the same executable preserves its identity.
Python is used only for optional tests and original-table extraction, not this
build identity generator or asset-free CLI construction.

The generator validates every input before writing, forces Unix newlines and
preserves output timestamps when content is unchanged. Dependencies include
libraries and actual object files so rebuilding inputs regenerates the identity.
The implementation follows CMake3.25's documented
[custom-command dependencies](https://cmake.org/cmake/help/v3.25/command/add_custom_command.html)
and [file configuration/newline handling](https://cmake.org/cmake/help/v3.25/command/file.html).
