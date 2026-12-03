// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#include <fltk_colorchooser/color_chooser.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Box.H>
#include <string_view>

// Standalone native consumer: no document engine, CSS, clipboard or saved state.
int main(int argc,char** argv) {
    Fl_Double_Window window(420,180,"FLTK color chooser");
    auto* highlight = new fltk_colorchooser::Button(24,30,170,32,"Highlight");
    highlight->kind(fltk_colorchooser::Kind::highlight); highlight->selected_color(0xffff00);
    auto* ink = new fltk_colorchooser::Button(220,30,170,32,"Text color");
    auto* sample = new Fl_Box(24,92,366,54,"Reusable native color palettes");
    sample->box(FL_FLAT_BOX); sample->color(FL_WHITE); sample->labelcolor(FL_BLACK);
    ink->callback([](Fl_Widget* w,void* p) { auto color = static_cast<fltk_colorchooser::Button*>(w)->selected_color(); auto* sample = static_cast<Fl_Box*>(p); sample->labelcolor(color == fltk_colorchooser::automatic ? FL_BLACK : fl_rgb_color(static_cast<uchar>(color>>16),static_cast<uchar>(color>>8),static_cast<uchar>(color))); sample->redraw(); },sample);
    highlight->callback([](Fl_Widget* w,void* p) { auto color = static_cast<fltk_colorchooser::Button*>(w)->selected_color(); auto* sample = static_cast<Fl_Box*>(p); sample->color(color == fltk_colorchooser::automatic ? FL_WHITE : fl_rgb_color(static_cast<uchar>(color>>16),static_cast<uchar>(color>>8),static_cast<uchar>(color))); sample->redraw(); },sample);
    window.end(); window.show();
    if (argc == 2 && std::string_view(argv[1]) == "--smoke") Fl::add_timeout(.15,[](void* p) { static_cast<Fl_Double_Window*>(p)->hide(); },&window);
    return Fl::run();
}
