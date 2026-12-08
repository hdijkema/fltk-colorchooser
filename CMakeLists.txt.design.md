# Build and installed package

Build one C++17 static library from palette/editor/popup modules and list its private
headers for IDE review. FLTK 1.4.5 is the only dependency and is discovered locally;
normal configuration never downloads it. Export fltk-colorchooser::fltk-colorchooser
with public include paths and transitive FLTK linkage. Generate a same-minor package
version and install public headers/license/README. Private helpers remain unexported.

Optional example and display-dependent contracts are ordinary targets; embedded
consumers default to neither tests nor example. Tests emit synthetic proof PNGs
under the explicit build directory. The separate installed consumer checks package
discovery, headers and runtime ownership without source-target aliases.

Patch SDK 0.1.1 includes corrected modal popup ownership without API/ABI
changes. Rebuild static consumers to receive the implementation correction.

## Patch package 0.1.2

The private rectangular hover paint and lost-capture popup cancellation fixes
retain public API/ABI and existing dependencies. Static consumers relink to receive
them. Windows source/example and installed contracts cover the native behavior.

Version 0.1.3 supplies coordinate-owned hover and bounded overlapping-hex repaint.
No public headers, target names, dependency or install layout changes.
