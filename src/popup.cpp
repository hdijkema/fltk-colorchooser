// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#include <fltk_colorchooser/color_chooser.h>
#include "swatch.h"
#include <FL/Fl_Menu_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl.H>
#ifdef _WIN32
#define NOMINMAX
#include <FL/platform.H>
#endif

namespace fltk_colorchooser {
namespace {
class Popup : public Fl_Menu_Window {
public:
    int action = 0;
    Popup(int x,int y,int w,int h) : Fl_Menu_Window(x,y,w,h) {
        // Like FLTK's native menus, participate in modal/transient ownership.
        // Fl_Menu_Window alone would fall behind a containing modal dialog.
        set_modal(); clear_border(); box(FL_BORDER_BOX);
    }
    int handle(int event) override {
        if (event == FL_KEYDOWN && Fl::event_key() == FL_Escape) { action = 3; hide(); return 1; }
        if (event == FL_PUSH && (Fl::event_x_root() < x_root() || Fl::event_x_root() >= x_root()+w() ||
            Fl::event_y_root() < y_root() || Fl::event_y_root() >= y_root()+h())) { action = 3; hide(); return 1; }
        const int handled=Fl_Menu_Window::handle(event);
        detail::update_hover(*this,event);
        return handled;
    }
};
}

// Restore grab and focus before opening a further modal, including exception and
// anchor-deletion paths. The caller's color is never changed by browsing.
std::optional<Color> choose(Fl_Widget& anchor,Kind kind,Color current,Translate translate,std::optional<Color> contrast) {
    detail::valid(current); if (contrast) detail::valid(*contrast,false);
    if (!anchor.window() || !anchor.visible_r() || !anchor.active_r()) return {};
    Fl_Widget_Tracker alive(&anchor), old_grab(Fl::grab()); detail::FocusRestore focus_restore;
    detail::GroupRestore construction;
    const int width = kind == Kind::highlight ? 228 : 308, height = (kind == Kind::highlight ? 188 : 312)+42;
    const int ax = anchor.window()->x_root()+anchor.x(), ay = anchor.window()->y_root()+anchor.y();
    int sx,sy,sw,sh; Fl::screen_work_area(sx,sy,sw,sh,Fl::screen_num(ax,ay));
    const int x = std::clamp(ax,sx,std::max(sx,sx+sw-width));
    const int y = ay+anchor.h()+height <= sy+sh ? ay+anchor.h() : std::max(sy,ay-height);
    Popup popup(x,y,width,height);
    auto* palette = new Palette(1,1,width-2,kind,translate); palette->selected_color(current);
    if (contrast) palette->contrast_color(*contrast);
    palette->callback([](Fl_Widget*,void* p) { auto& menu = *static_cast<Popup*>(p); menu.action = 1; menu.hide(); },&popup);
    auto* more = new detail::Action(10,height-36,width-20,28); more->copy_label(detail::tr(translate,"More colors...").c_str());
    more->callback([](Fl_Widget*,void* p) { auto& menu = *static_cast<Popup*>(p); menu.action = 2; menu.hide(); },&popup);
    popup.callback([](Fl_Widget* w,void* p) { static_cast<Popup*>(p)->action = 3; w->hide(); },&popup);
    popup.end(); construction.restore();
    const auto restore = [&] {
        if (!Fl::grab() || Fl::grab() == &popup) Fl::grab(old_grab.deleted() ? nullptr : static_cast<Fl_Window*>(old_grab.widget()));
        popup.hide();
        focus_restore.restore();
    };
    std::optional<Color> chosen;
    try {
        popup.show();
        Fl_Widget* focus = nullptr;
        for (int i = 0; i < palette->children(); ++i) {
            auto* child = palette->child(i);
            if (auto* tile = dynamic_cast<detail::Swatch*>(child); tile && tile->active_r() && tile->rgb == current) focus = tile;
            if (current == automatic) if (auto* option = dynamic_cast<detail::Action*>(child); option && option->chip) focus = option;
        }
        if (focus) focus->take_focus(); else palette->take_focus();
        Fl::grab(&popup);
        while (!alive.deleted() && anchor.visible_r() && anchor.active_r() && !popup.action && popup.shown()) {
            Fl::wait(.05);
            // Losing native capture can prevent the outside press from ever
            // reaching FLTK. Treat that loss as cancellation, like a menu.
            bool captured = Fl::grab() == &popup;
#ifdef _WIN32
            captured = captured && GetCapture() != nullptr;
#endif
            if (!popup.action && !captured) popup.action = 3;
        }
        if (!alive.deleted() && anchor.visible_r() && popup.action == 1) chosen = palette->selected_color();
    } catch (...) { restore(); throw; }
    restore();
    if (!alive.deleted() && anchor.visible_r() && popup.action == 2) return edit(current,std::move(translate));
    return chosen;
}

Button::Button(int x,int y,int width,int height,const char* label) : Fl_Menu_Button(x,y,width,height,label) {}
void Button::kind(Kind value) {
    if (value != Kind::text && value != Kind::highlight) throw std::invalid_argument("Unknown color palette kind");
    kind_ = value;
}
void Button::translator(Translate value) { translate_ = std::move(value); }
void Button::selected_color(Color value) { detail::valid(value); if (selected_ != value) { selected_ = value; redraw(); } }
void Button::contrast_color(Color value) { detail::valid(value,false); contrast_ = value; }

// The host may destroy this control while the nested menu is open or on commit.
void Button::open() {
    Fl_Widget_Tracker alive(this);
    const auto color = choose(*this,kind_,selected_,translate_,contrast_);
    if (alive.deleted() || !color) return;
    selected_ = *color; set_changed(); do_callback();
}
// Keep standard menu-arrow painting while using the component's palette content.
int Button::handle(int event) {
    if (event == FL_ENTER || event == FL_LEAVE || event == FL_FOCUS || event == FL_UNFOCUS) { redraw(); return 1; }
    if (!active_r()) return 0;
    if ((event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) ||
        (event == FL_KEYDOWN && (Fl::event_key() == ' ' || Fl::event_key() == FL_Enter ||
            (Fl::event_key() == FL_Down && Fl::event_state(FL_ALT))))) {
        if (Fl::visible_focus()) take_focus();
        open(); return 1;
    }
    return event == FL_RELEASE || event == FL_DRAG ? 1 : 0;
}
}
