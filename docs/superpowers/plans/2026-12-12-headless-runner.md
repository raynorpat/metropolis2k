# Headless simulation runner implementation plan

> For agentic workers: use superpowers:executing-plans inline, task by task.
> Driver: dev-test-driven and dev-incremental-implementation. Doubt: yes.

Goal: complete M1-12's exact-step shared-Session CLI and canonical reports.
Architecture: an MFC-free runner component owns configuration, headless callback
host and reports; the CLI delegates to it. The existing Session/driver own all
numeric simulation. Tech stack: C++17/MSVC Win32, existing loaders, CMake/CTest;
Windows SHA-256 API selected at its implementation step after official docs.
Task list target: this file. Approved scope: milestone-wide M1-12. See the
[design](../specs/2026-12-12-headless-runner-design.md) for the complete contract.

## Files and dependencies

- tools/RunnerOptions.h/.cpp: owned command/limit validation only.
- tools/SimulationReport.h/.cpp and ReportFiles.h/.cpp: explicit semantic encoding,
  SHA-256, canonical JSON, protected input leases and atomic output/comparison.
- tools/HeadlessSpriteAssets.h/.cpp: leased raw-bank hashes and owned metrics
  via the existing decoder/importer; no path reopens.
- tools/HeadlessNumericProfile.h/.cpp: immutable named initial owners and the
  complete field-by-field numeric/environment configuration record.
- tools/HeadlessRemovalConsumer.h/.cpp: ordered typed removal/tile intents,
  logical binding stack and bounded diagnostic trace.
- tools/HeadlessSimulationHost.h/.cpp: explicit effect consumption and logical
  resources using Phase0CallbackHost; no direct pass implementation.
- tools/DecisionScript.h/.cpp: strict owned decision-file syntax decoder;
  consumption and milestone matching belong to the runner.
- tools/SimulationRunner.h/.cpp: exact committed-count loop and decision script.
- tools/SimulationRunnerFiles.h/.cpp: original-handle buffer binding and a
  prepared report that retains its complete input lease through publication.
- tools/Simulate.cpp: thin process arguments, errors and exit codes.
- sim/SimulationSession.h/.cpp: only explicit owned constant scratch input policy.
- tests/test_simulation_runner.cpp and focused report/host files as needed:
  plain C++ tests; preserve existing Session/driver suites.

### Task1: Strict owned runner options (S1)

- [x] Write SimulationRunner failing unit cases for required run arguments,
  bounds, zero seeds/ticks, feedback width, optional byte and trace limits,
  duplicate/unknown/missing values, path ownership, exclusive compare/help.
- [x] Build the new test to confirm the absent API failure, then implement the
  minimal parser in RunnerOptions, without IO or simulation side effects.
- [x] Register an MFC-free runner library/test target; verify Debug/Release and
  asset-free. Review, update this task, commit this foundation.

### Task2: Canonical semantic bytes and reports (S4/S5)

- [x] Write failing report cases for fixed-width/signed/optional/string encoding,
  representative independent field changes, deterministic bytes and known SHA-256
  vectors. Inventory every semantic owner against current public headers.
- [x] Read official Windows hashing API documentation before using it; implement
  hashing without simulation RNG and with explicit IO errors.
- [x] Read official atomic-file API documentation before implementing publication.
- [x] Add report-schema validation, payload verification and comparison tests
  before implementing them.
- [x] Add input alias protection and failed-output preservation tests before
  implementing protected publication.
- [x] Verify focused Debug/Release/asset-free tests and review the inventory;
  commit a complete report/compare slice. No raw C++ memory hashing.

### Task3: Explicit headless host and reached scratch policy (S2)

- [x] Write Session regressions: explicit constant0 matches native-root0 fixture,
  absent byte still fails, sequence/policy conflict is atomic, callback changes
  cannot replace the captured policy, explicit A5 matches its native witness.
- [x] Add only the owned data policy required by those cases. No arbitrary
  callback during numeric work and no guessed root default.
- [x] Write headless-host tests before each supported request family: ownership,
  ordered intents, unknown-route decline, exception/cleanup and repair rejection.
- [x] Load actual metrics with existing SpriteBank/BuildSpriteMetrics. Add a
  buffer entry point to the existing loader so metrics and hashes consume the
  same leased bytes; preserve its current path-loader behavior. Review/commit.
