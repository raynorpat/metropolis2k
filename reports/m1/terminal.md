# Shared scenario-ending and bankruptcy callback

`ApplyTerminalCallback` implements numeric0040FE6C through RET0040FF94, with
explicit incoming runtime state and ordered frontend requests. The native
callback consumes a signed16 outcome:0 scenario failure,1 scenario success,
2 bankruptcy. Other codes emit no requests but still leave the modal field0.
The surrounding phase22 predicates, one-time session terminal publication and
decision continuation are not yet connected by this component.

## State and request order

|Raw32 owner|Native address|Behavior|
|---|---|---|
|scenarioActive|004B3944|Cleared for0/1/2; otherwise retained|
|cityActive|004B6B70|Cleared for0/2; otherwise retained|
|requestedAppState|004B6D90|Set to7 for0/2; otherwise retained|
|pendingAppChange|004B6BB8|Set to1 for0/2; otherwise retained|
|modal|004D27D0|Set to1 during the callback and finally0 for every code|

Actual instructions use DWORD stores for all five fields. In particular,
decompiler underscore/type suggestions must not narrow the city/pending fields
to words or normalize retained values to Booleans. `TerminalRuntime` is an
explicit callback-boundary value, not a new global or another live clock.
Callers must supply and retain their authoritative incoming state.

Outcomes0/1/2 request Sound, Text and Dialog in that order. The sound IDs are
200/201/200; text resources11E/11D/11F; dialog resources193/80/196 respectively
(all IDs hexadecimal). Each event includes its visible raw runtime snapshot:
modal1, with scenario/city/application fields still at their incoming values.
Only after the dialog request does the callback clear scenario and, for0/2,
request city/application termination. `stopsCity` reports a newly requested stop
even if incoming cityActive was already0. Success does not reactivate or stop
a city: it preserves the incoming city/application fields.

The fixed event output is returned for consumption once after the enclosing
transaction commits. It does not allocate/load strings, play audio, display a
dialog, advance time or alter an RNG. Full live frontend handling remains open.

## Direct native evidence

`tools/probe_win32_terminal.py` executes the complete original callback, its
sound wrapper0041EA6F, the sound-disabled0046FB3A path, and actual CString
construction/destruction. The explicit environment sets004B6C50=0 and provides
a private music-object pointer plus an FS:0 SEH head. Only resource-text loading
and modal dialog roots are adapted. Text requests return success while retaining
the original empty CString storage; numeric code does not inspect the text or
load result. Dialog requests verify resource, text-object pointer, context and
original return address. This is not enabled-audio or live dialog parity.

There are64 outcome/runtime profiles with four stack fills and exact repeats:
256 repeated cases,109 distinct native instructions, combined FNV1a `D1CC6841`.
Poisoned argument high halves verify the callback reads only the low16 code.
Runtime profiles cover zeros, ordinary values, all-one values and distinct
high-bit patterns. The97-byte packet packs final runtime20, event count1,
three25-byte events(kind1/resource2/text2/visible runtime20), and stop-request1.
C++ compares all64 independent native fingerprints, including preserved raw
values and event-time snapshots, without requiring original assets at runtime.

Guards enforce code/write ranges, restored stack/nonvolatile registers/SEH and
checked request arguments. No model writes or RNG computations come from an
adapter. A negative control changed the in-memory bankruptcy dialog ID to197;
the adapter rejected it. Outside-root output was rejected before publication.
The original file was not modified. Reference artifacts stay ignored under
`work/m1/terminal-native`; source identity remains that in `monthly-callback.md`.

```powershell
python tools/probe_win32_terminal.py --exe work/win95/simdemo.exe --out work/m1/terminal-native
ctest --test-dir build -C Debug -R '^Terminal$' --output-on-failure
```

## Recovered tail contract for the next integration

Disassembly of0040EEF9..0040F059 establishes these surrounding rules. They are
recorded here as recovered inputs, not yet an executed/implemented tail oracle:

|Goal owner (004Bxxxx)|Comparison|
|---|---|
|551E population minimumu32|Unsigned against population3674|
|5522/5526/552A account minima i32|Signed against account0/1/2 amounts|
|552E balance minimumi32|Signed low32(treasury−raw bond count), not debt currency|
|5532 land-value minimumu32|Unsigned against raw land-value total3040|
|5536 supportB /5538 supportA minima i16|Sign-extend, then compare unsigned with4010/B and50B4/A|
|553A/553E/5542 maximum pollution/crime/traffic i32|Only positive caps apply; compare raw totals unsigned|
|5546/5547 building IDs u8|ID0 disables that criterion; otherwise compare signed16 counts to5548/554A minima|

When scenarioActive is nonzero, all required goals must pass. Success calls
callback1 without decrementing the countdown. Failure decrements the **word**
at551C and calls callback0 only if it becomes0; incoming0 wraps toFFFF.
Afterward, independently of scenario mode/result, signed treasury below−100000
calls callback2. Equality does not. Thus a scenario outcome and bankruptcy can
both call the ending callback in the same tick; integration must preserve both
and their order. Scenario file/UI loading remains M2, but this shared numerical
tail and normal-city bankruptcy behavior belong to the remaining M1 boundary.

All43 CTests pass in Debug and Release. Asset-free Terminal runs every64-profile
native comparison. Fresh-context review on the same tier found no issue within
the stated callback contract and independently reproduced all256 native cases.
