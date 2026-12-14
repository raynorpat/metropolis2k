# Scenario-goal and bankruptcy tail

`UpdatePhase22Tail` implements actual0040EEF9..0040F059, ending at the common
dispatcher break0040F0B0. It invokes the verified ending callback0040FE6C and
returns each invocation and its ordered frontend requests. This completes the
numeric tail component; full milestone/tail composition and one-time session
decision/terminal publication remain open. It does not enable phase22 alone.

## Inputs and arithmetic

`ScenarioProgression` owns the original word countdown and explicit typed goals.
`TerminalRuntime` retains the incoming raw32 scenario/city/application/modal
fields. Simulation data and goals are read-only; only countdown and terminal
runtime can change. No RNG, table provider or resource loading is needed.
Scenario-file decoding and scenario UI remain M2; normal-city bankruptcy is M1.
The enclosing transaction must stage these runtime owners alongside city/state
and publish the returned effects once after commit.

|Goal at004Bxxxx|Original comparison|
|---|---|
|551E minimum population u32|Unsigned population3674|
|5522/5526/552A account minima i32|Signed account0/1/2 amounts|
|552E minimum balance i32|Signed low32(treasury3044 minus raw bondCount50E8)|
|5532 minimum land value u32|Unsigned raw land-value total3040|
|5536/5538 minimum support i16|Sign-extend then unsigned comparison against4010/B and50B4/A|
|553A/553E/5542 pollution/crime/traffic caps i32|Only positive caps enabled; actual totals unsigned|
|5546/5547 building IDs u8|Zero disables; otherwise signed16 counts compared to5548/554A signed16 minima|

Any nonzero scenarioActive enables all goal tests. Success calls callback1 and
retains countdown. Failure decrements the word at551C; only a result of0 calls
callback0. Incoming0 therefore wraps toFFFF. Independently, signed treasury
strictly below -100000 calls callback2. Equality does not. Both0 then2 and1 then2
can occur in a single call. The second invocation sees the first callback's
committed raw runtime changes; its request snapshots retain that ordering.

## Native evidence

`tools/probe_win32_phase22_tail.py` executes the original tail instructions and
real ending callbacks using the shared sound-disabled/text/dialog environment
from [terminal.md](terminal.md). It does not synthesize goal results, countdown
changes or callback outputs. The PE SHA-256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

There are152 input profiles at four memory fills with exact repeats:608 cases,
199 distinct native instructions, combined output FNV1a `05391611`. Each628-byte
canonical entry packet packs goals48, source scalars48, signed count words512
and runtime20. C++ independently constructs each entry and checks its native
fingerprint before comparing the output. Each181-byte result packs runtime20,
countdown2, invocation count1 and two79-byte callback slots, including all event
snapshots. Neither original assets nor generated native packets are needed to
run these152 C++ comparisons.

Profiles cover every goal boundary, signed/unsigned high-bit differences,
negative support sign extension, disabled negative/zero caps, byte ID255 and
ID0 disabling, negative building counts, raw bond-count subtraction overflow,
zero countdown wrap, exact bankruptcy threshold, and both double-callback paths.
Guards constrain instruction/write ranges, check unchanged goals, callback
stack/nonvolatile/SEH restoration and request arguments. ESI is checked against
the tail's actual count-table assignment when that comparison is reached; no
whole-dispatcher return is claimed. Reference JSON/binary stay ignored under
`work/m1/phase22-tail-native`.

```powershell
python tools/probe_win32_phase22_tail.py --exe work/win95/simdemo.exe --out work/m1/phase22-tail-native
ctest --test-dir build -C Debug -R '^(Terminal|Phase22Tail)$' --output-on-failure
```

All44 CTests pass in Debug and Release. Both Terminal and Phase22Tail also pass
in the asset-free build, including every native comparison. The refactored
standalone terminal probe retains its original256 cases,109 instructions and
FNV1a `D1CC6841`.

Fresh-context adversarial review on the same model tier found two fixture gaps:
failed scenario goals with a nonzero remaining countdown must still allow
bankruptcy, and even nonzero scenario flags must remain active. The152-profile
corpus includes both. Review also restored an independent CString address guard:
callback-entry ESP minus1C, rather than live EBP. No C++ semantic mismatch was
found. All native packets were regenerated after these harness changes.
