# Building catalog recovery (M1-08 in progress)

This records footprint-source and native query evidence, not a complete catalog. Building classifications, capacity/population/job
contracts, origin/ownership queries and the complete catalog remain open.

The target is the supplied Win95 demo, SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Addresses below use its preferred00400000 image base. Read-only Ghidra output
for four helpers is under `work/m1/building-footprints`; no project changes were
saved. Their966 instructions (3428 bytes) were compared instruction by
instruction with the PE.

```powershell
$env:JAVA_HOME = "C:\Program Files\Java\jdk-21.0.12"
D:\ghidra\support\analyzeHeadless.bat work/ghidra/win32 SimcityWin32 -process simdemo.exe -readOnly -noanalysis -scriptPath ghidra_scripts -postScript SurveyWin32Schedule.java work/m1/building-footprints 0044C340 004342F7 0042B630 0042B1FD
```

## Size lookup and mixed table boundaries

Within the catalog byte-ID domain0x00..0xFF, native0044C340 returns size1 for
IDs below0x70 except two transport ranges:
0x49..0x50 and0x61..0x6B use size2, rounding the queried x coordinate down to an
even value and y down to even then adding1. These transport cases do not read
the building-size table or use corner markers.

For IDs0x70..0xFF the helper reads signed16 at004D0468 +2*ID. This is the
288-byte subrange starting at004D0548:144 signed16 entries, all observed values
in1..4 in the pinned image. Its SHA-256 is
`2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018`.
The build generator now retains this precise ID base and subrange provenance.

Do not extract004D0468 as a homogeneous256-entry size table. Earlier addresses
are used differently:0044D293 indexes32-bit direction values from004D0468 and
004D0478 with a direction index, not a building ID. The native size helper's
explicit0x70 branch prevents those values from becoming dimensions. The original helper accepts a signed16 argument; behavior outside the byte-ID
domain is not covered by this catalog interpretation. A size result
also does not establish that an ID is an occupied building or a supported facility.

## Corner markers and origin queries

The corner table at004C3F08 has four rotation rows of four16-bit entries,32 bytes
total, SHA-256
`f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203`.
Placement code reads the low bytes at row offsets0,2,4,6. Origin helper0044C340
compares the16-bit entries with XZON's high nibble. Thus the table's stride is
eight bytes per rotation, not four byte-sized entries per rotation.

General placement004342F7 successively clears XZON's low and high nibbles on
each tile before marking corners: AND0xF0 at004345DC, then AND0x0F at00434607.
Its single-tile path subsequently sets all four high bits. The2x2 helper0042B630
likewise clears both nibbles at0042B6C0/0042B6EB before marking its corners.
In contrast, growth placement0042B1FD clears only the high nibble and preserves
the existing zone bits. Corner assignments preserve the current low nibble,
which may already have been cleared by the general placement path. Catalog query
accessors must be read-only, while later placement mutations must retain this
intentional distinction rather than imposing one shared zone-preservation rule.

For size2,0044C340 uses the queried corner marker to adjust its returned origin.
For sizes3/4 it first searches adjacent corner candidates, updating coordinates
as it goes, then converts the matching corner candidate to its returned origin.
These probes compare marker bits without checking neighbouring building IDs or
footprint membership; a marker match alone does not prove footprint ownership. The search is
not a generic connected-component flood fill. The native helper lacks explicit
coordinate checks on several neighbour reads; valid footprint probes and safe
reconstruction edge/error contracts must be established before translation.
Placement004342F7 separately enforces its own interior margin for multi-tile
structures. Do not mistake that placement rule for the bounds of every existing
footprint query.

## Consumer units are separate from footprint identity

Power refresh00458117 scans plant tile IDs0xC6..0xCF and invokes its network
traversal00458250. That traversal adds capacity contributions per eligible visited
plant tile (including its XBIT0x80 test and traversal visitation conditions); a catalog-wide rule that collapses every contribution to one anchor would
change the native computation. Police/fire coverage in0045AD35 instead gates
station IDs0xD2/0xD3 on XZON0x80. Existing building tile recount likewise counts
eligible tiles, not anchors. The catalog must support footprint identity while
each consumer retains its own recovered per-tile/per-building units.

The native query evidence gate below covers all byte IDs and controlled
1x1/2x2/3x3/4x4 footprints across rotations/query positions, separating transport
rounding, safe/unsafe border reads and malformed-marker observations. The size-provider/catalog slice below now uses those references. Corner-table
provision and origin/ownership queries remain the next geometry work.
Classifications and capacity/population/job tables still need independent sources.

