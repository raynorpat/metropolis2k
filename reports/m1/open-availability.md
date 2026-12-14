# Full availability refresh at session load

The successful original open handler00427284 performs saved-view setup through
CALL0042735F to0040DBF4, then CALL00427364 through thunk00402487 to0045A5E2.
The next instruction is00427369. The availability call is the full numeric
refresh/setter, including004353DD(4,1), rather than only the earlier metadata
prefix. Its signed milestone/group gate can set mask5 bit4 after MISC30 loading.

`SimulationSession::Load` now performs that full numeric refresh after metadata,
utility initialization and building recount, before publishing the candidate.
The decoder `SimulationState::Load` retains its earlier prefix-only contract;
isolated metadata tests and captured field ownership remain unchanged.

The output overload accepts `AvailabilityRefreshEffects&` before the error
argument. Successful load publishes both session and effects; failure preserves
the previous session, clock/pacing, RNG, terminal state and caller effect value.
The existing overload deliberately discards presentation output while still
executing the complete numeric refresh. A frontend that wants presentation uses
the output overload and, after success, marks toolbar5 before the menu refreshes.
No GUI objects or callbacks are introduced into simulation state.

## Bounded native capture

`tools/probe_win32_open_availability.py` executes the actual CALL00427364 through
return00427369, the full0045A5E2 and numeric004353DD. Its only adapted callees
are the checked toolbar/menu presentation leaves. No CRT or other RNG function
is allowed. Checks cover exact call frame and return address, final stack and
preserved EBP/EBX/ESI/EDI, unchanged SEH/CW027F, permitted instruction/write
ranges, unchanged years and presentation order. Every case repeats identically.

The33 cases cross signed milestone5/6/FFFF/8000/7FFF/0 with saved MISC30 values
0/1/10/8000/FFFF, then no unlocked groups, all years available with policy20000
and special-state3, and actual DEMOCITY saved inputs. Mask values above are
hexadecimal. The saved low16 mask is
sign-extended before the native call, matching the pinned loader. Other old
masks and derived fields are poisoned before refresh.

Each115-byte output contains17 year words34,18 masks72, additional mask2,
group count2, menu count4 and toolbar request1, little endian. The combined
FNV1a is `58008546`, covering119 distinct native instructions. Session tests
compare all33 independent native output fingerprints, including actual demo
loading. This is parity at the availability call boundary, not a capture of the
whole GUI open handler or preceding view effects. Other open/view callbacks and
frontend consumption remain separate live integration work.

The executable and demo hashes remain those in `monthly-callback.md`. Captures
stay ignored under `work/m1/open-availability-native`; no original assets are
committed.

## Regression and failure behavior

The initial regression failed after loading milestone6, an already-unlocked
group and saved mask5=0: the old session left bit4 clear. It now sets the bit and
returns toolbar5 followed by two menu refreshes, matching the original routine.
Existing mask5 values are retained except for the native conditional bit4 OR;
the signed milestone gate and no-group path retain their one-menu outcome.

Tests also verify failed reloads preserve the committed snapshot/time/pacing/RNG
and leave a sentinel effect output unchanged. A late undefined solar initializer
after an earlier wind RNG draw likewise preserves session and output. Asset-free
loads reject without changing effects or manufacturing availability data.

```powershell
python tools/probe_win32_open_availability.py --exe work/win95/simdemo.exe --out work/m1/open-availability-native
ctest --test-dir build -C Debug -R '^SimulationSession$' --output-on-failure
```

All39 CTests pass in Debug and Release; the asset-free session rejection test
passes. A final native rerun reproduces all33 outputs and `58008546`.
Fresh-context review on the same tier checked the pinned refresh/setter and
session ownership tests and found no concrete defect or fixture mismatch.
