# M2-24 Windows reachability audit

## Build choices

`SIMCITY2K_DEMO` defaults to ON. CMake defines the symbol on the desktop
target only when enabled. The asset path remains independent. For example,
from the repository root in PowerShell, configure and build both variants.

```powershell
cmake -S simcity2000 -B build -G "Visual Studio 18 2026" -A Win32 -DSC2K_DEMO_DIR=work/win95 -DSIMCITY2K_DEMO=ON
cmake -S simcity2000 -B build/full -G "Visual Studio 18 2026" -A Win32 -DSC2K_DEMO_DIR=work/win95 -DSIMCITY2K_DEMO=OFF
foreach ($tree in "build","build/full") {
    cmake --build $tree --config Release --target simcity2000
    ctest --test-dir $tree -C Release -R "^(Reachability|CommandRouting|DemoLifecycle|WindowLifecycle|LaunchSmoke.*)$" --output-on-failure
}
```

ON uses the [demo lifecycle](demo-lifecycle.md). OFF removes the countdown,
forced incident draws, time limit and demo notices. Load City on welcome
opens the city picker. The app still requires the supplied data and resources.
Load Scenario opens the [scenario chooser](interactive-dialogs.md).
Save, Save As and tile-set import lack implementations and
stay unavailable. Bankruptcy and regular simulation events still apply.
DemoLifecycle advances the paused OFF build past 9,000 beats and checks
the CRT state and absence of notices 81â€“83. CommandRouting verifies the
File popup and checks that no save route changes the temporary city.

## Command coverage

Reachability recursively compares the exact multiset of menu IDs from
resources 2, 3, 136, 185, 222, 223 and 243 with the [inventory](commands.md).
It checks 126 dispatchable entries, eight positional sentinels and all
22 accelerator records including modifier flags. An accelerator table
check establishes the binding. Actual command exercises are listed below.

| Commands | Runtime owner and evidence |
| --- | --- |
| 32801â€“32806, 32917, 57665 | App and MDI frame. Reachability exercises picker cancellation and Exit. DemoLifecycle drives welcome, city setup and editor entry. CommandRouting checks menu states with running, stopped and closed documents. Scenario, save and tile-set limits are described above. |
| 32768â€“32775, 32934 | CommandRouting translates Ctrl+P and Ctrl+1â€“4 and toggles the four options. Audio playback remains separate. |
| 32776â€“32782, 32919â€“32920 | [Disaster routing](disaster-routing.md), DisasterEffects and WindowLifecycle cover requests, suppression, pause, response and cleanup. |
| 32783â€“32789 | WindowLifecycle translates Ctrl+M/C/H/G/I and switches documents with all five windows open. BudgetDialog, CommandRouting and LaunchSmoke exercise drafts, policies, cancellation and callback ownership. |
| 32790 | Ctrl+T consumes the key and returns as at 0040B5C0. |
| 32791â€“32798 | WindowLifecycle toggles both subscriptions. Reachability refreshes the popup twice at milestone 6, opens all six issues and checks the nested article dialogs. 32799 has a static binding but no seventh insertion. |
| 32831â€“32883 | Menu 136. ToolPalette, Placement, CommandRouting and the individual [tool tests](../../docs/superpowers/plans/2026-12-12-m2-tools-ui.md) exercise the slot mappings. Reachability selects every offered plant and arcology from the generated 50000 and 50100 submenus. Dispatch 32850â€“32852 requires an incident and a matching unit. |
| 32894â€“32907 | Menu 185. DataMap, WindowLifecycle and CommandRouting cover mapped layers, positional controls and disabled entries. |
| 57664, 57666â€“57667, 32893, 57669 | About opens 100 and loads ABOUT.BMP. Contents, Search and F1 use HELP_FINDER (00407A7A, 00407A94 and 0047793D). Using Help returns immediately at 00407AAE. Reachability verifies local HLP access, suppresses launching the external viewer and sends a nested About command while modal. Windows Help viewer availability is machine dependent. |
| 32932 | Menu 222 contains About this dialog. No insertion in the observed frame or command receiver in the three audited chains. Resource-only coverage. |
| 32908â€“32911, 32922â€“32928, 32931 | 00408561 case 5 inserts menu 223 after the PRISCILLA key sequence. Reachability enters it twice, verifies a single menu and dispatches the IDs. Ctrl+Alt+T/U read VERSION.INF. More Money adds 500,000. Gifts also unlocks years and refreshes masks. Add All Inventions calls Help at 0040D9DE. The seven disaster commands queue types 13, 11, 4, 12, 9, 10 and 14. Graph Kludge limits the 52 samples using the first 12 at 0040E2EB. |
| 32938â€“32940 | View shortcut 243. Center pans to the selected point, Query uses the current pick and Bulldoze submits Clear with the current underground and protection flags. Data layers disable Bulldoze. LaunchSmoke exercises picking, panning, query and edit paths. |

## Linked executable comparison

DialogTemplates compares the supplied simdemo.exe to the linked
simcity2000.exe, independently of the hidden-window creation test.
The reference SHA-256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
All 35 original templates and 405 controls matched in Debug and Release
with demo limits enabled, and in Release with limits disabled. That includes
the 19 originally probed dialogs and their 150 controls. The three added
dialogs 4100, 4200 and 4300 are outside the original set.

Run `ctest --test-dir build -C Release -R "^(DialogTemplates|Reachability)$" -V`
and repeat with Debug. The comparison uses the project's PE reader on
both files. It checks resource IDs and language, geometry, styles, title,
menu, font, classes, control order, IDs, text and creation data. It
accounts for conversion from DLGTEMPLATE to DIALOGEX and the wider
IDC_STATIC value. This checks the stored layout before any runtime
initialization, owner drawing or message handling.