Independent source review corrected the placement-versus-growth XZON distinction
above and clarified the byte-ID scope, marker-only ownership limitation and
utility tile eligibility. No catalog implementation has yet relied on these
static findings. The native query evidence below now covers the controlled
helper inputs; broader catalog and classification gates remain open.

## Native size/origin query reference

```powershell
python tools/probe_win32_buildings.py --exe work/win95/simdemo.exe --out work/m1/building-footprint-native
python -m pytest tests/test_probe_win32_buildings.py -q
```

The probe executes only0044C340..0044C663 and returns through a sentinel. It
substitutes no instructions or calls. It pins the executable and both table byte
hashes, bounds execution to1000 instructions, checks the returned stack position,
and permits writes only to the stack and the two16-bit coordinate arguments.
The XZON fixture therefore remains read-only throughout the query.

Its fixture rows follow the native pointer-array first coordinate and byte-offset
second coordinate. The coordinate follow-up in `layers.md` now confirms that these
axes match `CityModel` and the renderer directly through x*128+y. Coarse statistics
conversion and scratch lifetime remain separate M1-09 work.
The four corner markers are read from the caller-supplied original table, with
single-tile fixtures using the native all-corners marker. Controlled interior
fixtures test every tile query and all16 low zone nibbles at every rotation.

The3880 cases run twice each with identical results:

| Family | Returned queries | Trapped native out-of-grid reads |
| --- | ---: | ---: |
| All256 byte IDs, four rotations, empty marker plane |1024|0|
| Controlled size1/2/3/4 interior footprints |1920|0|
| Footprints touching each map corner |204|276|
| Missing/repeated/all-corner-bit marker layouts |360|0|
| Special transport ranges, parity and map-edge positions |96|0|

All1920 controlled interior cases return the fixture's minimum first coordinate
and maximum second coordinate, with the expected size. This establishes query
normalization for those fixtures. It does not turn malformed marker matches into
validated building ownership. The byte-ID cases are observations of the native
query's size branch, not a classification of every ID as an occupied building.

Each logical XZON row is placed at a separate page stride with only128 readable
logical bytes. Read hooks stop on row-pointer indices or row offsets outside
0..127. Guard-page padding is never accepted as a zero tile or used to assert
an origin result. The first probe run exposed an incomplete upper-row guard and
failed on an unmapped read; the guard was corrected before this reference was
published. Every expected-safe family now rejects unsafe reads outright.

In the border family,276 queries are classified as unsafe native reads rather
than returned coordinates. For example, size3 at native origin(125,0), queried at
(127,1), attempts a row-index read at0044C466. The same fixture queried at(127,0)
attempts an out-of-row byte read at0044C3E4. The reconstruction must handle these
bounds explicitly; the probe does not define the original program's results after
such reads. Placement margins and existing-footprint bounds remain separate.

Three focused tests verify rejection outside the private reference directory,
rejection of unsupported binaries without replacing an existing reference, and
source/output alias protection. The alias regression first failed against the
unguarded publisher using a temporary copy of the supplied image, then passed
after the guard was added. It isolates real filesystem publication from emulation.
Native output records remain under ignored `work/m1`; no original tables or full
reference vectors are committed. Catalog origin/ownership code/tests and further classification,
capacity/population/job recovery remain open.

Independent review reran the complete latest query matrix to a separate ignored
reference directory: all3880 repeated cases and the output file matched byte for
byte. It also verified all three publication guards. No actionable issues remain
in this probe slice. No C++ runtime behavior changes in this research commit.

## Catalog size lookup implemented

`BuildingCatalog::FootprintSize` now implements the native size branch for byte
IDs. Arguments outside0..255 return unavailable instead of narrowing into another
ID. The two transport intervals return2, other IDs below0x70 return1, and higher
IDs read the verified144-entry table using ID minus0x70. A size does not classify
an ID as occupied, establish a valid footprint, or prescribe facility capacity.
No city layers, zone bits or random streams are read or modified by this lookup.

The catalog caches `OriginalBuildingSizes` once at construction. The generator
extracts only the288-byte subrange above, checks its independent byte hash, and
records `first_id:112` in the manifest. No table values are committed. Without
supplied tables, high-ID lookups remain unavailable while the native lower-ID
code branches remain usable. Availability follows successful current CMake
configuration, never the existence of an old generated header.

