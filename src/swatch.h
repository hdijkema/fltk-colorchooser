// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#pragma once
#include "colors.h"
#include <FL/Fl_Button.H>
#include <FL/Fl.H>

namespace fltk_colorchooser::detail {
// Native focus/press/keyboard ownership with an actual, theme-independent RGB tile.
class Swatch : public Fl_Button {
public:
    Color rgb;
    bool selected = false, hexagon = false, dim_when_inactive = true;
    Swatch(int x,int y,int w,int h,Color value,bool hex = false) : Fl_Button(x,y,w,h),rgb(value),hexagon(hex) {
        box(FL_FLAT_BOX); selection_color(FL_SELECTION_COLOR); copy_tooltip(detail::hex(value).c_str());
    }
    // Native button handling retains commit/cancel; hex corners remain unclickable.
    int handle(int event) override {
        if (hexagon && (event == FL_PUSH || event == FL_MOVE) && !hit()) return 0;
        if (event == FL_ENTER || event == FL_MOVE) { hovered_ = true; redraw(); }
        if (event == FL_LEAVE || event == FL_HIDE || event == FL_DEACTIVATE) { hovered_ = false; redraw(); }
        if (event == FL_RELEASE && hexagon && !hit()) value(0);
        if (event == FL_KEYDOWN && Fl::event_key() == FL_Enter && active_r()) { do_callback(); return 1; }
        const int handled = Fl_Button::handle(event);
        return event == FL_ENTER || event == FL_LEAVE || event == FL_MOVE ? 1 : handled;
    }
protected:
    // RGB ink stays distinct from hover chrome and from disabled filter feedback.
    void draw() override {
        // Erase the previous thick rectangular outline. Honeycomb bounding
        // rectangles overlap neighboring hexagons and must stay unpainted.
        if (!hexagon) draw_box(FL_FLAT_BOX,color());
        const bool dim = !active_r() && dim_when_inactive;
        const auto fill = dim ? fl_color_average(native(rgb),color(),.25f) : native(rgb);
        const bool hot = hovered_ || selected || value() || Fl::focus() == this;
        fl_color(fill);
        if (hexagon) polygon(false); else fl_rectf(x()+2,y()+2,std::max(1,w()-4),std::max(1,h()-4));
        fl_color(hot ? selection_color() : fl_color_average(FL_FOREGROUND_COLOR,color(),.25f));
        fl_line_style(FL_SOLID,hot ? 2 : 1);
        if (hexagon) polygon(true); else fl_rect(x()+1,y()+1,w()-2,h()-2);
        fl_line_style(0);
        if (dim) { fl_color(fl_inactive(FL_FOREGROUND_COLOR)); fl_line(x()+3,y()+h()-4,x()+w()-4,y()+3); }
        if (Fl::focus() == this) draw_focus();
    }
private:
    bool hovered_ = false;
    // Reject the empty corners of a hex tile before native hit dispatch continues.
    bool hit() const {
        const double px = Fl::event_x()-x(), py = Fl::event_y()-y();
        if (px < 0 || px >= w() || py < 0 || py >= h()) return false;
        const double edge = std::max(0.,h()/4.-std::min(py,h()-py))*2*w()/h();
        return px >= edge && px <= w()-edge;
    }
    // Fill and border use exactly the same six vertices.
    void polygon(bool outline) {
        if (outline) fl_begin_loop(); else fl_begin_polygon();
        fl_vertex(x()+w()/2.,y()+1); fl_vertex(x()+w()-1,y()+h()/4.);
        fl_vertex(x()+w()-1,y()+h()*3/4.); fl_vertex(x()+w()/2.,y()+h()-1);
        fl_vertex(x()+1,y()+h()*3/4.); fl_vertex(x()+1,y()+h()/4.);
        if (outline) fl_end_loop(); else fl_end_polygon();
    }
};

// Full-width native menu action with quiet hover, optional automatic/no-color chip.
class Action : public Fl_Button {
public:
    int chip = 0; // 0: none, 1: automatic ink, 2: no highlight.
    Action(int x,int y,int w,int h) : Fl_Button(x,y,w,h) { box(FL_FLAT_BOX); selection_color(FL_SELECTION_COLOR); }
    // Hover never selects; Enter is an explicit action like native Space/release.
    int handle(int event) override {
        if (event == FL_ENTER || event == FL_MOVE) { hovered_ = true; redraw(); }
        if (event == FL_LEAVE || event == FL_HIDE) { hovered_ = false; redraw(); }
        if (event == FL_KEYDOWN && Fl::event_key() == FL_Enter && active_r()) { do_callback(); return 1; }
        const int handled = Fl_Button::handle(event);
        return event == FL_ENTER || event == FL_LEAVE || event == FL_MOVE ? 1 : handled;
    }
protected:
    // Rows use the current FLTK palette, with a document-color-independent chip.
    void draw() override {
        const bool hot = hovered_ || value();
        draw_box(FL_FLAT_BOX,hot ? fl_color_average(selection_color(),color(),.15f) : color());
        if (hot) { fl_color(fl_color_average(selection_color(),color(),.5f)); fl_rect(x(),y(),w(),h()); }
        const int left = chip ? 30 : 8;
        if (chip) {
            fl_color(chip == 1 ? FL_BLACK : FL_WHITE); fl_rectf(x()+8,y()+h()/2-6,12,12);
            fl_color(FL_FOREGROUND_COLOR); fl_rect(x()+8,y()+h()/2-6,12,12);
            if (chip == 2) { fl_color(FL_BLACK); fl_line(x()+9,y()+h()/2+5,x()+18,y()+h()/2-5); }
        }
        draw_label(x()+left,y(),w()-left-4,h(),FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
        if (Fl::focus() == this) draw_focus();
    }
private:
    bool hovered_ = false;
};
}
