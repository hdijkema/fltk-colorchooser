# fltk-colorchooser

Native C++17/FLTK color palettes and a reusable RGB editor. LGPL-2.0-only WITH FLTK-exception.
No document engine, CSS, database, network service or commercial component is required.

- Highlight grid and text-color palette with shades, standard colors and automatic/no color.
- Optional contrast filtering against an explicit document color, independent of UI theme.
- Standard swatches and Custom tabs; New/Current previews, byte RGB (0-255) and hex.
- A rectangular saturation/value plane: white at top-left, black along the bottom,
  a separate hue strip, edge snapping and keyboard adjustment.
- Native press/keyboard/focus, popup cancellation and a host-owned translation callback.

```cpp
#include <fltk_colorchooser/color_chooser.h>
auto* color = new fltk_colorchooser::Button(20, 20, 120, 28, "Text color");
color->callback([](Fl_Widget* widget, void*) {
    auto rgb = static_cast<fltk_colorchooser::Button*>(widget)->selected_color();
    // Apply this explicit RGB/automatic value in the host's own command model.
});
```

Build with an installed FLTK 1.4.5 SDK; normal configuration downloads nothing:

```powershell
cmake -S . -B build/native -DFLTK_DIR=C:/path/to/FLTK/CMake -DFLTK_COLORCHOOSER_TESTS=ON
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
cmake --install build/native --config Release --prefix build/install
```

Consumers use `find_package(fltk-colorchooser 0.1.3 CONFIG REQUIRED)` and link
`fltk-colorchooser::fltk-colorchooser`. Source consumers may use add_subdirectory.

See [API](API.md), [modules](docs/MODULES.md), [development](docs/DEVELOPMENT.md)
and the [reuse decision](docs/adr/001-native-color-component.md). Windows/MSVC is
currently qualified; other platforms, assistive technology and ICC/wide-gamut
color management are not qualified. Palette shades are explicit sRGB values,
not references to a document theme. No persistent highlight-brush mode is supplied.

Version 0.1.1 corrects native popup stacking inside modal dialogs.
Synthetic Windows tests check native ownership/ordering and parent restoration,
including when the parent is raised while its popup is open.

## Project license

Original project code is licensed under **LGPL-2.0-only WITH FLTK-exception**, matching
FLTK's LGPL version 2 plus its exception. See [LICENSE](LICENSE) for the full
grant and [licensing scope](docs/LICENSING.md) for third-party boundaries.

fltk-colorchooser is based in part on the work of the
[FLTK project](https://www.fltk.org/).

Version 0.1.2 clears stale rectangular hover outlines and cancels an open palette
when native Windows mouse capture is lost, retaining color values on cancellation.
Rebuild static applications after installing the patch.

Version 0.1.3 fixes real grabbed-popup hover ownership and overlapping hexagonal
border repaint. Routed native mouse tests qualify text/highlight and Standard
editor movement; simply sending ENTER/LEAVE was insufficient in 0.1.2.
Rebuild statically linked hosts to receive the correction.
