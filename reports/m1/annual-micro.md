# January XMIC producer: native reference and translation contract

`UpdateAnnualMicro` implements the normal numeric paths of00440A94, called inside
the January/latch branch of00463EEC after cash settlement and title refresh.
Reached removal/newspaper callbacks and native division faults fail atomically.
Phase0 remains gated. The common monthly ledger is separately implemented in
`monthly-ledger.md`; this report records the native reference and its translation.

## Runtime layout and owners

The loader004273D9 calls00422E7C to swap the three words at offsets2/4/6 in
each8-byte XMIC record. `CityModel::xmic` retains file byte order, so translation
must explicitly decode/encode those words rather than reinterpret its bytes as
native little-endian storage. Record type and byte1 are single bytes. This
producer visits slots1 through149 inclusive and leaves slot0 untouched.

| Native input/output | Existing owner or integration requirement |
|---|---|
|004B3FEC|150 XMIC records,1200 bytes; raw file chunk exists but no producer yet|
|004B30C8|signed16 per-ID building tile counts|
|004B50CC|selected signed32 account rates5..9 and first three tax rates|
|004B20B4|20 cohort populations; D6 uses slots1/2, D9 uses slot3|
|004B3674|unsigned city population|
|004B4054|crime map total|
|004B2DDC|saved police-strength modifier; both old input and new output|
|004B3030|old crime-support input; replaced after the record loop|
|004B20C4|old feedback input; replaced by the new regional support sum|
|004B11A0/11A4/1200|utility accumulators read by EC/ED/E9, then cleared after the loop|
|004B3650/50B8|power/water metrics, narrowed where consumed|
|004B3044|treasury; automatic plant renewal debits it|
|004B50D4|raw nonzero event-suppression word; selects renewal/removal behavior|
|004B3200|XTXT row pointers; plant lookup searches slot ownership|
|004D1794|separate runtime word copied by F3; not a static resource table|
|004B6BA4|mutable locale string; FF lowercases it before comparing with `aus`|
|004B31D8 / current view|optional goto and map-removal callback context|
|004B50BC|saved `settings.newspaperExtra`; can open a dialog from notice36|
|004B6B74 /004B3914|explicit notice-resource unavailable / notice-suppression inputs|

004D1794 has a separate producer00462D01.0040FFF5 invokes it and updates F3
records when the query path0043FA44 sees XTXT6F. Its caller can consume CRT
draws. It must not be guessed from account funding or reset to zero on every
annual call. The current C++ simulation state has no explicit owner for it;
translation needs an explicit runtime input/lifetime contract.

## Numeric order and helpers

The original saves the old police modifier, clears its new aggregate, then
walks records in order. D2 still uses the saved old modifier in its divisor.
D8 adds into the new modifier while reading the old004B3030. Regional FB..FE
records read the old004B20C4 while building a new sum. Crime support, regional
feedback and the three utility resets publish only after the complete loop.
Reordering these updates would change later records' inputs and random draws.

00441DC9 is a pure cap helper, despite the surrounding random calculations.
It uses the signed tile-count sum FB/FC/FD/FE divided by16, then an **unsigned**
comparison with140 for its virtual-population adjustment. A negative normalized
count therefore also reaches that adjustment. The population/feedback sum wraps
at32 bits. A zero signed16 divisor becomes100; a negative divisor is sign-extended
then interpreted as unsigned32 for DIV. Finally the unsigned low16 quotient is
compared with the signed16 cap. A capped return replaces AX while retaining the
quotient's upper16 bits. Callers' actual word uses must be preserved.

0046F63A advances the same feedback LFSR as0046F51F and returns its low6 bits.
It is equivalent to `Random::Feedback(64)` for state and result; it is not an
independent fourth stream. DA consumes four Game draws. F8 consumes feedback
before its cap. FB..FE consume this six-bit feedback helper. Numerous other
records consume CRT, including FF's locale-dependent three-versus-four draws.

