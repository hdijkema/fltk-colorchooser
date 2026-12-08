# Anchored popup and native menu-arrow control

choose validates values, tracks anchor/focus/grab and fits the appropriate palette
under the anchor or above it when needed. A native menu window handles Escape and
outside presses. Swatches set a result; More sets a separate action. A bounded
50 ms loop observes hiding, deactivation or destruction without physical input.
Focus/grab are restored before a further edit dialog opens, including exception
paths. Prior construction group restoration is separately scoped/tracked.

Button keeps Fl_Menu_Button drawing but specializes its event handling for a
palette rather than a menu item list. Press, Space/Enter and Alt+Down call open;
cancel/setters are silent. open tracks itself through nested waits and invokes
one host callback only on confirmation, with no later access. This permits host
teardown during browsing or callback. UI profile, contrast and translator belong
to this control; authored data remains the host's responsibility.

Initial keyboard focus follows the current swatch or automatic/no-color action rather than the contrast filter. FocusRestore handles exceptional exits without masking their error.

## Modal dropdown ownership

The popup explicitly calls set_modal before show, matching FLTK 1.4.5's
own menu-window construction. Fl_Menu_Window alone does not set that flag. On
Windows it supplies transient ownership through FLTK's native driver, keeps the
popup above the active dialog and permits its editable/list controls to receive
focus. Hide restores the preceding modal through FLTK; scoped focus/grab cleanup
still runs on cancel, exceptions and anchor teardown. No global topmost flag,
platform-specific production code or new public API is introduced.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.

## Cancellation after lost capture (0.1.2)

The existing outside-press handler cancels ordinary clicks beyond the popup. The
bounded choose loop now also cancels when its FLTK grab is lost; on Windows it
checks that the GUI thread still has native mouse capture (GetCapture). Windows
can release capture before an outside click reaches this application, leaving
the old loop waiting with a visible popup and no event to dismiss it. The check
runs after the existing 50 ms wait and never converts cancellation into a color
commit. Existing tracked anchor, prior grab, modal and focus restoration remains
the only teardown path. More colors and confirmed choices retain their actions.

This adds one guarded Win32 capture query through FLTK's existing platform header,
not a global system hook or a desktop input listener. Other platforms retain the
FLTK-grab guard and their existing native outside-click behavior; they have not
been qualified by this Windows campaign.

## Grabbed hover ownership (0.1.3)

After native menu dispatch, Popup::handle calls detail::update_hover over its
children, including the nested Palette and separate More colors action. This
clears old hover even when the pointer leaves Palette for the action or moves
outside the popup without clicking. FLTK's frozen belowmouse under grab is not
used as authoritative hover state. Cancellation/ownership behavior is unchanged.
