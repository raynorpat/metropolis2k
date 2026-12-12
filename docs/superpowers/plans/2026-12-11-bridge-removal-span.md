# Bridge removal span body

Driver: dev-test-driven, inline under approved M1. Doubt:yes.

Reconstruct complete0044A706..exclusive0044AAA4: one already-admitted bridge
span, before the parent advances its chain coordinates. Parent selection,
backward/forward traversal, endpoint terrain calls, animation prepare/cleanup,
sound, timer wait and common redraw remain required for full chain removal.

- [x] Capture actual span body with real0042E439/00443C05,00435488,CRT and
  0044C28C. Only active view, graphics/invalidation and CRT TLS are adapters.
  Bind native cached size, classifier, zoom scalars and coordinates explicitly.
  Four fills; guard code/write domains, frame, full plane/count output and
  ordered dirty calls/sprite/invalidation/mutation events.
- [x] Add red integration BridgeRemovalSpan tests. Size1 or2, size2 cached
  classifier13..16. Dirty root then the other three corners only if size2
  classifier<15, all before drawing/mutation. Animated root draws CRT twice;
  size2 reuses sprite/height and draws CRT once for each other flip. Root is
  removed between first sprite and other three. Then remove other corners in
  (x,y+1),(x+1,y+1),(x+1,y) order. Each writer precedes XZON&0F and XBIT&FD.
- [x] Implement atomic helper with full tile-dirty composition and ordered
  effects. Lazy resources and failed reached checks preserve all public owners,
  RNG/runtime and prior effects. Preserve unrelated owner storage identities.
  Raw signed-word coordinate wrap/clip is retained. Animated root must be owned
  because native reads ALTM there. Receiver zoom validation is lazy to animation.
- [x] Independent review, focused/asset-free/full Debug/Release checks,
  evidence/main M1 updates and owned-file commit.

No table extraction is added. Source XTXT metadata is read only for dirty
geometry; removal body does not run general footprint metadata cleanup. It
clears XBIT02 only, not power/water bits. Cached receiver scale differs from
live active zoom used by sprite dirty width and current origin offsets.
