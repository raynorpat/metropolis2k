# Loaded demographic summary bindings

The saved-field loader at `004282B2..004282CC` establishes these owners:

| Saved word | Native address | Runtime field | Cohort source |
| --- | --- | --- | --- |
| MISC18 | `004B4010` | `selectedSupportAverageB` | `supportTotalB` at `004B3670` |
| MISC19 | `004B50B4` | `selectedSupportAverageA` | `supportTotalA` at `004B20BC` |

The loader was correct. Industry, cohort evolution and advisories had reversed
runtime field references, while their isolated synthetic fixtures reproduced
the same reversal. Correcting both references and fixture bindings preserves
the independent original-executable fingerprints. Cohort and demographic
capture packets retain their native address order: 50B4/A, then4010/B.
History already used the correct physical owners: graph10 reads4010/B and
graph11 reads50B4/A. Its implementation and fixtures remain unchanged.

`LoadedSummaryBindings` in the advisory test loads distinct MISC18=60 and
MISC19=80, supplies the remaining native profile1 inputs, and checks original
fingerprint `386FD8E3`. This failed before the consumer correction and passes
afterward. It covers the load-to-consumer boundary that the isolated fixtures
missed. No saved format, native oracle bytes, or original assets changed.

This correction precedes composition of the complete `00458959` callback;
it does not close the remaining phase21 or M1 integration gates.

Validation: all37 CTests pass in Debug and Release; the four affected
Industry/Cohorts/Demographics/Advisories suites also pass in the asset-free
build. A fresh-context reviewer independently checked pinned native graph
owners and the other probe fixtures; the history exception was retained.
