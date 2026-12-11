# Growth transport traversal

Parent:M1-36/37 and2026-12-11-growth-access.md. Driver:dev-test-driven.

Implement complete00448E20, including the14 traversal modes, random direction
order, bounded path/backtracking, traffic saturation and utility counter updates.
Do not replace it with the nearby-access predicate or a conventional BFS.

1. Native capture executes the full function, actual offset initializer, point
   stack helpers and CRT. Only CRT TLS access supplies a pointer. Guard code,
   stack/global/traffic writes and instruction bounds. Inputs include complete
   maps, rules, counters and CRT state. Compare gameplay outputs and streams;
   native queue contents/indices are ephemeral scratch, not published model state.
2. Recover the root backtracking cost byte:00449952 reads[EBP-624] after returning
   to depth1, but00448F11..00448F41 does not initialize it. Capture varied stack
   fills and expose this byte as a required explicit input to the core; never
   silently infer zero. Record caller-stack recovery as a live integration gate.
3. Red native-reference C++ tests; implement an atomic FindGrowthTransport helper
   with supplied tables/maps/root byte. Preserve fixed24 start order, all modes,
   directional masks, byte cost restoration, conditional draws and path-only
   traffic/counter publication. Model the511-in512 ring, including moved head
   after backtracking. Reject the first push to depth513, missing layers/resources and paths outside
   verified stack bounds without publishing city/counters/RNG or result.
4. Fresh-context review, focused/native/asset-free and full Debug/Release checks,
   evidence update and commit. Then connect candidate selection/mutations and
   recover the actual caller's scratch policy before enabling the live scan.

Tables are explicit inputs, as with other numeric kernels. A verified original
provider is required before Session scheduling; no synthetic default in production.
The path workspace is ephemeral to this search, whose native start clears queue
indices. This slice does not claim complete growth or live M1 acceptance.

Implemented: complete14-mode core, native back-pop/peek queue operations,
explicit root byte, atomic input/capacity rejection and verified original rules
provider.404 profiles compare full gameplay packets across four independent
stack fills; all14 modes and224 zone combinations are covered. Native capacity
controls stop before depth513, while depth512 and backtracking retain ring-head
eviction. See reports/m1/growth-transport.md for final review and verification.
Next: growth class/state weighting and selection, followed by actual footprint,
decline and maintenance transitions; recover real caller scratch before live use.
