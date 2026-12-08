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
