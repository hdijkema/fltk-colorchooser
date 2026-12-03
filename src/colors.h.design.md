# Color values and native construction scope

Pure inline helpers validate the RGB/sentinel domain, map explicit RGB to FLTK's
native color, format/parse #RRGGBB and compute sRGB luminance/contrast. Invalid hex
returns nullopt for intermediate editing; invalid API values throw before mutation.
The contrast formula/threshold's source and limits are in the component ADR.

GroupRestore tracks the prior FLTK construction group and restores it only if it
survives. Its scope handles construction/translation exceptions as well as normal
return. It owns no widget; the GUI thread remains the sole FLTK state authority.

FocusRestore similarly tracks prior native focus. Restoration is best-effort, once-only and noexcept, so optional UI focus cannot mask a construction/translation failure. Popup restores it before opening further editing; edit restores it after its modal dies.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.
