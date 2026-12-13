#pragma once

// Clean-room symbolic IDs for resources reconstructed from simdemo.exe.
//
// These numeric values are the original resource IDs recovered from the PE
// .rsrc directory.  The extractor regenerates the matching MENU/ICON/etc.
// resources into build/generated_rsrc/ at configure time; no extracted text or
// artwork is stored in this header or anywhere else in the repository.

// Main frame menu (top-level File/Speed/Options/Disasters/Windows/Newspaper/
// Help) and the 32x32 + 16x16 application icon group share ID 3.
#define IDR_MAINFRAME      3
#define IDR_MAINFRAME_ICON 3

// Single accelerator table in the demo (Ctrl+L, Ctrl+P, ...).
//
// NOTE: MFC's CFrameWnd::LoadFrame(IDR_MAINFRAME) looks for a menu,
// accelerator, icon, and string that all share IDR_MAINFRAME.  This demo's
// accelerator table is ID 2, not 3, so the app explicitly calls
// LoadAccelTable(MAKEINTRESOURCE(IDR_ACCELERATOR)).
#define IDR_ACCELERATOR    2

#define IDR_SCENARIO       77
#define ID_CITY_LOAD       32801
#define ID_CITY_NEW        32802
#define ID_EDIT_MAP        32803
#define ID_LOAD_SCENARIO   32804
#define ID_LOAD_TILE_SET   32917
#define ID_CITY_SAVE       32805
#define ID_CITY_SAVE_AS    32806
#define IDS_DEMO_SAVE      83
#define ID_CITY_MAP        32783
#define ID_POPULATION      32786
#define ID_INDUSTRY        32787
#define ID_GRAPHS          32788
#define ID_NEIGHBORS       32789
#define IDR_TILE_SHORTCUT  243
#define ID_CENTER_TILE     32938
#define ID_QUERY_TILE      32939
#define ID_BULLDOZE_TILE   32940

// Reconstruction-only dialog and controls.
#define IDD_TILE_QUERY     4100
#define IDC_QUERY_NAME     4101
#define IDC_QUERY_TILE     4102
#define IDC_QUERY_OWNER    4103
#define IDC_QUERY_ZONE     4104
#define IDC_QUERY_HEIGHT   4105
#define IDC_QUERY_POWER    4106
#define IDC_QUERY_WATER    4107
#define IDC_QUERY_VALUE    4108
#define IDC_QUERY_CRIME    4109
#define IDC_QUERY_POLLUTION 4110
#define IDC_QUERY_TRAFFIC  4111
#define IDC_QUERY_POLICE   4112
#define IDC_QUERY_FIRE     4113
#define IDC_QUERY_DENSITY  4114

#define ID_SUBSCRIPTION    32791
#define ID_EXTRA_EDITION   32792
#define ID_PAPER_FIRST     32793
#define ID_PAPER_LAST      32798
#define IDD_ARTICLE        4300
#define IDC_STORY          4301
#define ID_AUTO_BUDGET     32772
#define ID_AUTO_GOTO       32773
#define ID_SOUND_EFFECTS   32774
#define ID_MUSIC           32775
#define ID_BUDGET          32784
#define ID_ORDINANCES      32785
#define IDD_ORDINANCES     119
#define IDD_CITY_BUDGET    4200
#define IDC_RATE_BASE      4210
#define IDC_BUDGET_TOTALS  4230
#define IDC_BONDS          4231
#define IDC_ISSUE          4232
#define IDC_REPAY          4233
#define IDC_POLICIES       4234
#define IDC_BOND_LIST      4235

#define ID_SPEED_PAUSE     32768
#define ID_SPEED_TURTLE    32769
#define ID_SPEED_LLAMA     32770
#define ID_SPEED_CHEETAH   32771
#define ID_SPEED_SWALLOW   32934
