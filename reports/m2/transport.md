# M2-15 transport

See [the dialog follow-up](interactive-dialogs.md) for changes since this baseline.

## Using the palette

Drag Road or Rail on the surface. Subway switches to the underground view.
Hold the button to see the accepted path and price. Red indicates insufficient
funds. Release to purchase, or cancel with Escape, Shift or capture loss.
The preview belongs to the active view. The document updates all views and
the balance after a successful purchase.

Start Road or Rail on a shaped water shore to span the channel. Drag toward
the opposite bank to select direction. A click tries the saved orientation,
then the opposite and perpendicular directions. Click Tunnel on a hillside
facing an opposing slope. Use the rail-to-subway tool on flat ground next
to track or a subway line.

| Command | Cost | Demo evidence |
| --- | ---: | --- |
| 32853 Road | $10 per tile | `0043C920`, `0043D8D3` |
| 32855 Tunnel | $150 per tile including portals | `0043E878` |
| 32858 Rail | $25 per tile | `0043CC91`, `0043DD26` |
| 32859 Subway | $100 per tile | `0043D3E8`, `0043E522` |
| 32862 Rail-to-subway link | $0 | `00432A85` calls `00435130` without debiting the $250 menu value |
| Road / rail bridge | $25 / $75 per tile including approaches | `0044CAB8`, `004D0448` |

## Route and publication rules

* `0043B674`, `0043BA71`, `0043BB6C` and `0043BEB4` price the reachable
  prefix. Prefer the longer remaining axis, with Y winning ties. Crossings
  and slopes constrain the next step. A blocked continuation leaves earlier
  tiles in the quote. Even a matching start can count. Terrain codes below
  48 with low nibble 5 through 12 add $25 for grading.
* `PlanTransport` reads the committed planes and invention masks both
  during preview and on release. A rejected start, invalid endpoint or
  insufficient balance leaves the snapshot intact. A private candidate
  receives tile replacements, inventory changes, shape repairs and the
  debit. Construction and clearing share the cardinal shape table.
* Surface crossings retain both networks in XBLD. Subway crossings use
  XUND 31/32. A link uses XUND 35 and XBLD 108 through 111. Tunnel portals
  use XBLD 63 through 66. ALTM stores one plus the height over the bore.
* DEMOCITY stores -1 in MISC word 1040. Full editor repaints skip the
  missing entity's dirty rectangle. Simulation callbacks retain strict
  entity-slot validation.

## Verification and limits

`TransportDrag` uses controlled terrain in a DEMOCITY session. It exercises
junctions, reverse paths, obstacles, exact funds, rejected extensions,
grading, unlocks, power and pipe crossings, a rail-to-subway connection,
and construction followed by demolition of both bridge types and a tunnel.
`LaunchSmoke` drives a road drag in two Windows views after zoning, checks
cancellation, then verifies the charge, rendered changes and update counts.

## M4 highway and bridge update

Highways snap to even map coordinates. Flat sections cost $100 per 2 by 2 block. A two-axis drag follows the longer axis first, then turns to the other axis. Extending an existing section charges only for new sections. Neighbor masks select straights, bends and junctions using the table at 004D07E0. Perpendicular road, rail and power crossings retain both networks.

Ramps cost $25 and require a compatible pair of road and highway neighbors (00434D9F). Click a bank or drag a highway from land onto a bank. The chooser offers the standard highway deck for $200 per section and a reinforced design for $300 per section when the span exceeds two sections and both approaches are clear. Each approach occupies another 2 by 2 block for reinforced spans.

TransportDrag checks a bend, junction, extension, ramp, road crossing, deck orientation, obstruction and insufficient funds. It also checks one-level grades in both directions, steep terrain rejection, adjacent terraces, mixed shoreline and open water, and a reinforced span approached from dry land.

Roads, rail and highways can connect at a city boundary. The local route is quoted separately. Accepting the prompt adds $1,000 for a road or $1,500 for rail or highway and marks the connection with XTXT 250. Declining allows later purchase without rebuilding the route. Existing labels are protected and insufficient funds roll back both changes.
