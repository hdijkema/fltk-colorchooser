# Public API and ownership

Include [color_chooser.h](include/fltk_colorchooser/color_chooser.h.design.md).
The installed target is fltk-colorchooser::fltk-colorchooser; its only external
dependency is FLTK 1.4.5. All widget operations occur on the GUI thread.

Color is an explicit 0xRRGGBB integer, not FLTK's indexed/shifted Fl_Color encoding.
automatic (0x1000000) means automatic ink or no highlight according to Kind.
Invalid values throw before replacing existing selection. RGB editing resolves
an automatic starting value to black; OK returns explicit RGB, never a theme link.

Palette is a native Fl_Group with parent-owned swatches. Its kind/width determine a
fixed text/highlight layout; resizing does not reflow it. selected_color and contrast
setters are silent. Deliberate swatch/automatic actions invoke one FLTK callback.
Arrow navigation/hover/filtering do not choose a value. contrast_only disables
swatches below 4.5:1 relative to contrast_color; default reference is white for
text and black for highlight. This UI aid is not an accessibility conformance claim.

Button is a Fl_Menu_Button subclass retaining standard native arrow drawing but
opening this library's palette instead of a menu-item list. Use open(), not the
nonvirtual Fl_Menu_Button::popup(). Mouse press, Space/Enter and Alt+Down open it.
Confirmed selection emits one native callback even when unchanged; cancel and
programmatic setters remain silent. A host may supply a CSS wrapper around Button.

choose(anchor, kind, current, translator, optional_contrast) returns optional RGB/
automatic. It borrows/tracks the visible active anchor, fits a native menu window
to the work area and restores prior focus/grab before More colors opens edit.
Escape/outside/close/hiding or destroying the anchor cancels without a result.
Each popup starts with the unfiltered palette; contrast toggling is transient.

edit(current, translator) returns explicit RGB on OK and nullopt on Cancel/Escape/
close. Both tabs edit one private draft. RGB channel inputs use integers 0-255;
#RRGGBB accepts either case. Malformed intermediate hex disables OK and leaves the
last valid preview intact. The color plane uses saturation horizontally and value
vertically: white at top-left and black along the bottom. Three-pixel edge snapping,
Home=white, End=black and arrow/Shift-arrow fine/coarse movement avoid exact aiming.
The native hue slider changes the separate hue dimension.

Translate receives stable English message IDs and returns owned strings. Palette
copies its captions during construction; Button retains the callable for subsequent
popups. Captured host resources must outlive any active invocation. Widgets and
dialogs copy labels; the library retains no application model, preference or IO.
Scope-bound construction/focus/grab restoration also applies on exceptions.

Version 0.1.1 makes anchored palettes/search popups temporary modal menus.
They remain above the active dialog and restore its modality/focus/grab on
close. Browsing and cancellation still do not publish a selection.
