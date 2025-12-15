#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include "security_collector.hpp"

using namespace ftxui;

class SecurityMonitor {
private:
    std::vector<std::string> lines;
    int scroll_position = 0;
    bool collecting = false;

public:
    SecurityMonitor() {
        load_data();
    }

    void load_data() {
        if (collecting) return; // Prevent concurrent collection
        collecting = true;

        lines.clear();
        lines.push_back("Collecting system security data...");
        lines.push_back("This may take a few seconds...");

        try {
            lines = SecurityCollector::collect_security_data();
        } catch (const std::exception& e) {
            lines.clear();
            lines.push_back("Error collecting security data:");
            lines.push_back(e.what());
        }

        collecting = false;
    }

    Element render_line(const std::string& line) {
        // Headers
        if (line.substr(0, 1) == "#") {
            if (line.substr(0, 3) == "###") {
                return text(line) | color(Color::Cyan) | bold;
            } else if (line.substr(0, 2) == "##") {
                return text(line) | color(Color::CyanLight) | bold;
            } else {
                return text(line) | color(Color::Blue) | bold;
            }
        }

        // Separators
        if (line.substr(0, 3) == "---") {
            return separator() | color(Color::GrayDark);
        }

        // Status indicators
        if (line.find("✓") != std::string::npos) {
            return text(line) | color(Color::Green);
        }
        if (line.find("✗") != std::string::npos) {
            return text(line) | color(Color::Red);
        }
        if (line.find("⚠️") != std::string::npos) {
            return text(line) | color(Color::Yellow);
        }

        // Bold items (list items, etc)
        if (line.substr(0, 2) == "**" || line.substr(0, 1) == "-") {
            return text(line) | bold;
        }

        // Regular text
        return text(line);
    }

    Element render(int height) {
        Elements content;

        int start = scroll_position;
        int end = std::min(start + height - 10, static_cast<int>(lines.size()));

        for (int i = start; i < end; i++) {
            if (i < static_cast<int>(lines.size())) {
                content.push_back(render_line(lines[i]));
            }
        }

        return vbox(std::move(content)) | flex;
    }

    void scroll_up() {
        if (scroll_position > 0) {
            scroll_position--;
        }
    }

    void scroll_down() {
        if (scroll_position < static_cast<int>(lines.size()) - 10) {
            scroll_position++;
        }
    }

    void page_up(int page_size) {
        scroll_position -= page_size;
        if (scroll_position < 0) {
            scroll_position = 0;
        }
    }

    void page_down(int page_size) {
        scroll_position += page_size;
        int max_scroll = static_cast<int>(lines.size()) - 10;
        if (scroll_position > max_scroll) {
            scroll_position = max_scroll > 0 ? max_scroll : 0;
        }
    }

    void jump_to_top() {
        scroll_position = 0;
    }

    void jump_to_bottom() {
        int max_scroll = static_cast<int>(lines.size()) - 10;
        scroll_position = max_scroll > 0 ? max_scroll : 0;
    }

    int get_scroll_position() const { return scroll_position; }
    int get_line_count() const { return lines.size(); }
};

std::string get_current_time() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

int main() {
    auto screen = ScreenInteractive::Fullscreen();
    SecurityMonitor monitor;

    auto component = Renderer([&] {
        int height = screen.dimy();
        int width = screen.dimx();

        // Title bar
        auto title = hbox({
            text(" SYSTEM SECURITY MONITOR ") | bold,
            filler(),
            text(" " + get_current_time() + " ")
        }) | bgcolor(Color::Blue) | color(Color::White);

        // Main content
        auto content = monitor.render(height);

        // Status bar
        std::string status = " Line " + std::to_string(monitor.get_scroll_position() + 1) +
                           "/" + std::to_string(monitor.get_line_count()) +
                           " | [↑/↓] Scroll | [PgUp/PgDn] Page | [Home/End] | [R] Refresh | [Q] Quit ";

        auto status_bar = text(status) | bgcolor(Color::GrayDark) | color(Color::White);

        // Main layout
        return vbox({
            title,
            separator(),
            content | flex | border,
            separator(),
            status_bar
        });
    });

    // Handle keyboard events
    component |= CatchEvent([&](Event event) {
        if (event == Event::Character('q') || event == Event::Character('Q')) {
            screen.ExitLoopClosure()();
            return true;
        }
        if (event == Event::Character('r') || event == Event::Character('R')) {
            monitor.load_data();
            return true;
        }
        if (event == Event::ArrowUp) {
            monitor.scroll_up();
            return true;
        }
        if (event == Event::ArrowDown) {
            monitor.scroll_down();
            return true;
        }
        if (event == Event::PageUp) {
            monitor.page_up(20);
            return true;
        }
        if (event == Event::PageDown) {
            monitor.page_down(20);
            return true;
        }
        if (event == Event::Home) {
            monitor.jump_to_top();
            return true;
        }
        if (event == Event::End) {
            monitor.jump_to_bottom();
            return true;
        }
        return false;
    });

    screen.Loop(component);

    return 0;
}
