// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#pragma once
#include <fltk_colorchooser/color_chooser.h>
#include <FL/fl_draw.H>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace fltk_colorchooser::detail {
// Native construction state is borrowed; restore only a surviving prior group.
struct GroupRestore {
    Fl_Widget_Tracker previous{Fl_Group::current()};
    void restore() { Fl_Group::current(previous.deleted() ? nullptr : previous.widget()->as_group()); }
    ~GroupRestore() { restore(); }
};
// Optional UI focus restoration must not mask a construction/translation failure.
struct FocusRestore {
    Fl_Widget_Tracker previous{Fl::focus()};
    bool restored = false;
    void restore() noexcept {
        if (restored) return;
        restored = true;
        try { if (!previous.deleted()) previous.widget()->take_focus(); } catch (...) {}
    }
    ~FocusRestore() { restore(); }
};
inline void valid(Color color,bool special = true) {
    if (color > (special ? automatic : 0xffffff)) throw std::invalid_argument("Invalid RGB color");
}
inline std::string tr(const Translate& translate,std::string_view text) { return translate ? translate(text) : std::string(text); }
inline Fl_Color native(Color color) { return fl_rgb_color(static_cast<uchar>(color>>16),static_cast<uchar>(color>>8),static_cast<uchar>(color)); }
inline std::string hex(Color color) { char text[8]; std::snprintf(text,sizeof text,"#%06X",static_cast<unsigned>(color)); return text; }
// Intermediate edits are optional, not exceptions; publication validates separately.
inline std::optional<Color> parse(std::string_view text) {
    if (text.size() != 7 || text[0] != '#') return {};
    Color value = 0;
    for (char c : text.substr(1)) {
        const int digit = c >= '0' && c <= '9' ? c-'0' : c >= 'a' && c <= 'f' ? c-'a'+10 : c >= 'A' && c <= 'F' ? c-'A'+10 : -1;
        if (digit < 0) return {};
        value = value*16+static_cast<unsigned>(digit);
    }
    return value;
}
// WCAG sRGB luminance/contrast. This is a fixed palette aid, not conformance proof.
inline double luminance(Color color) {
    auto linear = [](unsigned byte) { const double c = byte/255.; return c <= .04045 ? c/12.92 : std::pow((c+.055)/1.055,2.4); };
    return .2126*linear((color>>16)&255)+.7152*linear((color>>8)&255)+.0722*linear(color&255);
}
inline double contrast(Color a,Color b) { const double x = luminance(a), y = luminance(b); return (std::max(x,y)+.05)/(std::min(x,y)+.05); }
}