The extractor test first failed on the missing generated table, then passed.
The catalog test first failed against an unavailable stub, then passed against
independently executed native query outputs. All112 lower-ID sizes match
FNV-1a03DD09D6 over224 little-endian bytes; all256 byte-ID sizes matchAF7F579D
over512 bytes. These are behavior references from the `byte-ids` probe family,
not a second committed copy of the table. Tests also reject negative,256 and
signed-int-extreme arguments and verify every high ID is unavailable without assets.

Full Debug and Release builds each pass all16 CTests. The15 extractor tests
pass. A separate configure/build/test matrix passes catalog/state checks with
supplied assets, then without assets while retaining the generated size header.
Independent review recomputed both native hashes and found no actionable issue.
M1-08 remains open for corner/origin queries, classifications and domain lookups;
The tile-coordinate mapping is now confirmed in `layers.md`; coarse statistics
conversions and scratch lifetime remain M1-09 work.

## Catalog origin query implemented

`BuildingCatalog::QueryOrigin` now performs the read-only engine query over the
current tile ID and XZON corner markers. It caches the original corner table
alongside sizes. The new provider checks the32-byte corner table's independent
hash, encoding and4x4 shape before publishing ignored generated output. No table
values are committed.

The query retains transport parity rounding, single-tile returns, the ordered
coordinate-mutating3/4-size marker search, and final corner-to-origin adjustment.
Every initial/candidate coordinate is checked through `TileIndex`; an unsafe
native read returns unavailable. Invalid initial coordinates, rotations outside
0..3, missing required data or a final out-of-grid origin also return unavailable.
These bounds rules provide defined reconstruction behavior where the original
could read outside its logical planes. Known transport branches still work
without supplied table assets.

This is an origin query, not a validated footprint/ownership lookup. Like the
native helper, it does not check neighbouring tile IDs and can return coordinates
for incomplete marker layouts. Facility/occupancy classification and complete
footprint ownership remain later M1-08 work; callers must not infer those solely
from a successful query.

C++ tests reproduce all3880 captured native cases with explicit native fixture
offsets. They match FNV-1a9EF665DD over a status byte (1 for unsafe/unavailable;
0 followed by returned size,x,y as little-endian signed16). Exactly276 cases
return unavailable; all1920 controlled interiors normalize to the expected
minimum-first/maximum-second coordinate. XZON/XBLD inputs remain unchanged. A
separate native32-byte corner-provider FNV7E15F185 prevents a provider permutation
from changing both fixture and query consistently. Invalid-coordinate/rotation
and missing-table cases cover the reconstruction API's bounds contract.

The extractor and query tests each failed first, then passed after implementation.
The shared tile-coordinate helper also passed its own failing-first test.
Independent review found no actionable issues in the translation, native search
ordering, bounds policy, provider, coordinate mapping or fixture construction.

Full Debug and Release builds each pass all17 CTests. The16 extractor checks
pass. A separate matrix passes catalog/state/layer tests with supplied assets,
then without them while retaining the generated corner header. A final test-only
corner-provider identity assertion also passes the catalog test in Debug and
Release; the previously verified runtime code did not change for that addition.

## Zone-building definitions and census base weights

`ZoneBuilding(id)` now supplies definitions for the86 IDs0x70..0xC5 used by the
zone-evolution path of00429D26. It returns a native growth class, developed/
construction/abandoned state, and a base census scan weight. Other IDs and missing
original table data return unavailable. These definitions do not classify service
facilities or validate neighbouring footprint ownership.

Three independent original data sources are retained in ignored generated output:

| Table | Native address | Shape/encoding | SHA-256 |
| --- | --- | --- | --- |
| Growth classes |004CF2E0|86 signed16 LE, first ID0x70|536e81ee027ea5acf525e7c8d9b42d80b314fc9cb6befbf0d42d6900b879f0b2|
| States |004CF390|86 unsigned bytes, first ID0x70|288bcf5c66055ccefdba5017bd4de6d73e7e42b1894562d1504fd4b0b00e5b59|
| Census base weights |004CF438|5 signed16 LE, indexed by growth class|f4d6080157d2239d280c31a62dcf89cc9b70f1e387d81e9561c9360d6a7c4487|

Growth class is not physical side length: two native classes use2x2 footprints
with distinct base weights, while another class uses3x3 footprints. The state
branch has70 developed,8 construction and8 abandoned IDs. Native state0 adds its
base weight to the selected zone's scan slot; state1 skips that contribution;
state2 adds the weight to slot7. These are pre-RNG effects, not the complete
eligibility and evolution contract. The caller separately applies zone and
rotation-dependent corner-mask rules before reaching this code. Do not apply a
base weight unconditionally or substitute the footprint size for its lookup key.
Weights retain native scan units; individual population/job interpretations and
later aggregate conversion remain census-recovery work.

