# Phase23 enclosing callback audit

This audit identifies the MFC callbacks around the recovered numeric frames.
It does not enable phase23 or claim full UI/pixel parity. The supplied original
`simdemo.exe` has SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

## Dispatch and bindings

The phase23 case in0040EB0F calls document00497662 with senderNULL, hint2 and
objectNULL, then wrappers0040FE18/2D/42 select80/A0/98 in that order. The document
walks its registered views in order and invokes their virtual+98 update method.
The main view's0040AEB7 checks application gate004B6B6C. When unblocked, hint2
calls0042D4E5 and then UpdateWindow on that view. A successful redraw itself
invokes wrapper0040FE03, selectingF6, before returning to the view update.

The binary's actual virtual/message-map bindings are:

| Selector | Main-frame child | Vtable | DDX target after thunk | WM_PAINT target after thunk |
|---|---|---|---|---|
|80|+C8|004C2D58|0045D9A1|0045DCF5|
|A0|+D4|004C35A8|004613A4|004614F8|
|98|+C4|004C3268|0045F04D|0045F4BC|
|F6|+CC|004C6150|004730D7|0047533F|

`tools/audit_win32_phase23_callbacks.py` checks the listed vtables' DDX,
message-map and paint targets from the PE and emits hashes of inspected code
spans. Selector/child associations are source-audited metadata in this tool;
it does not check constructor installation of each vtable. It also checks the main view vtable,
inherited paint and virtual preparation/draw methods. This is a static binding
check, not native callback execution. A negative control changed the graph DDX
slot to its paint thunk in an ignored temporary copy, with the identity guard
deliberately adjusted for that diagnostic; the binding check rejected it.

## Immediate panel callbacks

Selector80 reaches0045DC1E. If child+48 is nonzero, it obtains control121's
rectangle, converts it to client coordinates, forces top0, invalidates it,
sets child+4C to1, and calls UpdateWindow. Its paint0045DCF5 reads city statistics
into local chart data and clears child+4C. Its visible writes and helpers concern
dialog, local/string, GDI and bitmap state; no city/label or PRNG mutation was
found in the inspected normal paths.

SelectorA0 reaches0046148C. If child+5C is nonzero, it invalidates global rectangle
004B1FE0 and calls UpdateWindow. Paint004614F8 derives local chart values from
industry data, updates the dialog's scale at+68, and draws. It does not publish
the local values into simulation statistics. Inspected formatting/resource
helpers0042395B/00423B70 and bitmap helpers likewise do not draw random values.

Selector98 reaches0045F420, the history-graph dialog. If child+48 is nonzero,
it calls UpdateData(TRUE), unions child rectangles+50/+60, invalidates and calls
UpdateWindow. Its live virtual+54 slot contains thunk0040156E, which resolves
to0045F04D. Sixteen0049C2DE checkbox bindings use dialog fields+80..BC;0049C349
binds the radio selection at+C0. Save/validate mode reads stock control messages
into those object fields. The radio helper initializes the selection to-1 before
enumerating the group; load mode can clamp invalid checkbox values and send
control updates. Neither mode is an arbitrary simulation-state setter.

Graph paint0045F4BC calls thunk00401758, resolving to0046039A. That helper
rebuilds the dialog's dword mask at+4C (including byte+4D operations), then
painting reads graph history/maxima to draw the selected series. The mask is
dialog state, not a write to graph-history or graph-maxima owners. The earlier
assumption that this was a tax-panel update was incorrect; the DDX and paint
bindings identify a history graph.

These immediate callback conclusions assume stock vtables and controls,
valid nonaliasing backing buffers, normally returning allocation/GDI operations,
and no arbitrary custom/reentrant window procedure that mutates simulation
memory during SendMessage or UpdateWindow. They are a source/binary audit,
not exhaustive execution of every MFC/GDI branch or fault path.

## Deferred minimap consequence

F6 reaches0047323C; child+D8 gates00473225, which invalidates child+E4 without
UpdateWindow. Its paint is deferred. WM_PAINT0047533F calls004733D1, which resets
global004B3004 (the statistics-view mode) and assigns modes according to its
selected minimap display before drawing. Therefore an adapter must retain this
ordered presentation effect and expose the resulting live view mode to later
simulation attempts. Calling every callback a no-op would lose real behavior.
This audit does not independently prove every transitive minimap raster leaf.
There is no normal message pump in the immediate F6 invalidation wrapper.

## Main view's immediate repaint

Live vtable004BCD18's message map004BC210 inherits WM_PAINT00497E79 from map
004C9B78. Paint first invokes virtual+8C00498228 with null print-info, making
that helper a no-op, then invokes virtual+9C0040ADB6. The latter obtains the
client rectangle, updates the backing bitmap palette, optionally converts
backing pixels and blits/stretches the bitmap. Inspected bitmap helpers include
00466209/00466125,00466C74/00466CAE,0046704B,0046675F and004662C9. Erase helper
0040E163 also draws through the DC/backing bitmap.

These paths have GDI/bitmap consequences but do not repeat the entity/special
traversal. Numeric overlay helpers must remain tied to the scheduled redraw;
running them again from ordinary WM_PAINT would consume extra random draws.

## Integration requirements still open

The phase23 transaction must retain the document gate, ordered registered views,
resource initialization outcome, per-view numeric frame and F6 invalidation,
then the unconditional outer80/A0/98 callback requests. A blocked document update
suppresses its view work but does not suppress those outer requests. An empty
document view list is a distinct explicitly supplied state, not a default policy
for avoiding render-dependent random draws.

There is an additional view-binding constraint:00477937 returns global active
view004CE6F4. The outer redraw selects a surface root using the receiver's zoom,
whereas traversal/helper code can read that global active view. Existing numeric
frame APIs describe the matching receiver/current-view case. Multiple registered
views whose receiver/current-view states differ need an explicit representation
and verification before claiming full document traversal fidelity. Silently
equating all views to the active view would be incorrect.

The resource initializer004328ED allocates/prepares backing storage and may
show a one-time failure message. Graphics resource outcomes must remain explicit;
the callback audit does not establish arbitrary UI reentrancy behavior on that
failure path. Redraw setup/cleanup also writes rendering scratch, including
00429D06 clearing004B08EC and its clip rectangle. These are separate from city
maps, normalized labels and the special-marker dirty rectangle.

An independent read-only review confirmed the bounded immediate audit and the
minimap mode write. It identified the main-paint preparation call and bitmap
conversion path; both are reflected above. Static binding checks, the deliberate
binding negative control and Python compilation pass. No simulation implementation
changed in this increment, so the previously passing57-test suites were not rerun.

```powershell
python tools/audit_win32_phase23_callbacks.py --exe work/win95/simdemo.exe
```
