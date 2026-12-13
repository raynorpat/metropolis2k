# M2 command inventory

On 2026-12-12, the asset-backed build at `c3e7767` supplied seven menus and
one accelerator table. The inventory below records numeric IDs only. The
configure step generates `build/generated_rsrc/simcity2000.rc` from the local
demo. To reproduce, group MENUITEM records by resource number and exclude
IDs 0 and 65535 from the dispatchable ID count. Count accelerator records
separately and join by command ID. Inspect the MFC message maps in
`simcity2000/app` and constants in `simcity2000/resources/resource.h`.

| Resource | Dispatchable entries | IDs or purpose |
| --- | ---: | --- |
| 2 | 4 | 57664–57667, also present in menu 3 |
| 3 | 39 | Main frame, broken down below |
| 136 | 53 | 32831–32883, tool choices |
| 185 | 14 | 32894–32907, map data choices |
| 222 | 1 | 32932, help |
| 223 | 12 | 32908–32911, 32922–32928, 32931. Debug resource, reachability unknown |
| 243 | 3 | 32938–32940, shortcut menu |

There are 126 entries and 122 distinct numeric IDs. Three controls in 136
and five in 185 share sentinel 65535. Keep each control's position and owner
when recovering hit testing. The sentinel cannot identify a unique command.
Accelerator table 2 has 22 bindings to 21 distinct IDs. Ctrl+Alt+T and
Ctrl+Alt+U both target 32908. Ctrl+T (32790) and F1 (57669) have no menu
match. Preserve both for routing research.

| Main group | IDs | Explicit app handlers at `c3e7767` |
| --- | --- | --- |
| File | 32801–32806, 32917, 57665 | SimcityApp handles 32801 through the file dialog. Verify framework exit separately. Keep save paths 32805/32806 unavailable. |
| Speed | 32768–32771, 32934 | SimcityDoc handles all five. MainFrame disables them without a document. |
| Options | 32772–32775 | [M2-18 options and budget](budget.md) records ownership and the new Windows routes 32784 and 32785. |
| [Disasters](disaster-routing.md) | 32776–32782, 32919–32920 | Eight triggers, suppression and emergency dispatch via 32850–32852. |
| Windows | 32783–32789 | [M2-19 information windows](information-windows.md) covers City Map, Population, Industry, Graphs and Neighbors. |
| [Newspaper](newspaper.md) | 32791–32792 and 32793–32798 | Two toggles and up to six saved publications. |
| Help | 57664, 57666–57667, 32893 | Check inherited routes and external dependencies. |

Seven main commands had explicit project handlers at baseline.
[M2-02 routing](command-routing.md) adds two notice-only handlers and
classifies the native routes. Resource presence alone cannot establish availability. A
disabled MFC command may simply lack a handler. Record the original enable
predicate and receiver before implementing or excluding a command.

## Positional controls and dialog templates

Count top-level popup entries as one position each, starting at zero.
See the [facility inventory](facilities.md) for menu 136 placement commands.
Menu 136 positions 15, 16 and 17 select zoom out, zoom in and center.
Menu 185 positions 2, 3, 6, 7 and 9 select power, water, pollution, land
value and overlay respectively. All eight records use ID 65535.

The generated DIALOG and DIALOGEX declarations identify 35 templates.
The [M2-24 audit](reachability.md) records the route or remaining gap for each key.

- 100, 101, 102, 103, 104, 106, 113, 119, 120, 121, 125, 126, 127, 128
- 142, 145, 151, 152, 153, 154, 157, 160, 162, 163, 183, 184, 187, 190
- 219, 221, 232, 246, 255, 30721 and the named template `IDD_MAPGRAPH1`

For each key, record the original caller, launch condition, owner and test
or restriction as the relevant dialog is recovered. Include dynamically
created dialogs even when they have no matching resource declaration.
