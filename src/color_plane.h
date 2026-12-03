// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#pragma once
#include "colors.h"
#include <FL/Fl.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Slider.H>

namespace fltk_colorchooser::detail {
// Reuse native RGB/HSV authority, replacing only the radial hue-box interaction.
// White is top-left; the complete bottom edge is black. Edges snap within 3 px.
class ColorPlane : public Fl_Widget {
public:
    Fl_Color_Chooser& chooser;
    ColorPlane(int x,int y,int w,int h,Fl_Color_Chooser& value) : Fl_Widget(x,y,w,h),chooser(value) { box(FL_DOWN_BOX); }
    // Mouse and keyboard edits share the private chooser's HSV/callback authority.
    int handle(int event) override {
        if (event == FL_FOCUS || event == FL_UNFOCUS) { redraw(); return 1; }
        if (event == FL_PUSH || event == FL_DRAG) {
            if (event == FL_PUSH) { if (Fl::event_button() != FL_LEFT_MOUSE) return 0; take_focus(); }
            const int dx = Fl::box_dx(box()), dy = Fl::box_dy(box());
            const double s = position(Fl::event_x()-x()-dx,w()-Fl::box_dw(box()));
            const double v = 1-position(Fl::event_y()-y()-dy,h()-Fl::box_dh(box()));
            publish(s,v); return 1;
        }
        if (event == FL_KEYDOWN) {
            double s = chooser.saturation(), v = chooser.value();
            const double step = Fl::event_state(FL_SHIFT) ? .1 : .01;
            switch (Fl::event_key()) {
            case FL_Left: s -= step; break;
            case FL_Right: s += step; break;
            case FL_Up: v += step; break;
            case FL_Down: v -= step; break;
            case FL_Home: s = 0; v = 1; break;
            case FL_End: v = 0; break;
            default: return 0;
            }
            publish(std::clamp(s,0.,1.),std::clamp(v,0.,1.)); return 1;
        }
        return event == FL_RELEASE ? 1 : 0;
    }
protected:
    // Keep the full S/V range visible even while the selected value is black.
    void draw() override {
        draw_box();
        const int dx = Fl::box_dx(box()), dy = Fl::box_dy(box());
        const int width = w()-Fl::box_dw(box()), height = h()-Fl::box_dh(box());
        if (width < 2 || height < 2) return;
        Image context{width,height,0,0,0};
        Fl_Color_Chooser::hsv2rgb(chooser.hue(),1,1,context.r,context.g,context.b);
        fl_draw_image(scanline,&context,x()+dx,y()+dy,width,height,3);
        const int cx = x()+dx+static_cast<int>(std::lround(chooser.saturation()*(width-1)));
        const int cy = y()+dy+static_cast<int>(std::lround((1-chooser.value())*(height-1)));
        fl_push_clip(x()+dx,y()+dy,width,height);
        fl_color(FL_WHITE); fl_circle(cx,cy,4); fl_color(FL_BLACK); fl_circle(cx,cy,5);
        fl_pop_clip();
        if (Fl::focus() == this) draw_focus();
    }
private:
    struct Image { int width,height; double r,g,b; };
    // Generate only the native drawing callback's requested row, with no bitmap cache.
    static void scanline(void* p,int x,int y,int width,uchar* pixels) {
        const auto& image = *static_cast<Image*>(p);
        const double value = 1-static_cast<double>(y)/(image.height-1);
        for (int i = x; i < x+width; ++i) {
            const double saturation = static_cast<double>(i)/(image.width-1);
            for (double pure : {image.r,image.g,image.b}) *pixels++ = static_cast<uchar>(std::lround(255*value*(1-saturation+saturation*pure)));
        }
    }
    static double position(int coordinate,int extent) {
        if (coordinate <= 3) return 0;
        if (coordinate >= extent-4) return 1;
        return std::clamp(static_cast<double>(coordinate)/std::max(1,extent-1),0.,1.);
    }
    void publish(double saturation,double value) {
        chooser.hsv(chooser.hue(),saturation,value); chooser.do_callback(FL_REASON_CHANGED);
    }
};

// Native slider drag/keyboard handling with a visible spectrum instead of a gray track.
class HueStrip : public Fl_Slider {
public:
    HueStrip(int x,int y,int w,int h) : Fl_Slider(x,y,w,h) { type(FL_VERT_SLIDER); box(FL_DOWN_BOX); bounds(0,6); step(.01); slider_size(.04f); }
protected:
    // Marker geometry matches native slider hit testing instead of a second scale.
    void draw() override {
        draw_box(); const int dx = Fl::box_dx(box()), dy = Fl::box_dy(box());
        const int width = w()-Fl::box_dw(box()), height = h()-Fl::box_dh(box());
        if (width < 1 || height < 2) return;
        const int knob = std::max(static_cast<int>(slider_size()*height+.5),width/2+1);
        for (int row = 0; row < height; ++row) {
            const double hue = 6*std::clamp((row-knob/2.)/std::max(1,height-knob),0.,1.);
            double r,g,b; Fl_Color_Chooser::hsv2rgb(hue >= 6 ? 0 : hue,1,1,r,g,b);
            fl_color(fl_rgb_color(static_cast<uchar>(std::lround(r*255)),static_cast<uchar>(std::lround(g*255)),static_cast<uchar>(std::lround(b*255))));
            fl_xyline(x()+dx,y()+dy+row,x()+dx+width-1);
        }
        const int at = y()+dy+knob/2+static_cast<int>(std::lround(value()/6*(height-knob)));
        fl_color(FL_WHITE); fl_xyline(x()+dx,at-1,x()+dx+width-1); fl_xyline(x()+dx,at+1,x()+dx+width-1);
        fl_color(FL_BLACK); fl_xyline(x()+dx,at,x()+dx+width-1);
        if (Fl::focus() == this) draw_focus();
    }
};
}
