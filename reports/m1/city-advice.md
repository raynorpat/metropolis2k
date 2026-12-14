# Phase24 city-advice prefix

`UpdateCityAdvice` implements the numeric advice-selection prefix of004623EE,
through the exclusive cut004626D1. It includes actual notice-queue insertion,
returns the selected status-resource assignment or clear intent, and preserves
the original CRT consumption. Status refresh and subsequent random-event
selection are not included. Phase24 remains gated in the session.

The original executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Disassembly confirms that the notice call at004626C9 and stack cleanup at
004626CE complete before004626D1 begins pushing the status-refresh argument.

## Inputs and arithmetic

The selector first interprets raw004B20C4 as signed32 and divides by12 toward
zero. Weather is a byte. Severe conditions9..11 select status resources before
the utility/count tests. Other conditions use unsigned32 power/water metrics,
unsigned32 population, signed16 building counts, unsigned16 connection/marked
transport counts, accounting amounts, support flags and availability mask8.

Native accounting records have stride112 with amount at+96. The four amounts
used here map to typed accounts10,2,1,0 from offsets+4C0,+140,+D0,+60. No C++
struct is reinterpreted as native memory. The population-support addition is
wrapping unsigned32; service-capacity sums from signed divisions are converted
to unsigned for native comparisons. Later accounting subtractions wrap32 bits,
then undergo signed division. Doubling the signed `/12` offset cannot overflow.

Selection order and integer thresholds are retained. Most outcomes use no RNG;
the final eligible branch consumes exactly one CRT draw to select codes9..12.
Nonnegative advice codes insert notice `code+46`, parameter0. Severe weather and
clear selections do not insert notices. Notice suppression/resource flags affect
that insertion without suppressing the preceding status selection or CRT draw.

Utilities, availability and resource tables are required only on reached paths.
Weather resource indices beyond the verified9..11 interval fail explicitly.
An unavailable notice-priority table fails only on an unsuppressed insertion.
Message history, all streams and the effect packet publish together; late
resource failures preserve the original owners. Other simulation state is read-only.

## Verified resource tables

The existing pinned extractor/provider now supplies:

| Payload | VA | Entries | SHA256 |
|---|---|---|---|
| City advice resource IDs |004D1748|15 UINT32|`c44302cd0c819ead94ddcd41bce7089e213ce7c3717b019b4a7577ce58e6b571`|
| Severe-weather resource IDs |004D1788|3 UINT32|`59ec27d7a89005d771233072b1b1083cb126f3659bb7765634c417049ccdcf69`|

`OriginalCityAdviceTables()` follows successful-generation gating; stale headers
do not enable it in an asset-free build. Generated values stay ignored. These
two additions bring the manifest to28 payloads with DATA_USA,26 without it.

`statusResource` is an assignment intent. No value means explicitly clear the
status text; a value means load that resource using the presentation owner's
string-resource mechanism. CString allocation, converted text bytes and status
painting are outside this kernel. It does not replace missing resources with
invented text or claim UI/string-byte parity.

## Native comparison and tests

`tools/probe_win32_city_advice.py` executes the original selector, CRT generator
and complete reached0046B500 notice insertion. It adapts only the CRT TLS lookup
and CString load/clear calls, recording the latter as intents. Every case must
observe exactly one load or explicit clear; a default empty capture is not
accepted as proof of clearing. Write guards allow only private stack/SEH, the
CRT word and the first seven notice slots.

All128 C++ input/output profiles match512 serialized native cases, each repeated
exactly, across four stack fills and adjacent weather-byte canaries. The capture
reaches259 instructions and has combined FNV32 `8E8D909D`. It covers every code
from-2 through14, population boundaries, unsigned metric extremes, negative
building counts, signed/account wrap cases, raw flags, and notice suppression.
One profile uses the actual resource-ID tables; other profiles use explicit
synthetic IDs/priorities. The fixture header stores only input/output fingerprints.

Two in-memory negative controls leave the source executable untouched:

- Changing the power comparison immediate98 to99 makes profile1 select-1
  instead of0, changing output `4B47B926` to `85EAB405` at the same input hash.
- Replacing the CString-clear call at004626A4 with NOPs is rejected by the
  exactly-once status-action guard.

The RED builds failed on missing generated arrays and the missing kernel API
before implementation. All60 CTests pass in Debug and Release; the new test also
passes in an asset-free build. All47 extractor/resource tests pass. Python
compilation and whitespace checks pass. The recurring sandbox MSVC LNK1235 issue
was resolved by the identical native Debug build before running its full suite;
no product workaround was introduced. Independent review found no blocking
implementation defects and requested the explicit clear-operation guard above.

```powershell
python tools/probe_win32_city_advice.py --exe work/win95/simdemo.exe --out work/m1/city-advice-native
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
ctest --test-dir build -C Debug -R '^CityAdvice$' --output-on-failure
```

Remaining phase24 work includes its control/panel callbacks, status-refresh
audit, event-selection tail, event-location ownership and transactional session
composition. Broader M1 finance, growth, long-run tests and live migration remain.
