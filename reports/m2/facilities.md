# M2-17 facility placement

Menu 136 supplies the command IDs and labels. The demo dispatches these
choices at `00432A85`. Placement at `0043391C` uses the site check at
`004342F7`, the size and cost tables at `004C3AA0` and `004C3B78`, and
the rotated corner markers at `004C3F08`. Sizes below are square side
lengths in tiles. XBLD values are hexadecimal.

| Slot | Command | Choice | XBLD | Side | Cost |
|---|---|---|---|---|---|
| 5 | 32845 | Mayor's House | F3 | 2 | Free |
| 5 | 32846 | City Hall | D0 | 3 | Free |
| 5 | 32847 | Statue | DB | 1 | Free |
| 5 | 32848 | Braun Llama Dome | FF | 4 | Free |
| 5 | 32849 | Arcologies / Plymouth | FB | 4 | $100,000 |
| 5 | 32849 | Arcologies / Forest | FC | 4 | $120,000 |
| 5 | 32849 | Arcologies / Darco | FD | 4 | $150,000 |
| 5 | 32849 | Arcologies / Launch | FE | 4 | $200,000 |
| 6 | 32857 | Bus Depot | EC | 2 | $250 |
| 7 | 32860 | Rail Depot | ED | 2 | $500 |
| 7 | 32861 | Sub Station | E9 | 1 | $250 |
| 8 | 32863 | Seaport | Zone 9 | Area | $150/tile |
| 8 | 32864 | Airport | Zone 8 | Area | $250/tile |
| 12 | 32871 | School | D6 | 3 | $250 |
| 12 | 32872 | College | D9 | 4 | $1,000 |
| 12 | 32873 | Library | F5 | 2 | $500 |
| 12 | 32874 | Museum | D4 | 3 | $1,000 |
| 13 | 32875 | Police | D2 | 3 | $500 |
| 13 | 32876 | Fire Station | D3 | 3 | $500 |
| 13 | 32877 | Hospital | D1 | 3 | $500 |
| 13 | 32878 | Prison | D8 | 4 | $3,000 |
| 14 | 32879 | Small Park | 0D | 1 | $20 |
| 14 | 32880 | Big Park | D5 | 3 | $150 |
| 14 | 32881 | Zoo | DA | 4 | $3,000 |
| 14 | 32882 | Stadium | D7 | 4 | $5,000 |
| 14 | 32883 | Marina | F8 | 3 | $1,000 |

Slot 8 goes through [zoning](zoning.md) at `0043C4B8`. Simulation growth
places the individual airport and seaport structures. Emergency dispatch
(32850 through 32852) belongs to M2-21.

## Placement and side effects

- The preview and commit use the same footprint check. Large sites start
  one tile northwest of the pick. Multi-tile buildings leave the outer
  border clear. Dry cells require flat terrain. A marina needs one to
  eight wet cells and preserves water. Military land, existing parks
  and occupied structures block placement. Prisons can face opposition.
- The session checks availability and funds before publishing edits.
  A successful reward consumes its bit and refreshes the document's
  palettes (`004353DD`). Unlocked arcologies remain available for reuse.
- `0043F82F` and `00440501` create XTXT references to XMIC records.
  Depots, subway stations, big parks, museums, libraries and marinas use
  shared records. Individual records start at slot 10. City Hall, police
  and fire use the annual population cap at `00441DC9`. Schools, colleges,
  hospitals, police and fire increment their departmental counts.
- Sub stations write XUND 35 and repair neighboring subway links.
  Rail depots request a nearby train when transport state is available
  (`004455C4`).
- Stadium construction is implemented. The team naming prompt (template
  190, called from `0043391C` after registration) remains open for the
  dialog review.

## Verification

`Placement` uses controlled DEMOCITY sites for costs, all four corner
orientations, availability, occupied footprints, markers, departmental
counts, shoreline checks and port zoning. `SpecialZonePlacement` and
`PortGrowth` cover simulation placement. `LaunchSmoke` checks a private
park preview, a single charge, matching rendered frames and removal of a
consumed statue from both palettes.
