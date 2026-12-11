# Phase0 callback driver and headless reference host

Phase0CallbackDriver now binds exclusively to a Session and requires an explicit
host. It claims each callback before invoking that host, rejects nested dispatch,
and resolves success or fails the same candidate on rejection/exception. Callback
payloads are copies; candidate borrows must end before message pumping and be
reacquired using the original identity afterward.

The first callback identity is also the operation token. Resource cleanup occurs
once after completion, failure, reset, reload or destruction, and is deferred while
a handler is on the stack. Cleanup detaches the old token before invoking the host
and rereads Session state afterward. Root lifetime identity prevents reporting an
old result over a replacement city at the same simulation step. Destruction aborts
its matching continuation and temporarily returns Busy from raw Session advances,
so a cleanup hook cannot create an orphan continuation; a queued heartbeat remains
available to a replacement driver. Binding to an existing continuation is rejected.

Tests distinguish stale access inside a replacement's claimed handler, failed and
successful reload, reload during cleanup, raw Session advancement, construction
without Show, reentrant polling/dispatch and exception rollback. Host objects and
Session must outlive the single-threaded driver, which must outlive its host calls.

## Native comparison

probe_win32_phase0_driver.py pins the original executable SHA256 and restores the
verified stock16 settlement factors after the base fixture setup. Nine profiles
execute1540 distinct original instructions, with four stack fills and repeats.
The generated fixture contains98 state/sprite/argument boundaries. A concrete
headless host uses the production driver and actual Session kernels to match them.

Snapshots include XMIC, XBLD, XTXT, building counts, accounts, treasury, selected
utility/feedback fields, random streams, notice queue, scan totals, calendar and
subscription flags. XMIC word byte order is normalized explicitly. Sprite packets,
music IDs, Wait100 and signed newspaper selection are also compared. The initial
post-load normalization is supplied callback input, not native city-loading parity.

The host checks entry/tail payload presence and newspaper object lifetime. This
oracle does not independently validate all entry/tail contents or ordered graphics
events, and does not prove OS rendering, audio or physical UI delivery. Detailed
intent tests remain in the removal kernels; the live host must consume those
intents. Fresh-context same-tier review found that coverage distinction; claims
were narrowed. Separate lifecycle review found no remaining substantive defects
after corrections and their discriminating tests.

## Remaining work

Full Debug and Release builds pass all84 CTests (110.33s and29.31s).
Asset-free Debug builds and both new tests pass; the reference matrix explicitly
skips when original settlement factors are unavailable, while unloaded driver
guards still run. Native fixture regeneration matches the checked-in header
exactly. Python compilation and git diff whitespace checks pass.

CSimcityDoc still uses its prior clock path. Migrate the MFC document/app/view host
to Session and this driver, retaining actual numeric callback work and timer waits.
Growth3..18, long-run headless evolution and full-M1 live acceptance remain open.
