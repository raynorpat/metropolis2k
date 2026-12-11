# Decision-driven special-area reservation

The phase22 milestone path calls0040F806 when the incremented milestone index
becomes4. `tools/probe_win32_special_area.py` executes the complete function
through RET0040FCD0, with actual0046F4DD Game-LCG arithmetic. The only adapters
supply the initial message-box answer, record later alerts and record the
camera-centering request. No search, tile eligibility, reservation or count
operation is substituted.

`ResolveSpecialAreaOffer` implements the numeric operation transactionally.
The initial dialog answer is explicit: raw7 declines; every other32-bit value
takes the original acceptance path. Output contains only subsequent ordered
message/camera effects, so a later decision continuation must not repeat the
initial question. This kernel does not complete phase22, select an answer,
refresh availability, or introduce a second RNG or GUI owner.

## Original behavior

Declining sets special-area state1 and consumes no random draw. It does not
read the maps; C++ supports this even when XUND is absent. Acceptance currently
requires retained XUND, rejecting unsupported absence without mutation. This
is an explicit supported-input guard, not a claim that native absence fails.

Acceptance makes at most24 primary attempts. Each draws x and y with Game(119),
selects the origin's ALTM low5 bits and examines its8×8 area. A tile qualifies
when XBLD<13, XTER==0 and XBIT bit04 is clear. The search stops when the total
eligible count reaches40, irrespective of how many share the origin elevation.
If the matching-elevation count reaches40, special state becomes3 when it
equals the total, otherwise2. It requests messageF2 orF1 respectively, then
reserves eligible tiles whose zone low nibble is0 and whose **origin** XUND is0.
Reservation does not repeat the elevation comparison. Camera request is the
origin plus(4,4). A state3 result can therefore reserve zero tiles if existing
zones or underground data block the writes.

If the last primary total is below40, the fallback makes up to40 attempts,
using two Game(124) draws each. A3×3 site qualifies only if all9 tiles meet the
same basic eligibility test, match the **remembered last-primary elevation**,
have zone low nibble other than7, and have zero XUND at the candidate origin.
It collects six sites before changing any zone. There is no deduplication or
eligibility recheck while applying them, so overlapping reservations repeat
count decrements and sector increments. Success sets special state5, centers
on the last site's origin and then requests messageF4. Otherwise message19B
precedes final state1. If the primary total reached40 but matching elevation
did not, fallback search is skipped and this failure alert still occurs.

Every reservation decrements the signed16 building count indexed by the
unchanged XBLD byte with explicit low16 wrap, writes `(XZON & F7) | 7`, and
increments raw16 sector count0 with wrap. XBLD, ALTM, XTER, XBIT and XUND are
unchanged. There is no whole-city recount, footprint normalization, zone
deduplication or XMIC mutation. The camera helper's view changes are returned
as presentation effects rather than introducing a live viewport into this
numeric operation. CRT and feedback streams are untouched.

## Native and reconstruction evidence

The pinned executable/demo hashes are those in `monthly-callback.md`.
The corpus has168 input profiles, four stack fills each, and each case repeats
identically:672 repeated cases,356 distinct native instructions, combined
FNV1a `62526605`. Output is independent of initial stack fill. Inputs cover
uniform/mixed elevations, sparse terrain, blocked building/flag/zone/underground
data, high packed bits, multiple building IDs, raw answer0 and7, eight demo-map
seeds, remembered fallback elevation, mixed fallback XUND and overlapping sites.
Observed special states are1/2/3/5, with0..128 Game draws and0..64 zone writes.

The16944-byte packet packs XZON16384, building counts512, sector counts32,
special-state byte, Game state4, effect count1 and two5-byte effect slots
(kind byte, message-ID-or-x word, y word), little endian. C++ compares each
independent native fingerprint and verifies the other planes/treasury/unused
RNG streams remain unchanged. It runs160 comparisons without original assets;
only the eight actual demo-map inputs need the supplied city.

The harness enforces the complete code interval and Game helper, original
thunks, bounded execution, exact return stack/preserved registers, permitted
write ranges, read-only planes and message/camera arguments/order. Stack fill
and RNG inputs are explicit. Original assets and output packets stay ignored
under `work/m1/special-area-native`.

Review identified fallback coverage gaps in the initial corpus; added profiles
distinguish all three rules. Case148 fails at128 draws with differing remembered
elevation while its flat counterpart28 succeeds at116. Mixed-XUND case163
reaches six sites in126 draws. In case152, seed16 collects sites(67,109),
(114,36),(67,67),(66,67),(43,43),(109,103). Two overlap by six tiles:48 distinct
zones change, but54 reservations decrement count6 from−1 to−55 and increment
sector0 fromFFFF to0035. Both complete packet parity and explicit C++ checks
enforce that bookkeeping.

```powershell
python tools/probe_win32_special_area.py --exe work/win95/simdemo.exe --out work/m1/special-area-native
ctest --test-dir build -C Debug -R '^SpecialArea$' --output-on-failure
```

Phase22 still needs milestone-table bounds, generic availability setters,
cursor/status/notice ordering, explicit session decision suspension/continuation,
and the independent scenario/bankruptcy terminal paths. No phase22 success or
whole M1 task completion is claimed by this kernel.

All40 CTests pass in Debug and Release. The asset-free SpecialArea test runs
all160 synthetic native comparisons and missing-input/decline checks. A
fresh-context reviewer on the same tier found the initial fallback coverage
gaps described above; after their correction, no remaining issues were found.
