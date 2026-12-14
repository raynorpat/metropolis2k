# Phase21 tile evolution and native tile-write bookkeeping

Status: native research and isolated C++ translation for `00458D84..00458EBA` and
its complete tile-write callee `00435488..004356C7`. Complete00458959 composition
remains open. The block changes XBLD, not the terrain-height/XTER planes; physical
labels for the literal building IDs below are not inferred from their numbers.

## Original evidence

```powershell
python tools/probe_win32_terrain.py --exe work/win95/simdemo.exe --out work/m1/terrain-native
```

The pinned-image probe executes1,040 writer cases and2,386 tile-evolution cases,
each repeated. Together they reach264 distinct original instructions. The writer
has no adapted instructions/callees; the evolution block executes actual CRT
code, adapting only0047F4AB to private CRT TLS.

The writer's complete code is576 bytes,147 instructions, ending in RET at
004356C7. The shared generic512-byte helper decoder is too short for this
function. The new probe enumerates and checks the explicit complete code interval,
including both count paths. The indirect switch tables follow the RET and are
not treated as extra executable code.

Writer execution checks cdecl argument/frame layout, returned ESP and saved
EBP/EBX/ESI/EDI. Evolution execution checks the original block endpoint/parent
frame/stack, reached writer arguments,2..5 CRT draws and0..2 writer calls.
Code entries and writes are guarded. Flags/zones are read-only; the writer may
write only its selected XBLD byte and count arrays. The evolution block may
change XBLD and the two count arrays, with no XBIT/XZON edits. Reads are not
generally allowlisted, and arbitrary parent FP/status independence is not claimed.

## Tile writer00435488

Inputs are signed16 x/y and replacement words. Coordinates outside0..127 return
without any tile/count access, including when the replacement would otherwise
index outside the verified count array. In-range tiles use native `x*128+y` order.

If XZON's low nibble is not7:

* Decrement the signed16 building count for the old unsigned XBLD byte.
* Increment the count indexed by the **full signed16 replacement word**.
* Write that replacement's low byte to XBLD.

The verified count array has256 words behind004B30C8. Normal-zone replacement
indices outside0..255 are unchecked native out-of-array accesses, not additional
approved count entries. The probe rejects that unverified domain before execution.
`ReplaceBuildingTile` rejects transactionally rather than clamp/truncate the
index or invent a native CPU fault. Valid-coordinate cases remain distinct from
the earlier invalid-coordinate no-op.

If the low XZON nibble is7, the routine instead updates the16 raw16 sector counts
behind004B3534. Decrement the old byte's category and increment the full replacement
word's category, using this literal switch:

| Building value | Sector-count index |
| --- | --- |
|DD /DE |1 /2 |
|E0 /E2 |10 /11 |
|E3 /E4 /E5 |6 /7 /8 |
|E7 /E8 |12 /13 |
|EA /EF |5 /3 |
|F1 /F2 |9 /4 |
|F6 /F9 |14 /15 |
|all other full values |0 |

Only after this classification is the replacement narrowed to its stored byte.
Thus a zone7 replacement01DD writes DD but uses default category0, while00DD
uses category1. Signed negative words with low byteDD also use default0. The
zone7 path needs no extra256-entry count access, so these raw word aliases are
defined. Do not narrow the replacement before classifying it or short-circuit
because the old and replacement low bytes are equal: case1025 writes byteDD over
DD while changing the sector-count categories.

Both arrays use low16 wrapping arithmetic, regardless of the building counts'
signed storage type. Native decrement8000 becomes7FFF; increment7FFF becomes8000;
unsigned sector decrement0 becomesFFFF. The routine does not recount the map,
clamp counts to nonnegative values, change XZON/XBIT, apply a multi-tile footprint,
or update utilities. Those are separate callers' responsibilities.

## Evolution block00458D84

1. Consume two CRT draws and use each low7 bits as x/y. Cache the original XBLD
   byte in EBX. All initial coordinates are already0..127.
2. If the cached ID is5, consume one more CRT draw. Low4bits0 writes replacement0
   through the actual writer. Keep the original cached ID5 for later decisions.
3. Test source XBIT bit04. If set, finish. In particular, the preceding ID5 clear
   can occur despite this flag; do not move the flag check before cleanup.
4. Cached IDs6..13 proceed without an eligibility draw. Every other cached ID
   consumes CRT and proceeds only when low4bits0. If not selected, finish.
5. Cached IDs6..11 first write cachedID+1 to the source through the writer. IDs12/13
   have no source increment but still proceed to neighbor selection.
6. Consume CRT low2bits as direction:0 increases x,1 decreases x,2 increases y,
   3 decreases y. Move only when that step stays within0..127; otherwise keep the
   coordinate. There is no wrapping or substitute direction.
7. Read the target's **current** XBLD byte after any source write. If target
   XBIT04 is set, or its current ID is5 or at least12, finish. Otherwise write
   ID+1 for target IDs6..11, or6 for target IDs0..4.

An edge-blocked direction can select the source tile again. With original6,
the source write6→7 can be followed by target7→8. Original10 can become11 then12;
original11 becomes12 and then stops because the refreshed target byte is already12.
Do not suppress a repeated same-tile writer call or read the stale initial target
byte. An ID5 clear also does not change which eligibility branch consumes draws.

