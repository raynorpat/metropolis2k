# Growth building mutation

Parent:M1-38/39 and2026-12-11-growth-transport.md. Driver:dev-test-driven.

Implement complete0042B1FD renewal,0042BF8F abandonment/subdivision and0042B630
F7 conversion through the existing actual00435488 count-aware tile writer. These
are source-specific transitions, not a generic placement validator. Preserve their
unchecked occupancy behavior and exact edge/no-op/RNG rules.

1. Native capture runs all three original functions, nested renewal/tile writer
   and CRT with no substituted mutation. Capture all XBLD/XZON/XBIT, building and
   sector counts, stream state and draw count. Guard code/writes/stack; verify
   independent fills. Include class1..4, sector0..4, all rotations, mixed zones,
   land-value bands, wrapping counts, subdivision order and map edges.
2. Add red extraction test for the82-byte overlapping base/range block at004CF3E6;
   add hash-pinned provider. Existing original corner markers supply rotation.
3. Red C++ native-reference tests, then atomic BuildingMutation helpers. Retain
   one-draw selection before multi-footprint edge checks, class1 residential XVAL
   bands, signed arithmetic, low-nibble preservation, corner overwrite and E0 flags.
   F7 conversion clears the whole zone byte before setting anchors. Abandonment
   retains nested single-cell draw order and final reduced class selection.
4. Reject missing actually-used resources, unverified class/sector, invalid
   residential XVAL access, zero divisors and bad replacement count indices without
   publishing partial city/counts/random work. Edge no-ops still consume native
   draws. Explicitly test late rejection after private subdivision edits.
5. Fresh-context review; focused/native/asset-free/resource and full Debug/Release
   verification; evidence and commit. Then growth selection/expansion/maintenance
   and actual scan scheduling, followed by full-M1 headless/live acceptance.

No collision rejection is added where the original overwrites tiles. The helpers
do not infer population from XBLD, recount all totals, erase unrelated layers or
invent redraw/RNG work not present in these callees. The growth caller's earlier
eligibility and scan accounting remain separate required integration work.

Implemented: all three mutation primitives and verified original rules provider;
1112 native profiles/four fills plus15 asset-free controls. Review corrections
add nonuniform XVAL, varied centers, subdivision-order seeds and configured
provider assertions. See reports/m1/growth-building-mutation.md for verification
and scope. Next: actual expansion0042B8C7 and its candidate-footprint eligibility
helpers, then source-ordered selection/maintenance and scan scheduling.
