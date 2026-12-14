# Ordinary removal prefix

ApplyOrdinaryRemovalPrefix implements0044B256..exclusive0044B2FE, after ordinary
removal animation returns and before its footprint loop. The enclosing wrapper,
terrain continuations and removal dispatcher remain open. This is a necessary
composition step, not completed growth or M1 acceptance.

## Recovered behavior

Cached F3,D0,DB,FF re-enable availability features0,1,2,3 through actual004353DD.
SetAvailabilityFeature preserves mask5 and ordered Mark5/Menu frontend requests,
including Menu when the bit was already enabled. The milestone/group gate only
applies to feature4. Actual frontend effects must be consumed before subsequent
wrapper work; real frontend callback execution is outside this numeric prefix.

Cached D7 reads current XTXT at cached resolved origin, not the original click
or current XBLD. Text51..200 selects XMIC[(text-51)*8], including reserved51..60.
Only record kind D7 reaches byte4. Its low five bits select a16-bit SHL of FFFF;
that word is added to sectorMask with wrapping. This subtracts2^shift for counts
below16 rather than clearing a bit. Counts16..31 yield0 but still execute a real
word write. Counts32..255 repeat through x86's five-bit count. sectorAdjusted
means that write was reached, including a zero delta.

Other types do not read or validate coordinates/XTXT/XMIC. D7 requires owned
coordinates and XTXT, but XMIC only when the text gate reaches it. Failure
preserves numeric state and previous effects; successful no-op clears effects.
The city is const. Only availability mask5 or feedback.sectorMask can change.
No RNG, extracted table, footprint, terrain or redraw work is added here.

## Native evidence

`tools/probe_win32_ordinary_removal_prefix.py` pins executable SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
It executes the actual mid-function block and actual004353DD, stopping before
0044B2FE. Frontend request handlers are the only adapters. Code, complete data
read domain, writes, unchanged ESP/EBP and exact reached metadata read order
are guarded. Scratch registers intentionally change; this is not a standalone
function ABI claim. Actual setter entry and sector writes determine effects
independently of final state. Packets repeat literally across fills00,5A,A5,FF
and poisoned entry registers.

2,336 profiles execute82 native instructions. Their67,744 bytes have SHA256
1eac8a99661599656313a9333e29477812a79347421f10f3d7c4b189c4257352.
Each29-byte packet contains final mask5/sectorMask, observed setter presence,
event count, four kind/mask event slots and observed sector write. Cases sweep
all256 cached types, all256 text bytes, every byte shift for records51,60,61,200,
four kind/count combinations at each text and four setters/eight mask patterns.
There are662 zero-delta sector writes,662 nonzero-delta writes and36 availability
writes. Initial values/decoys are synthetic inputs; no extracted lookup data is
tracked. Tests retain146 computed16-packet digests.

Independent gpt-6.2-astra/high design, code and reference reviews checked pinned
instructions, all packets against a separately transcribed arithmetic model,
metadata reads/writes, UI event sequences and both headers. Reference review
replayed26 representative cases at four fills(104 fresh executions). It found
fixture-derived setter presence and an incomplete read guard; both were fixed.
The final full capture has identical packet/header bytes under the stronger
guard. Review then ran72 native replays and confirmed an adjacent-row-pointer
negative control is rejected. Code-review gaps for second-origin and prior-event
preservation were closed and re-reviewed with no remaining findings.

The integration test failed first because the API was absent, then passed all
native group digests and optional-owner controls. Asymmetric X/Y, transposed
metadata and adjacent record/field decoys catch indexing mistakes. A second
origin(93,7), conflicting first-origin record and shift35 from mask2 produce
65530 independently. A following missing-XMIC failure preserves a queued Menu
event's count/kind/mask and prior sector effect. Current XBLD is FE while cached
input varies; unrelated state and city owner identity survive. Animation, real
frontend execution, footprint/terrain/redraw composition and multi-year/live M1
acceptance remain required.

## Verification

Both full Debug and Release builds completed successfully. All104 CTests pass
in Debug(447.40s) and Release(102.65s). The new complete prefix suite also passes
in the asset-free Debug build(0.78s). Python syntax checking passes. Full native
four-fill recapture under the final strict read guard preserves the packet SHA
and all146 checked-in expected digests. This adds no table or scheduled phase.
