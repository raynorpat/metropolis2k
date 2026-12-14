# M1 live clock implementation plan

Driver: dev-test-driven + dev-source-driven + dev-incremental-implementation.
Spec: [live clock](../specs/2026-12-10-m1-live-clock-design.md).
Scope: the next integration step requested after Task 1; not utility simulation.

1. [x] Extend the success launch check to require live-clock evidence. Watch
   it fail on the existing application. Add real MFC boundary checks for clock
   loading, commands, timer/idle processing, shared views, titles and teardown.
2. [x] Load a document-owned clock transactionally. Add original speed command
   and UI-update routing, a single main-frame timer and app idle consumption.
   Use the framework sources in the spec. Verify focused launch/headless tests.
   Doubt: yes.
3. [x] Verify malformed simulation metadata through the actual startup path;
   verify a real timer message arrives within a bounded wait. Perform a live
   UI check of visible date progression, pause, speed controls and shared views.
4. [x] Independently review lifecycle and scheduling against the spec, resolve
   findings, run Debug/Release builds and all CTests, update findings and commit.

Files: app/SimcityDoc.h/.cpp (clock and date), MainFrame.h/.cpp (timer and active
document), SimcityApp.h/.cpp (idle processing and existing startup checks),
SimcityView.cpp (initial title), resources/resource.h (original speed IDs),
tools/smoke_win32_launch.py and tests/CMakeLists.txt (bounded integration checks).

Verification commands: `cmake --build build --config Debug`,
`ctest --test-dir build -C Debug --output-on-failure`; repeat for Release.
Focused suite: `ctest --test-dir build -C Debug -R 'LaunchSmoke|Simulation' --output-on-failure`.

Risks: MFC routing with a hidden startup frame, duplicate view ownership,
modal-loop pending work, and idle-loop spinning without a ready document.
The smoke check uses actual window messages and app idle handling rather than
adding test-only production clock injection APIs.

Plan review: cover two independent documents (not just two views), actual modal
loop coalescing, and saturated Swallow idle termination. The startup launcher
will provide an INT_MAX clock fixture through the real city-file boundary.

## Completion evidence (2026-12-10)

The success launcher first failed against the unchanged application because
the live-clock marker was absent. ClockSmoke now exercises actual document
loading, speed command/UI routing, a real queued timer, MFC idle counts 0..3,
two independently loaded documents, two shared views, date titles, a modal
loop with a later timer assertion, close/reload, and an empty workspace.
LaunchSmokeClockInvalid rejects speed 0 through the real document-open path;
LaunchSmokeClockLimit loads an INT_MAX/Swallow fixture and proves idle stops.

Framework investigation corrected the hidden-window test assumption:
CDocument::UpdateFrameCounts skips invisible views, so the headless check calls
each hidden frame's normal OnUpdateFrameTitle path before inspecting captions.
Visible caption propagation was checked separately in the actual app.

The independent reviewers ran on the same model tier as the author. Plan review
added inactive-document, modal and saturation coverage. Code review found that
the first modal assertion ran synchronously, and that idle-count sequencing was
unverified. The probe now returns to the modal pump and checks from a later
timer, allowing idle opportunities; count zero is checked not to advance and
increasing later counts each take exactly one Swallow step.

The later modal timer exposed a real self-check exit-status bug: because the
check exits during InitInstance, CWinApp::ExitInstance returned the last timer's
wParam (2) rather than a WM_QUIT status. The launch test failed despite success
markers. Smoke mode now returns its explicit status after base cleanup; normal
interactive shutdown retains MFC's result. The observed failing run passed
after this fix.

Live Debug UI verification: date progressed automatically through 1982;
Ctrl+P held June, choosing Cheetah resumed progression, Ctrl+M created two map
views with synchronized August/October captions, and Ctrl+P stopped both.
Ctrl+X closed without a save prompt; no app windows remained. This confirms the
normal message pump in addition to the bounded startup checks.

Final Debug and Release builds succeeded. All 13 CTests passed in each
configuration (Debug 7.42 s; Release 3.27 s). No original assets were committed.
The clock is live; city growth/budget/utility passes remain future M1 slices.
