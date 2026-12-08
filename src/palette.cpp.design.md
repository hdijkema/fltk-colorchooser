# Palette profiles and selection

Data creates a compact 15-color highlight grid or text profile with base colors,
five shade rows and standard colors. A native checkbox filters available swatches
against an explicit document-reference RGB, independent of UI theme. Automatic/no
color remains a semantic action rather than an RGB tile. Shades resolve immediately
to explicit RGB; there are no document-theme references.

Data owns no children; FLTK parents delete them. Setters validate before replacing
metadata and refresh visible selection/availability silently. commit refreshes then
invokes the owner's ordinary callback with no access afterward, permitting deletion.
Arrow navigation chooses an enabled tile by physical direction/position; it moves
focus only. Native Enter/Space commits separately. Width/profile are fixed at
construction; callbacks, filtering and translation are GUI-thread-only.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.

After native dispatch, handle calls the shared coordinate-owned hover helper,
including when this Palette is embedded in a grabbed popup. It clears prior
Swatch/Action hover on gaps and disabled tiles even if FLTK omits FL_LEAVE.
Selection, contrast filtering and host callbacks remain separate from hover.

Only hover events perform post-dispatch work; release/keyboard callback paths
return directly because the host is allowed to delete this Palette on commit.
