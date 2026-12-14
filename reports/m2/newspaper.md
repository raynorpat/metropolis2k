# M2-20 Newspaper

## Commands and editions

The frame rebuilds the Newspaper popup before MFC updates its checks.
004771C6 preserves Subscription (32791), Extra!!! (32792) and the blank
third row. The signed milestone index gives the final publication index,
capped at five. Commands 32793 through 32798 use string 360 plus byte 0
of each saved five-byte publication. DEMOCITY offers Picayune, Journal
and Courier. The seventh mapped handler has no corresponding saved slot.

0040BA16 and 0040BA41 toggle MISC words 1025 and 1026 independently.
Subscription requires a running city mode. Choosing a publication saves
its index in session word 1027 and opens it even with subscription off.
These edits last for the session. The demo's restricted save path is unchanged.

Phase 0 already requests a subscribed issue in April and August. The live
host delegates operation validation and construct/show/destroy bookkeeping
to HeadlessSimulationHost. It builds an owned issue from the claimed
callback's city and state before pumping messages. AnnualMicro's plant
warning supplies notice 36 and the plant parameter for an independent
extra. Other disaster producers remain outside this task. A cancelled
operation has no presentation state to write back to a replacement city.

## Text and draws

0046954D reads DATA_USA.IDX and DATA_USA.DAT. TextBank resolves the
outer index. Records 1000 and 1001 contain 250 big-endian start/count
pairs in separate tables. Record 1002 holds 2,500 big-endian offsets
into the NUL-terminated pool in 1003. The loader checks all used spans.
Expansion bounds recursion, work and output. A missing bank uses string 366.

00467A2B and 00469EC6 map slots 4 through 10 to notice indices
0, 8, 7, 1, 2, 3 and 4. Layout 2 omits editorial and weather.
The editorial table is 42, 43, 43, 44, 44, 45. Weather uses group 0
and the live condition. The editorial parameter comes from saved notice 8.
The original refresh from 004B2010 is still pending.

0046A142, 0046A329 and 0046A462 select and expand the headline and body.
Each pass restarts the CRT stream at
`salt + steps / 25 + publication * 500 + slot * 7` and draws the template.
Cached substitutions still consume their prescribed draws. The issue
retains expanded text across repaints and article opens. The reconstruction
uses salt 1 in place of the signed startup timer sample at 0046998E.
Presentation draws and substitution caches stay local to preserve gameplay
replay. Decorative filler, typography, code-page conversion and layout
remain approximate.

## Verification

- NewspaperDialog uses the supplied bank. At step 75, publication 1 and
  notice 51 select entry 305 with nine draws. It checks headline and body
  text, a second subscription month, the year-end extra, disabled toggles,
  malformed offsets, cyclic text, busy dispatch, reset and subsequent reload.
- WindowLifecycle opens the actual menu and dialog 187 offscreen, toggles
  both options and selects the second publication. During the article modal
  it sends timer 0x8094 and a frame heartbeat. Cancelling the article
  rearms the 60-second timer. Expiry closes the paper with the original
  city still active and its simulation step unchanged.
