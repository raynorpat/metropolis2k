# Phase24 callback and status-refresh audit

The original phase24 case in0040EB0F orders toolbar refresh00407FB7,
selectorF6 wrapper0040FE03, selector9D wrapper0040FE57, then004623EE.
Inside004623EE, city advice precedes status refresh00477406, which precedes
event selection. The callback order must survive session publication.

## Toolbar and neighboring-city window

00407FB7 calls0041D0FF on mainframe+198. When control+B8 is zero, it
invalidates rectangle(66,256,92,320), then validates(66,280,94,297).
It does not call UpdateWindow. SelectorF6 also only invalidates; its deferred
minimap paint can write statistics mode004B3004, as documented in the phase23
audit. Neither deferred callback should be executed as an extra numeric pass.

Selector9D reaches0045C7BC on mainframe+D0. If child+48 is nonzero, it
invalidates the full client area without erasing and calls UpdateWindow.
Vtable004C2A10's message-map getter returns004C2940; its WM_PAINT thunk
resolves to0045C82A. The constructor/selector association is source-audited;
the persistent tool verifies the map and paint binding, not installation.

Paint0045C82A fills the dialog bitmap with80, draws the city and four rotated
neighbors, and formats names/populations into a device context. Helpers
0045CE07/0045CE8B choose population sprites and perform a clipped transparent
bitmap copy;0045D089 draws outlined name/population text. The inspected paths
write bitmap, device-context, stack/string and dialog presentation state. No
simulation-map, numeric-statistics or random-stream mutation was found.
Bitmap accessor00466050 also increments its object's access counter at+1C;
this presentation bookkeeping is another reason not to model painting as a no-op.

## Status refresh is not a pure read

00477406 receives application004B6A70 in ECX and argument0. Native instruction
00477421 stores ECX at[EBP-14]; the old decompilation's apparently uninitialized
owner is a lost-this artifact. The argument0/iconic-mainframe guard returns
before text work. Otherwise004239F4/004239AF read Control/Shift through
GetAsyncKeyState to select status categories17/16 or the current tool category.

The selected global CString at004B20C8+(category*12+index)*12 is passed to
0048FAD1 with minimum capacity80 and subsequently0048FB22(-1). This can allocate,
replace its buffer, and update length/terminator. Thus this callback must not be
described as globally side-effect-free. The numeric companion at004C3B78 is
formatted with00449E47/0044A23D, using the configured currency. Status field0
uses the selected text/value and treasury-dependent color. Field1 chooses the
application mode message, current advice, or active-event resource; field2
chooses weather text or clears it. These choices precede the new event draw.

0040777E forwards to the mainframe's embedded status bar at+F4.0047565B copies
text into fields+70/+7C/+88, stores colors+94/+98/+9C, and invalidates the
corresponding rectangle. It does not call UpdateWindow. Formatting and CString
helpers do not call either simulation PRNG. CRT formatting/tokenizer state and
allocator state are presentation/runtime effects, not simulation outputs.

## Contract and limits

For headless composition, preserve ordered toolbar/F6/9D/status intents and
retain the advice result available at the status step. Consuming a status intent
after committing the event tail must use that step's snapshot, rather than
reading changed event state. The UI adapter still owns strings, keyboard state,
stock-window dispatch and drawing. No pixel/text parity is claimed here.

This is a static source/native-binding audit, not exhaustive callback execution.
It assumes stock vtables/controls, valid nonaliasing buffers, normal allocation
and GDI returns, and no custom/reentrant window procedure that mutates simulation
memory. Session phase24 remains gated until transactional composition exists.

`tools/audit_win32_phase24_callbacks.py` verifies the pinned PE identity, the
neighbor paint binding and saved status owner, and emits hashes for eight
inspected spans. Hashes identify inspected bytes; they do not prove purity.

The audit passes against the supplied original. A negative control replaces the
WM_PAINT handler with the close-handler thunk in an ignored PE copy, with the
identity guard deliberately adjusted for that diagnostic; the binding check
rejects it. Python compilation and whitespace checks pass. No C++ behavior is
changed by this audit, so the preceding61-test Debug/Release baseline was not
rerun for documentation/tooling alone.
A fresh-context adversarial review found no correctness issues in this scope.
