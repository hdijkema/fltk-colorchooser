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
