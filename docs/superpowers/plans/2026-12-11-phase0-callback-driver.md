# Claimed callback driver and headless reference host

Parent:2026-12-11-phase0-session.md. Driver:dev-test-driven.

1. Assign each pending phase0 operation a stable token equal to its first callback
   identity. Callback identities remain unique within it. Expose the active token
   even between a resolved callback and numeric continuation. Red tests distinguish
   successful/failed reload and same-step replacement. Doubt:yes.
2. Add a reusable Phase0CallbackDriver and required host interface (no default
   success). Advance drives numeric session work; DispatchPending claims exactly
   once before host invocation, rejects reentrant dispatch, resolves success and
   fails the same candidate on false/exception. If reload/reset changed identity,
   cancel the old dispatch without failing or resolving the replacement.
   Red tests: nested poll/dispatch, exception after edits, reload inside handler.
   Doubt:yes.
3. Host resources belong to the operation token. Synchronize/Advance and driver
   destruction release ended/replaced operations once via a noexcept host hook.
   Defer release while inside a handler so reset/reload cannot free resources still
   on its stack. A resolved callback alone must not release a newspaper between
   construct/show/destroy. Red lifecycle tests. Session and host outlive driver;
   driver outlives in-flight host calls. Doubt:yes.
   Enforce one noncopyable driver bound to the Session; refuse attaching to an
   already-live continuation without ownership. Teardown cancels a matching live
   operation before releasing resources, so a replacement driver cannot inherit
   Show without Construct. Detach tokens and guard dispatch before release hooks,
   then reread Session state. Cleanup may poll/synchronize without double release.
   Successful Load/Reset/terminal publication notifies the bound driver; defer
   cleanup while its handler is on the stack. A private root-lifetime identity
   distinguishes replacement even when simulation time is unchanged.
   Request payloads are owned copies. Candidate borrows must end before pumping
   messages and be reacquired by the original id afterward; stale reacquisition
   exits without applying edits to a replacement.
4. Build a concrete deterministic headless reference host using this production
   driver and actual Session kernels. Apply explicit supplied callback snapshots,
   check entry/tail payload presence, frame sprite packets, final wait arguments
   and newspaper lifecycle, and compare selected state snapshots with continuous original
   phase0 execution using verified stock settlement factors. No test-only resource
   override in production. Initial post-load fixture normalization at the first
   title is an explicit callback input, not a claim about native city loading.
   Red native-comparison tests; preserve all prior fixtures. Doubt:yes.
5. Fresh-context review, focused/native/asset-free and full Debug/Release checks,
   evidence and owned-file commit. Then migrate the MFC document/app/view host to
   the same driver with real frame/wait consumption. Physical UI/artifact parity
   retains the parent milestone deferrals; numeric callback work cannot be dropped.

Implemented: exclusive operation ownership, reentrant dispatch rejection,
reload/reset cancellation, deferred resource cleanup, and teardown Busy protection
are covered by driver tests. A concrete headless reference host runs nine profiles
through Session and compares98 native callback/final snapshots. The oracle checks
sprite packets and music/wait/newspaper arguments. It does not independently
compare entry/tail contents or every ordered graphics event: detailed intent
coverage remains in the removal kernel tests and physical consumption remains
part of the live host migration. Fresh-context review identified this distinction;
the acceptance claim above is narrowed accordingly, rather than treating presence
checks as complete graphics validation. No native city-loading parity is claimed.
