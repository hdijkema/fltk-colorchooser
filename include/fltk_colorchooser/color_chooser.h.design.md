# Public color component contract

Color encodes 0xRRGGBB plus automatic=0x1000000, independently of FLTK's indexed
Fl_Color. Kind distinguishes ink and highlight profiles. Translate is an optional
owned callable; its captures remain the host's lifetime responsibility.

Palette is a parent-owned native group, with private owned Data and borrowed child
pointers. Programmatic selection/contrast/filter setters are silent; a deliberate
color action emits one callback. Contrast does not silently replace a chosen value.

choose borrows/tracks an anchor and returns optional RGB/automatic. edit returns
optional explicit RGB over a private draft. Cancellation, hiding/destruction and
exceptions preserve caller state and restore surviving native context. Button is a
native menu-arrow subtype with specialized content; callers use open rather than
the nonvirtual base popup. Its callbacks fire only for a confirmed result.

All calls are GUI-thread only. There is no model/storage/clipboard/network policy.
See [API](../../API.md) for mode, ownership, keyboard and validation details.

Licensing: the owner-approved project grant is now LGPL-2.0-only WITH FLTK-exception.
Only the attribution header changes; behavior and API contracts remain unchanged.
See docs/LICENSING.md for third-party boundaries.
