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
- tools/SimulationReport.h/.cpp: explicit semantic encoding, SHA-256, canonical
  JSON and protected atomic output/comparison; split codec/IO files if needed.
- tools/HeadlessSimulationHost.h/.cpp: explicit effect consumption and logical
  resources using Phase0CallbackHost; no direct pass implementation.
- tools/SimulationRunner.h/.cpp: exact committed-count loop and decision script.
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

- [ ] Write failing report cases for fixed-width/signed/optional/string encoding,
  representative independent field changes, deterministic bytes and known SHA-256
  vectors. Inventory every semantic owner against current public headers.
- [ ] Read official Windows hashing/atomic-file API documentation before using
  it; implement hashing without simulation RNG and with explicit IO errors.
- [ ] Add report-schema validation, payload verification, comparison, input alias
  protection and failed-output preservation tests before implementing each.
- [ ] Verify focused Debug/Release/asset-free tests and review the inventory;
  commit a complete report/compare slice. No raw C++ memory hashing.

### Task3: Explicit headless host and reached scratch policy (S2)

- [ ] Write Session regressions: explicit constant0 matches native-root0 fixture,
  absent byte still fails, sequence/policy conflict is atomic, callback changes
  cannot replace the captured policy, explicit A5 matches its native witness.
- [ ] Add only the owned data policy required by those cases. No arbitrary
  callback during numeric work and no guessed root default.
- [ ] Write headless-host tests before each supported request family: ownership,
  ordered intents, unknown-route decline, exception/cleanup and repair rejection.
- [ ] Load actual metrics with existing SpriteBank/BuildSpriteMetrics. Record all
  profile inputs; verify against existing driver/reference tests. Review/commit.

### Task4: Exact-count runner and decision scripts (S3)

- [ ] Write failing run cases for0/1/25 steps, no callback double count, failed
  tick rollback, original stop counting, clock limit and absent assets.
- [ ] Add strict decision codec tests and a paused/resumed milestone trajectory;
  require exact-step consumption and reject stale/missing/unused entries.
- [ ] Implement using Session plus exclusive driver, no duplicate phase code.
  Emit committed and attempted information separately. Review/commit.

### Task5: CLI and failure-safe report workflow (S1/S4/S5)

- [ ] Add executable-level cases for invalid args/seeds/city, report failure,
  input aliases, exact requested count, compare equal/unequal/corrupt reports.
- [ ] Wire the thin CLI, documented exit codes and original proposed command.
  Root byte and host policy remain visible inputs, not hidden defaults.
- [ ] Verify focused process tests, full Debug/Release suites sequentially and
  separate asset-free checks. Review and commit.

### Task6: Asset-backed runner acceptance and reconciliation (S6)

- [ ] Complete an explicit demo25-step month and300-step year; record exact
  completed counts and causes of each stop. Fix genuine defects with failing
  regressions, never convert a reconstruction error to an accepted early stop.
- [ ] Repeat those runs and compare canonical reports. Preserve input/config/
  contract identities, RNG and layer summaries without checking in asset data.
- [ ] Reconcile M1-12 docs and CLI examples; list remaining M1-13/41/42/43 and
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