- [x] Record all numeric profile inputs while integrating the headless host;
  verify its handlers/configuration against existing driver/reference tests.

### Task4: Exact-count runner and decision scripts (S3)

- [x] Decode captured city bytes through the existing parser and add the owned
  strict decision syntax codec; verify path/buffer parity, errors and ownership.

- [x] Write failing run cases for0/1/25 steps, no callback double count, failed
  tick rollback, original stop counting, clock limit and absent assets.
- [x] Add strict decision codec tests and a paused/resumed milestone trajectory;
  require exact-step consumption and reject stale/missing/unused entries.
- [x] Implement using Session plus exclusive driver, no duplicate phase code.
  Add a buffer entry point to the existing CityFile loader so city decoding,
  script parsing and hashing use the exact ProtectedReportInputs buffers; do not
  reopen original paths after leasing (junctions can be retargeted).
  Emit committed and attempted information separately. Review/commit.

### Task5: CLI and failure-safe report workflow (S1/S4/S5)

- [x] Add executable-level cases for invalid args/seeds/city, report failure,
  input aliases, exact requested count, compare equal/unequal/corrupt reports.
- [x] Wire the thin CLI, documented exit codes and original proposed command.
  Root byte and host policy remain visible inputs, not hidden defaults.
- [x] Verify focused process tests, full Debug/Release suites sequentially and
  separate asset-free checks. Review and commit.

### Task6: Asset-backed runner acceptance and reconciliation (S6)

- [x] Complete an explicit demo25-step month and300-step year; record exact
  completed counts and causes of each stop. Fix genuine defects with failing
  regressions, never convert a reconstruction error to an accepted early stop.
- [x] Repeat those runs and compare canonical reports. Preserve input/config/
  contract identities, RNG and layer summaries without checking in asset data.
- [x] Reconcile M1-12 docs and CLI examples; list remaining M1-13/41/42/43 and
  frame/live work. Final review, test evidence and commit. Do not mark M1 done.

## Risks and review

The original root byte is unresolved input, so constant policy must be explicit.
The named profile is an environment experiment, not recovered desktop defaults.
Music playback0 can consume speed-dependent draws; the canonical profile's
playback1 is recorded and makes later same-policy pacing comparisons possible.
Entity movement and physical UI are still open; no report may conceal that.
Missing data or unsupported callbacks must remain visible incomplete outcomes.
Semantic inventories can drift; review all fields and bump the schema on changes.
Fresh plan review identified equality/provenance ambiguity, compiled-table
identity, numeric-versus-path whitespace, incomplete music policy and insufficient
asset-backed gameplay assertions. The design now specifies each correction.
Tasks2/3 must implement the classified inventory, embedded generated-manifest
identity, complete numeric profile and budget-music regression. Tasks5/6 must
test Unicode/spaced paths, summary/payload consistency and non-calendar gameplay
change with positively executed assets. These refinements stay in approved M1-12.

## Task1 evidence

RunnerOptions is an owned wide-string parser and MFC-free sc2k_runner library.
Tests first failed with missing RunnerOptions.h. Review regressions then failed
on the bare-city assets directory, before fixes. Final focused CTest passes:
Debug1/1 (0.35s), Release1/1 (0.24s), separate asset-free Debug1/1 (1.04s).
All three builds exited0 before their tests. Fresh review found no material
issues after fixing option-looking path operands and the default directory.
No simulation execution or report implementation is claimed by this slice.

## Task2 encoding foundation evidence (report workflow still open)

CanonicalEncoding, ReportHash and GameplayEncoding now implement the reviewed
committed-state projection, standard SHA-256 and compile-time manifest identity.
The complete [field inventory](../../../reports/m1/headless-gameplay-inventory.md)
classifies raw snapshots, numerical viewport/redraw owners and diagnostics.
The two new suites first failed at absent APIs. A further pointer-rejection
regression failed its compile-time assertions before the overload fix. Review
then cleared optional-content witnesses, known wire vectors, loaded synthetic
Session capture/pacing invariance and exclusively isolated test files.

Focused final Debug3/3 (5.20s), Release3/3 (1.15s), separate asset-free Debug3/3
(6.69s) passed after each successful build. The asset-backed test validates the
compiled table identity against the exact generated manifest; the asset-free
test requires its absence. A Python struct/hashlib assembly independently pins
the default v1 fixture (145612 bytes, SHA-256
18efdb009e1e3e65ff8186479f989e43529c2b3139bfd42f43ce6c67f6432062).
No original asset bytes are committed.

