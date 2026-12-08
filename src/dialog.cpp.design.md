# Private RGB editor and native control reuse

edit builds Standard/Custom tabs and one Draft, returning a value only on OK.
Standard uses generated hexagonal HSV samples and fixed grayscale ends. Custom
reuses the existing Fl_Color_Chooser numeric children/callbacks and fixes byte mode.
The known seven-child composition is checked before arranging; fields stay native
children because their original callbacks depend on that parent. Unsupported
upstream composition raises a clear error. Radial hue/value/mode views are hidden,
not repurposed as different controls; the private rectangular plane/hue slider
replace their interaction. FLTK conversion functions remain authoritative.

Draft::set synchronizes RGB, hex, swatch selection, plane, hue and New preview.
Malformed hex disables OK with inline feedback; last valid draft remains. Cancel
discards every intermediate edit. New/Current passive samples display exact RGB,
without disabled-widget dimming. An automatic starting value uses black and is
labeled Automatic; confirmed editing produces explicit RGB.

Native parents own controls. Local callback contexts and the native chooser outlive
plane/hue interaction. Group restoration is scoped/tracked; surviving prior focus
is restored after the modal dies. No host model or IO is accessed. Tests cover tabs,
byte ranges, invalid/valid hex, pointer/keyboard edges and nested cancellation.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.

The Standard tab uses private SwatchGroup, retaining ordinary FLTK parent/widget
ownership. Its flat background permits bounded erase/repaint of overlapping hex
borders; its post-dispatch coordinate hover update also handles empty hex corners.
Draft::set repaints changed selection through Swatch::repaint, restoring neighbors
when a thick selected border becomes thin. No new public dialog or model API.
