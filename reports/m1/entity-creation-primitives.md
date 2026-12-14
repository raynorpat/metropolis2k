# Entity creation primitives

`FindFreeEntitySlot` implements complete00442CAD. It inspects byte0 of the
12-byte XTHG records1..39 and returns the first zero kind, or0 when exhausted.
Slot0 is ignored. The operation does not reserve or clear a record. A retained
480-byte owner is explicit; creation callers must validate its presence when
reached. No load-time recount or runtime initialization policy is introduced.

`EntityHeading` implements complete0044389C. Subtraction and absolute-value
negation narrow to signed16 before sign extension and signed32 half-distance
division. Division truncates toward zero. It returns the native low-byte heading,
including zero displacement3. Overflow cases are intentionally unusual:
(-32768,0) yields4, (0,-32768) yields2, and (-32768,-32768) yields0. The helper
has no tile-bounds condition.

## Native evidence

`tools/probe_win32_entity_creation_primitives.py` checks executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`
and executes both actual routines without adapters or substituted results.
42 allocator profiles cover every individual hole, slot0-only/exhausted tables,
multiple simultaneous holes1/22/39, mixed nonzero kinds1/7F/80/FE/FF and zero
non-kind bytes. Full records are checked for mutation.

2646 heading profiles cover21 signed displacements per axis at six translated
origins, including the joint INT16_MIN corner and odd/even boundary values.
Each case repeats under four stack/register fills with varying argument upper
halves, callee-saved register canaries, return/stack checks, instruction guards
and stack-only write bounds. All75 native instructions across both routines
are reached. Native low words agree across fills; upper return residue is
deliberately excluded, matching caller use. Native literal heading sequences
are retained under ignored `work/m1/entity-primitives`; committed expected data
contain only slot results, fixture parameters and FNV32 sequence hashes.

The C++ unit test was compiled red before adding either primitive. It compares
all native slot results and heading hashes, checks unchanged records, and makes
the overflow/zero/boundary cases explicit. The production wrapping conversion
avoids out-of-range signed casts under C++17.

Fresh-context gpt-6.2-astra/high design and code reviews requested explicit
allocator differential coverage, joint overflow tests and mixed occupied kinds.
Those findings were applied and native references regenerated unchanged.

Full Debug and Release builds succeed. All93 CTests pass in Debug(131.08s)
and Release(36.29s), including the new asset-independent primitive test.

## Remaining M1 work

These are dependencies for airport/seaport vehicle creation, not completed
creation callbacks. Plane4448E9, helicopter444C3E and ship444D8A still need their
actual CRT, marker/record, counter and dirty/audio effects composed. Native
vehicle counters are maintained by frame update442CEA; do not infer a load-time
static recount from XTHG. Train/ferry callbacks, other remaining growth branches,
the full staggered scan, live Session/MFC migration and multi-year acceptance
remain open. The39 original tables and scheduled phases are unchanged.

Direct instruction inspection for the next slice confirms counters004D1850/
004D1854/004D1858 and suppression004D1864 are signed16 words, not DWORDs. Helicopter
timer004D1870 is a DWORD. Ship coordinates004CFF5C/004CFF60 are written as words.
The decompiler's overlapping/global labels must not determine runtime widths.