Still required before Task2 completion: canonical JSON/envelope validation,
summary/payload consistency, compare, atomic protected output, and process
relocation/alternate-runtime-assets integration. Full milestone tests and live
acceptance remain open. This is a verified subincrement, not Task2 sign-off.

## Task2 report/compare evidence (publication still open)

CanonicalDecoder now shares the gameplay field layout with the encoder; the
frozen v1 byte vector remains unchanged. Strict decoding rejects wrong array
lengths, presence tags, versions, truncated and trailing bytes. The canonical
record-backed JSON codec derives every readable summary from decoded owners and
requires whole-document consistency. Full details and equality classification
are in the [format](../../../reports/m1/headless-report-format.md).

The report API first failed at its absent header. Review regressions exposed
missing table identity and impossible attempts/outcomes, then a phase22 choice
carrying callback IDs; each failed before the corresponding validation fix.
Host failures at committed boundaries are explicitly separate from attempted
Session ticks. Valid decision/terminal/saturated-clock witnesses pass. Metadata
and trace changes preserve equality; configuration/artifact/outcome edits do not.
Python independently parses emitted JSON, decodes the synthetic record and
checks hashlib/struct SHA-256, XPOP1024/sum91 and UTF-8/control escaping. Fresh
review has no remaining material findings.

Final focused5/5 Debug (20.99s),5/5 Release (3.11s) and5/5 separate asset-free
Debug (23.19s) pass after successful builds. Main-build configurations tested
sequentially; separate-directory asset-free testing has its own CTest files.
No current numerical pass was changed. Full-suite, CLI, relocation/alternate
runtime assets and demo trajectories remain the later plan gates. Protected
atomic publication is the next open Task2 increment. M1 is not complete.

## Task2 publication completion evidence

The complete report/compare slice is implemented in ReportFiles; see the
[publication contract and sources](../../../reports/m1/headless-report-publication.md).
Input leases protect the full caller-supplied set and expose stable handle reads
for future loader/hash consumers. Output refuses SC2 suffixes (including dotfiles),
aliases, streams and final reparse points. A checked private temporary+flush is
published by one handle rename; there is no copy/delete fallback or SC2 writer.

The initial test failed at missing ReportFiles.h. Fresh adversarial review found
SC2 output, temporary/final-name collision and re-opened-path defects, plus weak
failure candidates. Regression tests failed before fixes. A real junction is
retargeted after acquiring inputs, while reads retain original source bytes.
Directory notification proves the collision-case final leaf appears via rename,
not initial creation. Read-only/sharing failures preserve different old report
bytes. Final review found no material issues after the dotfile suffix fix.

Final focused7/7 Debug (80.78s),7/7 Release (2.00s),7/7 separate asset-free Debug
(25.51s) pass. Every dependent CTest followed a successful build. An initial
Release build exited1 with only the MSBuild banner; diagnostic retry succeeded
with0 warnings/errors before Release testing. File symlink creation is skipped
for unavailable token privilege; mandatory real junction/reparse tests execute.
This limitation is recorded, not represented as a file-symlink test pass.

Task2 is complete. CLI process/relocation/alternate-asset and demo integration
gates remain in Tasks5/6, with actual headless host and scratch policy next in
Task3. No milestone-wide completion or live-render acceptance is claimed.

## Task3 scratch-policy increment

The first two Task3 items are complete. GrowthEnvironment::transportRootCost is
optional, captured per pass and mutually exclusive with strict coordinate bytes.
It remains lazy and reusable; callback environment changes cannot replace it,
nonempty appends conflict, and missing bytes preserve their exact old failure.
Native0/A5 packets now agree across four fills each; both are checked through
Session. The unused-source, entry rollback and two-search reuse cases also pass.
See [evidence](../../../reports/m1/growth-constant-scratch.md).

Fresh review is clear. Full Debug116/116 (906.15s), full Release116/116 (181.16s)
and asset-free Session/driver2/2 (0.55s) pass after successful builds; an initial
full Debug build returned1 and a logged unchanged-source retry succeeded. The
original positive native packet SHA-256 remains unchanged.

Task3 is still open: implement the explicit headless host, ordered intent/resource
ownership tests and real leased sprite-buffer metrics. No new default root byte,
headless execution, live publication or milestone completion is claimed here.

