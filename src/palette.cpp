// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#include <fltk_colorchooser/color_chooser.h>
#include "swatch.h"
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Box.H>
#include <array>
#include <vector>

namespace fltk_colorchooser {
using detail::Swatch;
struct Palette::Data {
    Palette& owner;
    Kind kind;
    Color selected = automatic, against;
    Fl_Check_Button* filter;
    Fl_Button* special;
    std::vector<Swatch*> tiles;
    // Own no widgets here: profile controls transfer directly to the native group.
    Data(Palette& view,Kind profile,Translate translate) : owner(view),kind(profile),against(profile == Kind::text ? 0xffffff : 0) {
        const int x = owner.x(), y = owner.y(), width = owner.w();
        filter = new Fl_Check_Button(x+10,y+6,width-20,28);
        filter->copy_label(detail::tr(translate,"High contrast only").c_str());
        filter->copy_tooltip(detail::tr(translate,"Colors with at least 4.5:1 contrast against the document color").c_str());
        filter->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->refresh(); },this);
        auto* automatic_button = new detail::Action(x+10,y+(profile == Kind::text ? 40 : 148),width-20,28);
        automatic_button->chip = profile == Kind::text ? 1 : 2;
        special = automatic_button;
        special->copy_label(detail::tr(translate,profile == Kind::text ? "Automatic" : "No color").c_str());
        special->callback([](Fl_Widget*,void* p) { static_cast<Data*>(p)->commit(automatic); },this);
        if (profile == Kind::highlight) {
            constexpr std::array<Color,15> colors{0xffff00,0x00ff00,0x00ffff,0xff00ff,0x0000ff,
                0xff0000,0x000080,0x008080,0x008000,0x800080,0x800000,0x808000,0x808080,0xc0c0c0,0};
            const int step = (width-20)/5;
            for (std::size_t i = 0; i < colors.size(); ++i)
                add(x+10+static_cast<int>(i%5)*step,y+42+static_cast<int>(i/5)*32,step-2,30,colors[i]);
        } else {
            heading(x+10,y+74,width-20,detail::tr(translate,"Palette colors"));
            constexpr std::array<Color,10> base{0xffffff,0,0xe7e6e6,0x44546a,0x4472c4,0xed7d31,0xa5a5a5,0xffc000,0x5b9bd5,0x70ad47};
            const int step = (width-20)/10;
            for (std::size_t column = 0; column < base.size(); ++column) {
                add(x+10+static_cast<int>(column)*step,y+100,step-2,28,base[column]);
                for (int row = 0; row < 5; ++row)
                    add(x+10+static_cast<int>(column)*step,y+134+row*21,step-2,21,shade(base[column],row));
            }
            heading(x+10,y+246,width-20,detail::tr(translate,"Standard colors"));
            constexpr std::array<Color,10> standard{0xc00000,0xff0000,0xffc000,0xffff00,0x92d050,0x00b050,0x00b0f0,0x0070c0,0x002060,0x7030a0};
            for (std::size_t i = 0; i < standard.size(); ++i) add(x+10+static_cast<int>(i)*step,y+272,step-2,28,standard[i]);
        }
    }
    // Palette variations resolve to explicit RGB; they are not document-theme links.
    static Color shade(Color base,int row) {
        const double amount[]{.8,.6,.4,-.25,-.5};
        Color result = 0;
        for (int shift : {16,8,0}) {
            const auto c = static_cast<int>((base>>shift)&255); const double t = amount[row];
            int value = static_cast<int>(std::lround(t >= 0 ? c+(255-c)*t : c*(1+t)));
            if (base == 0xffffff) value = 230-row*44;
            if (base == 0) value = 128-row*24;
            result |= static_cast<Color>(std::clamp(value,0,255))<<shift;
        }
        return result;
    }
    static void heading(int x,int y,int width,const std::string& text) {
        auto* label = new Fl_Box(x,y,width,20); label->copy_label(text.c_str());
        label->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE); label->labelfont(FL_HELVETICA_BOLD); label->labelsize(13);
    }
    void add(int x,int y,int w,int h,Color color) {
        auto* tile = new Swatch(x,y,w,h,color);
        tile->callback([](Fl_Widget* widget,void* p) { static_cast<Data*>(p)->commit(static_cast<Swatch*>(widget)->rgb); },this);
        tiles.push_back(tile);
    }
    // Filtering changes presentation only, retaining the current authored choice.
    void refresh() {
        for (auto* tile : tiles) {
            tile->selected = tile->rgb == selected;
            if (!filter->value() || detail::contrast(tile->rgb,against) >= 4.5) tile->activate(); else tile->deactivate();
            tile->redraw();
        }
        special->value(selected == automatic); special->redraw();
    }
    void commit(Color color) { selected = color; refresh(); owner.set_changed(); owner.do_callback(); }
};

// FLTK owns the swatches and checkbox; Data retains only their borrowed pointers.
Palette::Palette(int x,int y,int width,Kind kind,Translate translate)
    : Fl_Group(x,y,width,kind == Kind::text ? 312 : 188) {
    if (width < 180 || width > 1024 || (kind != Kind::text && kind != Kind::highlight))
        throw std::invalid_argument("Invalid color palette geometry or kind");
    box(FL_FLAT_BOX); resizable(nullptr);
    data_ = std::make_unique<Data>(*this,kind,std::move(translate));
    end(); data_->refresh();
}
Palette::~Palette() = default;
Color Palette::selected_color() const { return data_->selected; }
void Palette::selected_color(Color value) { detail::valid(value); data_->selected = value; data_->refresh(); }
void Palette::contrast_color(Color value) { detail::valid(value,false); data_->against = value; data_->refresh(); }
void Palette::contrast_only(bool value) { data_->filter->value(value); data_->refresh(); }
bool Palette::contrast_only() const { return data_->filter->value() != 0; }

// Arrows move native focus through enabled tiles; Enter/Space commits separately.
int Palette::handle(int event) {
    if (event == FL_KEYDOWN) {
        const auto key = Fl::event_key();
        if (key == FL_Left || key == FL_Right || key == FL_Up || key == FL_Down) {
            Swatch* current = nullptr; Swatch* next = nullptr; double score = 1e20;
            for (auto* tile : data_->tiles) if (Fl::focus() == tile) current = tile;
            for (auto* tile : data_->tiles) {
                if (!tile->active_r() || tile == current) continue;
                if (!current) { next = tile; break; }
                const double dx = tile->x()+tile->w()/2.-current->x()-current->w()/2.;
                const double dy = tile->y()+tile->h()/2.-current->y()-current->h()/2.;
                const bool horizontal = key == FL_Left || key == FL_Right;
                const double forward = (horizontal ? dx : dy)*(key == FL_Left || key == FL_Up ? -1 : 1);
                const double distance = forward+8*std::abs(horizontal ? dy : dx);
                if (forward > 0 && distance < score) { score = distance; next = tile; }
            }
            if (next) next->take_focus();
            return 1;
        }
    }
    // Commit callbacks may delete this Palette; only hover dispatch needs a
    // post-dispatch visit, never release/keyboard callback paths.
    if (!detail::hover_event(event)) return Fl_Group::handle(event);
    const int handled=Fl_Group::handle(event);
    detail::update_hover(*this,event);
    return handled;
}
}
