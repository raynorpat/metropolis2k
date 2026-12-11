# Scheduled redraw compatibility: special marker sprite helper

Phase23 is not a pure redraw notification. The original view update hint2 calls
0042D4E5, whose map paths can reach XTXT overlay dispatch0044012B. MarkersFB..FF
reach00451974 and consume the shared CRT stream. Entity markersC9..F0 reach
00442FDF, where entity type6 consumes feedback randomness and a stale coordinate
can clear XTXT. Ordinary replacement paints must not independently advance these
streams. The entity-marker numeric component is now implemented in [entity-sprite.md](entity-sprite.md).
Original dimensions are supplied in [sprite-metrics.md](sprite-metrics.md).
Full traversal/visibility, panel callbacks and
scheduled publication still gate phase23; it remains unsupported by the session.

`UpdateMarkerSprite` implements the numeric00451974 helper for a reached valid
map coordinate, markerFB..FF and zoom0..2. The caller supplies sprite height/width
records, screen origin and incoming dirty rectangle. It returns an optional
sprite request and CRT draw count; it does not invoke a rasterizer, GUI window,
full map traversal or the phase scheduler. This is compatibility work needed
before phase23 can be enabled, not disaster execution or a new repaint policy.

## Recovered behavior

|Guard/marker|Behavior|
|---|---|
|XBIT mask04 set and markerFD..FF|Return without draws or dirty-rectangle changes|
|Water FB/FC|Use ALTM surface-height bits5..9; other reached cases use low5 height|
|FB|Sprite zoom*500+496; one CRT draw for flip|
|FC|Sprite zoom*500+492; one CRT draw for flip|
|FD/FE|Sprite zoom*500+493+(first CRT&1); second CRT&1 selects flip|
|FF|Sprite zoom*500+396+(first CRT&3); second CRT&1 selects flip|

Base screen x is low16((x-y)*(4<<zoom)+originX); y is
low16((x+y)*(2<<zoom)-height*(3<<zoom)+originY). The selected dimensions produce
low16(baseX-(spriteWidth>>1)+(4<<zoom)) and low16(baseY-spriteHeight). The draw's fifth
argument is0. SetRect uses signed16 pixel coordinates plus unsigned16 dimensions
in signed32 arithmetic; UnionRect merges that rectangle with the incoming dirty
rectangle, including empty/inverted cases. Position wraps are explicit, avoiding
implementation-defined narrowing or signed overflow. Only CRT, output requests
and dirty rectangle change. Game/feedback and city/metrics are read-only.

Invalid coordinates, zoom, marker or missing selected dimensions reject without
publishing even a prior local frame-selection draw. The guarded underwater
return does not require dimensions. All missing graphics inputs remain explicit;
no placeholder sprite geometry or original-resource contents are invented.

## Original execution evidence

`tools/probe_win32_marker_sprite.py` executes00451974 through its original return,
including cold blocks00451B23..00451B61 after the first RET. A linear helper that
stops at that first RET would miss both random-frame branches. The oracle uses
a private CRT TLS pointer and executes actual00479D15. It records00471B67 pixel
requests with return0; raster effects are excluded. SetRect and UnionRect execute
the host's numeric USER32 functions, preserving destination/source aliasing;
no windows are opened. Adapters supply no random values or selection formulas.
Original PE SHA-256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

There are180 profiles, four stack fills and exact repeats:720 repeated cases,
142 distinct native instructions, combined output FNV1a `CBFE349D`. Inputs cover
all five markers, three zooms, edge coordinates, signed origins and position
wraps, raw mixed XBIT values, height/surface bits, full frame/flip combinations,
zero/FFFF dimensions and empty/inverted/extreme rectangles. The32-byte output
packs final CRT4, draw count1, request count1, five signed16 sprite arguments10
and dirty rectangle16. A6035-byte canonical entry packet reads actual native
arguments, zoom/origins, tile flags/altitude, seed/dirty rectangle and1500 compact
height/width records. C++ independently constructs and verifies each entry
fingerprint before comparing every output. These synthetic dimensions are an
explicit environment, not claimed original sprite assets. All comparisons run
without original assets at C++ test runtime.

Guards constrain native code/writes, original return addresses, arguments,
nonvolatile registers, restored stack and rectangle-call order. An in-memory
negative control removed the final CRT call: case0 changed output fingerprint
from `E164E4C9` to `C52AA0E7`, and draw count1 to0. The PE file was not modified.
References remain ignored under `work/m1/marker-sprite-native`.

```powershell
python tools/probe_win32_marker_sprite.py --exe work/win95/simdemo.exe --out work/m1/marker-sprite-native
ctest --test-dir build -C Debug -R '^MarkerSprite$' --output-on-failure
```

All47 CTests pass in Debug and Release. Asset-free MarkerSprite runs all180
native comparisons and rejection checks. Fresh-context review on the same tier
independently reproduced all720 packets and found no remaining issue after
frame/flip, mixed-flag and invalid-input coverage gaps were corrected.
