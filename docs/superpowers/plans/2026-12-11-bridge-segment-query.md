# Bridge segment classifier for general removal

Driver: dev-test-driven, inline under the approved M1 plan. Doubt:yes.

Goal: reconstruct complete numeric004546C0, required by the size2 bridge-chain
branches of general removal0044A2B1. This does not complete general removal.

- [x] Capture actual004546C0 with pinned PE, four stack/register fills, exact
  instruction/read/write bounds and callee-saved/stack checks. Compare native AX,
  not unspecified upper EAX. Cover every root building byte, both anchor paths,
  ordered four-corner priority, road/water precedence, raw flag/zone bytes and
  safe edge/outside coordinates. No tables or stubbed classifiers.
- [x] Add a red BridgeSegmentQuery unit test against native results and public
  read-domain controls. Query is const and consumes no random. Out-of-map root
  returns0. Unsupported root returns-1. Missing owned neighbor data returns
  unavailable only at an actual unsafe read, as BuildingCatalog::QueryOrigin
  does; do not invent off-map building bytes or add city padding.
- [x] Implement optional signed16 QueryBridgeSegment(city,x,y). Native root
  49..50 or61..6B gate precedes XZON. Upper nibbleF0 scans (x,y),(x+1,y),
  (x+1,y+1),(x,y+1) in order. Each first tests4B..50 parity, then XBIT04;
  water returns13 for49 or14 otherwise. Only the last corner falls back to
  49/4A parity+2 or-1. Other anchor nibbles return building-5D, except
  results>12 return15/16 from bounded(x,y+1) XBIT02, with outside neighbor15.
- [x] Review reference/code independently; run focused, asset-free, Debug and
  Release regression checks. Update M1/evidence, commit owned files.

No original lookup data is embedded. Native byte reads before neighbor bounds
checks are explicit API-domain limits, not permission to substitute empty tiles.
The signed16 coordinate API distinguishes engaged0 outside roots, engaged-1
unsupported roots and unavailable reached unsafe reads. Native fixture columns
have separate padding with per-column access guards, preventing y128 aliasing.
Priority cases include wet roads, earlier water/later roads, and dry49/4A before
the final corner. Edge controls pair early success with unsafe later reads.
After this dependency: reconstruct bridge-chain traversal/animation/terrain
continuations, tunnel route, port clusters and remaining ordinary prefix/suffix,
then compose growth maintenance and complete staggered scan.
