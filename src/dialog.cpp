// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#include <fltk_colorchooser/color_chooser.h>
#include "swatch.h"
#include "color_plane.h"
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Value_Input.H>
#include <vector>

namespace fltk_colorchooser {
namespace {
// Keep native FLTK hue/value and numeric editing; arrange its existing children
// into the familiar gradient/model/RGB layout without replacing their callbacks.
void arrange(Fl_Color_Chooser& chooser,const Translate& translate) {
    if (chooser.children() != 7 || !dynamic_cast<Fl_Choice*>(chooser.child(2)))
        throw std::runtime_error("Unsupported FLTK color chooser composition");
    chooser.resizable(nullptr);
    const int x = chooser.x(), y = chooser.y();
    chooser.child(0)->hide(); chooser.child(1)->hide();
    chooser.child(2)->hide(); // Keep byte RGB fixed; the public hex field is separate.
    auto* model = new Fl_Box(x+80,y+162,220,26);
    model->copy_label(detail::tr(translate,"RGB (0–255)").c_str()); model->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    const char* names[]{"Red","Green","Blue"};
    for (int i = 0; i < 3; ++i) {
        auto* field = dynamic_cast<Fl_Value_Input*>(chooser.child(i+3));
        if (!field) throw std::runtime_error("Unsupported FLTK RGB input composition");
        field->resize(x+80,y+198+i*36,85,28); field->copy_label(detail::tr(translate,names[i]).c_str());
        field->labelsize(13); field->textsize(14);
    }
    chooser.child(6)->hide(); chooser.mode(1);
}
struct Draft {
    Color value;
    Fl_Color_Chooser* chooser;
    Fl_Input* hex;
    Fl_Box* error;
    detail::Swatch* preview;
    Fl_Return_Button* ok;
    detail::ColorPlane* plane;
    detail::HueStrip* hue;
    std::vector<detail::Swatch*> tiles;
    // One byte-based draft synchronizes both tabs and never touches host state.
    void set(Color color,bool update_hex = true) {
        value = color; chooser->rgb(((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);
        if (update_hex) hex->value(detail::hex(color).c_str());
        preview->rgb = color; preview->redraw(); error->copy_label(""); ok->activate();
        plane->redraw(); hue->value(chooser->hue()); hue->redraw();
        for (auto* tile : tiles) { tile->selected = tile->rgb == color; tile->repaint(); }
    }
};
}

// The modal owns all widgets. Draft/callback contexts live until its loop exits;
// the native old focus is tracked before restoring it after window destruction.
std::optional<Color> edit(Color current,Translate translate) {
    detail::valid(current);
    detail::FocusRestore focus; detail::GroupRestore construction;
    std::optional<Color> result;
    {
        Fl_Double_Window window(500,480); window.copy_label(detail::tr(translate,"Colors").c_str());
        auto* tabs = new Fl_Tabs(12,12,350,448);
        auto* standard = new detail::SwatchGroup(12,42,350,418); standard->copy_label(detail::tr(translate,"Standard").c_str());
        std::vector<detail::Swatch*> tiles;
        constexpr int radius = 6;
        for (int row = -radius; row <= radius; ++row) for (int col = -radius; col <= radius; ++col) {
            if (std::abs(col+row) > radius) continue;
            const double px = (col+row*.5)*19, py = row*16.5;
            double hue = std::atan2(py,px)*3/3.141592653589793; if (hue < 0) hue += 6;
            const double saturation = std::min(1.,std::hypot(px,py)/114.);
            double red,green,blue; Fl_Color_Chooser::hsv2rgb(hue,saturation,1-.5*std::pow(saturation,3),red,green,blue);
            const auto color = (static_cast<Color>(std::lround(red*255))<<16)|(static_cast<Color>(std::lround(green*255))<<8)|static_cast<Color>(std::lround(blue*255));
            tiles.push_back(new detail::Swatch(177+static_cast<int>(std::lround(px))-10,178+static_cast<int>(std::lround(py))-11,20,22,color,true));
        }
        for (int i = 0; i < 11; ++i) {
            const auto byte = static_cast<Color>(255-std::lround(i*25.5));
            tiles.push_back(new detail::Swatch(47+i*25,308,24,28,(byte<<16)|(byte<<8)|byte));
        }
        auto* standard_note = new Fl_Box(28,355,315,42); standard_note->copy_label(detail::tr(translate,"Select a color, then choose OK.").c_str());
        standard_note->align(FL_ALIGN_CENTER|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
        standard->end();
        auto* custom = new Fl_Group(12,42,350,418); custom->copy_label(detail::tr(translate,"Custom").c_str());
        auto* chooser = new Fl_Color_Chooser(28,62,315,310); arrange(*chooser,translate);
        auto* plane = new detail::ColorPlane(28,62,280,148,*chooser);
        plane->copy_tooltip(detail::tr(translate,"White: top-left. Black: bottom edge. Arrow keys adjust; Home selects white, End black.").c_str());
        auto* hue = new detail::HueStrip(314,62,20,148); hue->copy_tooltip(detail::tr(translate,"Hue").c_str());
        auto* hex = new Fl_Input(108,384,235,28); hex->copy_label(detail::tr(translate,"Hexadecimal").c_str()); hex->when(FL_WHEN_CHANGED);
        auto* error = new Fl_Box(28,418,315,28); error->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE); error->labelsize(12);
        custom->end(); tabs->end(); tabs->value(standard);
        auto* ok = new Fl_Return_Button(378,22,108,30); ok->copy_label(detail::tr(translate,"OK").c_str());
        auto* cancel = new Fl_Button(378,62,108,30); cancel->copy_label(detail::tr(translate,"Cancel").c_str()); cancel->shortcut(FL_Escape);
        auto* new_label = new Fl_Box(378,220,108,22); new_label->copy_label(detail::tr(translate,"New").c_str());
        auto* preview = new detail::Swatch(390,246,84,48,current == automatic ? 0 : current); preview->deactivate();
        auto* original = new detail::Swatch(390,294,84,48,current == automatic ? 0 : current); original->deactivate();
        preview->dim_when_inactive = false; original->dim_when_inactive = false;
        auto* old_label = new Fl_Box(378,346,108,22); old_label->copy_label(detail::tr(translate,current == automatic ? "Automatic" : "Current").c_str());
        window.end(); construction.restore();
        Draft draft{current == automatic ? 0 : current,chooser,hex,error,preview,ok,plane,hue,std::move(tiles)};
        draft.set(draft.value);
        for (auto* tile : draft.tiles) tile->callback([](Fl_Widget* w,void* p) { static_cast<Draft*>(p)->set(static_cast<detail::Swatch*>(w)->rgb); },&draft);
        chooser->callback([](Fl_Widget* w,void* p) {
            auto& field = *static_cast<Fl_Color_Chooser*>(w);
            auto byte = [](double value) { return static_cast<Color>(std::clamp(std::lround(value*255),0L,255L)); };
            static_cast<Draft*>(p)->set((byte(field.r())<<16)|(byte(field.g())<<8)|byte(field.b()));
        },&draft);
        hue->callback([](Fl_Widget* w,void* p) {
            auto& draft = *static_cast<Draft*>(p); const auto value = static_cast<detail::HueStrip*>(w)->value();
            draft.chooser->hsv(value,draft.chooser->saturation(),draft.chooser->value()); draft.chooser->do_callback();
        },&draft);
        struct HexContext { Draft* draft; std::string invalid; } hex_context{&draft,detail::tr(translate,"Enter a color as #RRGGBB.")};
        hex->callback([](Fl_Widget*,void* p) {
            auto& context = *static_cast<HexContext*>(p);
            if (const auto color = detail::parse(context.draft->hex->value())) context.draft->set(*color,false);
            else { context.draft->error->copy_label(context.invalid.c_str()); context.draft->ok->deactivate(); }
        },&hex_context);
        int action = 0;
        ok->callback([](Fl_Widget*,void* p) { *static_cast<int*>(p) = 1; },&action);
        cancel->callback([](Fl_Widget*,void* p) { *static_cast<int*>(p) = 2; },&action);
        window.callback([](Fl_Widget*,void* p) { *static_cast<int*>(p) = 2; },&action);
        window.set_modal(); window.show();
        while (!action) Fl::wait(.05);
        if (action == 1 && detail::parse(hex->value())) result = draft.value;
        window.hide();
    }
    return result;
}
}
