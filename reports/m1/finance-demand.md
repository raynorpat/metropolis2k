# Finance and RCI demand recovery

Status: bounded arithmetic research only. M1-30 remains open. No finance or full
phase21 implementation is claimed, and phase21 remains explicitly unsupported
by the reconstruction scheduler.

## Native scope and repeatable evidence

`tools/probe_win32_demand.py` runs the pinned original Win95 image with SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes `0045896E..00458D84`, including the existing census finalizer and the
actual `__ftol` routine at `0047AA40`. It begins after the callback at `00458969`
and stops before the first CRT draw at `00458D84`. No instructions or numeric
operations are substituted. Code and write hooks reject escapes from this scope.

```powershell
python tools/probe_win32_demand.py --exe work/win95/simdemo.exe --out work/m1/demand-native
```

The manifest and 82-byte outputs remain under ignored `work/m1/demand-native`.
Each output packs scan totals8u32, sector units3u32, population, accumulator,
decrease, increase, previous-sector total (all u32), account amounts3i32 and
saved demand3i16, in that order, little endian. Forty-five fixtures run twice
at each supplied x87 control word `027F` and `037F`: 90 repeatable cases,
310 distinct original instructions, three real `__ftol` calls per case.
Both profiles yield identical exported bytes for these fixtures. This does not
establish that the profiles are equivalent for every input, nor identify the
original process's live control word. The FDIV compatibility flag `004D3B9C`
is explicitly supplied as zero; the alternate Pentium compatibility path has
not been captured here.

Fixtures cover difficulty indices1..3; rates0..22; each of the eight policy
adjustments separately; combined policies; negative rates; signed previous
sector totals; positive/negative industry modifiers; capacity-count extremes;
unsigned census overflow; supplementary account amounts; and demand wrapping.
Rate0..22 is an experimental table-read interval, not a proved legal UI domain.
Output containment, wrong-image and linked-output rejection checks supplement
native repetition. Independent review found an individual-output link escape;
publication now checks each target's containment and rejects aliased files.
The outside-root, wrong-image and temporary hardlink rejection controls pass;
the hardlink sentinel remains unchanged. Python compilation, diff whitespace
checks and all26 existing CTests in both Debug and Release pass. This increment
changes research tooling/documentation only, so those CTests are regression
checks rather than tests of a translated demand implementation.

## Arithmetic contract

The census prefix is described in `census-history.md`. Preserve its individual
unsigned slot3..6 sum for the floating-point calculation: this is not the sum
of already wrapped paired sector totals. With `J` that unwrapped sum and `S`
the three wrapped sector totals:

1. Compute ratio = signed32(old `004B2D94`) / (J +1.0), then overwrite
   `004B2D94` with current S0. Residential target = J + signed32(S0)/50,
   with integer division toward zero before conversion.
2. Commercial target = unsigned32(population +50000) * coefficient * ratio
   * unsigned32(S2). Coefficient is the binary double at `004C28C8`, approximately
   0.000006666666666666667. Preserve the native operation/store order.
3. Industrial target = (signed16(`004B2DE8`)*0.01 + indexed double at
   `004D13C8`[signed16 difficulty]) * ratio * unsigned32(S2). If below15,
   replace with15 before applying the cap. Difficulty is loaded MISC7 at
   `004B4004`; supported index validation is still required.
4. Residential cap is150 times (signed countD5/3 + signed countD7 + signed
   countDA +10 + signed countF8); also cap at unsigned32(S1*4+500).
   Commercial cap is1500 times ((signed countDD + signed countDE + unsigned16
   markedTransportTiles)/5 +1). Industrial cap is1500 times (signed countE0
   +1 + unsigned16(`004B2FF0`)). Divisions here truncate toward zero.
5. Normalize each capped target by unsigned32(Si+1), then subtract1.0.
   Account amount becomes wrapped Si*10 plus signed32(`004B20C4`)/6 for
   residential, /12 for commercial and industrial. These are account inputs,
   not evidence of a treasury cash movement.
