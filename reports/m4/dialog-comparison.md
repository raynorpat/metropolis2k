# M4 dialog comparison

Reference build SHA-256 `4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Both sessions used DEMOCITY on the same desktop. The simulation dates differed.
The Win95 demo warned about color depth. Display settings stayed unchanged.

## Observations

| Dialog | Original demo | Rebuild before this pass | Change or remaining work |
| --- | --- | --- | --- |
| Welcome 103 | Load Demo City, Start New City, Edit New Map, disabled Load Scenario, Quit | Same order and size | Original default focus appeared on Start New City |
| Population 128 | Narrow outlined bars, percentage ticks, decade labels and workforce bracket | Solid histogram scaled to the peak cohort | Restored percentage axis, age labels and bracket. Health and education scaling still need direct comparison |
| SimNation 157 | Five diamonds on brown, population above each name and a national total | Table of names, population and output | Replaced table with NEIGHBOR.BMP strip. Size thresholds and orientation need checks on other cities |
| Industry 160 | Icon column, leader lines and navy ratio bars | Numeric legend and small bars | Uses bitmap 178, leader lines and relative lengths |
| Graphs 152 | Four checked series, shared scale, month strip and right-edge annotations | One series, per-series scale, footer text | Restored opening selection, common population scale and edge labels. Dense series may overlap |
| City Map 246 | Nine icon tabs in three rows, first list Structures and Zones | Four text tabs | Uses bitmap 247, original strings 327 through 344 and menu grouping. Feature filters are local to the overview. The main viewport supports the existing data layers |
| Budget 102 | Eight categories with book and advice buttons, current and projected totals | Separate dialog 4200, editable category groups | Restored template 102 and bound the ledger, advisors, rate controls, monthly totals and annual forecast |
| Taxes 120, Education 125, Transit 126, Police 184 | Blue through November and red for December in November 1982, cumulative totals | Fixed-width plain text rows | Draw individual cells aligned with template headings and color by month. Accounting formulas still need numeric comparison |

The original windows above were opened interactively. The reconstructed welcome,
Population, SimNation and City Map were also inspected live before the changes.
After the changes, the live City Map showed the same nine icons in the same
three rows with Structures and Zones. Its square map and margins still differ
from the original. Other comparisons use the linked resources and drawing code. No pixel-perfect
match is claimed. The [inventory](../m2/reachability.md) tracks the remaining
dialog routes, including unavailable demo commands and framework-only templates.

## M4 runtime changes

- Power plants (113) and arcologies (151) open from the tool menu. Available choices use the city unlocks, supplied tile art and current prices. Info gives footprint and cost.
- Bridge selection (153) lays out the available designs, displays their sprites and quotes the span before any charge.
- Scenario results (163) use 403.BMP, 128.BMP or 406.BMP with the corresponding message. Version (219) displays VERSION.INF.
- City Hall Analyze (221) uses the thresholds from 00471434, strings 988 through 999 and the live building census. Groups 1 through 11 contribute to the percentage denominator. The percentages use integer division.
- Toolbox slots 28 through 31 toggle buildings, signs, infrastructure and zones for each view. Slot 33 opens the Help route.

The live February 1982 DEMOCITY Budget showed eight rows, six percentage controls, the book and advisor icons, $967,006 in current funds and $967,252 in forecast funds. The smoke checks exercise the controls and data bindings. Runtime text spacing, dialog sizing, tile previews, signs and Info detail still need visual comparison with the demo. The article reader retains its separate stacked sheet layout.

## Repeatable layout review

From the repository root, run

```powershell
python simcity2000/tests/dialog_comparison.py work/win95/simdemo.exe build/bin/Release/simcity2000.exe build/dialog-comparison.html
ctest --test-dir build -C Release -R "DialogTemplates|WindowLifecycle|BudgetDialog|Reachability"
```

Open the HTML locally. It draws both linked resource layouts at the same scale
with hover details. The additional 4100 and 4300 layouts are listed
beside related originals. The generated file contains resource text and stays
in the ignored build directory. These diagrams exclude runtime controls and
custom paint. Use Ctrl+C, Ctrl+H, Ctrl+I, Ctrl+G, Ctrl+M and Ctrl+B from the
active city to repeat the live comparison. Close each modeless window before
using the next shortcut.

## Editing follow-up

The bulldozer shows a moving tile outline during its existing continuous
stroke. Capture loss removes the outline. Highway command 32854 now previews
and commits straight, level, dry sections on the even 2Ã—2 grid used by
BuildingCatalog and QueryBridgeSegment. A single click defaults to the Y axis.
Dragging selects the dominant axis and stops before an obstructed section.
The provisional cost is $100 per section. Turns, ramps, bridges, grading and
connections to existing sections still need original behavior checks.