The corpus covers each draw count2/3/4/5 and write count0/1/2. Draw-count frequencies
are16/1,366/995/9 respectively. These frequencies describe the explicit fixture
matrix, not a probability model for arbitrary cities.

## Fixtures and output identities

The writer matrix covers every old byte with fixed replacement6, every replacement
byte with fixed old5, both normal and zone7 paths, high-nibble zone aliases,
raw replacement words, count limits, equality, map corners and invalid-coordinate
bypasses. Its selected XBLD byte plus512 building-count bytes and32 sector-count
bytes form a545-byte output. Only that tile byte is writable in each writer case;
other map bytes cannot silently change outside the packed output.

The evolution matrix covers every source byte under eight explicit seeds, every
target byte, all four directions blocked at boundaries, flag04 at source/target,
zone7, high flag/zone bits, ID5 clear/spread combinations and a map corner. Fixture
placement calculates the first two coordinates only to place inputs. An actual
instruction hook at00458DB1 independently checks native ESI/EDI against those
coordinates; all original draw operations still execute.

Evolution outputs include the full16,384-byte XBLD plane,512 building-count bytes,
32 sector-count bytes and final CRTu32:16,932 bytes. JSON records every input hash,
output fingerprint, draw count, selected coordinate and ordered writer arguments.
All outputs remain ignored under `work/m1/terrain-native`.

| Fixture | Native FNV1a | Evidence |
| --- | --- | --- |
|writer1024 |9F2912F0 |zone7 replacement01DD |
|writer1025 |9D408F00 |oldDD/replacement−35; same stored byte, different categories |
|writer1029 |42886FAC |zoneF7/category mapping |
|writer1033..1037 |B940AA28 |invalid-coordinate no-op before replacement lookup |
|evolution2304 |7A71EB92 |three draws; same tile7 then8 at x127 |
|evolution2308 |54B6AE70 |same tile11 then12 |
|evolution2368 |EAF35F3D |five draws; clear5 then spread6 to neighbor |
|evolution2376 |BAA886FD |three draws; clear5 despite source flag04, then stop |
|evolution2384 |09C8A0FA |corner0/0, zoneF7, ordered two writes |
|evolution2385 |68331434 |flag80 does not replace the bit04 gate |

Grouped native fingerprints are recorded for future compact C++ comparisons.
Writer groups (four256-case byte sweeps, then16 raw/boundary cases) are
2EC0903E,81B2332D,ECF27B57,1FA59D57,AE0D1A15. Evolution groups (four512-case source
sweeps,256 target cases,82 edge/flag/zone cases) are
CE4A3756,25C13CC5,16D260C5,7AACFDC5,951583BA,8208C587.

Negative controls reject outside-root output, source alias, changed image while
preserving references and normal-zone replacement indices−1/256/32767. A patched
in-memory RET-to-NOP control reaches an unapproved code address and is rejected.
Python compilation and diff checks pass. Independent static/source review found
no concrete probe defect and confirmed the complete helper boundary, raw-word
classification, cached ID, flag ordering and repeated same-tile writes. The
review did not rerun corpus repetition; the recorded captures supply that evidence.

## C++ translation

`BuildingEdits.cpp::ReplaceBuildingTile` checks coordinates before the ordinary
replacement domain, preserves the full signed replacement word for zone7's
switch, and uses explicit low16 arithmetic for both count arrays. It validates
an unverified ordinary replacement before any decrement, so rejection publishes
no partial count change. It does not optimize away same-byte raw-word writes or
recount the map.

`TerrainEvolution.cpp::UpdateTerrainTiles` stages city, simulation state and CRT.
Every successful exit publishes the candidate, including ID5 cleanup followed
by a source flag04 exit, or cleanup followed by a failed eligibility gate. The
original source ID remains cached for decisions; target lookup uses the current
candidate plane after directional clamping and any earlier write. Both kernels
require no original table provider or derived census-period optional.

`test_tile_evolution.cpp` compares all1,040 writer and2,386 evolution cases through
the11 independent grouped native fingerprints. Fixture coordinates are literal
native observations, not calls into the implementation's RNG to place expected
tiles. Checks cover unchanged XBIT/XZON/XTER/elevation/MISC, no extra writer tile
edits, untouched treasury/population, preserved game/feedback streams and late
ordinary-index rejection. These tests also run fully without original assets.

All37 CTests pass in Debug and Release; the asset-free TileEvolution checks pass.
Independent static translation review found no concrete defect and confirmed
fixture/group packing, signed classification, wrapping, cached IDs, draw order,
same-tile targets and staged publication. The reviewer did not rerun the corpus.

## Remaining integration

Capture/compose complete00458959 with demand, this block, advisories, unlocks
and weather, followed by complete demographics and history in dispatcher order.
Phase21 must not succeed before all of that is verified. When XBLD-changing phases
are enabled, add XBLD to the session's `cityChanged` publication condition so live
rendering observes these mutations. Startup availability's full numeric setter/
presentation integration also remains open. No whole M1 task closes at this gate.
