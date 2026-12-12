# Scheduled train and ferry growth evidence

The Session phase3 pass now has canonical (0,0), original-provider native
references for ED train and F8 ferry admissions. Each native pass runs the full
00429D26 traversal through its real footer and cdecl return, covering 1,024 tiles.
The native 004292BA utility initializer runs first with the same six planes,
explicit zero scratch, saved geometry-derived building counts, weather, rotation,
water level and CRT seed used by Session.Load. Session's actual post-Load recount
and power/water output match the native growth-entry packet.

Three fixtures visit stations at (32,48) and (32,60). Additional buildings on
unvisited x=1 supply actual saved/recounted quotas. Counts are separate owners:

| Fixture | Saved buildings | Initial frame count | Count after first station |
| --- | ---: | ---: | ---: |
| ED trains | 8 | 1 | 2 |
| F8 ferries, four water neighbors | 36 | 3 | 7 |
| F8 ferries, one first-station water neighbor | 18 | 1 | 2 |

Only the first station invokes the creation child in each native pass. Resetting
the frame counter before each native admission is a negative control: it admits
the second station. The third fixture keeps the first result below the ferry
child's separate cap of four, so stale second-station admission changes actual
entity/map output and is observable in the Session test. The four-neighbor case
also preserves the original helper's one-time cap check and resulting overshoot.

The computed entry/exit packet contains XBLD, XBIT, XZON, XUND, all 256 building
counts, XTHG, XTXT, game/feedback streams, ferry/train frame counts and dirty
rectangle. CRT is separately checked unchanged at 1. Other frame fields, unused
maps and complete load-state scalars are outside this packet's parity claim.
Native before/after map/count immutability, traversal, saved registers, stack,
footer multiplicity and write/code allowlists are checked. Four literal stack
and saved-register fills must produce identical packets and diagnostics.
Only the CRT TLS lookup in initialization is adapted; growth uses the real active
view getter and numeric transport/admission/allocation/search/random code.
No callback, drawing, movement, full-month or multiyear claim follows from these
callback-free phase3 fixtures.

Run `python tools/probe_win32_growth_scheduled_vehicles.py --exe
work/win95/simdemo.exe --out work/m1/growth-scheduled-vehicles`. Raw packets and
JSON receipts remain under work/m1. The tracked expected header contains only
computed packet hashes; original lookup data stays in the supplied executable.

The optional supplied-input argument to the utility probe preserves its default
four-profile corpus. All four existing packets and diagnostics were reproduced
byte-for-byte. Review identified the initially non-observable ferry skip and
mismatched saved initializer count inputs; both were corrected as described above.

The final three-packet capture is 248,814 bytes, SHA-256
`1a061d90428c5ceab0765571e953b9fab3b3478faa676086e11439c7ec1e9e9f`.
Focused SimulationSession passes Debug (4.15s), Release (0.81s), and separate
asset-free Debug (0.15s), after successful targeted builds. This increment changes
reference tooling and tests only; no production simulation algorithm changed.
Task4 remains open for the other scheduled mixed callback/provider witnesses;
Task5 full-month/cross-phase tests and live/multiyear acceptance remain open.
