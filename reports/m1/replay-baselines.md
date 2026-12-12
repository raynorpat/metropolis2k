# Demo simulation replay

[Captured month and year summaries](demo-evidence.json) retain artifact and
configuration hashes, build and contract identity, final RNG and layer summaries.
They omit the encoded city payload. The capture used a trace limit of 64.
The automated check uses zero and compares gameplay independently of tracing.

Run DemoSimulation in an asset-backed build and SimulationEvolution in Release.
Both launch fresh processes on DEMOCITY.SC2, using seeds 1/1/1, explicit
growth root cost 0, no decision script, zero retained trace entries and the
canonical-headless-v1 policy. No decision was requested. The root byte is a
controlled experiment input. Its original uninitialized value remains unknown.

| Ticks | Population | Treasury | Power capacity | Water supply | Release seconds per run |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 9,330 | 967,006 | 704 | 1,289 | 0.049 |
| 25 | 9,550 | 967,006 | 704 | 1,289 | 0.087–0.162 |
| 300 | 10,300 | 967,281 | 704 | 1,478 | 0.347–0.359 |
| 3,000 | 9,710 | 969,722 | 704 | 1,181 | 1.852–1.988 |
| 30,000 | 9,980 | 985,694 | 704 | 1,424 | 20.825–21.320 |

Each positive duration completed twice and compared equal using --compare.
The table describes observations. The test independently requires full counts,
calendar progression from step 9610, changed buildings and statistical maps,
consistent land value, crime and pollution sums, nonzero utilities and population,
changed annual treasury and zoning, no retained bindings and unchanged sources.
The month left zoning unchanged. Report filenames differ across repeats and are
excluded from semantic equality. These results establish repeatability under
the declared profile. A full original-executable trajectory with equivalent
scratch state and callbacks has not been established.
