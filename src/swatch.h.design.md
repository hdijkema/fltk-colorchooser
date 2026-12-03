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
