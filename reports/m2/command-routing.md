# M2-02 command routing

Run `python tools/audit_win32_commands.py --exe work/win95/simdemo.exe`
with pefile and Unicorn installed. The script checks the dispatch probe's
SHA-256, follows base maps and resolves jump thunks. Each 24-byte record
contains six DWORDs for message, code, first and last ID, signature and
target. WM_COMMAND uses code 0 for actions and FFFFFFFF for UI updates.
The audit reads the image without running it. Duplicate handlers establish
possible routes only. Their order at runtime depends on MFC dispatch.

The [M2-24 audit](reachability.md) covers later Help, Debug and shortcut changes and the SIMCITY2K_DEMO option.

## Original receivers

The frame (004BB000), view (004BC210) and application (004C6590) chains
cover 38 of 39 [menu 3 IDs](commands.md). [M2-23](demo-lifecycle.md) keeps tile set 32917 disabled.
The matching constant at 004077C5 is a timer ID.

| IDs | Static evidence and scope |
| --- | --- |
| 32801–32804 | Application targets 00426A53, 00426485, 00426589 and 0042704F respectively. Welcome loads DEMOCITY.SC2. File retains the existing city picker. New City and Edit New Map are active. Load Scenario displays 83. |
| 32805–32806 | Application 00427150 and 004271E7 load string 83 via 0048FCB0, display it via 0049BD49 and clear app+F8. Neither writes a city. No dedicated update entry found. |
| 32768–32771, 32934 | View updates 0040BD68, 0040BD88, 0040BD48, 0040BD28 and 0040BD08 check speed word 004B6D74 against 1–5 respectively. These set check marks only. |
| 32772–32775 | View updates 0040BB52 and 0040BBCA disable and clear automatic budget and goto when word 004B302C is zero. Otherwise they enable and check 004B50B0 and 004B31D8. Sound and music updates are 0040BCA5 and 0040BC42. |
| 32776–32782, 32919–32920 | [View disaster actions](disaster-routing.md). Only 32782 has an explicit update here (0040B344 checks 004B50D4). |
| 32783–32789 | View window actions. Map 0040B4FC uses selector F6. See [M2-19 information windows](information-windows.md) for the modeless routes. |
| 32791–32792, 32793–32799 | View newspaper updates check 004B3FD0 and 004B50BC. Seven additional action/update pairs exist outside the static main menu. 004771C6 appends up to six [publications](newspaper.md) at 32793–32798. No insertion for 32799 was found. |

Frame popup handler 004062DB calls 004A2A59 then uses positional flags
0400/0401. For non-system popup index 3 it grays position 0 when signed
004B3044 is negative, otherwise enabling it when word 004B302C is nonzero.
Index 4 grays positions 1 through count minus 3. A separate position 3
test uses the system-menu flag and 004B6D90. MDI menu merging can shift
positions, so these observations alone cannot establish per-ID availability.

## Framework, help and debug

- Exit 57665 has frame, view, app and inherited bindings at 00408037,
  0040DE51, 00476B82 and 0049601F. The reconstruction uses MFC Exit.
- Help group 57664 binds at app 00478522, 32893 at frame 00407A94,
  and 57666–57667 at both frame and app. F1 (57669) also has both.
  External help availability and popup 222 reachability remain open.
- Debug accelerators Ctrl+Alt+T and Ctrl+Alt+U share 32908 at view
  0040D7C9. This does not establish visibility of menu 223. The separate
  Ctrl+T binding 32790 goes to an immediate return at 0040B5C0.

## Reconstruction checks

These states are project choices for MDI and failed simulation sessions.
The native evidence above does not establish equivalent runtime states.

| Command | Active city | Stopped city | Empty workspace |
| --- | --- | --- | --- |
| Load City and Exit | Enabled | Enabled | Enabled |
| Document speeds | Enabled | Disabled | Disabled |
| Frame Map | Enabled | Enabled | Disabled |
| Demo Save and Save As | Notice only | Notice only | Disabled |
| Non-demo Save and Save As | Enabled for eligible cities | Disabled | Disabled |

Run `ctest --test-dir build -C Release -R "^(CommandRouting|LaunchSmoke.*)$" --output-on-failure`
and repeat with Debug. Both configurations passed all seven cases.
CommandRouting refreshes real popups, translates Ctrl+P and Ctrl+1–4,
toggles City Map with Ctrl+M, opens a shared editing view with New Window
and forces the existing failed-tick fixture
at step 9623. The harness expects exit 1 and precisely the divisor diagnostic.
In the demo, Save, Save As and Ctrl+S produce three notices before failure, three
after failure and none after document closure. The temporary city must
remain byte-identical with no additional SC2 file. Load and Exit are checked
for enablement in this check. Non-demo save pickers are cancelled here.
[SaveLifecycle](../m5/document-save.md) exercises successful saves and reloads.