```powershell
python tools/probe_win32_zone_buildings.py --exe work/win95/simdemo.exe --out work/m1/zone-building-native
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
```

The probe runs original class-load instructions0042A450..0042A463. It executes
the isolated base-weight load/add block0042A4DF..0042A4F8 independently of state
eligibility, then resets counters and runs the actual state branch from0042A4CC.
It stops at0042A4F8,0042A53A or0042A5AF according to the native branch, before
random calls or later mutation. It supplies frame/register/counter inputs, not
asserted class/state/weight outputs, and substitutes no instructions or callees.
Code/write/stack bounds and per-stage instruction limits are checked. Unsigned32
counter sentinels verify the native ADD's wraparound as well as the selected slot.

All516 tile/zone cases run twice identically. Their class16/state8/base-weight16
and eight32-bit counter deltas produce FNV-1a4560135B in little-endian order.
The probe is an isolated metadata/counter-branch reference; it does not run the
full tile pass, connectivity gates, random decisions or building transitions.
The cached tile-pass listing's1142 instructions (3966 bytes) were freshly matched
to the original executable. Publication controls reject unsupported images,
non-private output paths and supplied-image aliases while preserving existing data.

C++ tests independently match all86 definitions,430 bytes, through native
FNV-1a7767918E. They cover every supported ID, unsupported byte IDs, signed-int
bounds and missing-table builds. The extractor's three new shape/hash/provenance
cases and the catalog lookup each failed first, then passed after implementation.
All seven original tables validate before publication; no extracted values are
committed. Constructor caching and current-configuration availability follow the
existing provider contract.

Debug and Release each pass all17 CTests;19 extractor checks pass. The separate
catalog/state/layer matrix passes with assets, then without them while the generated
zone header remains. Independent review reran the516-case native probe and found
no actionable issue. M1-08 remains open for facility classifications, capacities,
complete footprint ownership and remaining population/job contracts.

## Power-plant base contributions

`PowerPlantContribution` now supplies the native base contribution for IDs
0xC6..0xCF. It is a pure, asset-independent catalog conversion over altitude,
weather support bytes and an optional caller-owned CRT draw. Static contributions
come from original instruction immediates; no original data table is copied into
the source. Units are the traversal's native integer power-budget units per
eligible visited plant tile, not an inferred physical capacity per whole plant.

The wind branch0xC8 uses `(ALT &31)` plus the remainder of the draw modulo
`(weatherB >>3)+1`, then divides their nonnegative sum by2. The solar branch0xCC
uses the signed divisor `(100-weatherC)/10` with truncation toward zero, and adds5
to the signed remainder of the nonnegative draw. Native IDIV instructions establish
that arithmetic; weather bytes110..255 have negative nonzero divisors and retain
their defined native results. The complete zero-divisor range is91..109.

The status protocol distinguishes a non-plant ID, a required draw, invalid weather
and a ready contribution. A present draw0 and a ready contribution0 are valid.
Undefined solar inputs are rejected before requesting a draw. The native path had
already consumed its draw before reaching the zero divisor; no random-state
matching is claimed after that undefined operation. Future utility/session code
must handle this explicit input failure, rather than inventing capacity or executing
an invalid division. Valid wind/solar inputs request exactly one draw; other plant
branches request none. The helper itself advances no stream and changes no city
state. Other byte IDs, and arguments outside the byte domain, report NotPlant.

NotPlant describes contribution eligibility only. Eligible non-plant tiles may
still add native demand during traversal. The caller must retain XBIT eligibility,
visitation, network connectivity and demand accumulation. Later policy adjustment
also remains separate:0045854A adds the unadjusted network contribution to
004B1FB0 before00458550..00458563 conditionally increases the working budget by
its signed quotient over12. That order and its statistics are not replaced by this
per-tile helper. Full power recovery/implementation remains M1-14/17.

```powershell
python tools/probe_win32_plant_power.py --exe work/win95/simdemo.exe --out work/m1/plant-power-native
```

The probe executes0045833A..004583F2 and original CRT random code00479D15.
Only the TLS accessor0047F4AB returns a scratch pointer. The adapter supplies no
random draw or capacity result. Instruction, write and stack bounds are enforced;
the probe stops before tile marking/queue work and traps a zero ECX before solar
IDIV. It verifies the native draw count, returned draw and updated32-bit CRT state,
including the114 zero-divisor cases where the original draw has already occurred.
The power helper listing's405 instructions (1401 bytes) were freshly matched to
original PE bytes. Publication controls reject wrong images, non-private paths
and source/output aliases without changing previous data.

