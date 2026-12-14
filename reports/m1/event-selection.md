# Phase24 random-event selection

`UpdateEventSelection` implements the004623EE tail starting at004626DD, after
status refresh. It selects pending events and event locations, including exact
CRT and feedback draws. It does not execute disaster physics. Phase24 remains
gated until its enclosing callbacks/status refresh and session composition are
implemented.

The source executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
The tail's common epilogue is004629FD; switch handlers after that epilogue extend
through00462AE8. The native probe includes those handlers but stops before the
epilogue restores the caller's registers.

## Recovered behavior and owners

Event suppression and an already pending event return before table lookup or
random draws. Difficulty is the signed interpretation of the saved low word.
The selected signed divisor governs both the initial elapsed-month gate and
the first CRT remainder. Elapsed months are signed32 `steps/25`, truncated
toward zero. No comparison is converted to floating point.

The table contains four signed16 entries at004D1798, indices0..3. New-city
setup004266A2 stores UI selection plus one and handles difficulties1,2,3.
Index0 is present and zero: a raw difficulty0 that reaches its division really
faults in the native code. The core neither renumbers nor clamps it. Missing
tables and indices outside0..3 fail only when lookup is reached.

`OriginalEventDivisors()` uses successful-generation gating. The verified
eight-byte payload has SHA256
`82c720521d3e5e7968ccf6c84f680c4ab76d71b76ff580c8095d46ef0bde92db`.
This adds one manifest payload, giving29 with DATA_USA and27 without it. Generated
values remain ignored; a stale header does not enable the asset-free provider.

Weather overrides precede generic event selection. Other outcomes preserve the
native weather, population, signed abandonment, support, building-count and
accounting gates. Codes0,5,11,12,17 take the original no-event path after their
draws. No extra gate on active-event state is invented: that field is not read
by this tail.

Location is a separate pair of signed32 runtime fields at004B3658/5C, rather
than the saved viewport centre. Uniform and centred choices draw Y before X.
The native coordinate setter sign-extends the resulting words; centred word
overflow is preserved. Events that do not set coordinates retain the complete
previous pair, even if those values lie outside the map.

The pollution event scans XPLT in `x*64+y` order. It considers scores at least150
and strictly above the highest accepted score. A rejected random candidate does
not raise that peak; equal scores after acceptance do not consume more draws.
Acceptance consumes feedback chance, X offset, then Y offset. Only the final
accepted location is range-checked. Before scanning, native code writes X=-1;
if the final location is outside0..127, that sentinel and the previous Y survive,
with no new pending event. There is no fallback to an earlier valid candidate.

Pending word, location, all random streams and effect counts publish together.
The effect's `queued` value records only a newly written pending event. City maps
and other state remain unchanged. A failure preserves every caller-owned value.

## Native undefined and faulting paths

If the pollution scan accepts no cell,00462896 reads a local coordinate that
the function never initialized. The probe's read-before-write guard detects that
specific read across all stack fills. It is not a CPU unmapped-memory fault and
does not supply a canonical result for arbitrary residual stack bytes.

The core reports this as a calculation failure and rolls back its candidate.
It does not invent coordinates, silently treat it as a defined no-event outcome,
or publish the native partial X=-1 write. The same transactional failure policy
applies to a reached zero divisor. The native divide fault follows a CRT draw;
the reconstruction discards that candidate draw with its other failed work.
This is reconstruction error handling, not a claim about native recovery.

This leaves original uninitialized-stack behavior explicitly unresolved. M1's
long-run acceptance is still unproven and must exercise the integrated demo
inputs rather than assume this path is unreachable.

## Comparison and verification

`tools/probe_win32_event_selection.py` executes the original tail, CRT, feedback
generator and coordinate setter. Only the CRT TLS accessor is adapted. It checks
helper targets, instruction bounds, exact pending-word/runtime-DWORD writes,
scratch initialization and the exit stack boundary. Canaries vary adjacent
weather/pending bytes and active-event state across the four fills.

All122 input profiles match the C++ outcomes:114 defined output fingerprints,
three reached divide-fault profiles and five uninitialized-coordinate profiles.
There are488 serialized cases with exact repeats,456 defined output packets,
283 reached instructions and combined FNV32 `5D3B7651`. The defined packets
compare pending events, both coordinates, both used random states, draw counts
and newly queued-event effects. Every reached event code is represented.
Four profiles use the original table entries; another independently distinguishes
synthetic difficulty index3. Original divisor values are excluded from the
tracked synthetic fixture header.

Two in-memory negative controls preserve the executable on disk:

- Replacing the signed abandonment branch with an unsigned branch changes
  profile54 output `8CED4E41` to `CA1C036D`, queuing event3 instead of none.
- Raising the pollution threshold150 to151 changes the score150 profile from
  defined output `CBEDCE48` to detected uninitialized coordinates.

The RED builds failed on the missing kernel and generated data. The provisional
table-bound test also failed before the fourth entry was supplied. Focused tests
cover missing tables/maps, raw bypass flags, retained pending state, active-event
independence, fault rollback and asset availability. Independent read-only review
found no remaining implementation defect after the final fixture regeneration.

All61 CTests pass in Debug and Release. The event-selection test passes without
original assets, including with a retained stale header. All48 extractor/resource
tests, Python compilation and whitespace checks pass.

```powershell
python tools/probe_win32_event_selection.py --exe work/win95/simdemo.exe --out work/m1/event-selection-native
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
ctest --test-dir build -C Debug -R '^EventSelection$' --output-on-failure
```

Status refresh, control/panel callbacks, complete phase24 transaction composition
and session-owned event runtime remain next. Finance, growth, multi-year tests
and live session migration remain outside this increment.
