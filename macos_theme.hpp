#pragma once

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

using namespace ftxui;

// macOS Color Palette
namespace MacOSColors {
    // System Colors
    const Color SystemBlue = Color::RGB(0, 122, 255);      // #007AFF
    const Color SystemGreen = Color::RGB(52, 199, 89);     // #34C759
    const Color SystemRed = Color::RGB(255, 59, 48);       // #FF3B30
    const Color SystemOrange = Color::RGB(255, 149, 0);    // #FF9500
    const Color SystemYellow = Color::RGB(255, 204, 0);    // #FFCC00
    const Color SystemPurple = Color::RGB(175, 82, 222);   // #AF52DE
    const Color SystemGray = Color::RGB(142, 142, 147);    // #8E8E93

    // Background Colors
    const Color BackgroundPrimary = Color::RGB(28, 28, 30);     // Dark mode primary
    const Color BackgroundSecondary = Color::RGB(44, 44, 46);   // Dark mode secondary
    const Color BackgroundTertiary = Color::RGB(58, 58, 60);    // Dark mode tertiary

    // Light backgrounds for contrast
    const Color LightBackground = Color::RGB(72, 72, 74);
    const Color VeryLightBackground = Color::RGB(99, 99, 102);

    // Text Colors
    const Color TextPrimary = Color::RGB(255, 255, 255);
    const Color TextSecondary = Color::RGB(235, 235, 245);
    const Color TextTertiary = Color::RGB(174, 174, 178);

    // Border Colors
    const Color BorderSubtle = Color::RGB(56, 56, 58);
    const Color BorderMedium = Color::RGB(72, 72, 74);
}

// macOS-style UI Components
namespace MacOSTheme {

    // Status badge (like macOS pills)
    inline Element StatusBadge(const std::string& label, Color bg_color, Color text_color = MacOSColors::TextPrimary) {
        return hbox({
            ftxui::text(" "),
            ftxui::text(label) | color(text_color) | bold,
            ftxui::text(" ")
        }) | bgcolor(bg_color) | border;
    }

    // Success badge
    inline Element SuccessBadge(const std::string& text = "Enabled") {
        return StatusBadge(text, MacOSColors::SystemGreen);
    }

    // Warning badge
    inline Element WarningBadge(const std::string& text = "Warning") {
        return StatusBadge(text, MacOSColors::SystemOrange);
    }

    // Error badge
    inline Element ErrorBadge(const std::string& text = "Disabled") {
        return StatusBadge(text, MacOSColors::SystemRed);
    }

    // Info badge
    inline Element InfoBadge(const std::string& text) {
        return StatusBadge(text, MacOSColors::SystemBlue);
    }

    // Section header (like macOS grouped settings)
    inline Element SectionHeader(const std::string& title) {
        return vbox({
            text(""),
            text(title) | bold | color(MacOSColors::TextPrimary),
            text("")
        });
    }

    // Card/Panel background (like macOS preference panes)
    inline Decorator Card() {
        return bgcolor(MacOSColors::BackgroundSecondary) | border;
    }

    // Subtle separator
    inline Element SubtleSeparator() {
        return separator() | color(MacOSColors::BorderSubtle);
    }

    // Setting row (label + value)
    inline Element SettingRow(const std::string& label, Element value) {
        return hbox({
            text(label) | color(MacOSColors::TextSecondary) | size(WIDTH, EQUAL, 30),
            text(" "),
            value
        });
    }

    // Stat display (number + label)
    inline Element StatBox(const std::string& number, const std::string& label, Color num_color = MacOSColors::SystemBlue) {
        return vbox({
            text(number) | bold | color(num_color) | center | size(HEIGHT, EQUAL, 1),
            text(label) | color(MacOSColors::TextTertiary) | center | dim
        }) | flex;
    }

    // macOS-style button (simulated with borders)
    inline Decorator MacButton(Color color = MacOSColors::SystemBlue) {
        return bgcolor(color) | bold | border;
    }

    // Title bar
    inline Element TitleBar(const std::string& title, const std::string& subtitle = "") {
        if (subtitle.empty()) {
            return vbox({
                text(""),
                text(title) | bold | color(MacOSColors::TextPrimary) | center,
                text("")
            }) | bgcolor(MacOSColors::BackgroundTertiary);
        } else {
            return vbox({
                text(""),
                text(title) | bold | color(MacOSColors::TextPrimary) | center,
                text(subtitle) | color(MacOSColors::TextTertiary) | center | dim,
                text("")
            }) | bgcolor(MacOSColors::BackgroundTertiary);
        }
    }

    // Status indicator dot
    inline Element StatusDot(bool active) {
        return text(active ? "●" : "○") | color(active ? MacOSColors::SystemGreen : MacOSColors::SystemGray);
    }

    // Connection state indicator
    inline Element StateIndicator(const std::string& state) {
        Color state_color = MacOSColors::SystemGray;
        if (state == "ESTABLISHED") state_color = MacOSColors::SystemGreen;
        else if (state == "LISTEN") state_color = MacOSColors::SystemBlue;
        else if (state.find("SYN") != std::string::npos) state_color = MacOSColors::SystemYellow;
        else if (state.find("CLOSE") != std::string::npos) state_color = MacOSColors::SystemRed;

        return text(state) | color(state_color) | bold;
    }

    // Security level indicator
    inline Element SecurityLevel(int level) {
        // 0 = Critical, 1 = Warning, 2 = Good, 3 = Excellent
        std::string text_str;
        Color badge_color;

        switch(level) {
            case 0:
                text_str = "⚠ CRITICAL";
                badge_color = MacOSColors::SystemRed;
                break;
            case 1:
                text_str = "⚠ NEEDS ATTENTION";
                badge_color = MacOSColors::SystemOrange;
                break;
            case 2:
                text_str = "✓ PROTECTED";
                badge_color = MacOSColors::SystemGreen;
                break;
            case 3:
                text_str = "✓ SECURE";
                badge_color = MacOSColors::SystemBlue;
                break;
            default:
                text_str = "UNKNOWN";
                badge_color = MacOSColors::SystemGray;
        }

        return ftxui::text(text_str) | color(badge_color) | bold;
    }

    // Grouped box (like macOS grouped table views)
    inline Decorator GroupedBox() {
        return bgcolor(MacOSColors::BackgroundSecondary) | border | flex;
    }

    // Table header
    inline Decorator TableHeader() {
        return bgcolor(MacOSColors::BackgroundTertiary) | bold;
    }

    // Selected row
    inline Decorator SelectedRow() {
        return bgcolor(MacOSColors::LightBackground) | bold;
    }
}