### Static checks of the probe routes

The following addresses are in the supplied Win95 executable. For each
pair the instruction pushes the template number before calling the dialog
constructor at 004709A0 through its thunk.

| Templates | ID loads in the same order |
| --- | --- |
| 104, 106 | 0041038B, 004100A0 |
| 120, 121, 125, 126, 127 | 0041449A, 00415573, 00415B02, 004163BD, 00414E25 |
| 142, 153, 154, 162 | 004205A1, 0041EF06, 0041FBBE, 00421F6C |
| 183, 184, 190, 221 | 00418436, 00418CEE, 0046C6DC, 00471360 |

* Query dispatch at 0043FA44 delegates a zero type to 004621F2
  (142). Otherwise it stores the type at offset 0x48 in dialog 154.
  Its Analyze button is command 120. The entry at 004C1128 routes
  through 00402D2E to 004204E3. Type 0xD0 opens 221 through
  0046227A and the modal call at 004622AF. Type 0xF5 takes a
  separate path with IDs 3000 through 3003.
* Frame creation at 00405E63 sets up a bar at frame offset 0xF4.
  The wrapper at 00475AFE supplies template 255, style 0x8200 and
  bar ID 111. The call at 0049E905 passes the parent window to
  CreateDialogParamA. The caller then hides the bar at 00405E83.
* The framework checks the document-template count at 0049ED9F.
  A single entry bypasses the chooser. Multiple entries construct
  30721 at 0049EDAF and run it modally at 0049EDE6.
* No direct constructor was confirmed for 145 or 232. The disabled
  scenario action and the purchase notice do not demonstrate either
  dialog opening. An immediate 232 at 0042A733 goes to 0042C393,
  outside the identified dialog constructor path.

## Dialog inventory

Reachability creates and destroys hidden copies of all 35 Windows
templates using the actual registered control classes. Only WS_VISIBLE
is cleared on each private copy. This checks resource viability and
lifetime. See [interactive coverage](interactive-dialogs.md) for differences
between template checks and functional coverage. An address in the native column can be the template constructor
call site, especially for dialogs with multiple launchers.

| Key | Native site or condition | Desktop owner and coverage |
| --- | --- | --- |
| 100 | 00478522 About, 0047796F | Frame modal, Reachability |
| 101 | 004266A2 new city | Document setup, DemoLifecycle |
| 102 | 004107C4 budget | Document uses 4200, BudgetDialog |
| 103 | 00406934 welcome | Application, DemoLifecycle |
| 104 | 0040C1BE terrain generation | New map progress over the existing flat initializer |
| 106 | 004067AF registration splash | Registration profile with timeout and input dismissal |
| 113 | 00409813 power plant | Palette flyout, Reachability |
| 119 | 00413EA8 ordinances | Budget or document, CommandRouting |
| 120 | 0041449C taxes | Monthly taxes and rate edits |
| 121 | 00415575 bonds | Bond history, issue, repay and summary |
| 125 | 00415B04 education | Education history and funding |
| 126 | 004163BF transport | Transit history and funding |
| 127 | 00412B31 and following budget detail calls | Budget advisor with approximate message selection |
| 128 | 0045DB6E population | Document, WindowLifecycle |
| 142 | 004621F2 from 0043FA44 query analysis | Ordinary tile analysis, LaunchSmoke |
| 145 | Scenario chooser | OFF chooser and Browse, ScenarioPicker. ON disabled on welcome and notice 83 in File |
| 151 | 00409926 arcology | Palette flyout, Reachability |
| 152 | 0045F31A graphs | Document, WindowLifecycle |
| 153 | 0044C985 bridge selection | Span chooser, TransportDrag and Reachability |
| 154 | 0043FA44 query | Facility query, rename and conditional Analyze |
| 157 | 0045C684 neighbors | Document, WindowLifecycle |
| 160 | 004613FB industry | Document, WindowLifecycle |
| 162 | 0043FF74 sign | Place, edit and delete signs, Reachability |
| 163 | 00423D05 illustrated result | Document uses terminal message resources, DemoLifecycle |
| 183 | 00415A7E bond summary | Outstanding rates, credit and city value |
| 184 | 00418CF3 department funding | Police, fire and health books |
| 187 | 00467A56 newspaper | Document, WindowLifecycle and Reachability |
| 190 | 0043391C stadium registration | Team name and sport after stadium placement |
| 219 | 00425E22 text display | Version uses a message box, article uses 4300 |
| 221 | 004204E3 query Analyze when the query type is 208 | City Hall information, partial content |
| 232 | 00408561 case 7 displays purchase notice | **probe**, no demo joke dialog launch found |
| 246 | 00473129 map | Document, WindowLifecycle |
| 255 | 00405E76 frame creates GoTo child bar 111, initially hidden | Incident bar and map navigation |
| 30721 | 0049ED9F framework New when multiple document templates exist | Framework fallback only. Ordinary New bypasses the chooser |
| IDD_MAPGRAPH1 | Map display anchors | CommandRouting checks ten positions and disabled hits |

Additional UI includes tile query 4100, consolidated budget 4200 and
article 4300. Reachability also constructs all three. LaunchSmoke,
BudgetDialog and WindowLifecycle exercise their behavior. The picker is
a system common dialog. The tool palette, tooltips, status bar and facility
flyouts are created at runtime. CommandRouting checks capture release and
palette destruction, WindowLifecycle checks modeless ownership across
reloads, and Reachability checks document and frame destruction. The
remaining presentation and behavior gaps are recorded in the interactive coverage report.
