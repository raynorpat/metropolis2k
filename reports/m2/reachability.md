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
Save, Save As, scenario import and tile-set import lack implementations and
stay unavailable. Bankruptcy and regular simulation events still apply.
DemoLifecycle advances the paused OFF build past 9,000 beats and checks
the CRT state and absence of notices 81–83. CommandRouting verifies the
File popup and checks that no save route changes the temporary city.

## Command coverage

Reachability recursively compares the exact multiset of menu IDs from
resources 2, 3, 136, 185, 222, 223 and 243 with the [inventory](commands.md).
It checks 126 dispatchable entries, eight positional sentinels and all
22 accelerator records including modifier flags. An accelerator table
check establishes the binding. Actual command exercises are listed below.

| Commands | Runtime owner and evidence |
| --- | --- |
| 32801–32806, 32917, 57665 | App and MDI frame. Reachability exercises picker cancellation and Exit. DemoLifecycle drives welcome, city setup and editor entry. CommandRouting checks menu states with running, stopped and closed documents. Scenario, save and tile-set limits are described above. |
| 32768–32775, 32934 | CommandRouting translates Ctrl+P and Ctrl+1–4 and toggles the four options. Audio playback remains separate. |
| 32776–32782, 32919–32920 | [Disaster routing](disaster-routing.md), DisasterEffects and WindowLifecycle cover requests, suppression, pause, response and cleanup. |
| 32783–32789 | WindowLifecycle translates Ctrl+M/C/H/G/I and switches documents with all five windows open. BudgetDialog, CommandRouting and LaunchSmoke exercise drafts, policies, cancellation and callback ownership. |
| 32790 | Ctrl+T consumes the key and returns as at 0040B5C0. |
| 32791–32798 | WindowLifecycle toggles both subscriptions. Reachability refreshes the popup twice at milestone 6, opens all six issues and checks the nested article dialogs. 32799 has a static binding but no seventh insertion. |
| 32831–32883 | Menu 136. ToolPalette, Placement, CommandRouting and the individual [tool tests](../../docs/superpowers/plans/2026-12-12-m2-tools-ui.md) exercise the slot mappings. Reachability selects every offered plant and arcology from the generated 50000 and 50100 submenus. Dispatch 32850–32852 requires an incident and a matching unit. |
| 32894–32907 | Menu 185. DataMap, WindowLifecycle and CommandRouting cover mapped layers, positional controls and disabled entries. |
| 57664, 57666–57667, 32893, 57669 | About opens 100 and loads ABOUT.BMP. Contents, Search and F1 use HELP_FINDER (00407A7A, 00407A94 and 0047793D). Using Help returns immediately at 00407AAE. Reachability verifies local HLP access, suppresses launching the external viewer and sends a nested About command while modal. Windows Help viewer availability is machine dependent. |
| 32932 | Menu 222 contains About this dialog. No insertion in the observed frame or command receiver in the three audited chains. Resource-only coverage. |
| 32908–32911, 32922–32928, 32931 | 00408561 case 5 inserts menu 223 after the PRISCILLA key sequence. Reachability enters it twice, verifies a single menu and dispatches the IDs. Ctrl+Alt+T/U read VERSION.INF. More Money adds 500,000. Gifts also unlocks years and refreshes masks. Add All Inventions calls Help at 0040D9DE. The seven disaster commands queue types 13, 11, 4, 12, 9, 10 and 14. Graph Kludge limits the 52 samples using the first 12 at 0040E2EB. |
| 32938–32940 | View shortcut 243. Center pans to the selected point, Query uses the current pick and Bulldoze submits Clear with the current underground and protection flags. Data layers disable Bulldoze. LaunchSmoke exercises picking, panning, query and edit paths. |

## Dialog inventory

Reachability creates and destroys hidden copies of all 35 Windows
templates using the actual registered control classes. Only WS_VISIBLE
is cleared on each private copy. This checks resource viability and
lifetime. Rows marked **probe** have no equivalent complete interactive
path yet. An address in the native column can be the template constructor
call site, especially for dialogs with multiple launchers.

| Key | Native site or condition | Desktop owner and coverage |
| --- | --- | --- |
| 100 | 00478522 About, 0047796F | Frame modal, Reachability |
| 101 | 004266A2 new city | Document setup, DemoLifecycle |
| 102 | 004107C4 budget | Document uses 4200, BudgetDialog |
| 103 | 00406934 welcome | Application, DemoLifecycle |
| 104 | 0040C1BE terrain generation | **probe**, flat new maps |
| 106 | 004067AF registration splash | **probe**, timed splash skipped |
| 113 | 00409813 power plant | Palette flyout, Reachability |
| 119 | 00413EA8 ordinances | Budget or document, CommandRouting |
| 120 | 0041449C taxes | Budget draft, monthly book **probe** |
| 121 | 00415575 bonds | Budget issue and repay, detail layout **probe** |
| 125 | 00415B04 education | Budget funding, monthly book **probe** |
| 126 | 004163BF transport | Budget funding, monthly book **probe** |
| 127 | 00412B31 and following budget detail calls | **probe**, separate advisor and book controls outstanding |
| 128 | 0045DB6E population | Document, WindowLifecycle |
| 142 | 004621F2 from 0043FA44 query analysis | Tile query uses 4100, analysis **probe** |
| 145 | Scenario chooser | **probe**, original demo disables welcome 114 and File displays 83 |
| 151 | 00409926 arcology | Palette flyout, Reachability |
| 152 | 0045F31A graphs | Document, WindowLifecycle |
| 153 | 0044C985 bridge selection | TransportDrag covers placement, chooser **probe** |
| 154 | 0043FA44 query | View uses 4100, LaunchSmoke. Rename **probe** |
| 157 | 0045C684 neighbors | Document, WindowLifecycle |
| 160 | 004613FB industry | Document, WindowLifecycle |
| 162 | 0043FF74 sign | **probe**, sign text editing outstanding |
| 163 | 00423D05 illustrated result | Document uses terminal message resources, DemoLifecycle |
| 183 | 00415A7E bond summary | Budget model, detail layout **probe** |
| 184 | 00418CF3 department funding | Budget funding, monthly book **probe** |
| 187 | 00467A56 newspaper | Document, WindowLifecycle and Reachability |
| 190 | 0043391C stadium registration | Placement covers building, team naming **probe** |
| 219 | 00425E22 text display | Version uses a message box, article uses 4300 |
| 221 | 0046229D secondary display | **probe**, launch condition unresolved |
| 232 | 00408561 case 7 displays purchase notice | **probe**, no demo joke dialog launch found |
| 246 | 00473129 map | Document, WindowLifecycle |
| 255 | GoTo child | **probe**, exact parent creation unresolved |
| 30721 | Framework New | **probe**, File routes directly to the city template |
| IDD_MAPGRAPH1 | Map display anchors | CommandRouting checks ten positions and disabled hits |

Additional UI includes tile query 4100, consolidated budget 4200 and
article 4300. Reachability also constructs all three. LaunchSmoke,
BudgetDialog and WindowLifecycle exercise their behavior. The picker is
a system common dialog. The tool palette, tooltips, status bar and facility
flyouts are created at runtime. CommandRouting checks capture release and
palette destruction, WindowLifecycle checks modeless ownership across
reloads, and Reachability checks document and frame destruction. The
original dialog art, sounds, separate book and advisor screens and the
probe-only behaviors above remain differences for acceptance review.
