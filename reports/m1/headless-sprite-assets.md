# Leased sprite inputs for the headless host

M1-12 Task3 now has sprite-bank decoding and metric import from the exact bytes
held by ProtectedReportInputs. The callback host itself remains open.

SpriteBank::LoadBytes exposes the existing private parser with the same guarded
failure result, retaining no references to the input. The path-based Load method
and format parser are unchanged. The new buffer test decodes a synthetic image,
replaces its source bytes, and checks the independently specified decoded pixels
and mask. Malformed input returns an empty failure result.

LoadHeadlessSpriteAssets takes a lease and three explicit indices for SPECIAL,
LARGE and SMALLMED. It reads each original handle, hashes and decodes that same
owned byte buffer, then calls the existing BuildSpriteMetrics in original import
order. It returns owned1500-slot metrics and the three canonical artifact-role
hashes. Raster banks and source buffers are released after import; there are no
path reopens, retained source pointers, simulation PRNG calls or partial success
results. Unfilled dimensions remain unknown rather than fabricated zero sizes.

## Independent witnesses

Synthetic leased slots are deliberately permuted. ID7 occurs in all three banks
with widths1/2/3, while ID8 occurs only in SPECIAL and LARGE. Expected widths3/2
pin both overwrite boundaries. Review found that the first version's one shared
ID could mask a SPECIAL/LARGE swap; the additional ID closes that gap. Temporarily
swapping those two arguments made the test fail specifically at ID8.width==2;
the correct call was restored before final builds. No production test hook is
retained. Python struct/hashlib independently assembled the fixture raw hashes.

The supplied Win95 banks additionally pass through the leased pipeline and match
the existing [native metadata import oracle](sprite-metrics.md): metric packet
hash8759be8a with1448 known slots. Their raw input identities, calculated with
Python hashlib independently of the C++ component, are:

| Artifact role | SHA-256 |
| --- | --- |
| sprites-special | c1d4e4d8a2d18ab96a46c9d1ee24c0ca02e1ec7a2f03588e6db61ba3bd101a25 |
| sprites-large |82855409f35f0ead2118b6de5961a5576086601eededb391a2d504b8b050404a |
| sprites-smallmed | d9a24ba5168b2eb10100acc63848122bf6cb508d1611c04d67b86067b54bf686 |

Only hashes and synthetic fixture bytes are tracked, never original assets.
Tests also reject an invalid lease index, a malformed final bank and an imported
ID outside the native1500-slot table. A previous returned asset bundle stays
unchanged after a later failed import. Asset-free testing executes the synthetic
pipeline; it does not claim to load absent original banks.

## Verification and scope

Tests first failed at the missing LoadBytes method and then at the absent leased
component header. Fresh review has no remaining findings after the strengthened
precedence fixture; the reviewer independently reproduced its three hashes.

| Focused CTest scope | Result |
| --- | --- |
| Debug: SpriteBank, SpriteMetrics, Render, MapRenderer, MapNavigation, HeadlessSpriteAssets |6/6,2.25s |
| Release: same checks |6/6,2.17s |
| Separate asset-free Debug: same checks |6/6,9.54s |

Each CTest followed a successful build. Main-build configurations ran sequentially.
This slice adds a parser entry point and input component, with no numerical pass
or legacy path-load behavior change. Callback ownership/effect handling, full
host configuration, CLI execution and live acceptance remain later gates. The
prior full116-test suites for the scratch policy are not misrepresented as a
full117-test run of this subsequent input-only change.
