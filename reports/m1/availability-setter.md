# General feature availability setter

`SetAvailabilityFeature` implements numeric004353DD for every signed16 feature
and raw32 enabled value. `RefreshAvailability` now calls it for(4,1), replacing
the earlier specialized bit4 implementation without changing existing native
output fingerprints.

Only exact feature4 receives the signed milestone>=6/nonzero group-count gate.
Other values, including36 and−28, bypass that gate even though their x86 shift
count aliases bit4. Bit position is low5 bits; enabled==0 clears the bit and
every other32-bit value sets it. Other masks/metadata are unchanged. No external
table or RNG input is required.

## Request order and visible mask

Disabling first requests00406D68(frame,21), then00406D93(frame). A zero/nonzero
transition of the whole mask requests00406D3C(frame,5), for either direction.
Only then does the setter write mask5 and request00406D93 again. Enabling skips
the first two requests; gated feature4 emits none and does not write the mask.

Returned events retain mask5 at each outgoing request. Clearing the sole bit0
produces Selection21(old1), Menu(old1), Mark5(old1), Menu(new0). A frontend can
preserve the first pre-write menu's visibility rather than treating every event
as observing the final mask. Only the first `count` entries are active.

Selection21 is an explicit frontend operation, not merely a menu repaint.
00406D68 clears a toolbar item and invokes0041C0B8 with selection21. That path
selects frontend mode0B/submode11, updates status and calls the audio helper.
These GUI/tool/audio responsibilities belong to the frontend consumer and its
live state; this numeric API neither silently performs nor discards them.
The native capture adapts this request boundary and does not claim its
transitive callbacks execute. Enable-only milestone/full-refresh paths do not
reach Selection21. Broader frontend callback integration remains open.

## Direct native evidence

`tools/probe_win32_availability_setter.py` executes complete004353DD through
RET00435465 from the pinned executable identified in `monthly-callback.md`.
Only the three frontend request roots are adapted, with checked object,
argument and return address. Guards cover code/write ranges, returned stack and
preserved EBP/EBX/ESI/EDI. The feature DWORD's high half is poisoned to verify
the original consumes its low16 argument.

There are1296 repeated cases:72 feature IDs (0..63 plus signed extremes and
negative aliases), four old-mask patterns and four enabled values, followed by
144 exact-feature4 milestone/group/mask/enable combinations. Gate fixtures
include signed milestonesFFFF/8000/7FFF and groupFFFF, which remains nonzero
under the native word test. C++ compares raw group bits when asserting metadata
preservation.

Each25-byte output packs final mask5u32, event countu8 and four(kindu8,mask5u32)
slots, little endian. There are81 independent grouped FNV1a checks, each covering
16 whole native packets. Combined native FNV is `A82C25B2`;50 distinct native
instructions execute. Existing load/unlock/monthly/phase21 references remain
unchanged after full-refresh reuse. Original bytes and output packets stay
ignored under `work/m1/availability-setter-native`.

```powershell
python tools/probe_win32_availability_setter.py --exe work/win95/simdemo.exe --out work/m1/availability-setter-native
ctest --test-dir build -C Debug -R '^(AvailabilitySetter|Unlocks)$' --output-on-failure
```

The generic setter and all1296 comparisons run without original assets. This
is a phase22 prerequisite; milestone/terminal composition, decision continuation
and frontend event consumption remain required before that phase is enabled.

All41 CTests pass in Debug and Release; asset-free AvailabilitySetter and Unlocks
checks pass. Fresh-context review on the same tier found no issue in the
numeric setter, refresh reuse, argument fixtures or native request-boundary probe.
