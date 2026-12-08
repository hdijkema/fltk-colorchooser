# Native value, popup and editor contracts

Synthetic controls qualify silent setters/filtering, contrast reference, explicit
automatic, invalid values and exactly one commit. Real popup event loops exercise
Escape, swatches, Button Space/open, cancellation, More colors and anchor deletion.

The modal probe uses actual native byte valuators and hex callbacks. It verifies
0-255 ranges, malformed/valid hex, exact white/black through Home/End and scoped
native mouse-coordinate injection at the plane's corner/bottom. Cancel discards
private edits; OK returns explicit RGB. Timed probes retry for native readiness and
are removed before their stack contexts die. No physical input or clipboard is used.

Explicit build output paths receive Standard/Custom/palette PNGs for visual review.
The installed consumer compiles this same source against exported headers/target.
Windows/display behavior is qualified; this is not a cross-platform, accessibility,
color-management or performance benchmark.

The fixture additionally verifies palette/editor nesting inside an existing modal parent and restoration of construction/focus after an injected translator exception.

## Native modal stacking regression

A synthetic large modal parent opens the actual popup. The fixture checks
active modal identity, Windows GW_OWNER and native stacking order after explicitly
raising the parent with SetWindowPos. The popup must remain above its owner; close
must restore that owner and release the grab. This tests the reported occlusion
bug, which a capture of the popup alone cannot establish. No desktop screenshot,
physical pointer movement or user document is involved.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.

## Hover and cancellation regression (0.1.2)

check_hover captures a settled test-owned window, sends enter/leave to two real
rectangular palette tiles and compares the tile's physical RGB bytes before and
after local painting. The old implementation fails "Leaving a color swatch
retained hover border pixels"; no pixel tolerance or full redraw hides the defect.
Existing callback-count and automatic-selection checks guard silent browsing.

DismissProbe posts Windows down/up messages to an unoccupied point in the owned
parent outside the popup, exercising native coordinate translation and routing.
A separate Windows probe releases capture while the popup is open. An Escape
watchdog bounds a failed test and marks it as failure, not successful dismissal.
The old loop fails "Native capture loss left the color popup open". Successful
cancellation preserves the button's color/callback count and releases its grab.
No physical pointer movement, external window, user document or clipboard is used.
The same contracts run in the standalone installed consumer.

## Actual routed hover regression (0.1.3)

The 0.1.2 direct ENTER/LEAVE test covered rectangular stroke erasure, but failed
to represent grabbed FLTK dispatch and honeycomb overlap. check_hover_route now
settles native show/paint messages first (UpdateWindow on Windows), moves through
every actual tile via WM_MOUSEMOVE sent only to the fixture's own HWND, then
returns to a gap. It compares all physical RGB bytes before and after without
a full repaint between visits. window.make_current before capture avoids reading
a stale graphics context from another native window. Source and installed runs
cover grabbed text/highlight and the ungrabbed Standard editor, verify unchanged
public palette values, and retain before/moving/after PNGs. No system pointer,
clipboard, external window or user document is manipulated.

A controlled build of the original 0.1.2 production sources with this test fails
all three routes: 70 text, 138 standard and 15 highlight tiles retain hover ink.
The 0.1.3 implementation restores exact original pixels on all three. Existing
outside-press/capture-loss, nested-modal, keyboard, RGB/hex and callback tests remain.

The route also requires visible hover feedback, crosses the separate More colors
action and outer window coordinates, and then checks exact restoration in a gap.
The current native display is 125%; this is not a full DPI/device campaign.
