# Build and verification

Use the standard CMake target with an installed FLTK 1.4.5. No configure-time fetch,
framework or CSS dependency is added. Source and installed consumers compile the
same public fixture; generated builds, PNG proofs and CMake cache belong under build/.

Native tests run sequentially on a display. They use synthetic colors/windows and
explicit output paths; no system clipboard, user documents, preferences or network
is read. Palette tests qualify silent setters/filtering, contrast reference, explicit
automatic, invalid input, real popup Escape/commit, Button callbacks, More colors
and anchor deletion. Modal tests inspect actual 0-255 valuators, invalid/valid hex,
exact white/black through keyboard and native pointer-coordinate injection, private
cancel and confirmed RGB. Standard/custom/light/dark captures are emitted for review.

The RGB editor reuses Fl_Color_Chooser's existing numeric children/callbacks and
conversion functions. Its seven-child FLTK 1.4.5 composition is checked before
arranging those children. Native radial hue/value views and mode control are hidden;
the new private rectangular plane and hue strip replace only those interactions.
Numeric inputs remain parented to Fl_Color_Chooser because their callbacks rely on
that relationship. A changed upstream layout fails with a clear error rather than
silently reparenting fields incorrectly. Qualify new FLTK versions explicitly.

Standard swatches are generated HSV samples plus a grayscale row, not Word's exact
palette. Text profile shades are resolved RGB, not document theme roles. ICC profiles,
wide gamut, automatic theme-derived document colors, persistent brush highlighting,
screen-reader and non-Windows qualification remain open.

Host colors use ordinary FLTK palette globals; hosts choose their scheme. Typelior
applies fltk-css's flat native scheme separately, preserving this component's standalone
use and LGPL-2.0-only WITH FLTK-exception license.

## Modal popup ownership

The popup explicitly calls set_modal before show, matching FLTK 1.4.5's
own menu-window construction. Fl_Menu_Window alone does not set that flag. On
Windows it supplies transient ownership through FLTK's native driver, keeps the
popup above the active dialog and permits its editable/list controls to receive
focus. Hide restores the preceding modal through FLTK; scoped focus/grab cleanup
still runs on cancel, exceptions and anchor teardown. No global topmost flag,
platform-specific production code or new public API is introduced.

A synthetic large modal parent opens the actual popup. The fixture checks
active modal identity, Windows GW_OWNER and native stacking order after explicitly
raising the parent with SetWindowPos. The popup must remain above its owner; close
must restore that owner and release the grab. This tests the reported occlusion
bug, which a capture of the popup alone cannot establish. No desktop screenshot,
physical pointer movement or user document is involved.

## Palette repaint/cancellation patch, 0.1.2

Rectangular swatches clear their old outline before painting; honeycomb polygons
keep their existing overlap-aware drawing. The popup retains ordinary outside
press handling and additionally detects a lost FLTK grab/native Windows capture
inside its existing bounded wait loop. Cancellation remains silent. No public
API, document dependency, global hook or persistent state is introduced.

Native tests preserve the original failing hover/capture-loss cases and rerun
unchanged modal, RGB255/hex, focus, callback and anchor-lifetime checks. The installed
consumer runs the same contracts; source native proof PNGs include the unchanged
honeycomb editor for visual review. See adjacent source/test designs for scope.

## Routed hover follow-up, 0.1.3

The prior direct ENTER/LEAVE check did not qualify real grabbed-menu motion. FLTK
1.4.5 Fl::belowmouse explicitly returns without dispatching leaves while a grab
is active. The shared private update_hover helper resolves hover by coordinates
after group dispatch, clearing prior tiles/actions, including in gaps/outside.
The Standard page uses a paintable group to restore damaged hex backgrounds and
intersecting neighbors together; damage is bounded, not an application refresh.

Native tests settle the actual mapped HWND before capturing and force its drawing
context current. WM_MOUSEMOVE traverses the real driver and groups without moving
the system pointer. With original 0.1.2 production code all three routes fail;
with 0.1.3 all 70/138/15 tile routes restore exact pixels. The installed consumer
runs the same checks. This corrects the earlier incomplete hover qualification;
Windows native/display scope applies, with no cross-platform claim.
