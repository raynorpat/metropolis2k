# Road, rail and small-bridge growth-scan wear

Parent:M1-36/39,2026-12-10-m1-simulation.md. Driver:dev-test-driven.

Implement the complete zone0 road/rail/small-bridge paths of00429D26 through
0042AC67 with native feedback, funding and count-aware mutations. Keep the full
milestone open:highway/tunnel removal, ED/F8/entity callbacks, special-zone
placement and full scan composition remain next. No guessed replacement for
those paths and no phase3..18/live enablement.

1. Native entry probe, actual0046F668,00479D15 and00435488, with only view/TLS
   pointer adapters. Supply original accounts; verify all69 supported transport
   IDs, road-before-rail overlap, raw signed rates, feedback128 admission,
   coordinate parity, all bridge XBIT4 combinations and original four-cell order.
   Guard code/writes/frame and compare literal packets over four stack fills.
2. Red GrowthTransportWear test using native reference profiles plus asset-free
   controls. Add one API for the named paths. Invalid coordinates and unsupported
   zone0 IDs reject without publication; nonzero-zone/ID<1D no-ops require no
   resources or random draws. This is not a generic whole-scan substitute.
3. Feedback(128) precedes all funding checks. Road/rail use accounts10/13;
   bridge account11 preserves odd origins. Reuse MaintenanceFunding, consuming
   CRT only on DrawRequired. Ordinary decline always draws replacement1..4,
   calls the count-aware writer, then clears XBIT80 only at the origin. Bridge
   visits(x,y),(x+1,y),(x,y+1),(x+1,y+1), writes0 for XBIT4, otherwise draws1..4;
   it preserves flags/zones and retains neighbour zone7 counter semantics.
4. Fresh-context design/code/reference review, exact native hashes and draw
   states, full Debug/Release tests, evidence and commit. Doubt:yes. Existing
   tables suffice; asset-free execution must not skip numeric coverage.

The native3F..42 removal branch is shadowed by the earlier road predicate. Do
not invent an eligible route to that branch without counterevidence. Actual
highway removal remains part of the eventual complete wrapper and scan.

Design review verified the actual classifier over all227 IDs1D..FF:29 road,
27 rail,13 bridge,14 weather-sensitive removal and144 other, with no arrival
at the shadowed3F..42 removal block. Integration must preserve feedback ownership:
the future full wrapper must route first or transfer admission, never draw once
in the wrapper and again in this helper. All zone0 IDs>=1D advance feedback in
the original, including unsupported routes and odd bridge origins.

Completed:1248 native profiles over four stack fills agree on every gameplay
packet byte, ordered writer arguments and per-stream counts. Fifteen API controls
and the entire native matrix pass asset-free. All90 Debug/Release CTests pass;
no resource provider changes. Evidence:`reports/m1/growth-transport-wear.md`.
Continue the actual highway/removal, other non-RCI and special-zone paths before
full scan composition, live migration and M1 acceptance.