6. Obtain the effective tax index from the corresponding account rate,
   applying the policy adjustments below with native signed32 wrapping.
   Clamp a negative effective index to zero. The original block has no
   upper clamp before its signed16 lookup at `004D11B8 +2*index`.
7. Delta = truncate(normalizedRatio*600.0 + signed tax response).
   Add the low16 bits to saved demand, wrap as signed16, then clamp to
   [-2000,2000]. Clamping a wide sum before narrowing would be incorrect.

| Sector | Increment effective tax index | Decrement effective tax index |
| --- | --- | --- |
| Residential | policy0x2 | policy0x4000 |
| Commercial | policy0x1 | each of0x1000,0x8000,0x40000 |
| Industrial | policy0x80000 | policy0x2000 |

Actual `__ftol` saves the x87 control word, ORs rounding-control bits with
`0x0C00`, executes `FISTP` to a signed64 local, restores the original word,
and returns EDX:EAX. The Ghidra `ROUND` rendering alone is insufficient to
describe this truncation. Invalid floating conversion and masked divide-by-zero
behavior still need explicit fixtures before translation.

Selected native output fingerprints, identical for both supplied profiles:

| Fixture | Output FNV1a | Saved demand R/C/I |
| --- | --- | --- |
| baseline0 | 8AB91717 | -229 / -37 /582 |
| empty1 | 439983EC | -600 / -600 /2000 |
| difficulty2 | 16318BDC | -229 / -37 /484 |
| difficulty3 | DF8C7D48 | -229 / -37 /336 |
| rate22, case26 | E3E369CE | -929 / -737 /-117 |
| demand wrap36 | 205630BE | 2000 /2000 /2000 |
| signed old total38 | F8B58E7D | -229 /2000 /-518 |
| extreme negative counts43 | 104D17D2 | -2000 /766 /2000 |

## Observed runtime floating-point profile

The follow-up original-process capture
`work/m1/runtime-load-fp-1/runtime-load.json` successfully records all nine load
stages plus26 paired dispatcher calls, covering steps9610 through9636 (including
phase21). The original demo city SHA matches the reference in `oracle.md`.
All61 snapshots report control word `027F` and FDIV compatibility flag0.
`tools/verify_win32_load.py` validates162,960 loaded chunk bytes,1,045 MISC
assignments,256 building counts, graph maxima, label records and RNG
initialization. The capture reports no failure, and the temporary application
profile was restored and compared for exact equality after owned-process cleanup.
Manifest SHA-256:
`f2d39608b9561dd6d0862f45afa9a5b329a539147e73ce86e8d76bbaba8d7b3f`.

`tools/capture_win32_load.py` requests a separate read-only
`WOW64_CONTEXT_FLOATING_POINT` buffer for these observations. Windows SDK
10.0.26100.0 `um/winnt.h` defines the flag as `0x10008` and places FloatSave's
ControlWord/StatusWord DWORDs at offsets28/32. The breakpoint-resume buffer
retains `WOW64_CONTEXT_FULL` (`0x10007`), which excludes floating-point state;
the observed buffer is never passed to `Wow64SetThreadContext`.
This establishes the profile at the recorded boundaries, not an observation
at every instruction inside the demand block or support for other FP profiles.

A private replay of the unchanged original arithmetic with phase21's captured
input agrees with the74 bytes of stable outputs after the full dispatcher call,
including all three demand values (1271/2000/2000), account amounts, population,
accumulator, sector totals and previous-sector total. The two32-bit fields for
decrease/increase have different values: arithmetic produces0/220; the full call finishes at
14/0. This is an expected scope distinction, not a full-phase parity result:
the dispatcher subsequently invokes `00459429`, whose native writes consume
and modify those counters. Its demographic work must remain ordered after
the finalizer and demand producer. Do not compare the finalizer's intermediate
counters with the end of phase21 as though they were the same boundary.

