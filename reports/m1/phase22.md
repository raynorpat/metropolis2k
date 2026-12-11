# Complete numeric phase22

`UpdatePhase22` composes milestone progression0040EE54..0040EEF9 followed by
scenario/countdown/bankruptcy0040EEF9..0040F059 in original order. Reward-site
reservation changes to city/counts feed the scenario predicates in that same
call. A resolved special-offer answer and explicit notice environment are inputs;
scenario goals and raw ending runtime are owned by the caller. Returned milestone
requests precede all returned terminal invocations.

Milestone progression stages all fallible work. Failure leaves city/state/RNG,
scenario/runtime and effects unchanged. Its successful commit is followed by a
noexcept tail with no allocations or table requirements. This composition does
not add another copy of the city. The session now supplies decision suspension, one-time effects/terminal
publication and phase22 routing, as recorded in [session.md](session.md). This
resolved-answer numeric component remains separate from that pacing/ownership layer.

## Joint original execution

`tools/probe_win32_phase22.py` executes actual0040EE54..0040F059 continuously to
the common break0040F0B0. It reaches the actual notice, availability, special-area,
ending callback, sound-disabled wrapper and CString code. Explicit adapters cover
special-offer input and frontend requests as documented in [milestones.md](milestones.md)
and [terminal.md](terminal.md). No model values change between native calls.
The caller instruction allowlist excludes the next switch case0040F05B even
though the emulator stops at the later common break.

There are64 joint profiles, four memory fills and exact repeats:256 repeated
cases,745 distinct instructions, combined output FNV1a `7B07ACF5`. Original PE
SHA-256 is `4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
The17377-byte result combines the milestone17196-byte packet and tail181-byte
packet without replacing state at their boundary. C++ compares each subpacket
fingerprint after one composition call and independently verifies the360-byte
milestone and112-byte extra tail entry-owner packets before executing it.

Profiles span all milestone indices, zero sentinel, declined reward, accepted
zero answer, primary64-cell and overlapping54-write fallback reservations,
and failed placement. Scenario building6 begins at count-1 with a minimum-1;
reached reservations lower that count before the predicate reads it. A stale
pre-reservation state would therefore incorrectly succeed. Each milestone has
inactive, active count1, bankrupt active count2 and bankrupt active count1
variants. Captures include failure0 then bankruptcy2, success1 then bankruptcy2,
and a still-nonzero countdown followed by bankruptcy2. Active values include2
and80000000. Callback event snapshots and post-callback flags remain ordered.

Tests require configured threshold assets rather than silently skipping success
comparisons when a provider fails. Asset-free mode checks rejection without
publishing terminal effects. A late reward-input rejection preserves native
owner fingerprints, nondefault scenario goals, treasury, absent XUND, all RNG
streams and sentinel effects. Lower-level components retain their broader
independent edge-case corpora. Reference artifacts stay ignored under
`work/m1/phase22-native`.

```powershell
python tools/probe_win32_phase22.py --exe work/win95/simdemo.exe --out work/m1/phase22-native
ctest --test-dir build -C Debug -R '^(Phase22|Milestones|SpecialArea|Terminal|Phase22Tail)$' --output-on-failure
```

All45 CTests pass in Debug and Release. Asset-free Phase22 rejection and the
four component suites pass. Shared-harness changes reproduce unchanged672
special-area cases (`62526605`) and928 milestone cases (`93C4ECC5`). A negative
control changed the in-memory jump at0040F059 to enter0040F05B; the allowlist
rejected it before executing case23. The original PE file was not changed.
Fresh-context review on the same model tier found three verification gaps:
caller bounds, configured-provider skipping and incomplete rollback assertions.
All were corrected and the reviewer found no remaining issue on reconciliation.
