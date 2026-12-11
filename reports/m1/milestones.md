# Milestone progression numerical boundary

`UpdateMilestoneProgression` implements actual dispatcher0040EE54..0040EEF9,
including reached notice, availability-setter, special-area reservation and full
refresh work. It takes an explicitly resolved special-area answer and stages
city, state, Game RNG and ordered output together. This is not complete phase22:
scenario/bankruptcy handling and session decision suspension/continuation remain
outside this boundary. It neither chooses an answer nor repeats the offer UI.

## Threshold ownership and domain

Signed16 MISC8/native004B3C10 selects a native unsigned32 threshold from004CE8D4.
The recovered natural progression range is0..10: ten nonzero entries followed
by a zero stop entry. Starting from0, the original increments one entry at a
time and cannot advance past that zero. Loaded raw negative/out-of-range values
are still retained by metadata loading; this consumer rejects them before any
table access instead of clamping or reading unrelated image bytes.

The new `OriginalMilestoneThresholds` provider has11 unsigned32 elements,44 bytes
at VA004CE8D4/RVA000CE8D4, SHA-256
`065da9b561af6461f8104bd6a8b18e9b56c073ac72c48884904bf2548d5801e8`.
The generator verifies that payload and the pinned executable before publishing
the ignored header/manifest. The provider is unavailable without this build's
successful generation, including when an old header remains. No threshold values
are committed. A new extraction test failed before generation was implemented,
then passed against the independent payload hash.

The guard requires a nonzero threshold **strictly below unsigned population**.
Equality does not advance. On a closed guard, state/RNG remain unchanged and
stale caller effects are cleared on successful completion. Missing tables or
unsupported indices reject without publishing anything.

## Original order

On a reached milestone, the numerical operation:

1. Requests cursor/app presentation mode24, observing the old milestone/mask.
2. Increments the milestone once and inserts notice3 with the old index byte.
3. Requests the newspaper menu update.
4. For new index1..3, executes setter(newIndex−1,1); for4, resolves0040F806
   using the supplied answer; for5, executes setter(3,1). Other indices skip
   these three cases.
5. Executes the complete availability refresh, including its conditional bit4
   setter, then requests another newspaper menu update and presentation mode0.

Every event stores its original request kind/arguments plus visible mask5 and
milestone index. Generic setter events preserve their pre/post-write mask
snapshots. The special-area operation preserves alert/centering order and exact
Game consumption as documented in `special-area.md`. The initial decision
request is already resolved and is not returned as a second outgoing question.
Notice resource/suppression flags bypass only the native insertion behavior;
they do not suppress index changes, reservation, refresh or surrounding requests.

The cursor/app-presentation and newspaper/menu/toolbar roots are explicit frontend
requests. The capture does not execute those transitive GUI callbacks or claim
full GUI parity. A future live consumer must handle them; no GUI object becomes
another engine state owner. The complete phase22 tail is still required before
the scheduler can return success for22.

## Whole-boundary native evidence

`tools/probe_win32_milestones.py` executes the actual branch and reached numeric
callees, with no state edits between calls. Its232 profiles run at four stack
fills, each repeated identically:928 repeated cases,577 distinct native
instructions, combined output FNV1a `93C4ECC5`. Cases cover below/equal/above
every table entry, unsigned maximum population, old masks, policy/group gates,
resource and announcement suppression, and all168 special-area fixtures including
decline/raw answer0, demo maps, remembered elevation and overlapping sites.

The17196-byte packet contains XZON/counts/sector counts/special/Game16933,
milestone2, notices72, masks72, additional mask2, group count2, event count1,
ten11-byte event slots(kind/first/second/mask5/milestone), and optional old-index
word2 (FFFF means no advance). C++ compares every independent whole-boundary
output fingerprint. The additional360-byte entry-owner packet covers notices,
priorities, masks, years, derived-field poison, population/index/policy and
resource/suppression flags; its per-case FNV is also checked before C++ execution.
Its SHA-256 joins the map/RNG fixture identity in the capture report.

Native guards check entry frames/return addresses at notice, reservation and
refresh roots, overall return stack/preserved registers, restored SEH, allowed
code/write ranges, inactive notices and read-only map planes. Frontend requests
check their original object/arguments/return sites and bracket order.

An absent-XUND failure in a reached new-index4 branch occurs after index/notice
changes and prefix requests; the outer transaction discards all of them. Missing
notice resources and malformed indices likewise preserve the caller's city,
state, streams and preexisting effects. Asset-free builds require explicit
table-unavailable rejection; standalone reservation and setter comparisons retain
their wider asset-free coverage.

Original executable/demo identities are those in `monthly-callback.md`. Reference
artifacts remain ignored under `work/m1/milestones-native`.

```powershell
python tools/probe_win32_milestones.py --exe work/win95/simdemo.exe --out work/m1/milestones-native
ctest --test-dir build -C Debug -R '^(SpecialArea|Milestones)$' --output-on-failure
```

All42 CTests pass in Debug and Release; all41 extractor/resource Python checks
pass. Asset-free SpecialArea comparisons and Milestones rejection checks pass.
The shared-harness refactor reproduces the unchanged672 special-area packets
and `62526605`. Fresh-context review on the same tier found no actionable issue
in the composition, provider, fixtures or bounded native capture.

The verified component now also exposes a private-candidate continuation at
actual0040F806 entry. `milestone-continuation.md` records172 native checkpoint
comparisons, one-time resolution and retained transactional wrapper behavior.
This prepares session decision integration; it does not enable a phase22 tick.
