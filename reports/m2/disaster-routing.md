# M2-21 Disaster routing

## Command evidence

Run `python tools/probe_win32_disaster_commands.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. The probe verifies the demo hash, resolves MFC
command records and executes each action with a local CRT thread block.
The fixture starts at centre (2,3), old location (31,29), pending 12,
suppression 255 and CRT seed 1. The handlers preserve suppression.
Where two draws occur the first supplies Y and the second X.

| Menu | Command | Entry | Pending | X,Y | Final CRT |
| --- | --- | --- | --- | --- | --- |
| Fire | 32776 | 0040B169 | 1 | 9,−16 | 3357800067 |
| Flood | 32777 | 0040B1C9 | 2 | 2,3 | 1 |
| Air Crash | 32778 | 0040B1F8 | 18 | 31,29 | 1 |
| Tornado | 32779 | 0040B204 | 7 | 72,42 | 3357800067 |
| Earthquake | 32780 | 0040B24D | 6 | 72,42 | 3357800067 |
| Monster | 32781 | 0040B296 | 8 | −10,−3 | 3357800067 |
| Hurricane | 32919 | 0040B338 | 16 | 31,29 | 1 |
| Rioters | 32920 | 0040B2E7 | 3 | −10,−3 | 3357800067 |

00423A11 sign-extends each coordinate. The active view uses the picked
centre tile, falling back to the saved centre when the middle of the
window is off-map. No Disasters (32782, 0040B344/0040B35A) normalizes
the saved DWORD to zero or one. It leaves existing requests intact.

## Ownership and order

The session owns one pending word (MISC 28) and the phase 24 coordinate
pair. Manual requests replace that word. [Automatic selection](../m1/event-selection.md)
respects suppression and an existing request before any random draw.
The demo timer generator is separate and remains available for M2-23.

004763A6 calls the simulation before 0044DEC6 in city mode. The live
document routes after a completed step. Pauses, failed steps and callbacks
do not consume requests. The numeric runner keeps the M1 selection contract.
Routing takes the pending word before checking targets. A rejected target
leaves an earlier active emergency intact. Success records the event,
initializes services on the transition into mode 2 and publishes the targets
to every view of that document. Loading another city replaces this runtime.

| Trigger | Target evidence |
| --- | --- |
| Fire | 0044F83A rerolls X then Y around the centre, spirals over buildings above 111 and tries up to 200 fallback sites. 00451BDC checks XBIT, building ID and XTXT. |
| Flood | 0044EA75 scans increasing squares in X-major order for XTER 32–47, then tries 200 flat sites. |
| Rioters | 0044F514 spirals to dry, empty road tiles. 0044DEC6 requests two further sites after the first succeeds. |
| Air Crash | 0044F701 draws central X,Y pairs in 32–95 and needs an empty tile and an XTHG slot. A repeated feedback state ends a blocked search. |
| Monster and Tornado | 0044FCBB and 0044FF16 require an available entity slot and clamp coordinates. Existing XTHG kinds 5 and 15 approximate the native duplicate counters. |
| Earthquake and Hurricane | 0044FA2C uses the supplied epicentre. 0044E46B starts a citywide event. |

## Response tools

00476EB5 calls 00441EDF on entry. Police and firefighter capacity are
the counts of building tiles 210 and 211 divided by eight. Special-area
values 2, 3 and 4 supply 5, 2 and 3 military units. If all three counts
are zero the city gets one military unit. The palette filters group 2 by
these capacities. The reconstruction caps each rotation at 39 usable
slots. Restoring a saved emergency infers rotation order from XTHG links.

00432A85 routes commands 32850–32852 to 00442103, 004422E4 and 004424C6.
A dispatch needs an in-bounds dry tile with empty XTXT. Each service
warns once for an invalid site. Replacing a unit checks its previous link
and kind. 00442B1F uses the first free slot in 1–39, reusing 39 when full
in emergency mode. Police, firefighters and military use kinds 7, 8 and
14. XTXT stores 201 plus the slot. The view draws temporary target and
service labels over the projected tiles.

## Verification and remaining work

DisasterCommands checks the native command fixture, suppression, automatic
priority, rejected and successful targets, fallback capacity, palette
masks, invalid tile warnings, replacement and restored links.
WindowLifecycle sends all eight menu commands and toggles suppression
through the frame, advances a tick, selects available services and reloads.

This stage routes starts and dispatches units. The incident remains active
until replaced or reloaded. M2-22 owns event-specific damage, motion,
response, expiration and service rebuilds. The other automatic event IDs
currently retain generic start records. Fire side effects on occupied
tiles, sprite timing, sounds and effect-specific random draws are pending.
