# Airport and seaport entity creation

`CreateAirplane`, `CreateHelicopter` and `CreateShip` implement complete native
004448E9,00444C3E and00444D8A. They compose the recovered first-free allocator,
heading primitive, independent CRT stream and actual entity dirty geometry.
They are growth dependencies; the parent zone8/9 scan and frame movement owner
are still separate required M1 work.

## Runtime and source behavior

`EntityCreationRuntime` owns raw counter words004D1850/54/58, suppression word
004D1864, DWORD helicopter timer004D1870 and signed-word ship coordinates
004CFF5C/60. Signed comparisons use the native word interpretation. This owner
is explicit input/output; it does not infer counts from loaded XTHG. The native
frame pass00442CEA resets/rebuilds counters as movement callbacks execute.

Aircraft read the source XTXT first, requiring a retained owner and in-map
coordinates. Marker>=201, nonzero suppression and the signed count limits
(airplane2,helicopter1) skip allocation and draws. Reached allocation requires
XTHG. An exhausted allocator leaves records and streams alone. Record bytes
not written by the original are preserved.

Airplanes draw once to choose inbound(CRT%10<5) or outbound. Inbound draws twice
more for one of four edges and position10..109, snapshots that edge's marker,
and overwrites it even if it was occupied. The source marker is only overwritten
when it aliases the edge. Orientation is stored with byte wrapping, while the
destination-offset branch tests the full signed16 argument against zero.
Outbound planes install the source marker, use target bytes20/20, and consume
only one draw. Helicopters consume two CRT draws masked127, reset their DWORD
timer, and install the source marker. Both increment their own word count and
execute actual00443C05 after the record/marker writes.

Ships check only their signed count before drawing once for an edge. They retain
the last exact XTER=0x10 match along that edge; other terrain encodings such as
0x0F/0x11 do not qualify. No water, an occupied last marker or exhausted XTHG
still commits the one draw. Suppression004D1864 is ignored. The destination is
only a heading operand, so all signed16 destination coordinates are supported.
Ship record bytes8/9/11 remain intact. Ships do not call dirty geometry.

## Audio boundary

The source installs the ship record and coordinates, calls41EA6F with sound
`0x205` (517 decimal), then increments the ship count and writes the marker.
The wrapper's normal return is constant1 and is ignored. Its46FB3A playback path
uses asynchronous sndPlaySoundA flags7/15, with no simulation random draw,
gameplay callback or message loop. An uncached WAV can be read synchronously;
native host I/O exceptions are outside this normal-return numerical capture.
The core publishes one `shipSound` intent for the host. Audio enablement/cache/
playback policy remains with the host, rather than entering the numeric model.

## Atomicity and evidence

Missing reached XTXT/XTHG/rules or unsupported reached geometry rejects without
publishing city, runtime, CRT, dirty bounds or prior effects. Aircraft stage the
candidate before dirty expansion. Ships validate every reached owner before
mutation. Earlier gates do not require later owners: in particular, a no-water
ship attempt works without XTXT/XTHG and commits its draw; a reached missing
XTXT rejects and rolls it back. Out-of-map aircraft coordinates reject before
an unsafe native dereference.

`tools/probe_win32_airport_seaport_creation.py` verifies executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes the original creation, allocator, heading, CRT and dirty routines.
Only TLS lookup, active-view lookup/invalidation, host USER32 UnionRect and
the normal-return audio request are adapters. Code/write bounds, argument and
callee-saved register canaries, read-only planes and return/stack checks guard
each execution. Four stack/register fills produce identical literal packets.

The816 profiles cover all inbound sides, outbound planes, marker200/201/255,
edge/source aliases, positive airplane count1, full/multiple-hole allocation,
signed count extremes, both full-word and stored-byte orientation behavior,
last ship water selection, exact terrain encoding, blocked last markers,
out-of-map ship destinations, clipping, zoom and invalidation inputs. All665
reached native instructions are retained. The native trace records332 aircraft
dirty calls,223 active invalidations and160 ship sound requests. Each sound
boundary snapshot verifies the initialized record/coordinates alongside the
old counter/marker; final packets alone would not prove that ordering.

Native packets are16916 bytes: XTHG480, XTXT16384, four runtime counter words,
timer, two coordinate words, CRT state, dirty rectangle, diagonal bounds,
invalidation count and sound intent. C++ tests compare FNV32 over that entire
published packet, independently check all random streams/effects and unchanged
terrain/altitude/flags/building/zone planes. Expected hashes come from actual
native execution, not the port. Generated literal packets remain in ignored
`work/m1/airport-seaport-creation-final`; no original asset payload is committed.
Additional API controls verify lazy ownership and rollback after candidate
record/marker writes. The test compiled red before adding the three callbacks.

Fresh-context gpt-6.2-astra/high design, code and native-reference reviews found
acceptance gaps for occupied edge markers/aliases, count1, exact water bytes,
missing XTXT and invalid-zoom rollback. Those cases were added. An independent
review replayed13 representative profiles under all four fills byte-for-byte
and checked all816 packet hashes and160 intermediate sound snapshots. Native
trace metadata remains in the capture; no production trace hook was added.

Full Debug/Release application and test builds succeed. All94 CTests pass in
Debug(163.60s) and Release(37.33s). The complete816-profile creation test and API
controls also pass with SC2K_DEMO_DIR empty, using explicit synthetic geometry
inputs; no new original table is needed.

## Remaining work

The parent airport/seaport selection and creation branches still need composition
into00429D26. Train/ferry creation, remaining zone0/underground branches, complete
staggered scan, frame movement/runtime ownership, live Session/MFC migration and
multi-year M1 acceptance remain open. No scheduled phase or original table was
changed by this increment.