## Task3 leased sprite increment

The leased input dependency is complete: SpriteBank::LoadBytes shares the existing
parser without changing path Load, and HeadlessSpriteAssets hashes/decodes the
same leased buffers before original-order metric import. It retains only owned
metrics/hashes. Role permutation, both overlap precedence boundaries, malformed
inputs and the original native metric packet are tested. The SPECIAL/LARGE swap
negative control failed at the intended assertion, then the production order
was restored. Fresh review is clear. See [evidence](../../../reports/m1/headless-sprite-assets.md).

Focused6/6 Debug (2.25s),6/6 Release (2.17s) and6/6 separate asset-free Debug
(9.54s) pass after successful builds, including legacy sprite/render consumers.
Actual original-bank identities are independent Python hashlib values; no raw
assets are tracked. Task3 remains open for callback handlers and the complete
headless numeric profile. No CLI or live simulation completion is claimed.

## Task3 logical phase0 host increment (host still incomplete)

HeadlessSimulationHost now consumes outer title/budget and newspaper lifecycle
callbacks, plus the four finance callbacks, through the existing exclusive
Phase0CallbackDriver. Its environment is an explicit owned input, not yet the
complete named numeric profile. One host belongs to exactly one driver/Session;
it must outlive the driver and cannot be shared across Sessions (identities are
Session-local). Cancellation retires only that operation's newspaper. Handlers
use the current claimed Session payload and reject stale/foreign identities.
No numeric state or RNG changes are made by these logical UI handlers. Core
resume owns automatic-budget changes and budget feedback music selection.

The test first failed at the absent host header. Final tests cover budget-open
with playback1, all three candidate streams unchanged by music handling, claimed
stale identity and wrong-operation rejection, canonical rather than forged-stage
handling, construct/show/destroy, cancellation after actual construction followed
by host reuse, and January low-funds finance callback order. Automatic budget
remains enabled after host handling and changes only when core resumes. Fresh
adversarial review prompted the stronger identity/RNG/finance/cancellation
assertions and explicit single-driver ownership contract.

Final focused CTests: Debug2/2 (16.06s), Release2/2 (6.77s), separate asset-free
Debug1/1 (0.48s), following successful builds. The asset-free test exercises
identity/repair rejection and explicitly skips the original-table trajectory.
Annual warning/message/center, every ordered removal/growth consumer, complete
numeric-profile recording and runner integration remain open. Unsupported routes
return failure; no missing resource repair is fabricated. This is not Task3 or
M1 completion.

## Task3 annual, removal and growth host increment (profile still open)

HeadlessSimulationHost now handles annual extra-newspaper, center and message
requests; phase0 plant and growth removal entry/present/wait/frontend/nested/tail
requests; growth center and tile effects. Missing XUND Repair is explicitly
refused. HeadlessRemovalConsumer consumes ordinary, bridge (including indexed
spans), tunnel and port effects in order, plus interleaved redraw sprites,
shadows and labels. It never repeats numeric helpers, mutates gameplay owners,
draws RNG, sleeps or pumps messages. Known logical frontend requests retain the
recorded old/new mask order. Unsupported enums and missing indexed payloads
fail explicitly. This is the declared headless protocol, not desktop parity.

Bitmap bindings use the complete operation/invocation/leaf identity (invocation0
for phase0). Normal tails retire children first. Cancellation and host failure
pop the same stack child-first without allocation; separate nonallocating
retirement count/last-key diagnostics preserve noexcept cleanup. Resource owners
are noncopyable. Diagnostic intent trace is bounded independently of its total;
normal retirement is traced, cancellation retirement uses the counters rather
than allocating strings during noexcept cleanup.

Failing-first evidence: annual warning trajectory failed at the unsupported
annual route; expired plant failed at PlantEntry; removal test first lacked the
consumer API, then failed on tunnel support; redraw interleaving failed before
its consumer; tile consumer tests failed at the absent typed API. Tests now
assert real annual warning completion, low-funds finance, completed expired
plant removal, growth bridge removal without a fabricated center edit, scheduled
port tile mutations with exact invalidations, and direct military/ship audio
intent order. The existing mixed bridge/plant fixture is installed at a writable
callback only in the test, then loses XUND at its fourth child wait. Actual
canonical Repair must fail with the child already retired and the parent cleaned
up, preserving the committed city/tick. A second run cancels with two live
bindings. Tests assert complete three-part retirement identities, stale callback
rejection, foreign-operation cleanup isolation, exact typed route/overlay traces,
unknown/index rejection and a zero-length trace bound.

