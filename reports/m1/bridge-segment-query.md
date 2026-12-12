# Bridge segment classification

QueryBridgeSegment reconstructs native004546C0, a required classifier in the
size2 bridge-chain route of general removal0044A2B1. It is read-only and adds no
lookup table, random draw or scheduled phase. This does not complete removal.

## Native contract

Arguments are signed16 coordinates; callers must not silently narrow wider
unvalidated values. An outside root returns engaged0. For an owned root, XBLD
outside49..50 and61..6B returns engaged-1 before reading zone or flags. For
eligible roots, any XZON upper nibble other thanF0 returns building-5D, except
values above12 return16 when the bounded tile(x,y+1) has XBIT02, or15 otherwise.
Thus49 and50 return signed-20 and-13;69 returns12 without reading below.

With upper nibbleF0 the helper reads corners in order(x,y),(x+1,y),(x+1,y+1),
(x,y+1). Each corner tests XBLD4B..50 first and returns its low bit, even if wet.
Otherwise XBIT04 returns13 for building49 or14 for any other byte, including
unsupported-at-root values0 andFF. A match ends the scan. Only the last dry
corner falls back to49/4A low bit+2; other last bytes return-1. Earlier dry49/4A
do not trigger that fallback. Earlier water wins over later road matches.

Native code reads each neighbor building before its water bounds check. The
typed API returns unavailable when a reached read leaves owned city storage,
following BuildingCatalog::QueryOrigin. It does not fabricate off-map data.
Earlier successful corners remain available at edges. Outside roots still
return0, and non-F0 below-neighbor bounds still produce15. A general-removal
caller must handle unavailable explicitly; it cannot treat it as a segment.

## Evidence and tests

tools/probe_win32_bridge_segment.py verifies original executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`
and executes actual004546C0 without replacing any instruction or helper. It
captures signed AX only; upper EAX is not part of the native short contract.
All3520 profiles repeat identically across four stack/EAX/callee-saved register
fills, including upper argument junk. Callee-saved registers and final stack are
checked. ECX/EDX/flags keep emulator defaults; native assigns them before use.
Native instructions are bounded to the helper; writes are stack-only. Each
fixture column has padding and reads are bounded per column, so y128 cannot
silently alias the next column. Output includes ordered plane reads.

The capture covers173 distinct instructions. Profiles0..2047 vary every root
building with eight anchor/flag/neighbor configurations;2048..2303 vary all last
corner flag bytes;2304..2559 vary all zone bytes;2560..3327 vary every byte at
each later corner;3328..3391 cover origin, asymmetric far edges and outside
roots. The final128 profiles exercise competing road/water/fallback priorities.
Native packets/read traces remain ignored under work/m1/bridge-segment; tracked
reference values are computed scalar outputs, with no original lookup data.

The C++ test failed compilation before BridgeSegment.h existed. It compares all
3520 results, pins that corpus length at compile time and verifies unchanged
source maps. Fourteen public controls cover early edge success versus reached
unsafe reads, separate XBLD/XBIT y128 alias rejection and signed extreme/outside
coordinates. Fresh-context gpt-6.2-astra/high design/code review found two
actionable test gaps: corpus length
and the separate flag alias case; both are covered. Independent reference review
matched all3520 scalar results and replayed85 profiles at all four fills,
reproducing ordered reads. It also forced both unsafe axes and observed the
probe guards reject them. All173 native instructions are observed; this is
instruction coverage rather than exhaustive state/branch-combination coverage.

Full Debug/Release builds pass. All99 CTests pass in both configurations
(185.53s Debug,43.50s Release). The final asset-free BridgeSegmentQuery run passes
all3520 native outputs and14 public controls in4.98s including CTest overhead.

## Remaining work

Bridge-chain traversal, animation and recursive terrain continuations, tunnel
removal, port clusters and the remaining ordinary wrapper branches must be
composed before general removal can serve growth maintenance. Full staggered
scan, frame runtime/movement, live Session/MFC migration and multi-year M1
acceptance remain open.