The separate derived counter `004B2FF0` is zero at all nine captured load stages,
as it was in `runtime-load-13`. Native reset `00409F06` explicitly clears it;
combined utility initialization `004292BA` recounts marked transport tiles at
`004B50D8` but does not recount `004B2FF0`. Connection placement/removal updates
the latter independently. A typed implementation must preserve this lifetime,
including reload behavior, instead of deriving it from an undifferentiated
marker count.

## Demand input implementation

`OriginalDemandTables` now supplies three independently hash-verified intervals
through the existing current-configuration asset gate. The source executable,
generated arrays and extracted payloads remain uncommitted.

| Input | Native address | Shape / encoding | SHA-256 |
| --- | --- | --- | --- |
| Tax response | 004D11B8 | 23 signed16 LE entries, indices0..22 | 0a42171a4f828064dc8a386a22d3ce86c7810dd06109a42593c7913d6ae7df71 |
| Industry factor | 004D13C8 | 4 binary64 LE entries, indices0..3 | 0a2695139ee159a62c65e790237e672faea6c7fc1b1fb57822762f98670d3f9c |
| Arithmetic coefficients | 004C28C0 | 5 binary64 LE entries | f6eaf4750f2929f783f2dddffb6a3f56e40953cae373525c78ea66d2996c9211 |

These are verified extraction intervals, not proof that native code bounds-checks
its indices or that the surrounding PE bytes are inaccessible. The provider
does not clamp inputs. Native tax adjustment `004131F7` and budget-dialog spin
handler `00414913` use0..20 for ordinary rates; `00464701` clamps the eleven
industrial component rates before averaging them. Policy changes are applied
after the account-rate read, as documented above. New-city `004266A2` stores
the difficulty selection plus1; loading retains the saved low16 bits without
validating that domain. Consumer checks and malformed-saved-input behavior
must remain explicit in the later arithmetic implementation.

`SimulationState::native004B2FF0` now owns the unsigned16 counter. A successful
fresh load resets it to zero; a failed load preserves its old value, and building
recount leaves it unchanged even on a marker-filled map. This follows demo-open
`00426A53` setting engine mode10, then `00426068` calling `00409E20`, which calls
`00409F06` and clears the native counter before file loading. MISC and combined
utility initialization never derive it. Connection editing remains unimplemented;
the address-based name avoids claiming an unproved transport classification.

Three new extraction tests first failed for absent tables, then passed with
exact provenance and reconstructed byte hashes. C++ provider checks verify the
same native fingerprints, including binary64 bytes after decimal-literal
compilation, and the asset-free configuration checks explicit unavailability
despite retained generated output. State tests cover successful/failed reload
and recount behavior. The16 extractor tests pass. No demand arithmetic or phase21
execution is enabled by these input changes.
All26 CTests pass in Debug and Release, the asset-free SimulationState test
passes, and the combined simulation/resource extractor suite passes25 tests.
Independent code and documentation review found no actionable issues.

## Remaining gates

- Preserve the observed `027F`/flag0 runtime profile and explicit distinctions
  from the supplied `037F` experiment. Any claim of exact arithmetic-entry
  observation requires an additional breakpoint at that boundary.
- Validate consumer difficulty/tax indices against the verified intervals;
  finish malformed-input and floating-conversion edge contracts before translation.
- Recover the remaining edit-operation lifetime of `004B2FF0`. Native placement paths
  `00452E46`/`0043CC91` increment it when installing XBLD FA after a boundary
  connection purchase, while demolition paths decrement it. This is evidence
  of a derived counter, not permission to substitute a count of all FA tiles.
  Its load/reset ownership is implemented; placement/removal updates are not.
- Retain the opening callback `0041E9FA`'s conditional CRT draws. Its external
  object predicate and live-speed dependency remain part of full phase21;
  deferred audio presentation does not justify omitting simulation RNG draws.
- Recover random terrain/rubble changes, macro/demographic updates, weather,
  availability/unlocks and required advisory/event effects in the remainder
  of phase21, including their ordering before graph history.
- Attribute growth's demand consumer separately from this saved/displayed
  demand producer. Recover finance phases0/22/24, settlement, debt and decision
  behavior, then capture normal/annual/low-funds periods before declaring M1-30
  complete.
