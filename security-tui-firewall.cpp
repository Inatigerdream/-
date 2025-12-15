#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <thread>
#include "security_collector.hpp"
#include "firewall_manager.hpp"
#include "pfctl_manager.hpp"

using namespace ftxui;

std::string get_current_time() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

// Dashboard Tab
Component DashboardTab(ScreenInteractive* screen) {
    auto status_lines = std::make_shared<std::vector<std::string>>();
    auto collecting = std::make_shared<bool>(false);
    auto selected_line = std::make_shared<int>(0);

    auto load_data = [=]() {
        if (*collecting) return;
        *collecting = true;
        *status_lines = SecurityCollector::collect_security_data();
        *collecting = false;
        screen->Post(Event::Custom);
    };

    // Initial load
    load_data();

    auto refresh_btn = Button("Refresh (R)", [=]() {
        load_data();
        *selected_line = 0;
    }, ButtonOption::Animated(Color::Cyan));

    auto container = Container::Vertical({ refresh_btn });

    auto color_line = [](const std::string& line) -> Element {
        // Color coding based on content
        if (line.find("#") == 0) {
            if (line.find("###") == 0) {
                return text(line) | color(Color::Cyan) | bold;
            } else if (line.find("##") == 0) {
                return text(line) | color(Color::CyanLight) | bold;
            } else {
                return text(line) | color(Color::Blue) | bold;
            }
        } else if (line.find("---") == 0) {
            return separator() | color(Color::GrayDark);
        } else if (line.find("✓") != std::string::npos) {
            return text(line) | color(Color::Green);
        } else if (line.find("✗") != std::string::npos) {
            return text(line) | color(Color::Red);
        } else if (line.find("⚠️") != std::string::npos) {
            return text(line) | color(Color::Yellow);
        } else if (line.find("**") == 0 || line.find("-") == 0) {
            return text(line) | bold;
        }
        return text(line);
    };

    return Renderer(container, [=] {
        Elements content;

        for (const auto& line : *status_lines) {
            content.push_back(color_line(line));
        }

        return vbox({
            vbox(std::move(content)) | focusPositionRelative(0,
                static_cast<float>(*selected_line) / std::max(1, static_cast<int>(status_lines->size()) - 1)
            ) | vscroll_indicator | frame | flex,
            separator(),
            hbox({
                refresh_btn->Render(),
                text("  Press ↑/↓ to scroll | PgUp/PgDn | Home/End") | dim
            })
        }) | flex;
    }) | CatchEvent([=](Event event) {
        if (event == Event::ArrowUp && *selected_line > 0) {
            (*selected_line)--;
            return true;
        }
        if (event == Event::ArrowDown && *selected_line < static_cast<int>(status_lines->size()) - 1) {
            (*selected_line)++;
            return true;
        }
        if (event == Event::PageUp) {
            *selected_line -= 10;
            if (*selected_line < 0) *selected_line = 0;
            return true;
        }
        if (event == Event::PageDown) {
            *selected_line += 10;
            if (*selected_line >= static_cast<int>(status_lines->size())) {
                *selected_line = status_lines->size() - 1;
            }
            return true;
        }
        if (event == Event::Home) {
            *selected_line = 0;
            return true;
        }
        if (event == Event::End) {
            *selected_line = status_lines->size() - 1;
            return true;
        }
        if (event == Event::Character('r') || event == Event::Character('R')) {
            load_data();
            *selected_line = 0;
            return true;
        }
        return false;
    });
}

