# M2-23 Scenario and demo lifecycle

See [the dialog follow-up](interactive-dialogs.md) for changes since this baseline.

This report describes the default SIMCITY2K_DEMO=ON build. See the [build options](reachability.md) for OFF behavior. The baseline is the supplied Windows demo. The desktop application opens
dialog 103 on idle. Smoke checks can still enter the bundled city directly.
The M1 numeric runner retains its own clock and event selection policy.

## Routes and restrictions

| Entry | Demo evidence | Desktop behavior |
| --- | --- | --- |
| Load Demo City | 004102C4 renames control 111 and sets focus. 004763A6 routes result 1 to 00426A53, which names DEMOCITY.SC2. | Load a fresh document from the executable's data_files directory. The existing File menu city picker remains available. |
| Start New City | Result 2 enters 00426485. 004266A2 uses dialog 101 via 0041826F. | Choose a name, year from 1900 to 2050 in 50-year intervals, and difficulty. Easy starts with 20,000, Medium with 10,000 and Hard with 10,000 and a 3% bond. |
| Edit New Map | Result 3 enters 00426589 and uses a separate terrain state. | Start paused with the countdown suspended. Use the existing terrain tools and select a running speed to enter play. |
| Load Scenario | 0041030F disables 114 through EnableWindow. The File handler at 0042704F loads string 83 at 00427078 and displays it via 0049BD49. | The welcome control is disabled. File command 32804 and an explicit SCN selection in the city picker display the restriction. No scenario file is opened. |
| Load Tile Set | Control 116 has no WS_VISIBLE. Result 6 has no case in 004763A6. No menu 32917 action appeared in the [message map audit](command-routing.md). | Hidden on welcome and disabled on File. |
| Quit | Result 5 calls 00476B82. | Close the frame. Escape also exits the welcome screen. |
| Save and Save As | 00427150 and 004271E7 display 83. | Retain the notice-only actions for an active city. |

## Timer and endings

004763A6 arms 9,000 beats. 00407ADC decrements in city and incident modes
independently of the selected speed. At 200 ms per beat the nominal limit
is 30 minutes. At 1,500 remaining, notice 81 announces the disaster sequence
and Extra editions turn off. Each positive multiple of 100 from 1,500
through 100 calls the existing 00462F5B generator, replacing any pending
incident and clearing suppression. Zero shows 82 and returns to state 7.

The MDI implementation counts the active document's heartbeats. It defers
events to idle and holds the count during an in-flight advance or unhandled
pulse. Closing an expired document also happens on idle, after the member
function and modal callbacks have returned. Reloading constructs fresh
session, timer and terminal state.

The [phase 22 tail](../m1/phase22-tail.md) evaluates goals and bankruptcy.
Committed callbacks display their message resources in order. Success
(285) allows continued play. Failure (286) and bankruptcy (287) end the
city. The supplied demo contains no playable scenario file. DemoLifecycle
injects explicit goals into a copy of the loaded city at step 9621 to
exercise the dormant scenario paths without changing the source file.

## Checks and limits

Run `ctest --test-dir build -C Release -R "DemoLifecycle|CommandRouting|Phase22|Terminal|EventSelection" --output-on-failure`
and repeat for Debug. DemoLifecycle drives real dialog controls, the
session and all 9,000 timer beats while paused. It checks the 15 event
draws, notices, idle close, reset and first month of both new-map routes.
CommandRouting checks File menu states and save restrictions.

State 7 at 004763A6 loads TITLESCR.BMP through 00406632 before
00406934 opens dialog 103. The MDI workspace displays that supplied
bitmap behind the buttons, centered and scaled with black margins to
preserve its aspect ratio. Closing the dialog removes the background
before the selected action runs. DemoLifecycle checks the workspace
paint for red and blue pixels. The live walkthrough confirmed the
title and buttons appeared together and the city replaced the title.

The reconstructed opening skips the timed splash sequence. Countdown
text uses the document title. Terminal notices use message boxes and omit
the original sound and illustrated dialogs. New maps use a flat plain,
initial budget defaults and the current city tool palette. Native terrain
generation, the dedicated editor interface and exact economic setup remain
unverified. Scenario success and failure use controlled inputs. Retail SCN
decoding and tile-set import are outside the demo routes.
