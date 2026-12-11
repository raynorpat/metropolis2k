# Actual removal timer wait0044C72D

Driver: dev-test-driven + dev-source-driven. Parent:2026-12-10-m1-simulation.md.

Implement the complete timer-message wait and its actual Win32/MFC adapter. The
original uses a do/while loop and unsigned absolute deadline addition/comparison,
including early exit on wrap; do not replace it with elapsed-time arithmetic or
Sleep. Save the raw busy word, set1, restore only on normal return; nested waits
therefore retain the outer busy state. Translate/Dispatch only after an unhandled
PreTranslateMessage result. No normal idle loop is invoked by the wait.

1. Native reference executes0044C72D with specified Win32/framework call results,
   callback mutations and an actual nested invocation with separate saved CPU/
   stack state. Capture complete API/busy/message order for zero/negative/raw
   durations, deadline wrap, filter paths and nested restoration. Doubt: yes.
2. Write failing core tests from those traces and independent fixed controls.
   Implement one API-parameterized protocol used by the production Win32 adapter;
   it is a syscall port, not an alternative simulation. Doubt: yes.
3. Add Win32 adapter with real GetTickCount, PeekMessageA(null,WM_TIMER,WM_TIMER,
   PM_REMOVE), TranslateMessage and DispatchMessageA. Supply actual MFC
   PreTranslateMessage at the app boundary. Actual queue tests use message-only
   windows, TimerProc callbacks, generated timers, filtered messages and WM_QUIT.
   Doubt: yes.
4. Application owns the busy word and exposes the real removal-wait entry point.
   Keep framework OnIdle work first, then gate normal city advancement on busy.
   Extend bounded MFC smoke checks to dispatch nested timer waits, call actual
   app OnIdle from the timer handler, and verify no model step until return.
   Doubt: yes.
5. Fresh-context review, Debug/Release full builds/CTest, asset-free focused
   protocol/Win32 tests and exact native fixture comparison. Update M1 evidence
   and commit only owned files.

Official contracts consulted:
- [PeekMessageA](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-peekmessagea)
- [CWinThread](https://learn.microsoft.com/en-us/cpp/mfc/reference/cwinthread-class)
- [DispatchMessage](https://learn.microsoft.com/en-us/windows/desktop/api/winuser/nf-winuser-dispatchmessage)

PeekMessage always retrieves WM_QUIT despite filters and may dispatch nonqueued
sent messages. Preserve these API behaviors rather than adding a WM_QUIT branch
or claiming that no other callbacks can execute. Actual queue/window creation
and generated timer assertions are bounded; no wall-clock exact-count oracle.

This supplies the actual wait service, not the complete explosion graphics/audio,
heartbeat callback adapter, AnnualMicro/phase0 or whole-M1 exit condition.

Implemented: shared protocol, real Win32 adapter, app-owned busy gate and actual
MFC entry point.88 native profiles match all352 packets across four fills plus
repeat,47 instructions,FNV71EE1AB1. Actual platform tests include registered
TimerProc, generated timers and cross-thread nonqueued sent dispatch. The MFC
idle-guard regression was observed red without the guard and green with it.
All79 CTests pass after successful Debug/Release full builds, including the
extended MFC smoke test. Both asset-free wait tests, exact fixture comparison,
Python compilation, whitespace checks and fresh-context review pass.
