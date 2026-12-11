# One pacing owner for calendar and heartbeat

SimulationClock now binds a stable external HeartbeatRuntime instead of storing
separate speed, heartbeat phase and pending fields. Full HeartbeatInvocation and
the calendar clock therefore read/write the same native pacing owner. A full
heartbeat can make TryStep due directly; calling the legacy Heartbeat as well
would incorrectly supply a second beat and is explicitly prohibited.

The numeric00407C7E..00407CB8 tick/dirty flags and00407D41..00407DDA pending/trial
tail are shared functions in HeartbeatPacing.cpp. The full wrapper retains their
original positions around callbacks and supplies its cached mode word. The
legacy pacing-only Heartbeat increments ticks and calls those same calculations,
using the current mode because it executes no callbacks. It does not implement
countdown, UI, audio or message dispatch.

The clock owns only calendar/base-year state and a reference to the runtime.
It is noncopyable/nonmovable. SetSpeed changes the actual runtime word. TryStep
consumes the actual pending flag, retaining speed5 work as before. Session time
rollback still changes only elapsed time and cannot replace pacing state.

## Loading and lifetime

PrepareLoad validates the original city clock fields into opaque immutable
ClockInitialization data without touching live owners. Session and document
publish it only after the rest of loading succeeds. No arbitrary time setter or
temporary-clock assignment is introduced. SimulationState uses the same pure
validation boundary. Failed loads preserve live time and pending work.

Clock Reset/CommitLoad retain established calendar/pacing initialization behavior:
reset ticks/pending and set the appropriate validated/default speed. They do not
replace independent countdown, modal latch, trial parity, palette, audio, status
or owner-identity fields. This preserves the reconstruction's existing clock
lifecycle policy; it does not establish native ResetApplication initialization.

Session and document each own a runtime member before their bound clock, preserving
its identity through Reset/Load. These remain **session/document lifetimes**, not
application lifetime. Full adapters must supply/protect an owner that outlives all
pending invocations, especially if a callback can destroy a document. The current
MDI frontend still uses its existing per-document pacing-only path. No unproven
active-city policy binds all documents to one global runtime.

## Verification scope

The new headless ClockHeartbeat integration test proves full invocation→TryStep
without an extra beat, mixed successive full/pacing-only beats, coalescing and
speed changes during a pending palette callback. A suspended expiration callback
survives clock Reset and prepared city-load publication while independent runtime
fields remain intact; its continuation then writes the expected expiration tail.
This is ownership/continuation evidence under specified callbacks, not a live
application reset or Windows message-dispatch observation.

Existing clock/rate tests and Session pending-decision/rollback tests remain the
primary checks for those contracts. The unchanged560 native heartbeat traces
(266 instructions,FNVBBD7C5E1) verify that extracting the shared calculations does
not change numeric wrapper behavior. No new original asset tables are needed.

The live callback adapter, active-city/application lifetime policy, actual timer
dispatch and AnnualMicro/phase0/full-M1 completion remain outstanding.

Verification: all77 CTests pass after successful full Debug/Release builds
(169.78s Debug,58.86s Release), including MFC launch/lifecycle checks. All three
focused asset-free clock/heartbeat tests pass. The unchanged native fixture
matches the captured header, and fresh-context ownership/implementation review
and whitespace checks pass. Debug initially hit LNK1235 in the sandbox; the
identical outside-sandbox build succeeded without source or build-input changes.
