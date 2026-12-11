# Entity creation primitives

Driver: dev-test-driven. Execute inline under the approved M1 plan.

Goal: recover the shared allocator00442CAD and heading0044389C before composing
airport/seaport creation. This increment does not complete the creation callbacks,
their runtime ownership, the growth scan, or M1 acceptance.

- [x] Add unit test `EntityCreationPrimitives`: every first-free slot1..39,
  exhausted owner, ignored slot0 and ignored non-kind bytes. Verify no mutation.
  Execute the actual allocator under the same four-fill native checks, including
  simultaneous holes1/22/39 and exhausted records with all non-kind bytes zero.
  Require the fixed480-byte retained XTHG owner explicitly.
- [x] Add heading boundary tests and native differential hashes using original
 0044389C. Include zero displacement, both sides of every half-distance boundary,
  signed16 subtraction/absolute overflow, translated coordinates, and all
  quadrant combinations. Native runs four stack/register fills, checks preserved
  registers/stack, restricts instruction and write ranges, and compares returns.
- [x] Run the test red; implement `FindFreeEntitySlot` and `EntityHeading` in
  `sim/EntityCreation.h/.cpp`, retaining signed16 narrowing before signed32
  division truncated toward zero. Add core/test CMake entries. No lookup tables.
- [x] Run focused Debug/Release tests, full regressions, fresh adversarial review,
  record native provenance and remaining creation/runtime work, commit owned files.

Doubt: yes. References: `work/decomp_win32/simdemo.exe/00442cad.c` and
`0044389c.c`, checked against executable instructions and independent execution.
Native return upper bits are compiler residue; callers consume the low word.
No reservation, marker mutation, counter initialization or entity movement policy
is introduced by this increment.
