# Complete regional, industry and cohort evolution

Status: complete native `00459429..0045A256` captured and composed through
`Demographics.cpp::UpdateDemographicState`. This is one function within phase21;
the complete phase and multi-year simulation remain open.

## Whole-function native evidence

```powershell
python tools/probe_win32_demographics.py --exe work/win95/simdemo.exe --out work/m1/demographics-native
```

The probe enters the original prologue and runs through its actual RET to a
sentinel caller address. It checks returned ESP and saved EBP/EBX/ESI/EDI, plus
the restored SEH chain. Actual CRT/feedback generators, x87 conversions and
notice insertion execute. The only adapters supply private CRT TLS and a mapped
SEH environment. CW027F and FDIV workaround flag0 follow the observed original
runtime profile. Priorities and the initial nine-slot notice queue are explicitly
synthetic; the separate regional tests cover the real resource1004 provider.

Thirty joint fixture families run under frame fills00/5A/A5/FF, each repeated:
120 cases,1,076 visited original instructions,92 defined476-byte outputs. Six
families produce24 verified divide faults; one family produces four bounded
exhausted-cohort loop observations. All fills agree on published output, CRT/
feedback draw counts, stage boundaries, notice calls and failure/limit sites.

Output packing, little endian:

| Segment | Bytes | Contents |
| --- | --- | --- |
| Regional |44 | quantitiesA/B, controlsA/B, four neighbourA then four neighbourB |
| Notices |72 | all nine8-byte records |
| Industry |92 |11 smoothedi16,11 taxi16,11 quantityu32, two modifieri16 |
| Cohorts/census/CRT |264 | three20u32 arrays, increase/decrease, three selected summaries, CRTu32 |
| Feedback |4 | zero-extended native feedback state |

The probe reuses the previously reviewed synthetic component input definitions,
then explicitly resolves shared owners **before** executing the original:

* A single CRT seed is used throughout. It normally comes from the regional
  fixture; the alternate cohort-seed profile supplies its own seed explicitly.
* Policy bits combine the industry and cohort fixture flags into one word.
* The current period has one increase counter: the cohort value when nonzero,
  otherwise the industry fixture's increase value. Its decrease is the cohort
  fixture's value. Industry reads these values before cohort reconciliation.
* Saved selected support50B4 is one shared input. The cohort fixture's explicit
  nondefault value wins; otherwise the industry fixture supplies its support
  threshold value. Cohort births read it before the final summary rewrite.
* Calendar, industry scores/taxes/quantities and sector totals have one owner;
  counts, accounts, population, pollution and scan slot7 come from the cohort
  fixture. The supplied population scalar is not recalculated from cohorts.

This is a direct whole-function oracle, not concatenated component outputs.
For example, baseline0 consumes8 CRT draws before industry and19 before cohorts,
then finishes at46 CRT and44 feedback draws. Joint policy/notice fixture1 inserts
notice9/parameter3, reaches industry after15 CRT draws and cohorts after25, then
finishes at55 CRT draws. Component draw counts cannot be added from isolated
fixtures whose inputs or entering RNG state differ.

Instruction entries and writes are guarded. Counts/accounts/calendar/policy,
sector inputs, census population, pollution and tax arrays remain read-only.
Memory reads are not allowlisted; helper instruction lists use the existing
linear decoder through the first return. Four fills establish corpus-specific
frame independence, not a general claim about arbitrary FP status/parent state.

## Faults and full transaction

| Joint fixture | Native outcome | CRT / feedback draws |
| --- | --- | --- |
|23 | exhausted removal reaches1,000,000 instructions |20 /44 |
|24 | zero divisor at00459552 |3 /0 |
|25 | zero divisor at00459583, after notice9/0 |4 /0 |
|26 | sector denominator wraps at00459B28 |19 /44 |
|27 | pollution denominator zero at00459DA6 |23 /44 |
|28 | selected summary denominator zero at0045A249 |43 /44 |
|29 | wrapped scan/population denominator at00459DA6 |23 /44 |

The divide predicate requires the expected case, site, draw counts, zero ECX/EDX
and original frame/stack. The loop predicate additionally requires all cohorts
empty and decrease1 in the known removal loop. No undefined case publishes a
binary. Publication checks the exact defined/fault/limit partition and rejects
stale binaries for undefined cases.

Negative controls reject an outside-root output, changed image, source alias,
unexpected divide fault, unexpected instruction limit and stale undefined binary.
Stale-output rejection preserves the previous manifest and all92 binaries.

`UpdateDemographicState` stages the entire state and RNG, then calls Regional,
Industry and Cohorts in native order. It commits only after all succeed. This
outer transaction is necessary: later industry/cohort failures must not publish
the regional prefix's earlier quantities, notice insertion or CRT draws. It
preserves each component's reached-input/domain checks rather than inventing
divisors or discarding an exhausted removal counter.

The API takes signed16 calendar values and explicit `RegionalNoticeInputs`.
It adds no second clock owner or default notice/audio/environment policy.
Game RNG is untouched; CRT and feedback are committed together.

## C++ verification and remaining phase work

`test_demographics.cpp` materializes the joint synthetic inputs as explicit
overrides and compares all23 defined native476-byte fingerprints. It verifies
full rollback for all seven undefined families, including notice-before-fault
and late-summary failure. Additional checks reject an unverified calendar row
after regional work and missing priorities when a notice is reached. Unused
game RNG, supplied population, treasury and neighbour metadata remain unchanged.
The asset-free test verifies explicit missing-table failure with no publication.

Independent static review found no actionable issues in fixture merging, probe
guards, adapters, return checks, C++ transaction or test-input equivalence.
This review did not independently execute the corpus; the recorded native runs
and CTests supply that execution evidence.
All32 CTests pass in Debug and Release. The asset-free Demographics test passes,
as do probe Python compilation and diff checks. No additional whole M1 task is
completed by this function-level increment.

Remaining: recover and compose the rest of00458959's random terrain/rubble,
advisory and availability effects. `weather.md` now records the original weather
tail and its isolated kernel. Then connect music callback,
census/demand, complete demographics and graph history in the original order.
Phase21 remains unsupported in the schedule until that entire callback succeeds
with equivalent-boundary evidence. Finance, growth, complete headless runner,
multi-year deterministic tests and live evolution still remain M1 exit gates.
