# Actual timer wait0044C72D

The shared WaitForTimerMessages protocol now has a real Win32 adapter and an
application entry point, CSimcityApp::WaitForRemovalAnimation. It saves the raw
application-lifetime busy word, sets1, reads GetTickCount, and executes the native
do/while polling loop. It restores the entry word on normal return only. Nested
waits keep independent saved words, deadlines and MSG buffers.

Deadline arithmetic is unsigned32 absolute addition/comparison, including native
wrap quirks. Zero duration still performs one Peek. No elapsed-time rewrite,
Sleep, idle dispatch, WM_QUIT branch or exception-time restoration is added.
The same mutable MSG passes through actual MFC PreTranslateMessage and, when
unhandled, real TranslateMessage/DispatchMessageA. The required Peek uses null
HWND, WM_TIMER minimum/maximum and PM_REMOVE.

The [PeekMessageA contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-peekmessagea)
still applies: WM_QUIT can be retrieved despite the filter and nonqueued sent
messages can be dispatched inside Peek. The adapter deliberately preserves both.
The [MFC filter contract](https://learn.microsoft.com/en-us/cpp/mfc/reference/cwinthread-class)
determines whether translation/dispatch follows. Registered TimerProc dispatch is
left to the actual [DispatchMessage API](https://learn.microsoft.com/en-us/windows/desktop/api/winuser/nf-winuser-dispatchmessage).

Application OnIdle still performs framework work first, then suppresses normal
city advancement while the busy word is nonzero. The wait itself does not invoke
an idle loop. The current MFC timer route remains pacing-only; this does not
silently replace the remaining native heartbeat callback adapter.

## Native reference

`tools/probe_win32_timer_wait.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes the complete original wait while supplying explicit syscall/filter/
callback outcomes. Instruction/write guards, Peek argument checks and framework
owner checks constrain the reference. This establishes protocol parity under
specified callbacks, not Windows queue implementation or disaster physics.

All88 profiles match C++ across four stack fills plus repeat:352 serialized
traces,47 native instructions,FNV`71EE1AB1`. Traces include API order/results,
busy values and all seven32-bit MSG fields. Controls cover noncanonical BOOLs,
negative/zero durations, 100ms overflow before wrap, zero-duration wrap, callback
message/busy mutation, and nested calls. Separate nested native stacks/registers
preserve the parent deadline and MSG; a tick after the child deadline but before
the parent deadline forces the parent to continue. Depth-dependent busy writes
make restoration observable at both levels.

```powershell
python tools/probe_win32_timer_wait.py --exe work/win95/simdemo.exe --out work/m1/timer-wait
```

The generated `timer_wait_expected.h` matches the tracked synthetic fixture.

## Actual platform checks

The real Win32 test uses a message-only window, handled/unhandled filters,
registered TimerProc, posted and generated WM_TIMER messages, nested waits,
unconsumed non-timer posts, WM_QUIT retrieval, synchronous SendMessage and a
bounded cross-thread SendMessageTimeout. The latter verifies automatic sent-
message dispatch inside Peek while busy. No exact wall-clock timer count is used.

The existing bounded MFC startup smoke check dispatches a nested wait through the
actual framework, invokes app OnIdle from its timer handlers, and verifies that
simulation time remains fixed until the outer wait returns and advances afterward.
It failed with the idle guard removed and passed when restored. Current MFC
filtering is exercised; original00476A8B keyboard/input bookkeeping is not claimed.

Remaining work includes the full presentation/audio/heartbeat callback adapter,
plant-effect consumption, AnnualMicro/phase0 and the complete M1 exit condition.

Verification: successful full Debug/Release builds followed by all79 CTests
passing (95.94s Debug,24.38s Release), including the extended real MFC smoke
checks. Both asset-free wait tests pass. Exact native fixture comparison, Python
compilation, whitespace checks and fresh-context design/implementation/provenance
review pass. Debug linking used the outside-sandbox path after reproducing the
environment's LNK1235 issue; the idle-guard red/green check then ran successfully.
