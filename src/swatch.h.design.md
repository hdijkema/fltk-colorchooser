# Native RGB swatches and action rows

Swatch retains Fl_Button's focus/press/callback handling while painting actual RGB
rectangles or hexagons. Hover/selection/focus are presentation metadata; Enter commits
the focused tile and ordinary Space remains native. Hexagonal hit testing rejects
empty corners. Filtered colors dim/cross out; passive New/Current samples explicitly
retain their real color. Native parent ownership applies to every tile.

Action paints full-width automatic/no-color/More rows with a theme-derived hover,
focus, optional chip and native button callback. The no-color chip's black slash
remains visible in either UI palette. Palette callbacks own selection semantics;
these controls retain no document state. Draw functions use FLTK primitives and
reset line style after custom borders. Theme-independent document colors remain
separate from native chrome colors.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.

## Rectangular hover repaint (0.1.2)

Rectangular Swatch::draw first fills its complete widget background, then paints
RGB and the current thin/thick border. A thick hover outline extends beyond the
following thin outline, so redrawing only the inner color and thin border left
blue pixels behind. Local enter/leave paints must now reproduce the exact initial
tile pixels without a whole-window repaint. Hover never commits or changes RGB.
The honeycomb path retains polygon-only drawing: adjacent hexagons overlap their
bounding rectangles, so clearing those rectangles would erase neighboring colors.

## Coordinate-owned hover and overlapping hex repaint (0.1.3)

FLTK freezes belowmouse while Fl::grab is active: entering a grabbed menu tile
does not produce a matching FL_LEAVE when moving onward. update_hover therefore
resolves at most one eligible, visible tile/action from current coordinates after
native group dispatch. Recursive reverse child order matches FLTK stacking; gaps,
outside points, hidden/disabled controls and leave/hide clear old hover state.
No global or borrowed hover pointer survives an event, and browsing never commits.
Palette, Popup and the private standard-page SwatchGroup call this same helper.

Swatch::repaint damages the hexagon's bounding box plus two logical pixels on
each side through its parent, with FL_DAMAGE_ALL. SwatchGroup has a flat background;
FLTK clips the parent/background/neighbor repaint to the damaged window region.
This removes the outer half of the previous thick stroke without clearing a
neighbor's overlapping rectangle. Rectangular tiles still clear themselves.
Draft selection and native focus/press changes use the same hex repaint path.
This is component-private implementation: public API and widget ownership stay
unchanged. Native routed tests cover all 70 text, 15 highlight and 138 standard
tiles and compare exact restored physical pixels after returning to an empty gap.
