# M1 live clock integration

Date: 2026-12-10. User requested continuing after the completed clock core;
this is the next integration slice recorded by the Task 1 plan.

## Behavior and ownership

Each CSimcityDoc owns one SimulationClock, loaded transactionally with its city
from MISC. All views of that document share it. One main-frame Win32 timer
requests a 200 ms heartbeat; it signals only the active ready city. The app's
OnIdle consumes at most one pending step per invocation, after base MFC idle
processing finishes. Swallow returns for more idle work, while the Windows
message queue remains responsible for user-input priority. Inactive documents
do not progress and do not accumulate time to catch up later.
Further idle work is requested only after a successful step, so saturation,
pause and an empty workspace cannot create an endless idle loop. Modal dialogs
suspend app idle advancement; timer messages may leave one coalesced pending
step, consumed after returning to normal idle processing.

Original command IDs remain Pause=32768, Turtle=32769, Llama=32770,
Cheetah=32771, Swallow=32934. Pause selects pause, matching the original handler;
a speed command resumes. The existing accelerators route to the same handlers.
Menu state follows the active document; speed controls are disabled without a
ready document. Switching views neither reloads nor advances the clock.

The MDI document title shows the city label and calendar month/year. Update the
title on initial view creation and month transitions, propagating through
CDocument::SetTitle to all document frames. Date updates do not invalidate the
unchanged map bitmap. Do not mark documents modified or implement save writing
in this slice. Raw MISC remains the loaded snapshot; the document clock is the
authoritative running calendar. Growth, budget, utilities, random calls and
simulation-pass dispatch are subsequent M1 work.

Closing the last view deletes its clock through normal MFC ownership. Frame
destruction cancels the timer. Timer creation and bad clock metadata report a
visible error and fail startup using the established failure path.

## Acceptance

- The demo loads January 1982/Cheetah and progresses when timer messages and
  idle processing run. Pause stops it; all four running speeds route correctly.
- A second map view shares the clock, retains its date, and does not double the
  step rate. Month transitions update both view titles.
- Empty workspace commands are disabled; timer and idle delivery after closing
  all documents are harmless. Reload initializes calendar/speed from the file.
- Two independently loaded documents retain separate calendars; activation
  switches which one receives beats, with no catch-up. An actual modal loop
  does not advance the date and leaves at most one ordinary step pending.
- A saturated Swallow clock returns no further idle work after base MFC cleanup.
- Existing bounded launch smoke verifies actual MFC command routing, timer
  delivery, idle stepping, view sharing, titles and teardown. Negative clock
  metadata fails without a modal hang. Both configurations pass all tests.

## Framework sources

Stack: C++17, Win32 x86, static MFC/CRT, MSVC 14.52.37025, Visual Studio 18.
The installed MFC source confirms WM_TIMER re-arms idle processing and SetTitle
updates all frames through UpdateFrameCounts.

- [CWinApp::OnIdle](https://learn.microsoft.com/en-us/cpp/mfc/reference/cwinapp-class?view=msvc-180#onidle): call base idle processing; return nonzero for further work, keep each call short.
- [CWnd timers](https://learn.microsoft.com/en-us/cpp/mfc/reference/cwnd-class?view=msvc-180#settimer): handle WM_TIMER in the owning window, check creation and cancel on teardown.
- [CDocument::SetTitle](https://learn.microsoft.com/en-us/cpp/mfc/reference/cdocument-class?view=msvc-180#settitle): update the document's title.
- [CCmdUI](https://learn.microsoft.com/en-us/cpp/mfc/reference/ccmdui-class?view=msvc-180): Enable and SetRadio maintain menu state through update-command handlers.

The original binary's timer, idle and calendar attribution is recorded in the
Task 1 design and reports/win32_functions.tsv. SetTimer is the original's
fallback path, selected here instead of restoring its multimedia-timer thread.
This preserves the nominal heartbeat and coalescing contract, not exact legacy
wall-time or full-game parity. Swallow is deliberately unthrottled as recovered.
