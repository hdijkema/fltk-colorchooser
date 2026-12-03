// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#include <fltk_colorchooser/color_chooser.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Value_Input.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <FL/platform.H>
#endif

using namespace fltk_colorchooser;
void require(bool condition,const char* text) { if (!condition) throw std::runtime_error(text); }
// Locate real native controls by owned captions/tooltips, without private headers.
Fl_Widget* find(Fl_Group& group,const char* text) {
    for (int i = 0; i < group.children(); ++i) {
        auto* child = group.child(i);
        if ((child->label() && std::string(child->label()) == text) || (child->tooltip() && std::string(child->tooltip()) == text)) return child;
        if (auto* nested = child->as_group()) if (auto* result = find(*nested,text)) return result;
    }
    return nullptr;
}
void key(Fl_Widget& widget,int value) {
    const int old = Fl::e_keysym; Fl::e_keysym = value; widget.handle(FL_KEYDOWN); Fl::e_keysym = old;
}
void capture(Fl_Window& window,const std::filesystem::path& path) {
    Fl::check(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(image && fl_write_png(path.string().c_str(),image.get()) == 0,"Cannot capture synthetic color UI");
}
struct PopupProbe { const char* tile; bool cancel = false, more = false, invoked = false; std::filesystem::path image; Fl_Window* parent = nullptr; };
// Timed callbacks interact only with the synthetic component's grabbed popup.
void popup_probe(void* context) {
    auto& probe = *static_cast<PopupProbe*>(context); auto* popup = Fl::grab();
    if (!popup) { Fl::add_timeout(.01,popup_probe,context); return; }
    probe.invoked = true;
    if (probe.parent) {
        require(Fl::modal() == popup,"Color popup did not become the active modal");
#ifdef _WIN32
        require(GetWindow(fl_xid(popup),GW_OWNER) == fl_xid(probe.parent),"Color popup has no native modal owner");
        SetWindowPos(fl_xid(probe.parent),HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        auto above = GetWindow(fl_xid(probe.parent),GW_HWNDPREV);
        while (above && above != fl_xid(popup)) above = GetWindow(above,GW_HWNDPREV);
        require(above == fl_xid(popup),"Color popup fell behind its modal owner");
#endif
    }
    if (!probe.image.empty()) capture(*popup,probe.image);
    if (probe.cancel) key(*popup,FL_Escape);
    else {
        auto* tile = find(*popup,probe.more ? "More colors..." : probe.tile);
        require(tile,"Missing palette color/action"); tile->do_callback();
    }
}
struct DialogProbe { bool accept, invalid = false, invoked = false; std::filesystem::path image; };
// Drive private draft edits and real native byte fields inside the modal loop.
void dialog_probe(void* context) {
    auto& probe = *static_cast<DialogProbe*>(context); auto* dialog = Fl::modal();
    if (!dialog || !dialog->label() || std::string(dialog->label()) != "Colors") { Fl::add_timeout(.01,dialog_probe,context); return; }
    probe.invoked = true;
    Fl_Tabs* tabs = nullptr; Fl_Color_Chooser* chooser = nullptr;
    for (int i = 0; i < dialog->children(); ++i) if (auto* p = dynamic_cast<Fl_Tabs*>(dialog->child(i))) tabs = p;
    require(tabs,"Missing color tabs");
    if (!probe.image.empty()) capture(*dialog,probe.image.parent_path()/"standard-colors.png");
    auto* custom = find(*dialog,"Custom"); require(custom,"Missing Custom tab"); tabs->value(custom);
    for (int i = 0; i < custom->as_group()->children(); ++i) if (auto* p = dynamic_cast<Fl_Color_Chooser*>(custom->as_group()->child(i))) chooser = p;
    require(chooser && chooser->mode() == 1,"RGB editor does not default to 0..255");
    for (int i = 3; i <= 5; ++i) {
        auto* input = dynamic_cast<Fl_Value_Input*>(chooser->child(i));
        require(input && input->minimum() == 0 && input->maximum() == 255,"RGB channel range is not byte based");
    }
    auto* hex = dynamic_cast<Fl_Input*>(find(*dialog,"Hexadecimal")); auto* ok = find(*dialog,"OK");
    require(hex && ok,"Missing hex/OK controls");
    auto* plane = find(*dialog,"White: top-left. Black: bottom edge. Arrow keys adjust; Home selects white, End black.");
    require(plane,"Missing rectangular RGB color plane");
    key(*plane,FL_Home); require(std::string(hex->value()) == "#FFFFFF","Home did not select exact white");
    key(*plane,FL_End); require(std::string(hex->value()) == "#000000","End did not select exact black");
    const int old_x = Fl::e_x, old_y = Fl::e_y, old_button = Fl::e_keysym;
    Fl::e_x = plane->x()+Fl::box_dx(plane->box())+1; Fl::e_y = plane->y()+Fl::box_dy(plane->box())+1;
    Fl::e_keysym = FL_Button+FL_LEFT_MOUSE; plane->handle(FL_PUSH); plane->handle(FL_RELEASE);
    require(std::string(hex->value()) == "#FFFFFF","Top-left corner did not select exact white");
    Fl::e_x = plane->x()+plane->w()/2; Fl::e_y = plane->y()+plane->h()-Fl::box_dy(plane->box())-2;
    plane->handle(FL_PUSH); plane->handle(FL_RELEASE);
    Fl::e_x = old_x; Fl::e_y = old_y; Fl::e_keysym = old_button;
    require(std::string(hex->value()) == "#000000","Bottom edge did not select exact black");
    hex->take_focus(); hex->value("#12GG00"); hex->do_callback(); require(!ok->active(),"Malformed hex was accepted");
    if (!probe.invalid) { hex->value("#1270C0"); hex->do_callback(); require(ok->active(),"Valid hex was rejected"); }
    if (!probe.image.empty()) capture(*dialog,probe.image);
    find(*dialog,probe.accept ? "OK" : "Cancel")->do_callback();
}

// Exercise actual palette/draft publication, cancellation and nested native lifetime.
int main(int argc,char** argv) {
    try {
        const std::filesystem::path output = argc == 2 ? argv[1] : "proof"; std::filesystem::create_directories(output);
        Fl_Double_Window window(500,400,"Synthetic color tests");
        auto* anchor = new Button(20,20,160,30,"Color");
        auto* palette = new Palette(20,70,308,Kind::text);
        int commits = 0; palette->callback([](Fl_Widget*,void* p) { ++*static_cast<int*>(p); },&commits);
        window.end(); window.show(); Fl::check();
        palette->selected_color(0x1270c0); palette->contrast_only(true);
        require(!commits && palette->selected_color() == 0x1270c0,"Filtering/setter authored a color");
        require(!find(*palette,"#FFFFFF")->active() && find(*palette,"#000000")->active(),"Text contrast filtering uses the wrong reference");
        palette->contrast_only(false); find(*palette,"#C00000")->do_callback();
        require(commits == 1 && palette->selected_color() == 0xc00000,"Swatch did not commit once");
        find(*palette,"Automatic")->do_callback(); require(commits == 2 && palette->selected_color() == automatic,"Automatic collapsed to black");
        bool rejected = false; try { palette->selected_color(automatic+1); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected && palette->selected_color() == automatic,"Invalid setter damaged selection");
        anchor->take_focus(); auto* saved_focus = Fl::focus(); auto* saved_group = Fl_Group::current();
        bool translation_failed = false;
        try { (void)edit(0,[](std::string_view) -> std::string { throw std::runtime_error("Synthetic translation failure"); }); }
        catch (const std::runtime_error&) { translation_failed = true; }
        require(translation_failed && Fl::focus() == saved_focus && Fl_Group::current() == saved_group,
                "Translation failure did not restore native construction/focus state");
        PopupProbe cancel{nullptr,true,false,false,output/"text-palette.png"}; Fl::add_timeout(.01,popup_probe,&cancel);
        require(!choose(*anchor,Kind::text,0xc00000),"Palette Escape authored a result"); Fl::remove_timeout(popup_probe,&cancel);
        require(cancel.invoked && !Fl::grab(),"Palette did not release its grab");
        int button_commits = 0;
        anchor->callback([](Fl_Widget*,void* p) { ++*static_cast<int*>(p); },&button_commits);
        PopupProbe button_pick{"#C00000"}; Fl::add_timeout(.01,popup_probe,&button_pick);
        key(*anchor,' '); Fl::remove_timeout(popup_probe,&button_pick);
        require(button_pick.invoked && button_commits == 1 && anchor->selected_color() == 0xc00000,"Native color button did not publish once");
        PopupProbe button_cancel{nullptr,true}; Fl::add_timeout(.01,popup_probe,&button_cancel);
        anchor->open(); Fl::remove_timeout(popup_probe,&button_cancel);
        require(button_commits == 1 && anchor->selected_color() == 0xc00000,"Button cancellation changed its value or emitted a callback");
        PopupProbe select{"#FFFF00"}; Fl::add_timeout(.01,popup_probe,&select);
        require(choose(*anchor,Kind::highlight,automatic) == Color{0xffff00},"Highlight selection failed"); Fl::remove_timeout(popup_probe,&select);
        DialogProbe reject{false}; Fl::add_timeout(.01,dialog_probe,&reject);
        require(!edit(0xc00000),"Dialog Cancel authored its private draft"); Fl::remove_timeout(dialog_probe,&reject);
        DialogProbe accept{true,false,false,output/"custom-rgb.png"}; Fl::add_timeout(.01,dialog_probe,&accept);
        require(edit(0xc00000) == Color{0x1270c0},"RGB/hex draft did not commit"); Fl::remove_timeout(dialog_probe,&accept);
        PopupProbe more{nullptr,false,true}; DialogProbe nested{true};
        Fl::add_timeout(.01,popup_probe,&more); Fl::add_timeout(.02,dialog_probe,&nested);
        require(choose(*anchor,Kind::text,0) == Color{0x1270c0},"More colors did not restore grab before modal editing");
        Fl::remove_timeout(popup_probe,&more); Fl::remove_timeout(dialog_probe,&nested);
        require(more.invoked && nested.invoked && !Fl::grab(),"Nested palette/dialog lifetime failed");
        {
            Fl_Double_Window parent(500,500,"Parent modal");
            auto* control = new Button(20,20,160,30,"Nested color"); parent.end(); parent.set_modal(); parent.show();
            PopupProbe parent_more{nullptr,false,true}; parent_more.parent = &parent; DialogProbe child{true};
            Fl::add_timeout(.01,popup_probe,&parent_more); Fl::add_timeout(.02,dialog_probe,&child);
            require(choose(*control,Kind::text,0) == Color{0x1270c0} && Fl::modal() == &parent,
                "Nested color editor did not restore its parent modal");
            Fl::remove_timeout(popup_probe,&parent_more); Fl::remove_timeout(dialog_probe,&child); parent.hide();
        }
        window.begin(); auto* removed = new Button(220,20,160,30,"Transient"); window.end();
        Fl::add_timeout(.02,[](void* p) { delete static_cast<Button*>(p); },removed);
        removed->open(); require(!Fl::grab(),"Anchor destruction retained a color popup grab");
        Fl::background(36,39,44); Fl::foreground(241,241,241); Fl::background2(30,32,36);
        PopupProbe dark{nullptr,true,false,false,output/"highlight-dark.png"}; Fl::add_timeout(.01,popup_probe,&dark);
        require(!choose(*anchor,Kind::highlight,0xffff00),"Dark palette cancel changed value"); Fl::remove_timeout(popup_probe,&dark);
        window.hide(); std::cout << "PASS palette values/filtering, commit/cancel, RGB255/hex and nested dialogs\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
