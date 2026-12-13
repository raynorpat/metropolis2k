# M2 dialog follow-up

The [inventory](reachability.md) covers the 35 templates. This pass
adds behavior to the dialogs originally checked only for construction.
The following changes supersede the limitations recorded at M2-25.

## Welcome, new cities and scenarios

Registration 106 uses the two profile keys and defaults at 004067AF.
The state 5 timer lasts up to 5,001 ms. A key or click skips it.
Progress dialog 104 accompanies initialization of the existing flat
new city. It does not implement the original terrain generator.

With SIMCITY2K_DEMO enabled, Load Demo City opens DEMOCITY.SC2.
Welcome button 114 stays disabled and File > Load Scenario gives
notice 83. With the option disabled, Load City opens the city picker.
Both scenario entry points open 145. The list scans data_files, its
SCENARIOS and SCEN directories and SCENARIOS beside the executable.
Browse accepts another path. Cancel with no open city restores the menu.

The [SC2k file specification](https://github.com/OpenCity2k/SC2k-docs/blob/master/sc2%20file%20spec.md#scen)
documents the raw scenario block. The loader checks the header and
52 or 56 byte length, reads the two TEXT entries and passes the time
limit and numeric goals to phase 22. The app queues supported disasters
and warns on other types. PICT artwork, external tile sets and additional
retail disaster types are not implemented. No retail scenario was supplied.
ScenarioPicker constructs a private test file from the supplied city,
selects it and verifies the active goals and countdown. The non-demo
welcome, empty list and Cancel path were checked interactively.

## Editing and information

* Sign 162 accepts up to 24 bytes. New signs take the first available
  label from 1 through 50. Delete clears the text and tile marker.
  Cancel preserves the previous label. Facility labels use separate
  slots and the query dialog. See 0043FF74 and 00440102.
* Query 142 displays site information. Facility query 154 enables
  Rename, with edits committed on OK. Analyze dispatches City Hall
  to 221 and the library to TEXT entries 3000 through 3003. The City
  Hall statistics and compact field layout are partial reproductions.
* Stadium 190 selects a sport and a shared label from 251 through 255.
  The record and sport mask change together. The Win95 city stores
  the sport and text references as big-endian words. See 0046CAB0.
* Bridge 153 quotes a route before placement. Road causeways cost
  $25 per tile. Raising bridges are available over 5 through 11 tiles
  for $50 per tile. Suspension spans require 7 or more and cost $75
  per tile. Rail and power use their existing spans. See 0044CAB8 and
  004D0448. The chooser uses text and prices. Highway variants and
  illustrated bridge previews remain outstanding.
* Bar 255 is hidden at startup and offers GoTo for the first active
  incident target. Automatic navigation follows the city setting.
  Other native bar triggers have not been established.

## Finance

Budget opens the original monthly templates 120, 121, 125, 126 and
184. The books display account histories and edit a private draft.
Cancel discards the book draft. Done on the parent budget commits
to the city. The bond book supports issue, repayment and summary 183.
Advisor 127 uses the original department portraits and messages.
The selection logic follows 00414F30, with simplified health advice,
credit labels and monetary formatting. The parent remains consolidated.
The live walkthrough checked the tax book and advisor.

## Coverage limits

Resource 232 has no verified joke launch in the demo. Framework
chooser 30721 is bypassed by the direct New City route. Both remain
template checks. No new menu commands were invented for them.
The automated checks cover selected control actions, the simulation
edits and lifecycle paths. They do not establish pixel or interaction
parity for every original screen.
