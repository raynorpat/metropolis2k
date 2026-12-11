# Remaining M1-07 initialization and semantics

Typed saved-input retention now covers the97 native assignment groups consuming
MISC words1..1043. This is source-input coverage, not97 independent runtime
destinations: remembered speed also uses word1019. It now has a separate typed
controls field, while the session owns the single live pacing clock outside copied
metadata. Raw MISC retains the full1200-word source, including the trailing
words that this native assignment block does not consume. The latest batch adds
controls, feedback, events, support values, sector counters, the five entries
beside RCI demand and the packed viewport. This closes the prior missing-input
owner list; it does not complete M1-07 or the simulation initialization contract.

The binding source remains `state-fields.tsv`; typed ownership is in
`SimulationState.h/.cpp` and the clock. Stored bit patterns and widths are
established independently of consumer units or allowed execution ranges.

| Remaining contract | Evidence / next work |
| --- | --- |
| Unknown saved-field semantics | Native-address names in SavedSupport/SavedFeedback/SavedEvents retain bits without invented physical units. Recover producers/consumers before arithmetic or domain validation. |
| Control execution ranges | Loaded mode, rotation, difficulty, milestone, zoom and event bits are retained; authoritative session validation and UI migration remain later tasks. |
| Census sector meanings | The16 saved sector counters and five entries beside RCI remain distinct from the eight scan totals, three demand entries and256 building counts. Recover eligibility, signed arithmetic and scales in census/growth tasks. |
| Full post-load order | The complete explicit-seed004292BA stage is implemented (`initial-utilities.md`), preserving powerâ†’waterâ†’terrain ordering and loaded counts until the later recount. Graph maxima, availability refresh and explicit recount do not replace the complete initializer. |
| Scratch and optional layers | M1-09 provides shared scratch layout/explicit seed ownership; canonical startup, missing-plane contracts and full phase lifetimes remain open. |
| Ancillary runtime chunks | Raw XMIC/XTHG retention is not interpretation. Their owners and defaults remain M1-08/09 and the consuming simulation tasks. |
| Failure atomicity | Saved-input Load is transactional. Later derived/session initialization must also preserve the existing session on any failure. |

The new batch is verified against116 original misc-assigned bytes (FNV2F3F07AE),
all native assignment groups under demo/boundary/two independent bit patterns,
and C++ narrowing/order/packed-view/transaction/reload cases. The native demo
reference is a load-stage observation, not evolved-city output or a complete
post-load initializer reference. `runtime-state.md` records the packing order.
