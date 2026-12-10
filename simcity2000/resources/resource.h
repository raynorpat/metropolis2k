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
#define IDR_ACCELERATOR    2
