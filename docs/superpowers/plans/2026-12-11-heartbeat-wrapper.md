# Reentrant heartbeat wrapper00407ADC

Driver: dev-test-driven. Parent:2026-12-10-m1-simulation.md, removal wait dispatch.

Reconstruct the complete numeric heartbeat with explicit external callback
boundaries. A HeartbeatInvocation owns only program position and the native
cached app-mode word. Runtime/city/state/random/event-location owners are supplied
fresh on each Advance; nested invocations can use the same working owners while
an outer callback is pending. No frozen whole-callback transaction is allowed.

1. Native reference: execute original00407ADC and real00462F5B/CRT/feedback/point
   helpers. Adapt FS exception linkage, string/resource lifetime and external UI,
   reset, palette and audio calls. Record callback-entry snapshots and final
   owners, including callback mutations and an explicit nested timer invocation.
   These controls establish wrapper behavior under specified callbacks, not
   actual Windows modal delivery policy. Doubt: yes.
2. Failing C++ tests compare complete runtime/effect/stream/location snapshots.
   Cover unsigned countdown boundaries, raw flags, signed speeds, tick wrap,
   mode2 alternate-beat throttle, palette exact-one gates and callback changes.
   Add duplicate-resume/advance guards, missing-XPLT failure/retry and nested
   countdown1500 callbacks. Doubt: yes.
3. Implement a noncopyable staged invocation with PrepareNotice, ShowNotice,
   ResetApplication, ReleaseNotice, RefreshStatus, Palette0/1 and AudioTransition
   requests. Advance executes to the next external boundary; ResumeAfterCallback
   acknowledges actual completion. Per-segment atomic failure retains owners,
   invocation position and previous output, without undoing external callbacks.
   Execute actual GenerateDemoEvent when reached. Doubt: yes.
4. Match source lifetimes: entry app mode/countdown/modal values are cached where
   native registers retain them; app mode reload occurs after generator/status,
   each palette application and audio callback. Palette-enabled is tested once,
   palette flags are tested exactly1 and cleared after actual callbacks. The
   expiration route bypasses pacing. Do not normalize raw globals. Doubt: yes.
5. Fresh-context review; focused asset-free checks; Debug/Release full builds and
   CTest; regenerate native fixture exactly; document evidence and commit owned
   files. Doubt: yes.

Resource preparation groups adjacent CString construction/load calls with no
wrapper model writes between; palette requests group GetPalette/apply the same
way. Adapters must execute those groups in original order, not invoke numeric
helpers again. Callback failures/exceptions remain adapter/outer-owner concerns.

At countdown1500, a modal-latched nested callback still runs the demo generator.
Whether Windows actually delivers owner timer messages inside a particular modal
UI is unproven; tests inject the nested callback explicitly. This wrapper remains
distinct from actual WM_TIMER message dispatch and from the live SimulationClock
adapter. Do not enable AnnualMicro/phase0 or claim full M1 completion from it.

Adapter lifetime contract: each invocation receives a nonzero token unique among
live invocations. It cannot be copied or moved. The adapter owns a separate RAII
notice context per token through Prepare/Show/Reset/Release and cleans up on
abandonment. ResumeAfterCallback plus the following Advance is one uninterrupted
numeric continuation at callback return, with no intervening owner mutation or
dispatch. This specifies the native mode-reload/flag-clear linearization point.

Implemented: HeartbeatInvocation and560 native-reference profiles pass focused
C++ checks, including distinct nested warning/expiration contexts and explicit
mode-reload mutation controls. Missing-XPLT retry after notice release retains
the numeric position and prior effects. External adapter bodies/Windows delivery
and live SimulationClock integration are still outside this core increment.
