# Availability metadata and initialization (M1-07)

The original executable identity is pinned by `original-tables.md`. This slice
recovers saved state and the engine portion of0045A5E2; it does not implement
announcements, menu refreshes or the later scheduled year-unlock pass. Those
later numeric/setter effects are now captured and implemented in `unlocks.md`,
with GUI presentation requests explicit. Full numeric session-load integration
is now captured in `open-availability.md`; frontend consumption remains separate.

MISC462..478 narrow into17 signed16 calendar years at004B4030. Zero means
already available. In00458959, native instructions0045912D..0045914A read a
nonzero entry, sign-extend it, compare it with base year plus elapsed year, and
eventually clear one eligible entry before refreshing availability. Negative or
otherwise unusual saved values are retained rather than clamped on load.

MISC915 narrows to the unsigned special-area byte at004B50E4. Values2,3,4 enable
one additional mask bit; other byte values take the ordinary branch. Physical
area classifications remain part of building/catalog recovery.

MISC30 supplies the previously unresolved skipped slot:0042835E sign-extends
its low16 bits and00428364 writes the32-bit result to004D18B4. This is exactly
slot5 of the18-element mask array starting at004D18A0. It is one runtime field,
not an independent option followed by another overwritten mask. The pre-setter
prefix preserves the current slot5 value; the full routine can OR bit4 under
the signed milestone/group gate. Neither restores the original saved value.

The other17 mask slots come from the18-entry unsigned32 table at004D13F0.
The build generator checks its72 bytes against SHA-256
`6fffc1a840c587e3e5222307ff97878bcf8de18f0a3ba589bf3f95640c96bb49`.
Only the address, shape, encoding and identity are committed. Generated table
values and native output records remain ignored caller-supplied data.

`InitializeAvailability` copies all table entries except slot5, resets the16-bit
additional mask to7 and the16-bit group count to0, then applies the native
year-equals-zero cases. Policy bit0x20000 suppresses the year-slot1 bit. Zero
entries12..15 increment the group count; slot16 has no switch action. The final
special-area branch applies to states2..4. Category labels for these masks remain
M1-08 research; the API does not guess their building meanings.

Loading decodes these inputs and initializes derived availability when original
tables are supplied. Without tables only the saved fields, including mask5, are
valid; `initialized` remains false. Other mask values are not approved native
defaults. Explicit initialization without tables fails without changing the
existing availability state. Successful refresh publishes a complete candidate
and clears the error. All raw MISC bytes remain unchanged.

```powershell
python tools/probe_win32_availability.py --exe work/win95/simdemo.exe --out work/m1/availability-native
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
```

The native probe executes0045A5E2 through0045A6CE, stopping before the first UI
push or call. It substitutes no code or calls, checks instruction/write/stack
bounds, poisons previous output masks, and verifies that years and slot5 survive.
It runs530 cases twice each: all years blocked, all available across both policy
states and all256 special-area bytes, and each individual year available among
negative nonzero entries. The76 output bytes per case produce aggregate
FNV-1a5835FAA8; the C++ implementation independently matches that reference.
This is an isolated native engine initializer reference, not a full original UI
or multi-month simulation capture.

The generator test first failed on the missing table; runtime tests first failed
on missing metadata and then on the unimplemented initializer. Boundary tests
cover each year's signed16 limits and discarded high bits, special-byte narrowing,
sign-extended slot5, refresh preservation, unavailable input, failed-load
preservation and reload. The39 loaded availability input bytes in the demo also match the native MISC
snapshot through FNV-1a8D440276. The existing graph table remains independently checked.

All15 CTests pass in Debug and Release. The14 extractor checks pass. A separate
build/configuration matrix verifies supplied assets and unavailable tables with
the stale availability header retained. Later signed-boundary additions pass
focused state tests in both configurations and in the asset-free build. Independent
review reran all530 native cases and found no actionable issue. Native listings
for the initializer and scheduled year consumer were also compared with the PE:
753 instruction byte sequences match. Neither this slice nor these checks complete
M1-07 or establish multi-year city evolution.
