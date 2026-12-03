// SPDX-License-Identifier: LGPL-2.0-only WITH FLTK-exception
#pragma once
#include <FL/Fl_Group.H>
#include <FL/Fl_Menu_Button.H>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace fltk_colorchooser {
using Color = std::uint32_t; // Explicit sRGB 0xRRGGBB, never an FLTK palette index.
inline constexpr Color automatic = 0x1000000; // Automatic ink / no highlight.
enum class Kind { text, highlight };
using Translate = std::function<std::string(std::string_view)>;

// goal: Select one explicit RGB/automatic value using visible native swatch buttons.
// pre: GUI thread, ordinary FLTK parent ownership. Translator resources outlive it.
// result: Setters/filtering are silent; a deliberate tile/automatic action emits
//         one native callback. Hover/navigation never commits a color.
// internals: Fixed text/highlight profiles, independent selection and contrast
//            filtering against an explicit document color, not UI theme chrome.
class Palette : public Fl_Group {
public:
    Palette(int x,int y,int width,Kind kind,Translate translate = {});
    ~Palette() override;
    Color selected_color() const;
    void selected_color(Color value); // RGB or automatic; invalid input throws unchanged.
    void contrast_color(Color value); // RGB only; default white for ink, black for highlight.
    void contrast_only(bool value); // Disables colors below 4.5:1; no callback.
    bool contrast_only() const;
    int handle(int event) override;
private:
    struct Data;
    std::unique_ptr<Data> data_;
};

// goal: Choose from a palette anchored below a native control, with More colors.
// pre: GUI thread; anchor remains borrowed/tracked, translator lives through call.
// result: RGB/automatic after a deliberate choice; nullopt on Escape/outside/close
//         or anchor destruction. Cancel never changes caller-owned state.
// internals: Native menu window/grab with restoration before an optional edit dialog.
std::optional<Color> choose(Fl_Widget& anchor,Kind kind,Color current,
    Translate translate = {},std::optional<Color> contrast = {});

// goal: Edit a private RGB draft in Standard/Custom tabs and New/Current previews.
// pre: GUI thread; current is RGB or automatic (resolved to black for RGB editing).
// result: Explicit RGB on OK; nullopt on Cancel/Escape/close. No host callbacks/IO.
// internals: Standard swatches and native Fl_Color_Chooser defaulting to byte RGB,
//            synchronized hex input, validation and native modal/focus restoration.
std::optional<Color> edit(Color current,Translate translate = {});

// goal: Supply a native menu-arrow control opening this component's palette.
// pre: GUI thread and parent ownership as for Fl_Menu_Button; no menu items needed.
// result: One native callback on confirmed choice, setters and cancellation silent.
// internals: Standard native arrow drawing, specialized press/Space/Alt+Down popup.
// Use open(), not Fl_Menu_Button::popup(), for the specialized palette.
class Button : public Fl_Menu_Button {
public:
    Button(int x,int y,int width,int height,const char* label = nullptr);
    void kind(Kind value);
    void translator(Translate value);
    void selected_color(Color value);
    Color selected_color() const noexcept { return selected_; }
    void contrast_color(Color value);
    void open();
    int handle(int event) override;
private:
    Kind kind_ = Kind::text;
    Color selected_ = automatic;
    std::optional<Color> contrast_;
    Translate translate_;
};
}