The D8 branch has a genuine native remainder-by-zero path. With its pre-cap
quantity calculation9101, the later quotient91 and account5 rate110 produce
divisor91-90+(100-110)/10=0. Native IDIV at00441304 traps after one CRT draw.
Rates109 and120 in adjacent fixtures return normally. A C++ implementation
must reject the reached fault atomically, without choosing a replacement divisor.

## Renewal and removal boundaries

C9..CF increment byte age with wrap, draw their power metric, and insert notice36
when the new age exceeds48. Above50,00441E67 searches XTXT in x-major/y-minor
order for a byte in51..200 whose value minus the requested record slot equals51.
Its packed return is(y<<8)|x; zero means no owner even if the match was at0,0.

With an owner found, nonzero004B50D4 and sufficient signed treasury renew the
plant: subtract the original indexed cost and clear age. Otherwise the routine
may call goto004348FC, invokes the numeric map-removal helper0044A2B1 and clears
the XMIC type byte. The two original price/index tables are read from the pinned
PE in this reference; extraction/runtime ownership is still needed for C++.
This branch cannot be represented by a presentation-only deletion request.

Notice insertion0046B500 has another boundary: after queue insertion, warning36
with nonzero004B50BC constructs00467A2B and invokes modal00470B2E. The initial
reference used the PE's initial zero without naming this dependency. Review
caught that gap; the final probe explicitly binds the option and classifies
the reached constructor as `notice_newspaper` without returning a normal packet.
Resource-unavailable or notice-suppression flags bypass queue insertion and this
dialog together. The dialog's callbacks still require audit before claiming
complete producer equivalence for a live city with newspaper extras enabled.

The final large-region guard requires signed countFE/16>300 and new feedback
>6000000. It presents resource211, removes every XBLDFE tile through0044A2B1,
credits100000 per FE record counted earlier, then presents212. The reference
stops before the first message. It does not omit the map changes and report a
normal return. Both plant removal and this mass removal remain implementation
dependencies, alongside the shared removal helper's actual map/count effects.

## Repeatable native capture

`tools/probe_win32_annual_micro.py` pins PE SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
It runs the entire original00440A94 on normal paths, including its real cap,
locator, three random streams, six-bit feedback helper, string comparison and
notice insertion. The only adapted calls are CRT TLS and ASCII CharLowerA.
CRT collation mode is explicitly0; locale fixtures are ASCII `USA`/`AUS`.
This is not a test of arbitrary Windows locale conversions.

Code and write guards reject unexpected instructions/owners. Slot0 is a canary;
stack and SEH balance are checked on normal return. Input fingerprints include
the complete record/count fixtures, account/cohort inputs, scalar/address/width
bindings, notice queue/priorities, locale and XTXT. Normal output packets contain
all1200 XMIC bytes, all72 queue bytes, the three stream states, feedback/support/
modifier/utility/treasury outputs, draw counts, ordered notice arguments and
the resulting locale bytes. Packet length is recorded per case. The raw native
records and JSON manifest remain under ignored `work/m1/annual-micro-native`.

All203 profiles run with four stack fills and exact repeats:812 cases,
1624 executions,1118 distinct original instructions across normal and boundary
paths.191 profiles return normally, giving764 normal packets totaling1014816
bytes, combined FNVA35DF505. Three profiles stop at plant removal, six at mass
removal, two at native IDIV00441304 and one at the notice-newspaper constructor.
The extra-newspaper fixtures also verify both notice bypass flags.
Boundary/fault cases have no normal packet or output fingerprint. Normal packets
are identical across fills; call traces repeat from equal inputs.

Fixtures cover every switch kind, unknown/empty records, full149-record mixed
loops, signed count/rate extremes, population/feedback wrapping, age wrap and
warning boundaries, absent/found plant owners, unaffordable/affordable renewal,
F3 countdown boundaries, D8 zero/negative remainder divisors, D2 accumulation,
notice suppression and both locale branches. This is a finite corpus, not
exhaustive coverage of their cross-product or the unexecuted removal callees.

Private in-memory PE mutation controls hold the input fingerprint fixed for profile0:

