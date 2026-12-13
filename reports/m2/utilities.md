# M2-16 utilities

## Using the tools

Right-click or hold the power group to choose a line or open the plant
submenu. Each available plant shows its price. The choice stays with the
view. Select Pipe to switch underground. Pump works in either view, while
the other buildings use the surface. Leave statistical overlays before
editing. Drag to preview a network or position a building. Release to
purchase, or use Escape, Shift or capture loss to cancel.

| Tool | Cost | Placement |
| --- | ---: | --- |
| Power line (32838) | $2 per tile | Cross straight road, rail and highway tiles. Start on a shaped shore for a $10 per tile span. |
| Pipe (32840) | $3 per tile | Cross straight subway track underground. |
| Pump (32841) | $100 | One tile with a pipe connection |
| Tower (32842) | $250 | 2 by 2 |
| Treatment (32843) | $500 | 2 by 2 |
| Desalination (32844) | $1,000 | 3 by 3 |

The power plant submenu (32839) follows the invention mask and nuclear
policy. The table lists the placement prices from the supplied demo.

| Plant | XBLD | Size | Cost |
| --- | --- | --- | ---: |
| Coal | CF | 4 by 4 | $4,000 |
| Hydro | C6 or C7 | Waterfall | $400 |
| Oil | CA | 4 by 4 | $6,600 |
| Gas | C9 | 4 by 4 | $2,000 |
| Nuclear | CB | 4 by 4 | $15,000 |
| Wind | C8 | 1 by 1 | $100 |
| Solar | CC | 4 by 4 | $1,300 |
| Microwave | CD | 4 by 4 | $28,000 |
| Fusion | CE | 4 by 4 | $40,000 |

## Evidence and behavior

* `00432A85` dispatches palette groups 3 and 4. `0043D020` and
  `0043D287` use the same traversal and grading prices as
  [transport](transport.md). `0043D549` and `0043E1DE` set network
  membership bits 0x80 and 0x20, preserving zoning and the other layer.
  `0044C810` selects the power span in `0044CAB8`.
* `0043391C` uses the group tables at `004C3AA0` and `004C3B78`.
  `004342F7` offsets sites larger than two tiles by one in each axis,
  requires flat dry land and applies the rotated XZON corner markers.
  Ordinary buildings initialize XBIT with 0xE0. `00434A10` instead
  requires terrain 46 or 62 and selects the hydro orientation from higher
  neighbors and rotation. `0043F82F` and `00440501` supply XMIC record
  allocation, XTXT references and initial capacities.
* Coal, oil, gas, nuclear and treatment sites count nearby residential
  cells. A neighborhood veto consumes a feedback draw without charging
  or publishing a footprint. Previewing never draws. Failed service
  rebuilds discard the candidate, including its random state.
* Below 50,000 residents a line refreshes power, a pipe refreshes water
  and ordinary buildings refresh both in that order. Hydro refreshes
  power only. At 50,000 and above the normal phase 1 power and phase 20
  water passes determine service. Membership and service are separate.
  Placement flags can be provisional until the scheduled rebuilds.

## Verification and remaining differences

`UtilityDrag` uses controlled DEMOCITY fixtures for all nine plants, water
facilities, costs, footprints, records, locks, rejection, crossings and
service. It advances a live session from phase 0 through 20 at the threshold.
`LaunchSmoke` checks the plant submenu, a road crossing and an underground
pipe purchase in two Windows views.

The picker uses a priced submenu in place of the native plant dialog.
Building labels use local English names. Neighborhood objections currently
return a blocked edit without the native notice or sound. As with roads,
start a water crossing separately at the shore.
