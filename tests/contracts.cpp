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
    Fl::check(); window.make_current(); std::unique_ptr<Fl_RGB_Image> image(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(image && fl_write_png(path.string().c_str(),image.get()) == 0,"Cannot capture synthetic color UI");
}
// Repainting a hovered tile locally must restore its original pixels on leave,
// without relying on a later whole-window redraw to erase the thick border.
void check_hover(Fl_Window& window,Fl_Widget& tile,const std::filesystem::path& output) {
    Fl::flush(); window.make_current();
    std::unique_ptr<Fl_RGB_Image> before(fl_capture_window(&window,0,0,window.w(),window.h()));
    tile.handle(FL_ENTER); Fl::flush();
    tile.handle(FL_LEAVE); Fl::flush(); window.make_current();
    std::unique_ptr<Fl_RGB_Image> after(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(before && after && before->d()==3 && after->d()==3,"Cannot capture hover pixels");
    const double density=double(before->data_w())/window.w();
    const int left=static_cast<int>(tile.x()*density),top=static_cast<int>(tile.y()*density);
    const int right=static_cast<int>((tile.x()+tile.w())*density),bottom=static_cast<int>((tile.y()+tile.h())*density);
    const int stride=before->ld() ? before->ld() : before->data_w()*3;
    const int after_stride=after->ld() ? after->ld() : after->data_w()*3;
    bool equal=true;
    for(int y=top;y<bottom;++y) for(int x=left*3;x<right*3;++x)
        equal=equal && before->data()[0][y*stride+x]==after->data()[0][y*after_stride+x];
    if(!equal) {
        fl_write_png((output/"hover-before.png").string().c_str(),before.get());
        fl_write_png((output/"hover-after.png").string().c_str(),after.get());
    }
    require(equal,"Leaving a color swatch retained hover border pixels");
}
int hover_failures=0;
// Route real mouse moves through the native window and FLTK groups. A grabbed
// menu deliberately suppresses FL_LEAVE; direct tile ENTER/LEAVE misses that case.
void move_pointer(Fl_Window& window,int x,int y) {
#ifdef _WIN32
    const auto scale=Fl::screen_scale(window.screen_num());
    SendMessageW(fl_xid(&window),WM_MOUSEMOVE,0,MAKELPARAM(static_cast<int>(x*scale),static_cast<int>(y*scale)));
#else
    const int old_x=Fl::e_x,old_y=Fl::e_y,old_rx=Fl::e_x_root,old_ry=Fl::e_y_root;
    Fl::e_x=x; Fl::e_y=y; Fl::e_x_root=window.x_root()+x; Fl::e_y_root=window.y_root()+y;
    Fl::handle(FL_MOVE,&window);
    Fl::e_x=old_x; Fl::e_y=old_y; Fl::e_x_root=old_rx; Fl::e_y_root=old_ry;
#endif
    Fl::flush();
}
// After visiting every tile and returning to a gap, every pixel must match the
// original settled palette. The pointer never moves outside this owned fixture.
void check_hover_route(Fl_Window& window,Fl_Group& group,const std::filesystem::path& output,const char* name) {
    Fl::check();
#ifdef _WIN32
    UpdateWindow(fl_xid(&window));
#endif
    const int gap_x=group.x()+4,gap_y=group.y()+group.h()-4;
    move_pointer(window,gap_x,gap_y); window.redraw(); Fl::flush(); window.make_current();
    std::unique_ptr<Fl_RGB_Image> before(fl_capture_window(&window,0,0,window.w(),window.h()));
    const auto* palette=dynamic_cast<Palette*>(&group);
    const auto selected=palette ? palette->selected_color() : automatic;
    int visited=0;
    for(int i=0;i<group.children();++i) {
        auto* tile=group.child(i);
        if(!tile->tooltip() || tile->tooltip()[0]!='#' || !tile->active_r()) continue;
        move_pointer(window,tile->x()+tile->w()/2,tile->y()+tile->h()/2);
        ++visited;
        if(visited==2) {
            window.make_current();
            std::unique_ptr<Fl_RGB_Image> moving(fl_capture_window(&window,0,0,window.w(),window.h()));
            require(before && moving && before->d()==3 && moving->d()==3,"Missing active hover capture");
            const int stride=before->ld() ? before->ld() : before->data_w()*3;
            const int moving_stride=moving->ld() ? moving->ld() : moving->data_w()*3;
            bool changed=false;
            for(int y=0;y<before->data_h();++y) for(int x=0;x<before->data_w()*3;++x)
                changed=changed || before->data()[0][y*stride+x]!=moving->data()[0][y*moving_stride+x];
            require(changed,"Native mouse route did not display hover feedback");
            fl_write_png((output/(std::string(name)+"-moving.png")).string().c_str(),moving.get());
        }
    }
    // Crossing a popup's More colors row and its outer bounds must also clear
    // tile hover without committing or dismissing on mere motion.
    if (palette) move_pointer(window,window.w()/2,window.h()-16);
    move_pointer(window,window.w()+8,window.h()+8);
    move_pointer(window,gap_x,gap_y); window.make_current();
    std::unique_ptr<Fl_RGB_Image> after(fl_capture_window(&window,0,0,window.w(),window.h()));
    require(visited>10 && before && after && before->d()==3 && after->d()==3,"Missing native multi-tile hover capture");
    const int stride=before->ld() ? before->ld() : before->data_w()*3;
    const int after_stride=after->ld() ? after->ld() : after->data_w()*3;
    bool equal=true;
    for(int y=0;y<before->data_h();++y) for(int x=0;x<before->data_w()*3;++x)
        equal=equal && before->data()[0][y*stride+x]==after->data()[0][y*after_stride+x];
    fl_write_png((output/(std::string(name)+"-before.png")).string().c_str(),before.get());
    fl_write_png((output/(std::string(name)+"-after.png")).string().c_str(),after.get());
    if (!equal) { ++hover_failures; std::cerr << name << ": native multi-tile mouse route retained hover pixels\n"; }
    require(!palette || palette->selected_color()==selected,"Native hover route authored a color");
    std::cout << name << ": visited " << visited << " tiles, exact restored pixels=" << equal << '\n';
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
    if (!probe.image.empty()) {
        auto* palette=dynamic_cast<Palette*>(popup->child(0)); require(palette,"Missing popup palette");
        check_hover_route(*popup,*palette,probe.image.parent_path(),palette->h()>200 ? "grabbed-text-hover" : "grabbed-highlight-hover");
        capture(*popup,probe.image);
    }
    if (probe.cancel) key(*popup,FL_Escape);
    else {
        auto* tile = find(*popup,probe.more ? "More colors..." : probe.tile);
        require(tile,"Missing palette color/action"); tile->do_callback();
    }
}
struct DialogProbe { bool accept, invalid = false, invoked = false; std::filesystem::path image; };
struct DismissProbe { Fl_Window* parent; bool capture_loss=false,invoked=false,forced=false; };
// Bound a failed cancellation test; Escape is cleanup, never passing evidence.
void dismiss_fallback(void* context) {
    auto& probe=*static_cast<DismissProbe*>(context);
    if(auto* popup=Fl::grab()) { probe.forced=true; key(*popup,FL_Escape); }
}
// Exercise the real Windows message translation/capture path without moving the
// desktop pointer or sending input to any window outside this synthetic fixture.
void dismiss_probe(void* context) {
    auto& probe=*static_cast<DismissProbe*>(context); auto* popup=Fl::grab();
    if(!popup) { Fl::add_timeout(.01,dismiss_probe,context); return; }
    probe.invoked=true;
    Fl::add_timeout(.2,dismiss_fallback,context);
#ifdef _WIN32
    if(probe.capture_loss) ReleaseCapture();
    else {
        const auto scale=Fl::screen_scale(probe.parent->screen_num());
        const auto point=MAKELPARAM(static_cast<int>((probe.parent->w()-5)*scale),static_cast<int>((probe.parent->h()-5)*scale));
        PostMessageW(fl_xid(probe.parent),WM_LBUTTONDOWN,MK_LBUTTON,point);
        PostMessageW(fl_xid(probe.parent),WM_LBUTTONUP,0,point);
    }
#else
    const int old_x=Fl::e_x_root,old_y=Fl::e_y_root;
    Fl::e_x_root=popup->x_root()-10; Fl::e_y_root=popup->y_root()-10;
    popup->handle(FL_PUSH); Fl::e_x_root=old_x; Fl::e_y_root=old_y;
#endif
}
// Drive private draft edits and real native byte fields inside the modal loop.
void dialog_probe(void* context) {
    auto& probe = *static_cast<DialogProbe*>(context); auto* dialog = Fl::modal();
    if (!dialog || !dialog->label() || std::string(dialog->label()) != "Colors") { Fl::add_timeout(.01,dialog_probe,context); return; }
    probe.invoked = true;
    Fl_Tabs* tabs = nullptr; Fl_Color_Chooser* chooser = nullptr;
    for (int i = 0; i < dialog->children(); ++i) if (auto* p = dynamic_cast<Fl_Tabs*>(dialog->child(i))) tabs = p;
    require(tabs,"Missing color tabs");
    if (!probe.image.empty()) {
        check_hover_route(*dialog,*tabs->value()->as_group(),probe.image.parent_path(),"honeycomb-hover");
        capture(*dialog,probe.image.parent_path()/"standard-colors.png");
    }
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
        anchor->take_focus(); Fl::check();
        check_hover(window,*find(*palette,"#4472C4"),output);
        check_hover(window,*find(*palette,"#ED7D31"),output);
        require(commits==2 && palette->selected_color()==automatic,"Hover authored a color selection");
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
        DismissProbe outside{&window}; Fl::add_timeout(.01,dismiss_probe,&outside);
        anchor->open(); Fl::remove_timeout(dismiss_probe,&outside); Fl::remove_timeout(dismiss_fallback,&outside);
        require(outside.invoked && !outside.forced && !Fl::grab() && button_commits==1 && anchor->selected_color()==0xc00000,
            "Outside press did not cancel silently and release the popup");
#ifdef _WIN32
        DismissProbe lost{&window,true}; Fl::add_timeout(.01,dismiss_probe,&lost);
        anchor->open(); Fl::remove_timeout(dismiss_probe,&lost); Fl::remove_timeout(dismiss_fallback,&lost);
        require(lost.invoked && !lost.forced && !Fl::grab() && button_commits==1 && anchor->selected_color()==0xc00000,
            "Native capture loss left the color popup open");
#endif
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
        window.hide(); require(!hover_failures,"Native multi-tile mouse routes retained hover pixels"); std::cout << "PASS palette values/filtering, commit/cancel, RGB255/hex and nested dialogs\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
