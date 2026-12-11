# Reentrant heartbeat00407ADC

`HeartbeatInvocation` composes complete numeric00407ADC and the actual recovered
demo generator. It yields at external notice preparation/display/release,
application reset, status refresh, palette application and audio-transition calls.
These are requests to execute actual callbacks, not supplied success outcomes.
The adapter groups adjacent CString construction/load and GetPalette/apply calls
in source order; the wrapper has no model writes between each grouped pair.

Each invocation owns only control-flow position and the native cached app-mode
word. Fresh runtime/city/state/RNG/event-location owners are supplied at every
Advance. Numeric segments publish before each callback. Reached numeric failure
retains owners, invocation position and previous effects and is retryable without
requesting an already-completed callback again. External callback effects cannot
be undone by that segment rollback; an outer simulation transaction owns any
larger publication policy.

## Source lifetimes and reentrancy

Countdown subtraction and comparisons use raw unsigned32 semantics. Mode/speed
and trial parity retain native16-bit bits. Ticks wrap at32 bits; the eight-beat
reset and speed divisibility gates preserve native signed-remainder zero tests.
The pending flag coalesces, retaining raw values until a source assignment.
Mode2 increments the trial parity word and clears pending on an odd prior value,
except at speed5. The expired-countdown route bypasses all pacing work.

Entry mode is cached, then reloaded after generator/status, each palette apply
and audio transition at the actual source reload sites. Palette-enabled is checked
once before both branches. Dirty flags are tested exactly1 and cleared after
their callbacks, so disabling palette in the first callback does not prevent
the second branch. Palette/audio callback changes to other current owners remain
visible to the following source code.

The audio boundary is0041EADC/0046F704, which can choose another queued sound via
0046FCEB/sndPlaySoundA. It must not be reduced to a stop-only command. The actual
audio-object transition remains adapter-owned.

At countdown1500, the modal latch stops decrement and repeated warning display;
it does not gate the demo generator. A delivered nested timer can therefore
generate another event while the outer notice remains pending. The outer return
then clears the latch/newspaper-extra setting, releases its notice and invokes
the generator with current streams. Actual Windows modal-delivery policy remains
unproven; tests inject the nested invocation explicitly.

Invocations are noncopyable and nonmovable. The caller supplies a nonzero lifetime
token unique among live invocations. Each token requires a distinct adapter-owned
RAII notice context through Prepare/Show/Reset/Release, including cleanup if
abandoned. ResumeAfterCallback and the following Advance form one uninterrupted
numeric continuation at callback return; no owner mutations or message dispatch
may intervene. This is the mode-reload/flag-clear linearization contract.

## Native reference

`tools/probe_win32_heartbeat.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes the original wrapper, demo generator, CRT, feedback and coordinate
helpers. External UI/resource/reset/palette/audio bodies are explicit adapters
with specified mutations. The probe does not establish those bodies' behavior.
Instruction and write guards constrain execution. Exception linkage runs against
isolated FS storage and is checked after return.

All560 profiles repeat across four stack fills plus a second execution per fill.
The2240 serialized traces execute266 distinct native instructions; combined
FNV1a is `BBD7C5E1`. Each trace hashes callback kind/value/owner/lifetime token and
the complete retained runtime, changed saved settings/pending, current RNG and
event coordinates, and cumulative CRT/feedback draws, at each callback and return.
C++ independently drives its invocation and compares that complete trace.

Coverage includes unsigned countdown edges, tick wrap, invalid signed speeds,
raw flags, exact-one palette gates, mode2 parity, callbacks changing globals,
mode reload controls after each relevant call, and nested warning/expiration.
Nested native execution saves/restores outer CPU registers, uses an independent
stack and string context, shares current globals, and verifies restored SEH
linkage. Separate retry tests reject missing XPLT after notice release without
replaying callbacks or incrementing ticks twice.

```powershell
python tools/probe_win32_heartbeat.py --exe work/win95/simdemo.exe --out work/m1/heartbeat
```

The generated `heartbeat_expected.h` matches the tracked synthetic fixture.

## Remaining integration

The live adapter still must execute resource/UI/reset/palette/audio requests and
actual WM_TIMER dispatch, associate working owners and per-invocation resource
contexts, and reconcile pacing with the sole live SimulationClock. This core does
not run message dispatch or claim live MFC timer parity. AnnualMicro/phase0 and
the remaining M1 work remain open.

Verification: successful Debug/Release full builds followed by all76 CTests passing
(209.05s Debug,56.18s Release). The final mechanical AudioTransition naming change
also passes focused Debug/Release and asset-free rebuild/tests. Native fixture
regeneration matches exactly; Python compilation, whitespace checks and fresh-
context design/implementation/provenance review pass.
