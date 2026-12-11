# Bind the calendar clock to stable heartbeat pacing

Driver: dev-test-driven. Parent:2026-12-10-m1-simulation.md.

Keep HeartbeatRuntime in a stable owner outside the calendar clock. Bind a
noncopyable/nonmovable SimulationClock to it through an explicit reference.
Speed, ticks and pending have one authoritative location, shared by full
HeartbeatInvocation and the existing pacing-only Heartbeat convenience path.
The invocation adapter must choose one path per beat, never call both.

1. Write a failing headless integration test: a full heartbeat makes the bound
   clock due without an extra Heartbeat call; SetSpeed while a palette callback
   is pending affects the same invocation; idle consumes the same pending flag.
   Test mixed successive full/pacing-only beats and ordinary coalescing.
2. Extract source tick/dirty-flag and pending/throttle calculations into common
   functions. Existing560 native heartbeat traces and existing clock-rate tests
   must remain unchanged. Doubt: yes.
3. Bind SimulationClock to external HeartbeatRuntime, delete copy/move operations,
   and retain calendar state/time-only rollback locally. Split load validation
   into an opaque immutable initialization token and explicit publication;
   introduce no arbitrary time setter. Failed validation/init leaves owners
   unchanged. Clock Reset/Load reset only its established pacing/calendar fields,
   preserving independent countdown/modal/status/palette/audio runtime. Doubt: yes.
4. Migrate Session and document legacy callers to stable runtime members. Replace
   temporary-clock assignment with prepared-load publication after all validation.
   Session candidates still never own a clock/runtime copy. The current MDI
   frontend retains per-document pacing-only operation; do not bind all documents
   to one application-global runtime before active-city policy is recovered.
   Full adapters can supply an application-owned runtime to the same binding.
   Doubt: yes.
5. Add load/reset while a heartbeat callback is pending: runtime identity and
   independent fields survive; the continuation uses current owners. This proves
   binding/lifetime behavior, not native application reset initialization policy.
6. Fresh-context review, focused asset-free tests, full Debug/Release builds and
   CTest, unchanged native fixture comparison, smoke checks and owned-file commit.

Runtime must outlive its bound clock and every invocation/adapter context using
it. Owner resets do not replace that runtime object. Pacing-only Heartbeat does
not dispatch countdown, UI, audio or message callbacks and is not live full-timer
integration. The full WM_TIMER/removal adapter and M1 completion remain required.

Implemented and verified: the clock binds stable runtime by reference, shared
source pacing functions feed both routes, opaque load publication replaces clock
copies, and all callers use stable owners. All77 Debug/Release CTests and three
focused asset-free tests pass. MFC remains on its established pacing-only route;
the full live callback/application-lifetime adapter is still required.
