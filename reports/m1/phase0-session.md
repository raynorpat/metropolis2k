# Session phase0 callback protocol

SimulationSession now drives configured phase0 through the actual Phase0,
MonthlyFinance, AnnualMicro and PlantRemoval operations. Candidate model/state,
streams and canonical redraw state remain private until one final publication.
No default callback-success policy is supplied. A caller without phase0 runtime
initialization still fails at that phase explicitly.

## Request and owner lifecycle

Every external boundary receives a never-reset64-bit identity, entered step,
kind and the appropriate source-stage/payload. Claim must succeed before a
handler accesses candidate owners. Nested polls retain the same claimed request;
a second claim cannot dispatch it again. Resolve is accepted once and invalidates
candidate views. The following TryAdvance consumes that return and runs numeric
segments uninterrupted to the next explicit boundary. Hosts must not pump extra
messages between resolution and that continuation.

The session exposes candidate owner references by validated claimed id, without
exposing child Commit or stepping APIs. Graphics-only entry and tail boundaries
permit const candidate reads only and no added message pumping. Entry carries
actual buffer/entity intents; each frame carries all16 sprites and ordered
events ending in Wait(100); tail carries actual footprint/redraw results before
child consumption and the annual explicit XMIC clear. Transient payloads are
consumed once and are not replayed from the final Phase0Effects aggregate.

The current annual receiver is resolved after the finance title returns, retained
through all removal frames independently of fresh active helper-view snapshots,
and exposed in annual/removal requests. Every later removal snapshot must name
that captured target. Finishing the annual child clears the receiver so later
finance/newspaper requests do not advertise an expired target.

Fresh notice and view inputs are supplied per numeric attempt. Final publication
uses callback-edited nonnegative signed steps, preserving the entered phase0
attribution while reporting the resulting completed time. Pause gates new ticks,
not the in-flight native call. Live heartbeat flags/speed are never replaced by
the candidate. Negative edited time or handler/kernel failure rejects candidate
changes and restores prior completed time. Failures remain latched per the
existing session contract.

Successful load/reset invalidates old identities; failed load preserves the
current claimed request. Matching handler failure can roll back even after
candidate edits. Physical effects and host-owned dialog objects remain the host's
responsibility: invalidation must also release/cancel those objects in the
production adapter. Existing phase22 decision semantics, including pause after
an answered offer, remain separate.

City change detection now compares every CityModel field, including XMIC, XTHG,
XUND, elevation/terrain, ancillary snapshots and metadata. A January change
affecting only XMIC is no longer reported as an unchanged city.

## Integration controls

Tests run actual configured January settlement and XMIC production through two
title requests, then complete while live speed is Pause. A newspaper fixture
enters at75, edits time through225 to300, publishes once, and dispatches301 using
the beat supplied during its callback. An XUND-only edit sets cityChanged.
Independent controls cover unclaimed access, duplicate claims/resolutions,
claimed reentrant polls, failed reload preserving candidate access, successful
reload/reset invalidation, handler failure after state/stream edits, and negative
time rejection after completed numeric work.

The removal fixture executes phase23 at298 and phase24 at299 before January300.
It supplies receiverA only after the real finance title, consumes actual entry,
four waits and tail, and switches the active registration toB during the first
wait while retaining targetA. Each frame checks16 sprites/Wait100; toggled active
invalidation produces16 events in later frames. Freshly enabled notice resources
produce the actual warning36 queue entry. Parent month/subscription/scan edits
survive the child; scans stay91 until tail, then clear. Tail const views expose
rubble with the reserved-tag XMIC slot still present before the annual clear.
Edited time322 skips unimplemented growth slots solely for this integration
control; a later blocked-document phase23 at323 retains canonical render state.
A wrong target snapshot after a wait fails without publishing any rubble.

Fresh-context Astra review corrected missing const render views, lifetime and
identity of the captured target, complete CityModel change detection, and added
discriminating frame/view/notice controls. No remaining substantive runtime
defect was found in the reviewed protocol.

## Verification and remaining adapters

Full Debug and Release builds pass all82 CTests (106.92s and26.35s). Final receiver
lifetime and strengthened controls pass focused Debug/Release session checks,
with Phase0/MonthlyFinance rechecks in Release. Asset-free Session and Phase0
build/tests pass; actual session paths require original assets, while the pure
Phase0 test uses its synthetic inputs. Native kernels/resources are unchanged
from their previously exact reference fixtures.

This supplies the session protocol, not the production headless or live handler.
Those must consume actual callback numeric/model work, claim before message
pumping, clean up host objects on cancellation and compare an end-to-end session
trace with the original callback fixture. CSimcityDoc still uses its prior clock
path until its adapter migration. Growth3..18 and full-M1 long-run/live exit tests
remain open; no whole-M1 completion is claimed.
