# Phase21 opening music callback

This recovers `0041E9FA(this,0)`, invoked by `00458959` before the census/demand
block. Full phase21 remains unsupported. The nonzero-parameter route, forced
playlist rotation, MCI lifecycle and presentation policy are separate contracts.

## Source and native evidence

`tools/probe_win32_music_callback.py` executes the SHA-pinned original Win95 PE,
including the predicate, option gates, selector routing and actual CRT generator.
Two explicit environment adaptations supply the private CRT TLS pointer through
`0047F4AB` and the external `IsIconic` result. No random arithmetic or branch is
substituted. Instruction/write guards and a10,000-instruction limit reject
unexpected calls or mutations. Output must remain under ignored `work/m1`;
the executable and linked/outside-root destinations are protected.

```powershell
python tools/probe_win32_music_callback.py --exe work/win95/simdemo.exe --out work/m1/music-callback-native
```

The private manifest covers5,400 cases, each repeated:9 signed16 speed inputs,
3 playback-state DWORDs,25 CRT seeds and8 option/suppression/minimization
combinations. All19 random selector values are exercised. The72 reached original
instructions include full callback return and stack cleanup. Every case records
draw count, selected ID, `IsIconic` call count, final CRT state, unchanged playback
state and returned EAX. Packed outputs are three LE DWORDs: CRT state, playback
state, EAX. Full combined FNV1a is `BCF5C755`.

For every speed/state/seed input, the eight presentation combinations produce
identical packed numeric output. The675 canonical outputs (8,100 bytes, product
order speed/state/seed) have FNV1a `019B06C6`. These numeric outputs, rather than
the supplied OS answers, define the headless callback contract.

## Recovered behavior

- Read live signed16 speed at app+`0x304` (`004B6D74`). Locally map1 to2.
  Do not substitute saved remembered speed MISC1019 (`004B6D76`).
- `00470439` reads the DWORD at the object pointer's+`0x42`; the app stores this
  object at+`0x144` (`004B6BB4`). `0046FFF3` sets/clears that field around MIDI
  sequencer MCI play/open/close operations, and `004701A6` clears it when stopping.
  This establishes a playback-state field, rather than an iconic-window flag.
- If playback state is nonzero, consume no CRT draws and return its raw EAX bits.
- Otherwise draw once from CRT. Divide the signed nonnegative result by
  `(mappedSpeed-1)*24`, retaining its signed quotient. The divisor cannot be zero:
  the only signed16 speed that would produce it was remapped from1 to2.
- If the remainder is nonzero, return the quotient's raw32 bits.
- If the remainder is zero, draw again, select `%19`, call `0041EAE9` with that
  selector, and return1. Game and feedback random streams are untouched.

`0041EAE9` calls `0046FF3A` unchanged. That callee tests option/suppression flags,
may call `IsIconic`, then requires a selector in10000..10018 before constructing
a MIDI filename or entering `0046FFF3`. The random callback supplies0..18;
therefore none of its selections can reach MCI or mutate playback state. This
does not justify deleting the second draw. It also does not describe the forced
playlist route `0041EB12`, which supplies IDs in the accepted interval.

The numeric API must receive both live speed and playback state explicitly.
Choosing a headless status, loading an actual status from the native environment,
or connecting future live playback updates is an integration decision. Disabling
music presentation alone does not authorize suppressing these simulation-visible
draws. The complete scheduler must stage the resulting CRT state with the rest
of phase21, preserving rollback on later failure.

## Numeric implementation

`Phase21MusicCallback` now implements this param0 route in the MFC-free core.
It requires explicit signed16 live speed and raw playback-state inputs, advances
the owned CRT stream exactly, and returns native EAX bits. It neither owns nor
updates playback state. Presentation options are absent from the API because
the native matrix proves them numerically irrelevant to this route, including
the returned value. This is not an implementation of the forced playlist route.

The `SimulationCallbacks` CTest compares all675 canonical inputs against the
independent8,100-byte native fingerprint and checks game/feedback streams remain
unchanged. It works without original data at test time because the expected
result is a literal observed digest, not a copied game table or a second CRT
implementation. The test first failed for the missing callback header before
implementation. Scheduler integration and a deterministic headless playback-state
policy remain open; phase21 remains explicitly unsupported.
All28 CTests pass in both Debug and Release. The asset-free callback test passes,
and Python compilation plus outside-root, wrong-image and source-alias rejection
controls pass. Independent source-gate and implementation reviews found no
remaining actionable issues after selector and return-value coverage was added.
