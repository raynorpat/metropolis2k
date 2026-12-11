# Phase24 transaction and session publication

`UpdatePhase24` composes the previously recovered city-advice and event-selection
kernels in the original0040EB0F/004623EE order. It returns ordered toolbar,
F6,9D,advice-load/clear and status-refresh intents. The adapter consumes these
after a successful publication; it must not run either numeric kernel again.
The callback contract and inspected normal-path effects are documented in
`phase24-callbacks.md`. This does not implement the MFC adapter or claim pixel,
localized-string or stock-window parity.

The status packet captures treasury, active-event DWORD, event-type word and
weather byte at the status step. Together with advice's resource-or-clear result,
these are the simulation inputs used by00477406. The event-type word retains
raw bits; native presentation interprets it as signed. Tool/category strings,
keyboard modifiers, app mode, colors, currency and live windows remain adapter
inputs. Status work occurs before event selection even though intents are
delivered after the successful transaction.

A private state candidate and independent random copy prevent advice notices
or random draws from escaping if the event tail fails. Success publishes only
the owned notice history, pending event, event coordinates, random streams and
effects. City maps and unrelated state remain untouched. Missing event resources
retain the original tail's lazy guards; an existing pending event still allows
advice to publish without event-table access. The native pollution no-accepted-cell
uninitialized-coordinate case remains an explicit failure, as recorded in
`event-selection.md`; this change does not invent a fallback.

`SimulationInputs::phase24` explicitly supplies the initial native event
coordinates. The session copies and owns them, exposes a value snapshot, and
requires an explicit notice environment on phase24. A successful step publishes
the complete candidate with calendar and effects. Missing ownership/environment,
an invalid difficulty, unavailable resources or a kernel failure restores the
clock checkpoint, clears all phase effects and latches failure until reload.
The standalone dispatcher requires a runtime environment for24 rather than
silently skipping the phase. No new implicit disaster execution is added.

## Validation

Tests first failed because the new composition API and session owner did not
exist. Focused tests then passed for storm selection, status inputs, callback
order, notice rollback on late failure, rollback of an advice CRT draw, pending
event bypass, explicit coordinate ownership/environment, clock rollback,
failure latching and no presentation effects from failed attempts. A fixture's
difficulty field was corrected to the source decoder's MISC7 before the final
session pass; MISC1017 is a building count, not difficulty.

The numeric kernels retain their independent native-corpus evidence in
`city-advice.md` and `event-selection.md`. Composition tests add transaction and
session lifecycle proof, not another claim of exhaustive native callback
execution. Asset-free Phase24 and SimulationSession tests pass with a stale
generated header retained, demonstrating the provider gate still holds.
A fresh-context adversarial review found no correctness issues.
All62 CTests pass in Debug(77.10s) and Release(26.20s); both configurations
were rebuilt successfully before testing. Whitespace checks also pass.

Phases0 and3..18, long-running demo-city tests and live MFC session migration
remain required before claiming a complete evolving-city milestone.