// Firewall Control Tab
Component FirewallTab(ScreenInteractive* screen) {
    auto fw_status = std::make_shared<FirewallStatus>();
    auto status_message = std::make_shared<std::string>("");

    auto refresh_status = [=]() {
        *fw_status = FirewallManager::get_firewall_status();
    };

    refresh_status();

    auto enable_btn = Button("Enable Firewall", [=]() {
        if (FirewallManager::enable_firewall()) {
            *status_message = "✓ Firewall enabled successfully";
            refresh_status();
        } else {
            *status_message = "✗ Failed to enable firewall (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Green));

    auto disable_btn = Button("Disable Firewall", [=]() {
        if (FirewallManager::disable_firewall()) {
            *status_message = "⚠️  Firewall disabled";
            refresh_status();
        } else {
            *status_message = "✗ Failed to disable firewall (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Red));

    auto stealth_on_btn = Button("Enable Stealth Mode", [=]() {
        if (FirewallManager::enable_stealth_mode()) {
            *status_message = "✓ Stealth mode enabled";
            refresh_status();
        } else {
            *status_message = "✗ Failed (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Cyan));

    auto stealth_off_btn = Button("Disable Stealth Mode", [=]() {
        if (FirewallManager::disable_stealth_mode()) {
            *status_message = "Stealth mode disabled";
            refresh_status();
        } else {
            *status_message = "✗ Failed (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::GrayDark));

    auto block_all_on_btn = Button("Block All Incoming", [=]() {
        if (FirewallManager::enable_block_all()) {
            *status_message = "✓ Blocking all incoming connections";
            refresh_status();
        } else {
            *status_message = "✗ Failed (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::RedLight));

    auto block_all_off_btn = Button("Allow Incoming", [=]() {
        if (FirewallManager::disable_block_all()) {
            *status_message = "Incoming connections allowed";
            refresh_status();
        } else {
            *status_message = "✗ Failed (may need sudo)";
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::GreenLight));

    auto refresh_btn = Button("Refresh Status", [=]() {
        refresh_status();
        *status_message = "Status refreshed";
        screen->Post(Event::Custom);
    }, ButtonOption::Simple());

    auto container = Container::Vertical({
        enable_btn,
        disable_btn,
        stealth_on_btn,
        stealth_off_btn,
        block_all_on_btn,
        block_all_off_btn,
        refresh_btn
    });

    return Renderer(container, [=] {
        return vbox({
            text("FIREWALL CONTROL CENTER") | bold | color(Color::Blue) | center,
            separator(),
            hbox({
                text("Status: "),
                text(fw_status->status_message) | bold | color(fw_status->enabled ? Color::Green : Color::Red)
            }),
            hbox({
                text("Stealth Mode: "),
                text(fw_status->stealth_mode ? "✓ Enabled" : "✗ Disabled") |
                    color(fw_status->stealth_mode ? Color::Green : Color::GrayDark)
            }),
            hbox({
                text("Block All Incoming: "),
                text(fw_status->block_all_incoming ? "✓ Enabled" : "✗ Disabled") |
                    color(fw_status->block_all_incoming ? Color::Red : Color::GrayDark)
            }),
            separator(),
            text("") | flex,
            hbox({
                enable_btn->Render() | size(WIDTH, EQUAL, 20),
                text("  "),
                disable_btn->Render() | size(WIDTH, EQUAL, 20)
            }),
            text(""),
            hbox({
                stealth_on_btn->Render() | size(WIDTH, EQUAL, 20),
                text("  "),
                stealth_off_btn->Render() | size(WIDTH, EQUAL, 20)
            }),
            text(""),
            hbox({
                block_all_on_btn->Render() | size(WIDTH, EQUAL, 20),
                text("  "),
                block_all_off_btn->Render() | size(WIDTH, EQUAL, 20)
            }),
            text(""),
            refresh_btn->Render() | center,
            text(""),
            separator(),
            text(*status_message) | center | bold |
                color(status_message->find("✓") != std::string::npos ? Color::Green :
                      status_message->find("✗") != std::string::npos ? Color::Red : Color::Yellow)
        }) | border | flex;
    });
}

// Connections Tab
Component ConnectionsTab(ScreenInteractive* screen) {
    auto connections = std::make_shared<std::vector<NetworkConnection>>();
    auto selected = std::make_shared<int>(0);
    auto status_msg = std::make_shared<std::string>("");
    auto auto_refresh = std::make_shared<bool>(true);

    auto refresh_connections = [=]() {
        *connections = FirewallManager::get_active_connections();
        *status_msg = "Loaded " + std::to_string(connections->size()) + " connections";
    };

    refresh_connections();

    auto refresh_btn = Button("Refresh", [=]() {
        refresh_connections();
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Cyan));

    auto kill_btn = Button("Kill Selected", [=]() {
        if (*selected >= 0 && *selected < static_cast<int>(connections->size())) {
            auto& conn = (*connections)[*selected];
            if (!conn.pid.empty()) {
                if (FirewallManager::kill_connection(conn.pid)) {
                    *status_msg = "✓ Killed process " + conn.pid + " (" + conn.process + ")";
                    refresh_connections();
                } else {
                    *status_msg = "✗ Failed to kill process (may need sudo)";
                }
            } else {
                *status_msg = "✗ No PID available for this connection";
            }
        }
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Red));

    auto toggle_auto_btn = Button("Toggle Auto-Refresh", [=]() {
        *auto_refresh = !*auto_refresh;
        *status_msg = *auto_refresh ? "Auto-refresh enabled" : "Auto-refresh disabled";
        screen->Post(Event::Custom);
    }, ButtonOption::Simple());

    auto container = Container::Vertical({
        refresh_btn,
        kill_btn,
        toggle_auto_btn
    });

    return Renderer(container, [=] {
        // Auto-refresh every 3 seconds if enabled
        static auto last_refresh = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        if (*auto_refresh && std::chrono::duration_cast<std::chrono::seconds>(now - last_refresh).count() >= 3) {
            refresh_connections();
            last_refresh = now;
        }

        auto stats = FirewallManager::get_connection_statistics();

        Elements rows;
        rows.push_back(
            hbox({
                text("Proto") | size(WIDTH, EQUAL, 6) | bold,
                separator(),
                text("Local Address") | size(WIDTH, EQUAL, 25) | bold,
                separator(),
                text("Remote Address") | size(WIDTH, EQUAL, 25) | bold,
                separator(),
                text("State") | size(WIDTH, EQUAL, 12) | bold,
                separator(),
                text("Process") | flex | bold
            }) | bgcolor(Color::Blue)
        );

        int idx = 0;
        for (const auto& conn : *connections) {
            bool is_selected = (idx == *selected);

            auto row = hbox({
                text(conn.protocol) | size(WIDTH, EQUAL, 6),
                separator(),
                text(conn.local_address + ":" + conn.local_port) | size(WIDTH, EQUAL, 25),
                separator(),
                text(conn.remote_address + ":" + conn.remote_port) | size(WIDTH, EQUAL, 25),
                separator(),
                text(conn.state) | size(WIDTH, EQUAL, 12) |
                    color(conn.state == "ESTABLISHED" ? Color::Green :
                          conn.state == "LISTEN" ? Color::Cyan : Color::Yellow),
                separator(),
                text(conn.process.empty() ? "?" : conn.process + " (" + conn.pid + ")") | flex
            });

            if (is_selected) {
                row = row | bgcolor(Color::GrayDark) | bold;
            }

            rows.push_back(row);
            idx++;
        }

        return vbox({
            text("ACTIVE NETWORK CONNECTIONS") | bold | color(Color::Blue) | center,
            separator(),
            hbox({
                text("Total: " + std::to_string(stats["total"])) | color(Color::White),
                text(" | "),
                text("Established: " + std::to_string(stats["established"])) | color(Color::Green),
                text(" | "),
                text("Listening: " + std::to_string(stats["listening"])) | color(Color::Cyan),
                text(" | "),
                text("TCP: " + std::to_string(stats["tcp"])),
                text(" | "),
                text("UDP: " + std::to_string(stats["udp"]))
            }) | center,
            separator(),
            vbox(std::move(rows)) | vscroll_indicator | frame | flex,
            separator(),
            hbox({
                refresh_btn->Render(),
                text("  "),
                kill_btn->Render(),
                text("  "),
                toggle_auto_btn->Render(),
                text("  "),
                text(*status_msg) | flex | color(
                    status_msg->find("✓") != std::string::npos ? Color::Green :
                    status_msg->find("✗") != std::string::npos ? Color::Red : Color::Yellow
                )
            })
        }) | flex;
    }) | CatchEvent([=](Event event) {
        if (event == Event::ArrowUp && *selected > 0) {
            (*selected)--;
            return true;
        }
        if (event == Event::ArrowDown && *selected < static_cast<int>(connections->size()) - 1) {
            (*selected)++;
            return true;
        }
        return false;
    });
}

// Listening Ports Tab
Component ListeningPortsTab(ScreenInteractive* screen) {
    auto listeners = std::make_shared<std::vector<NetworkConnection>>();
    auto status_msg = std::make_shared<std::string>("");

    auto refresh_listeners = [=]() {
        *listeners = FirewallManager::get_listening_ports();
        *status_msg = "Found " + std::to_string(listeners->size()) + " listening ports";
    };

    refresh_listeners();

    auto refresh_btn = Button("Refresh", [=]() {
        refresh_listeners();
        screen->Post(Event::Custom);
    }, ButtonOption::Animated(Color::Cyan));

    auto container = Container::Vertical({ refresh_btn });

    return Renderer(container, [=] {
        Elements rows;
        rows.push_back(
            hbox({
                text("Port") | size(WIDTH, EQUAL, 8) | bold,
                separator(),
                text("Address") | size(WIDTH, EQUAL, 20) | bold,
                separator(),
                text("Process") | size(WIDTH, EQUAL, 25) | bold,
                separator(),
                text("PID") | flex | bold
            }) | bgcolor(Color::Blue)
        );

        for (const auto& listener : *listeners) {
            rows.push_back(
                hbox({
                    text(listener.local_port) | size(WIDTH, EQUAL, 8) | color(Color::Cyan),
                    separator(),
                    text(listener.local_address) | size(WIDTH, EQUAL, 20),
                    separator(),
                    text(listener.process) | size(WIDTH, EQUAL, 25) | color(Color::Green),
                    separator(),
                    text(listener.pid) | flex
                })
            );
        }

        return vbox({
            text("LISTENING PORTS") | bold | color(Color::Blue) | center,
            separator(),
            text("Total listening ports: " + std::to_string(listeners->size())) | center,
            separator(),
            vbox(std::move(rows)) | vscroll_indicator | frame | flex,
            separator(),
            hbox({
                refresh_btn->Render(),
                text("  "),
                text(*status_msg) | flex | color(Color::Yellow)
            })
        }) | flex;
    });
}

// Packet Filter Control Tab
Component PfctlControlTab(ScreenInteractive* screen) {
    auto status_msg = std::make_shared<std::string>("");
    auto pf_enabled = std::make_shared<bool>(false);
    auto stats = std::make_shared<PfStats>();

    auto refresh_status = [=]() {
        *pf_enabled = PfctlManager::is_enabled();
        *stats = PfctlManager::get_statistics();
        screen->Post(Event::Custom);
    };

    refresh_status();

    auto enable_btn = Button("Enable pfctl", [=]() {
        if (PfctlManager::enable()) {
            *status_msg = "✓ Packet Filter enabled";
            refresh_status();
        } else {
            *status_msg = "✗ Failed to enable (need sudo)";
        }
    }, ButtonOption::Animated(Color::Green));

    auto disable_btn = Button("Disable pfctl", [=]() {
        if (PfctlManager::disable()) {
            *status_msg = "⚠️  Packet Filter disabled";
            refresh_status();
        } else {
            *status_msg = "✗ Failed to disable (need sudo)";
        }
    }, ButtonOption::Animated(Color::Red));

    auto reload_btn = Button("Reload Rules", [=]() {
        if (PfctlManager::reload_rules()) {
            *status_msg = "✓ Rules reloaded from /etc/pf.conf";
        } else {
            *status_msg = "✗ Failed to reload rules";
        }
    }, ButtonOption::Animated(Color::Cyan));

    auto flush_btn = Button("Flush All Rules", [=]() {
        if (PfctlManager::flush_all_rules()) {
            *status_msg = "⚠️  All rules flushed!";
            refresh_status();
        } else {
            *status_msg = "✗ Failed to flush rules";
        }
    }, ButtonOption::Animated(Color::Yellow));

    auto secure_btn = Button("Load Secure Ruleset", [=]() {
        if (PfctlManager::create_secure_ruleset()) {
            *status_msg = "✓ Loaded default secure ruleset";
            refresh_status();
        } else {
            *status_msg = "✗ Failed to load ruleset";
        }
    }, ButtonOption::Animated(Color::Blue));

    auto container = Container::Vertical({
        enable_btn, disable_btn, reload_btn, flush_btn, secure_btn
    });

    return Renderer(container, [=] {
        return vbox({
            text("PACKET FILTER (pfctl) CONTROL") | bold | color(Color::Blue) | center,
            separator(),
            hbox({
                text("Status: "),
                text(*pf_enabled ? "✓ ENABLED" : "✗ DISABLED") | bold |
                    color(*pf_enabled ? Color::Green : Color::Red)
            }),
            separator(),
            text("STATISTICS") | bold | color(Color::Cyan),
            hbox({ text("Packets Passed: "), text(std::to_string(stats->packets_passed)) | color(Color::Green) }),
            hbox({ text("Packets Blocked: "), text(std::to_string(stats->packets_blocked)) | color(Color::Red) }),
            hbox({ text("Current States: "), text(std::to_string(stats->states_current)) | color(Color::Yellow) }),
            separator(),
            text("") | flex,
            hbox({ enable_btn->Render() | size(WIDTH, EQUAL, 18), text("  "), disable_btn->Render() | size(WIDTH, EQUAL, 18) }),
            text(""),
            reload_btn->Render() | center,
            text(""),
            hbox({ flush_btn->Render() | size(WIDTH, EQUAL, 18), text("  "), secure_btn->Render() | size(WIDTH, EQUAL, 22) }),
            text(""),
            separator(),
            text(*status_msg) | center | bold |
                color(status_msg->find("✓") != std::string::npos ? Color::Green :
                      status_msg->find("✗") != std::string::npos ? Color::Red : Color::Yellow)
        }) | border | flex;
    });
}

// IP Blocking Tab
Component IpBlockingTab(ScreenInteractive* screen) {
    auto blocked_ips = std::make_shared<std::vector<std::string>>();
    auto status_msg = std::make_shared<std::string>("");
    auto input_ip = std::make_shared<std::string>("");
    auto selected = std::make_shared<int>(0);

    auto refresh_list = [=]() {
        *blocked_ips = PfctlManager::get_blocked_ips();
        *status_msg = "Loaded " + std::to_string(blocked_ips->size()) + " blocked IPs";
        screen->Post(Event::Custom);
    };

    refresh_list();

    InputOption input_opt;
    input_opt.placeholder = "IP address (e.g., 192.168.1.100)";
    auto input_component = Input(input_ip.get(), input_opt);

    auto block_btn = Button("Block IP", [=]() {
        if (input_ip->empty()) {
            *status_msg = "✗ Enter an IP address first";
            return;
        }
        if (PfctlManager::block_ip(*input_ip)) {
            *status_msg = "✓ Blocked " + *input_ip;
            *input_ip = "";
            refresh_list();
        } else {
            *status_msg = "✗ Failed to block IP (need sudo)";
        }
    }, ButtonOption::Animated(Color::Red));

    auto unblock_btn = Button("Unblock Selected", [=]() {
        if (*selected >= 0 && *selected < static_cast<int>(blocked_ips->size())) {
            std::string ip = (*blocked_ips)[*selected];
            if (PfctlManager::unblock_ip(ip)) {
                *status_msg = "✓ Unblocked " + ip;
                refresh_list();
            } else {
                *status_msg = "✗ Failed to unblock IP";
            }
        }
    }, ButtonOption::Animated(Color::Green));

    auto refresh_btn = Button("Refresh", [=]() {
        refresh_list();
    }, ButtonOption::Simple());

    auto container = Container::Vertical({
        input_component, block_btn, unblock_btn, refresh_btn
    });

    return Renderer(container, [=] {
        Elements ip_list;
        ip_list.push_back(text("BLOCKED IP ADDRESSES") | bold | bgcolor(Color::Blue));

        int idx = 0;
        for (const auto& ip : *blocked_ips) {
            auto row = text(" " + ip);
            if (idx == *selected) {
                row = row | bgcolor(Color::GrayDark) | bold;
            }
            ip_list.push_back(row);
            idx++;
        }

        return vbox({
            text("IP ADDRESS BLOCKING") | bold | color(Color::Blue) | center,
            separator(),
            hbox({ text("Add IP to block: "), input_component->Render() | flex }),
            block_btn->Render(),
            separator(),
            vbox(std::move(ip_list)) | frame | flex | vscroll_indicator,
            separator(),
            hbox({
                unblock_btn->Render(),
                text("  "),
                refresh_btn->Render(),
                text("  "),
                text(*status_msg) | flex | color(
                    status_msg->find("✓") != std::string::npos ? Color::Green :
                    status_msg->find("✗") != std::string::npos ? Color::Red : Color::Yellow
                )
            })
        }) | flex;
    }) | CatchEvent([=](Event event) {
        if (event == Event::ArrowUp && *selected > 0) {
            (*selected)--;
            return true;
        }
        if (event == Event::ArrowDown && *selected < static_cast<int>(blocked_ips->size()) - 1) {
            (*selected)++;
            return true;
        }
        return false;
    });
}

// Rules Management Tab
Component RulesTab(ScreenInteractive* screen) {
    auto rules = std::make_shared<std::vector<PfRule>>();
    auto status_msg = std::make_shared<std::string>("");

    auto refresh_rules = [=]() {
        *rules = PfctlManager::get_rules();
        *status_msg = "Loaded " + std::to_string(rules->size()) + " rules";
        screen->Post(Event::Custom);
    };

    refresh_rules();

    auto refresh_btn = Button("Refresh", [=]() {
        refresh_rules();
    }, ButtonOption::Animated(Color::Cyan));

    auto container = Container::Vertical({ refresh_btn });

    return Renderer(container, [=] {
        Elements rule_list;
        rule_list.push_back(
            hbox({
                text("Action") | size(WIDTH, EQUAL, 8) | bold,
                separator(),
                text("Dir") | size(WIDTH, EQUAL, 6) | bold,
                separator(),
                text("Proto") | size(WIDTH, EQUAL, 8) | bold,
                separator(),
                text("Rule Description") | flex | bold
            }) | bgcolor(Color::Blue)
        );

        for (const auto& rule : *rules) {
            rule_list.push_back(
                hbox({
                    text(rule.action) | size(WIDTH, EQUAL, 8) |
                        color(rule.action == "block" ? Color::Red : Color::Green),
                    separator(),
                    text(rule.direction) | size(WIDTH, EQUAL, 6),
                    separator(),
                    text(rule.protocol) | size(WIDTH, EQUAL, 8) | color(Color::Cyan),
                    separator(),
                    text(rule.description) | flex
                })
            );
        }

        return vbox({
            text("PACKET FILTER RULES") | bold | color(Color::Blue) | center,
            separator(),
            text("Active rules: " + std::to_string(rules->size())) | center,
            separator(),
            vbox(std::move(rule_list)) | vscroll_indicator | frame | flex,
            separator(),
            hbox({
                refresh_btn->Render(),
                text("  "),
                text(*status_msg) | flex | color(Color::Yellow)
            })
        }) | flex;
    });
}

int main() {
    auto screen = ScreenInteractive::Fullscreen();

    int tab_selected = 0;
    std::vector<std::string> tab_entries = {
        "Dashboard",
        "Firewall",
        "Connections",
        "Listening",
        "pfctl",
        "IP Block",
        "Rules"
    };

    auto tab_menu = Menu(&tab_entries, &tab_selected, MenuOption::HorizontalAnimated());

    auto dashboard = DashboardTab(&screen);
    auto firewall = FirewallTab(&screen);
    auto connections = ConnectionsTab(&screen);
    auto listening = ListeningPortsTab(&screen);
    auto pfctl = PfctlControlTab(&screen);
    auto ip_blocking = IpBlockingTab(&screen);
    auto rules = RulesTab(&screen);

    auto tab_container = Container::Tab(
        {
            dashboard,
            firewall,
            connections,
            listening,
            pfctl,
            ip_blocking,
            rules
        },
        &tab_selected
    );

    auto main_container = Container::Vertical({
        tab_menu,
        tab_container
    });

    auto main_renderer = Renderer(main_container, [&] {
        return vbox({
            hbox({
                text(" SECURITY & FIREWALL MONITOR ") | bold | color(Color::White),
                filler(),
                text(" " + get_current_time() + " ") | color(Color::White)
            }) | bgcolor(Color::Blue),
            separator(),
            tab_menu->Render(),
            separator(),
            tab_container->Render() | flex
        });
    });

    // Global keybindings
    main_renderer |= CatchEvent([&](Event event) {
        if (event == Event::Character('q') || event == Event::Character('Q')) {
            screen.ExitLoopClosure()();
            return true;
        }
        return false;
    });

    screen.Loop(main_renderer);

    return 0;
}
