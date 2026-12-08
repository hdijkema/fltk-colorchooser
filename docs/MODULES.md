# Modules and data flow

```text
host action / Button
       -> choose -> Palette -> confirmed explicit RGB / automatic
              -> More colors -> edit -> private RGB draft -> OK
       -> one host callback -> host document command
```

- [Public header](../include/fltk_colorchooser/color_chooser.h.design.md): value
  encoding, Palette/Button interfaces and optional-result chooser/editor functions.
- [palette.cpp](../src/palette.cpp.design.md): profiles, automatic option, keyboard
  navigation and document-reference contrast filtering.
- [popup.cpp](../src/popup.cpp.design.md): anchored placement, native grabs, restoration
  and Button commit/cancel; no host command implementation.
- [dialog.cpp](../src/dialog.cpp.design.md): private draft, tabs, native numeric RGB,
  synchronized hex, standard colors and Current/New samples.
- [color_plane.h](../src/color_plane.h.design.md): rectangular saturation/value paint/
  interaction and a spectrum-painted native hue slider.
- [swatch.h](../src/swatch.h.design.md): RGB tiles and palette action-row painting over
  native button handling; document colors remain independent of UI palette colors.
- [colors.h](../src/colors.h.design.md): validation, hex, native color mapping,
  luminance/contrast and scoped FLTK construction-group restoration.
- [Build](../CMakeLists.txt.design.md), [example](../examples/colors.cpp.design.md)
  and [contracts](../tests/contracts.cpp.design.md) qualify standalone and
  [installed](../tests/consumer/CMakeLists.txt.design.md) use.

FLTK parents own widgets. Data structs retain only borrowed child pointers;
translators are copied callables. No application document or persistence state is
kept. Native mode/layout adaptation is confined to the editor, with an explicit
runtime composition check and a version-qualified build; see [decision](adr/001-native-color-component.md).

The popup implementation also owns temporary modal-menu lifetime. The native
contract fixture checks Windows ownership and stacking above an active dialog;
the host does not need to implement window-order workarounds.

Hover data flow is native move -> Palette/Popup/Standard group dispatch ->
swatch.h coordinate resolution -> previous/new tile damage -> bounded repaint.
No hover operation reaches the host document callback. Overlapping hex background
restoration belongs to the component's private standard-page group.
