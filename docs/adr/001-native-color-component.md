# ADR-001: Reuse FLTK and isolate palette/editor presentation

Status: accepted, 2026-12-01.

The host needs visible highlight/text palettes, further standard/custom editing,
integer RGB and exact hex without embedding document logic in a widget. A standard
FLTK color dialog supplies numeric RGB/HSV and native editing, but lacks these
palette profiles/tabs and uses a radial color plane with white at its center.

## Make or Reuse Open Source

Reuse FLTK's buttons/groups/tabs/menu window, Fl_Color_Chooser numeric editing and
RGB/HSV conversion, and Fl_Slider hue interaction. The local 1.4.5 source was read:
Fl_Color_Chooser.cxx defines CIRCLE internally; mode() changes numeric representation,
not plane geometry. Its rectangular compile-time alternative would require a custom
FLTK build and would still not provide the requested saturation/value interaction.
fl_show_colormap supplies a fixed indexed palette instead of arbitrary RGB.

Develop only the compact missing palette compositions and rectangular color plane
inside this separate component. White is top-left, black spans the bottom, hue has
its own native slider. Keep the native RGB field callbacks/parent identity, byte
mode and conversion authority. Validate the known native child composition before
arranging it. A global FLTK fork or another UI framework is unnecessary.

The contrast filter uses the sRGB luminance and contrast formula from
[W3C G18](https://www.w3.org/WAI/WCAG21/Techniques/general/G18), with a 4.5:1 threshold
against an explicit host/document color. This is a selection aid, not proof of full
document/UI accessibility. Palette values are ordinary 24-bit RGB with one explicit
automatic/no-fill sentinel, compatible with Typelior's existing canonical values.

Only FLTK and the standard library are required. The C++17 static component follows
the repository's LGPL-2.0-only WITH FLTK-exception grant, builds independently and has no supplier
service, proprietary SDK or engine dependency. Source/installed consumers exercise
callbacks, cancellation, destruction, numeric ranges and white/black edge selection.
Portability/accessibility/color-management limits remain explicit.

References: [Fl_Color_Chooser API](https://www.fltk.org/doc-1.4/classFl__Color__Chooser.html),
[FLTK drawing/color interfaces](https://www.fltk.org/doc-1.4/drawing.html).

## Modal menu correction (2026-12-01)

Make or Reuse Open Source: reuse the existing FLTK modal-menu mechanism.
Source inspection of FLTK 1.4.5 Fl_Menu.cxx shows its window_with_items
constructor calling set_modal; Fl_Menu_Window.cxx constructors alone do not.
The WinAPI driver creates transient ownership for modal/non-modal windows.
Use that same mechanism instead of a Windows-only always-on-top workaround.
Native ownership/raise-order tests cover the original reported failure.
No new dependency, license change or document representation is needed.
