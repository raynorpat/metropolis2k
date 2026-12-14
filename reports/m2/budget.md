# M2-18 options and budget

See [the dialog follow-up](interactive-dialogs.md) for changes since this baseline.

## Ownership and routes

| Command | Owner | Behavior |
|---|---|---|
| 32772 Auto-Budget | Active document | MISC 1020. Skip the annual prompt while enabled. Monthly finance can clear it after a deficit. |
| 32773 Auto-Goto | Active document | MISC 1021. The existing simulation reads this when requesting automatic centering. |
| 32774 Sound Effects | Application | Checked at startup. Toggle independently of the city. |
| 32775 Music | Application | Checked at startup. Toggle independently of sound effects. |
| 32784 Budget, Ctrl+B | Active document | Open a budget draft for this city. |
| 32785 Ordinances, Ctrl+O | Active document | Open the same policy editor directly. |

The view updates at `0040BB52` and `0040BBCA` test the city mode word
before checking the two city settings. A missing document or zero mode
clears both checks. A stopped session cannot edit its options or finances.
The audio handlers at `0040BC42` through `0040BCF8` use the application
words at `004B6C4C` and `004B6C50`. The toggles are process-local.
Playback is M3 work. No file or registry changes are made.

## Editing and settlement

- The Windows budget dialog groups the three property taxes, five service
  rates, six transit rates, bonds and cash flow on one form. Rates are
  entered as whole percentages. Taxes range from 0 to 20 and funding from
  0 to 100. Industrial adjustments shift all eleven industry rates with
  individual clamping and recompute the aggregate (`00464701`).
- The estimate at `004137B3` combines year-to-date accruals with remaining
  months at the proposed rates. With the settlement latch set it projects
  twelve new months. The factors at `004CEA28` match the settlement table
  at `004D1D40`. Opening a dialog never performs settlement.
- Template 119 uses the checkbox, cost and subtotal tables at `004CEAB8`,
  `004CEA48` and `004CEA98`. The 20 choices reuse the monthly policy
  amounts. Accepting a policy change refreshes tool availability, including
  the nuclear plant restriction. Closing the outer budget without accepting
  discards nested ordinance and debt changes too.
- `00415976` calls `0045A77C` to value the current inventory. Credit uses
  the low signed word of outstanding bonds times 2,500 divided by this
  value plus one. A result of six or more blocks borrowing. The editor
  also refuses a zero divisor and cash overflow. `0046440D` issues a
  $10,000 bond at MISC 22 plus one, up to 50 outstanding. `00464558`
  repays the oldest bond first. Both recalculate the interest sum and
  account 4. The existing monthly ledger owns the next history sample.
- The annual dialog runs only at the driver's claimed `NeedsBudgetDialog`
  stage. The driver owns resume and the simulation owns the music draw.
  The UI copies the pending state before pumping messages and checks the
  callback identity again before applying an accepted draft. A minimized
  frame skips the wrapper. The headless replay policy remains unchanged.

## Verification and remaining UI work

`OptionsRouting` covers mode gating and noncanonical saved checks.
`BudgetDialog` exercises acceptance, cancellation, nested dispatch,
automatic and minimized skips, rates, forecasting, ordinance effects,
credit limits and FIFO repayment. `CommandRouting` exercises real menu
updates, blank-workspace behavior and dialog controls. `LaunchSmoke`
cancels one annual budget during its year-long two-view replay.

The consolidated form replaces the separate budget summary and detail
layouts for now. Original monthly book displays, advisor buttons and
their individual dialog reachability remain for the M2-24 audit. The
ordinance editor uses the supplied resource. Escape or the title-bar
close button cancels it.
