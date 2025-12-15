#pragma once

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

using namespace ftxui;

// Bubbletea-inspired Color Palette (Subtle & Modern)
namespace BubbleColors {
    // Soft, muted primary colors
    const Color Primary = Color::RGB(139, 92, 246);      // Soft purple
    const Color Success = Color::RGB(74, 222, 128);      // Soft green
    const Color Warning = Color::RGB(251, 191, 36);      // Soft amber
    const Color Danger = Color::RGB(248, 113, 113);      // Soft red
    const Color Info = Color::RGB(96, 165, 250);         // Soft blue

    // Neutral colors
    const Color Gray50 = Color::RGB(249, 250, 251);
    const Color Gray100 = Color::RGB(243, 244, 246);
    const Color Gray200 = Color::RGB(229, 231, 235);
    const Color Gray300 = Color::RGB(209, 213, 219);
    const Color Gray400 = Color::RGB(156, 163, 175);
    const Color Gray500 = Color::RGB(107, 114, 128);
    const Color Gray600 = Color::RGB(75, 85, 99);
    const Color Gray700 = Color::RGB(55, 65, 81);
    const Color Gray800 = Color::RGB(31, 41, 55);
    const Color Gray900 = Color::RGB(17, 24, 39);

    // Special accents
    const Color Accent1 = Color::RGB(167, 139, 250);     // Light purple
    const Color Accent2 = Color::RGB(110, 231, 183);     // Light teal
    const Color Accent3 = Color::RGB(252, 211, 77);      // Light yellow
}

namespace BubbleTheme {

    // Clean title with subtle styling
    inline Element Title(const std::string& title) {
        return vbox({
            text(""),
            hbox({
                text("  ∆ ") | color(BubbleColors::Primary) | bold,
                text(title) | bold | color(BubbleColors::Gray100),
                text(" ") | flex
            }),
            text("")
        }) | bgcolor(BubbleColors::Gray900);
    }

    // Section header
    inline Element SectionTitle(const std::string& title) {
        return hbox({
            text("▌") | color(BubbleColors::Primary),
            text(" " + title) | bold | color(BubbleColors::Gray200)
        });
    }

    // Info card/panel
    inline Decorator Card() {
        return bgcolor(BubbleColors::Gray800) | border;
    }

    // Subtle separator
    inline Element Line() {
        return separatorEmpty() | color(BubbleColors::Gray700);
    }

    // Status badge
    inline Element Badge(const std::string& label, Color bg, Color fg = BubbleColors::Gray900) {
        return hbox({
            ftxui::text(" " + label + " ") | bgcolor(bg) | color(fg) | bold
        });
    }

    // Success badge
    inline Element SuccessBadge(const std::string& text = "Active") {
        return Badge(text, BubbleColors::Success, BubbleColors::Gray900);
    }

    // Error badge
    inline Element ErrorBadge(const std::string& text = "Inactive") {
        return Badge(text, BubbleColors::Danger, BubbleColors::Gray900);
    }

    // Warning badge
    inline Element WarningBadge(const std::string& text) {
        return Badge(text, BubbleColors::Warning, BubbleColors::Gray900);
    }

    // Info badge
    inline Element InfoBadge(const std::string& text) {
        return Badge(text, BubbleColors::Info, BubbleColors::Gray900);
    }

    // Key-value row
    inline Element Row(const std::string& key, Element value) {
        return hbox({
            text("  " + key) | color(BubbleColors::Gray400) | size(WIDTH, EQUAL, 25),
            value | flex
        });
    }

    // Stat box
    inline Element Stat(const std::string& value, const std::string& label, Color accent = BubbleColors::Primary) {
        return vbox({
            text(value) | bold | color(accent) | center,
            text(label) | color(BubbleColors::Gray500) | center | dim
        }) | flex;
    }

    // Status indicator dot
    inline Element Dot(bool active, Color active_color = BubbleColors::Success) {
        return text(active ? "●" : "○") | color(active ? active_color : BubbleColors::Gray600);
    }

    // Connection state with color
    inline Element State(const std::string& state) {
        Color c = BubbleColors::Gray500;
        if (state == "ESTABLISHED") c = BubbleColors::Success;
        else if (state == "LISTEN") c = BubbleColors::Info;
        else if (state.find("SYN") != std::string::npos) c = BubbleColors::Warning;
        else if (state.find("CLOSE") != std::string::npos) c = BubbleColors::Danger;

        return text(state) | color(c);
    }

    // Table header row
    inline Decorator TableHeader() {
        return bgcolor(BubbleColors::Gray800) | bold | color(BubbleColors::Gray300);
    }

    // Selected row
    inline Decorator Selected() {
        return bgcolor(BubbleColors::Gray700) | bold;
    }

    // Footer/status bar
    inline Element Footer(const std::string& message) {
        return hbox({
            text("  " + message) | color(BubbleColors::Gray400) | dim,
            text(" ") | flex
        }) | bgcolor(BubbleColors::Gray900);
    }

    // Main background
    inline Decorator MainBg() {
        return bgcolor(BubbleColors::Gray900);
    }

    // Panel background
    inline Decorator PanelBg() {
        return bgcolor(BubbleColors::Gray800);
    }
}