All3016 cases run twice identically: every byte ID, wind altitude/shift-boundary
inputs and all256 solar support bytes, using six seeds including draws0 and32767.
The outcomes are246 non-plants,2656 ready contributions and114 trapped undefined
weather inputs. FNV-1aC9AAC99B covers each status byte followed only for Ready by
the signed32 little-endian contribution. This is an isolated contribution/RNG
reference, not a power-network or full-plant oracle.

The C++ test first failed against an empty implementation. A preliminary test-count
expectation omitted91..99 from the zero-divisor range; the native capture corrected
that expectation before completion. C++ now matches the full native outcome hash
and requests2648 draws for defined inputs. The114 undefined inputs reject before
requests, accounting for their deliberate validation-boundary difference. The
complete test runs without original table assets as well as with them. Debug and
Release each pass all17 CTests, and independent review found no actionable issue.
M1-08 still requires remaining facility/transport classifications, water inputs,
complete ownership and remaining census contracts.


## Eligible-tile water inputs

`BuildingCatalog::WaterContribution` recovers00455478..004556D0 in0045539D,
after traversal eligibility and before visited marking. PumpDC requires powered
XBIT40, contributes `(weatherC >> 1) + signed16(waterLevel)*5`, then10 for each
inclusive, clipped3x3 sample with `XBIT &5 ==4`. DesalinationFA requires power
and contributes20 per sample with `XBIT &5 ==5`. TankEB supplies100 when bit10
was set and always contributes100 storage capacity. The query returns bit10 as
a deferred clear request, preserving its input city. IDs below70 andF4 have no
demand; other ordinary eligible tiles contribute one demand. Negative loaded
water levels retain native unsigned32 wrapping. These are per eligible tile
inputs, not complete facility capacities or a water-network implementation.

`tools/probe_win32_water_inputs.py` executes the original block without call
substitutions, with instruction, stack, write and row-access guards. All3088
cases ran twice identically; FNV-1a465C0A2D covers supply, demand and storage
as little-endian32 followed by the native post-effect XBIT byte. Cases cover all
byte IDs, all pump/desalination/tank flags, weather and signed-level extremes,
and clipped edge/corner neighborhoods. C++ failed against the empty helper,
then matched this native checksum while preserving input arrays. Debug and
Release each pass all17 CTests; asset-free catalog/state/layer checks also pass.
Independent review found no correctness findings. Traversal eligibility, visited
marking, allocation, storage refill and their phase order remain later work.

## Police/fire coverage sources

`BuildingCatalog::CoverageSource` implements the source identity used by0045AD35,
not a general definition of ownership. The outer loops visit only coordinates
1..126. A D2 police or D3 fire tile is selected when XZON80 is set, including
when other high/low zone bits are present. The source coordinates are integer
x/4,y/4 on the32-cell coverage grid; XBIT40 selects powered strength. Unpowered
stations still supply a source, using the existing funding half-strength rule.
The query preserves every map byte and returns unavailable for non-sources or
coordinates outside that scan. It does not validate neighbouring footprint IDs,
collapse malformed duplicate corner markers, or apply coverage to a map.

`tools/probe_win32_station_sources.py` executes0045B66D..0045B842. Only the call
at0045B83A is intercepted to observe the original plane, coarse coordinates and
strength arguments; the native caller's stack cleanup still executes. Rates100
and police modifier5 give distinct powered/unpowered strengths. All2688 cases
ran twice identically: every byte ID, all station XZON values, all station XBIT
values and asymmetric/boundary-adjacent interior coordinates. FNV-1a351E31CD
packs a zero byte for no call, otherwise kind1(police)/2(fire), then x,y,strength
as little-endian16. The scan bounds and arithmetic listing133 instructions
(505 bytes) match the original PE. This is a station-selection/call-input oracle;
coverage spreading and crime-map effects remain future passes.

The C++ test failed against the empty query before implementation, then matched
the native checksum through the existing funding functions. Separate populated
border fixtures verify the excluded0/127 edges, and signed extremes are rejected
before indexing. All17 Debug and Release CTests pass, as does the asset-free
catalog test. Independent review found no correctness issue. M1-08 remains open
for transportation classification, complete ownership and remaining census units.
