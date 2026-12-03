# Rectangular free color selection

ColorPlane borrows a longer-lived Fl_Color_Chooser as RGB/HSV authority. Saturation
runs left to right and value top to bottom: white is top-left, full hue top-right,
black spans the bottom. Pointer coordinates clamp and snap within three logical
pixels of edges. Arrow/Shift-arrow changes fine/coarse values; Home/End selects
exact white/black. All deliberate operations refresh the private RGB editor,
including an unchanged color which can replace invalid intermediate hex input.

Painting generates only requested image scanlines from the hue's pure RGB with
S/V interpolation, without a retained bitmap/cache. Marker/focus are clipped to
the native frame. The scanline context exists through the synchronous FLTK draw.

HueStrip reuses Fl_Slider drag/keyboard/range behavior and paints a spectrum track
plus marker using the same native knob geometry. Draft synchronizes both controls
after RGB/hex updates. Neither widget calls a host document command. Native tests
verify exact white/black through both pointer and keyboard paths.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.