| Mutation | Original output | Changed output |
|---|---|---|
|Loop upper bound150 to149 at0044173D, omitting slot149|4FFF8452|E00B249D|
|Six-bit feedback mask63 to31 at0046F654|4FFF8452|92CE70D2|

The original executable is unchanged. Python compilation and whitespace checks
pass. The reference-only increment did not change C++ behavior and retained its
preceding63-test Debug/Release baseline. Subsequent translation is described below.
Wrong-image and outside-work/m1 output controls also reject their inputs before
execution/publication. The original executable's SHA remains unchanged.
Fresh-context review on the same model tier found the notice-dialog dependency
and an indexing error in the newly added fixtures. Both were corrected; the
final re-review found no further issues, and all203 fixtures completed capture.

## C++ translation

`AnnualMicro.h/.cpp` decodes and rewrites the raw file-order XMIC words while
retaining every unaffected byte. It publishes only XMIC, notices, treasury, new
police/crime/feedback values, the three cleared utility accumulators, all random
streams, mutable locale and ordered notice/draw effects. A copied record buffer,
message history, runtime and PRNG keep every earlier update private until success.
Other city planes and simulation fields are read-only.

`AnnualMicroRuntime` explicitly supplies004D1794 and owns the mutable locale string.
F3 copies its input without running the query producer. FF lowercases only the
ASCII prefix through the first NUL; a reached non-ASCII conversion fails instead
of guessing Windows behavior. Missing XMIC/utilities fail at entry. XTXT and
renewal prices are required only when an old plant reaches lookup/renewal. A
warning that would enter the extra-newspaper dialog rejects the entire attempt.
Removal and mass-removal paths likewise reject before any public mutation.
The D8 zero divisor and any reached native signed-division overflow fail atomically.

The original cap helper retains signed16 arguments, the unsigned virtual-count
comparison, wrapped sums, unsigned division by a sign-extended divisor and the
signed-cap/unsigned-low-word comparison. All its callers consume AX, so the
private C++ helper returns that word. Arithmetic right shift is explicit where
the original uses SAR; division otherwise truncates toward zero. Wrapped products,
adds and subtractions use unsigned32 intermediates rather than C++ signed overflow.

`OriginalPlantRenewalCosts` uses the existing successful-generation asset gate.
The extractor verifies seven signed index words at004CFE46(SHA256
8df86aa7ae4473fd9bf7ed7d74b258ddb4cd0ef1c27c5361429d6064fcd2d9e0)
and the11-price signed32 prefix at004C3C08(SHA256
fc7b240269a2696854ec9ef36e96e842fcf175ba9e1319d6f64c957aef6b8117).
The provider checks each index before deriving costs forC9..CF. Values remain in
ignored generated data; no original price/index payload is committed. The
manifest now contains31 tables with DATA_USA or29 without those notice resources.

The extractor test first failed at its missing generated array; both new payload
tests then passed. The C++ test first failed at the absent producer API. All203
native input fingerprints now match, all191 normal output fingerprints match,
and each of the12 boundary/fault cases rejects with its expected reason and
unchanged output owners. Tests also prove rollback after a reached missing notice
resource, a late non-ASCII locale, and missing renewal costs. The age50 case
requires neither XTXT nor prices. The first missing-resource fixture did not
actually request a notice; its account8 funding was corrected to reach the
documented D6 warning before accepting that rollback proof.

Fresh-context adversarial review on the same model tier found no concrete issues
in arithmetic, lifetime, byte order, random order, lazy gates or provider extraction.
All50 Python extractor/resource tests pass. After successful full builds,
all64 CTests pass in Debug(173.21s) and Release(40.84s). Final focused producer
checks were rebuilt/rerun after correcting the asset-free test's expected
failure precedence: without prices, missing costs precede unaffordability.
The asset-free run retains a stale generated header and verifies the provider
stays unavailable. A native-derived hash3AC9D114 checks all seven exposed costs
when assets exist. Python compilation and whitespace checks pass.

This does not enable January settlement or a full simulated month. The live
query-produced input/locale ownership, real removal helper, newspaper callbacks,
cash settlement, budget decisions and enclosing session transaction remain open.
