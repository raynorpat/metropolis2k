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
#define ID_CITY_SAVE       32805
#define ID_CITY_SAVE_AS    32806
#define IDS_DEMO_SAVE      83
#define ID_CITY_MAP        32783

#define ID_SPEED_PAUSE     32768
#define ID_SPEED_TURTLE    32769
#define ID_SPEED_LLAMA     32770
#define ID_SPEED_CHEETAH   32771
#define ID_SPEED_SWALLOW   32934
