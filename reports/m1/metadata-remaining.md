# Remaining M1-07 metadata ownership

This is the remaining-work audit after the message-history decoder, not a new
scope boundary or completion claim. The binding source is `state-fields.tsv`;
implemented runtime ownership is in `SimulationState.h/.cpp` and the clock.
All native assignments must retain a documented owner. Consumer units, valid
ranges and derived initialization still require their corresponding research.

| MISC words | Remaining input family | Native storage / next evidence |
| --- | --- | --- |
| 1..2 | City mode and rotation | low16; reconcile renderer/session ownership |
| 7..9 | Difficulty, milestone index,004B30D0 | low16,low16,32; consumers/defaults |
| 14..15 |004B3928 and004B3C18 |32 each; consumers/defaults |
| 20..23 | Regional quantities and two controls |32,32,low16,low16; demand feedback consumers |
| 28..29 | Pending event and004B2D94 | low16,32; event/demand feedback |
| 438..453 | Four neighbour records | low16 plus three32-bit values per record |
| 457..461 | Trailing five entries beside RCI demand | low16 each; only454..456 are currently owned as demand |
| 911..914 | Settlement latch and three support fields |32,low16,32,32; finance/consumer audit |
| 1001 |004B31F8 |32; advisory/statistics consumers |
| 1002..1017 | Sixteen sector counts | low16 each; distinguish these from eight scan totals |
| 1018 |004B301C | low16; consumer audit |
| 1028..1031 | Packed viewport, zoom and centre coordinates | packed halves/low16; reconcile MFC/session ownership |
| 1032..1034 |004B20C4,004B39DC,004B50E0 |32,low16,low16; census/feedback consumers |
| 1036..1038 | Three feedback values | low16 each; native producer and consumer scales |
| 1040..1043 |004B341C, last/active event, water predicate | low16,low16,32,low16; domain consumers |

Already retained groups include clock inputs, treasury/bonds/accounts, settings,
population/scan/RCI inputs, demographics, industry records, building tile counts,
weather, statistics totals, availability and the message-history arrays916..999.
XGRP and XLAB additionally have runtime decoding and recovered initialization.
This audit does not classify unknown loaded fields as unused or replace them with
zero. Raw MISC remains preserved, but raw preservation alone does not complete
typed runtime ownership.

Beyond these saved fields, M1-07 still needs the complete post-load initialization
contract. Initial utilities, scratch provenance, sector totals and other derived
state must follow the native ordering and later research gates. Graph maxima,
availability refresh and explicit building recount do not stand in for that whole
sequence. Optional ancillary chunk interpretation remains assigned to M1-08/09
and the relevant simulation passes; retention alone does not establish defaults.