Fresh adversarial review found and prompted fixes for overlay consumption and
child-first cancellation, plus genuine Repair, route-order, growth tile and full
identity witnesses. Final focused CTests after successful builds: Debug3/3
(16.93s), Release3/3 (6.42s), separate asset-free Debug2/2 (1.55s). The asset-free
suite runs all synthetic consumer tests and explicitly skips table-backed host
trajectories. Existing driver tests retain generic exception/reload/destruction
coverage; no duplicate throw-only production seam was added.

Still open in Task3: construct and record the complete canonical-headless-v1
numeric input profile (including runtime/environment fields and explicit root
policy), then integrate with the exact-count runner. Task4/5/6 and the milestone's
live/frame/multi-year acceptance remain open. No full-suite or demo CLI acceptance
is claimed by this increment.

## Task3 immutable numeric profile evidence

HeadlessNumericProfile now owns the canonical-headless-v1 SimulationInputs and
SimulationEnvironment as immutable values. Its configuration is computed from
those same values, with every optional-presence flag, runtime/environment
member, ordered collection, notice table element and sprite metric preserved.
The [design initialization inventory](../specs/2026-12-12-headless-runner-design.md#canonical-headless-v1-numeric-initialization)
freezes the explicit experiment inputs. Scratch/array RLE is computed from the
actual words, not a hardcoded zero label. Root omission, zero and255 remain
distinct. Original notice-table availability is preserved, including asset-free
absence. No saved entity counts or arbitrary scratch bytes are inferred.
Budget and both newspaper mechanisms have explicit no-pump policy entries.

The first profile build failed at its absent API. Fresh independent review
confirmed the complete public field inventory and consistent shared redraw
seeds, then identified the missing newspaper policy entry and underspecified
baseline/seed tests. The clean policy regression failed before its fix. An
independently assembled fixed key/value fixture now checks the entire map after
normalizing only build-dependent notice table records; independent expansion
checks the original table contents. Distinct7/11/9 seeds detect stream swaps.
The test catches missing-map exceptions so regressions report failure instead
of blocking on a runtime dialog (one such owned test was explicitly stopped
while developing the missing-key assertion, then replaced by a clean failure).

With compiled tables, two independent 50-tick synthetic runs use this exact
profile, production host and exclusive driver in Swallow pacing. They execute
all25 phases twice across steps274..324/year1951, compare complete canonical
committed gameplay bytes, and verify initial profile owners remain unchanged.
This is a numeric-profile integration witness, not demo CLI or stress acceptance.
Asset-free builds run the entire fixed-profile/table-absence suite and explicitly
skip only the compiled-table trajectory. The final reviewed checks passed after
successful builds: focused Debug profile1/1 (6.27s), Release profile/host/removal
3/3 (6.62s), separate asset-free Debug3/3 (8.83s). Fresh follow-up review found no
remaining material S2 issue. No full-suite verification is claimed for this
increment.

Task3 is complete as a reusable owned policy/host component. Task4 must copy its
configuration into reports and pass these exact owners into the run; Task5/6
still require process, publication, demo and comparison acceptance. M1 remains
open, including actual live/frame publication and multi-year validation.

## Task4 captured input and decision-codec foundation (runner still open)

CityFile::LoadBytes shares the existing private parser and its structured error
contract, retaining no input pointers. The legacy path method is unchanged.
Tests compare all decoded base/retained planes against path loading, destroy the
source byte storage before reading retained values, and compare chunk/offset/
message diagnostics on short/header and late layer failures. Failed decoding
publishes a default city with no partially retained layers. This API lets the
runner decode and hash the same original-handle lease bytes without reopening.

DecisionScript is a data-only owned syntax decoder. It requires the version1
header, decimal step0..INT_MAX/answer0..UINT32_MAX, one TAB and strictly increasing
numeric steps. LF and CRLF may be mixed; final newline is optional and header
alone is a valid empty script. BOM, empty file, blank records, comments, bare CR,
extra fields, signs, whitespace, overflow, duplicates (including leading-zero
aliases), reversed steps, NUL and invalid/non-ASCII protocol bytes fail. Outputs
are retained numeric records, independent of later source buffer mutations.
The design now records these exact grammar choices. Malformed-case diagnostics
identify the failing fixture index rather than placing every case on one line.

Both new APIs first failed their builds when absent. Fresh read-only adversarial
review found no functional codec/ownership defect and prompted clearer test
case formatting/diagnostics. Final focused CTests passed after successful builds:
Debug2/2 (0.47s), Release2/2 (0.57s), separate asset-free Debug2/2 (1.08s).
The asset-free link initially reported LNK1235 in its core archive; Microsoft
DUMPBIN inspection exited0, an unchanged-archive relink succeeded, and the core
archive size/timestamp remained25930730 bytes/2026-12-12 10:58:36. No source or
baseline change was made to conceal that transient, nonreproducible link failure.
No full-suite result is claimed here.

Still open: exact committed-count orchestration, actual milestone matching and
stale/missing/unused decision handling, report provenance/consumed entries,
lease-to-run integration, and all Task5/6 process/demo acceptance. Parsing step0
does not answer a decision at step0; run-time consumption must reject it as stale.
This increment does not complete Task4 or M1.

## Task4 exact-count engine and leased file workflow evidence

RunSimulation now drives the actual Session and exclusive production callback
host, sets Swallow and issues only the initial due heartbeat for positive runs.
Only completed results count; suspended callbacks and matching decisions resume
the same tick. It returns canonical reports containing last committed gameplay,
precise separate attempts and complete profile plus planned/consumed/remaining
choice ledger. The compiled manifest is authoritative; conflicting provenance,
invalid counts/trace limits, malformed public decision aggregates and inconsistent
script/artifact presence reject before simulation. Source file hashes and CLI
build identity remain caller prerequisites pending the file/CLI integration.

Tests first failed at the absent runner API. Valid0/1/25 runs match independent
direct Session/driver captures. A synthetic difficulty0 fixture correctly failed
at native phase24's zero divisor after24 commits; that case is retained as a
fault/rollback witness, while valid month fixtures use difficulty1. The matching
choice continuation then failed before implementation. Current tests cover real
missing/future/matching choices, accepted-answer numeric rollback, stale/missed/
unused boundary records, empty and invalid scripts, completed terminal ticks
that exactly meet the requested count, clock saturation with leftover script,
and reached absent-root rollback after a prior completed tick. Explicit root0
completes the same trajectory; a typed missing-input marker is set only at the
actual unavailable provider. Existing native scheduled-growth reference tests
assert that marker while retaining their original numeric hashes and RNG output.

A new host committed-intent consumer was tested before implementation. It
consumes ordered unlock, milestone, ending, panel, advice and status packets,
rejects unknown events/unregistered views and never repeats numeric helpers.
Fresh design and code reviews prompted retaining callback IDs before rejection,
raw seeds before Load, decision IDs through a failed accepted continuation, and
terminal/clock priority over remaining script. The failed-choice identity
regression failed before its fix. Trace tests cover zero and1/2/8/32 limits,
exact chronological prefixes and unchanged totals/gameplay, with explicit panel
ordering between commits. The prefix iterator has a baseline-size guard. Native
pacing is excluded from gameplay; separate metadata checks record0/1 initial
heartbeats and the direct reference skips the heartbeat for zero ticks.

RunSimulationFromFiles now captures the city, SPECIAL/LARGE/SMALLMED and optional
script in one complete ProtectedReportInputs lease. City decoding/hash, sprite
decoding/hash and script parsing/hash consume the same original-handle buffers;
no source path is reopened. The function constructs the actual immutable profile,
delegates to RunSimulation and returns the report together with its still-live
lease. Preparation is read-only. The caller must retain that object through
protected atomic publication. Unicode/spaced source and output paths are recorded
as UTF-8 metadata; scheduled frame/live publication limitations remain visible.

The file tests first failed at the missing workflow API. A minimal renderer-only
city then correctly failed the simulation's existing required-layer checks; its
rejection is retained and the valid synthetic fixture supplies explicit retained
chunks. Tests verify every raw source hash binding, header-only script presence,
read-only preparation, lease reads, alias rejection for the script, successful
canonical publication, and preservation of a previous report on missing layers,
malformed script and missing bank. A real DEMOCITY0 load verifies actual native
bank hashes; it is not monthly/yearly acceptance. Independent review found no
production binding/lifetime defect, then prompted a positive one-tick file run,
SMALLMED slot7 dimension assertion, and compile-time expected manifest-availability
checks. The asset-free path requires the manifest-specific error, not any failure.

Native Session/reference, callback, report/independent-JSON, headless host, exact
runner and file workflow gates all passed after successful final builds:
Debug7/7 (99.84s), Release7/7 (18.41s), separate asset-free Debug7/7 (16.92s).
The asset-free suites exercise unavailable-input/protocol paths and explicitly
skip only compiled-table trajectories. Fresh follow-up reviews found no remaining
material implementation defect. Earlier interrupted builds/global compiler cleanup
and transient archive-link errors were investigated; unchanged relinks/builds
ultimately completed without simulation or reference changes. Those build issues
are no longer a pending Task4 gate. Ignored work/m1 logs are diagnostics only.
No full-suite result is claimed by these focused checks.

Task4 is complete. Task5 still owns the actual executable, authoritative compiled
build identity, documented exit codes, process-level protection/relocation tests
and full suites. Task6 must run/repeat/compare complete demo25/300 trajectories
with non-calendar gameplay witnesses. M1 live/frame and multi-year acceptance
remain open; no milestone-complete claim follows from this component's tests.

## Task5 console and compiled identity evidence

The MFC-free `build/bin/<config>/simcity2000_simulate.exe` now delegates wide
arguments, comparison, shared simulation and protected publication. Its returned
input lease remains alive until publication finishes. Help documents exit0..9;
publication failure overrides a terminal/failed numeric result. Preparation
failure never publishes. The spec records each code and the embedded build-input
identity contract. The CLI test first failed because the executable was absent.

The CMake-only generator hashes finished numeric libraries and frontend objects,
the small identity accessor and build rules, compiler/SDK/architecture/config and
selected compile/link flag fingerprints. Its independent Python oracle checks
exact manifest bytes, all input/metadata mutations, relocation, unchanged output
timestamps and failure preservation. A failing Windows newline check exposed
CRLF output versus LF digest input; file(CONFIGURE NEWLINE_STYLE UNIX) fixes the
binding. Fresh review found a custom-configuration linker gap; the implementation
now enumerates actual CMAKE_CONFIGURATION_TYPES. A Python-disabled, asset-free
Profile configure/build/help succeeded. Changing only its linker flag from
/LARGEADDRESSAWARE:NO to /LARGEADDRESSAWARE regenerated the identity while core,
runner and frontend object hashes stayed unchanged. The generated digest matched
an independent SHA-256 of the active configured flags.

Process cases cover help/exclusivity, invalid/overflow seeds, missing/malformed
city, old-output preservation, valid/corrupt/unreadable/equal/unequal comparison,
raw seed boundaries,0/1/25 commits, trace-independent equality, Unicode/spaced and
bare paths, actual source hashes, every input role's output alias, hardlinks,
optional symlink aliases, invalid destinations, executable/input relocation,
runtime sprite changes without changing compiled identity, real milestone choice
and matching script, native failure, exact-count terminal and clock saturation.
Unavailable symlink creation emits an explicit ASCII-safe skip; it does not
request privileges. All source bytes remain unchanged after alias rejection.

Fresh review's seed/malformed-city gaps were added and the follow-up found both
resolved. Successful final builds preceded tests. Full Debug ran124 passing
tests plus one CLI diagnostic failure: its optional symlink-skip error contained
a Unicode filename that cp1252 stdout could not encode. The diagnostic now prints
only its numeric Windows error; the complete CLI rerun passed1/1 (7.02s). No
production code changed after that full run. Full Release passed125/125 (69.53s)
and the separate asset-free Debug suite passed120/120 (269.74s). Debug and Release
CTest invocations were sequential. The intermittent LNK1235 archive errors
required unchanged serial relinks; final build exits were0. No reference or
simulation baseline was changed to hide those errors.

Task5 is complete. Task6 still owns repeatable asset-backed25/300 acceptance and
M1-12 reconciliation; preliminary successful runs alone do not complete M1.

## Task 6 evidence

The [replay report](../../../reports/m1/replay-baselines.md) records the completed
month and year, repeated comparisons and observed longer runs. DemoSimulation
exercises the CLI with original inputs and verifies counts, layer changes,
calendar, utility availability, source integrity and report equality. M1-12 is
complete. Live ownership and publication, pacing comparisons, frame movement,
physical callbacks and integrated acceptance remain separate M1 obligations.
