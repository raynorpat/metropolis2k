# M5-06  Scenario play

In a full build, choose **Load Scenario** and select a file. The picker
shows the time limit, summary and optional picture. The document title
tracks the remaining months as phase 22 checks the objectives. A zero
deadline or a disaster target outside the 128 by 128 grid prevents launch.
A malformed picture falls back to the text brief.

Active scenarios cannot be saved. After a win, **Save** asks for a new
SC2 location. The game protects the source even if it has an SC2 extension.
The city keeps its buildings, calendar and economy. Its completed goals,
brief, picture and scenario template stay in the source. Only SCEN, the
two recognized TEXT record types, PICT and TMPL are excluded from the
city chunk count during scenario startup. Unknown city chunks still
block a potentially lossy save. Defeat stops the city.

## Verification

- CityFile exercises optional padding, picture scanlines, truncated image
  data, missing time, invalid coordinates and unknown chunk accounting.
- ScenarioPicker builds temporary files from DEMOCITY.SC2. It checks a
  detailed goal set, a zero deadline, a two-month loss and an immediate
  win at the first evaluation. It checks the result dialogs, save eligibility,
  exported data and resumed simulation, and compares all source files
  with their original bytes.
- Phase22Tail tests numeric goal comparisons separately. DemoLifecycle
  checks the demo restrictions and terminal events.

The [SC2K scenario format](https://github.com/OpenCity2k/SC2k-docs/blob/master/sc2%20file%20spec.md#pict)
informs the picture reader. It accepts bounded indexed rows with a trailing
byte and uses an approximate master-palette conversion. No retail SCN was
available to verify artwork, special colour mappings or disaster variants.
The existing warning for unsupported starting events remains in place.
