#pragma once

#include <string>
#include <vector>
#include <array>
#include <memory>
#include <sstream>
#include <map>
#include <algorithm>

struct FirewallStatus {
    bool enabled;
    bool stealth_mode;
    bool block_all_incoming;
    std::string status_message;
};

struct NetworkConnection {
    std::string protocol;
    std::string local_address;
    std::string local_port;
    std::string remote_address;
    std::string remote_port;
    std::string state;
    std::string process;
    std::string pid;
};

struct ApplicationRule {
    std::string app_name;
    std::string app_path;
    bool allowed;
};

class FirewallManager {
private:
    static std::string exec_command(const char* cmd) {
        std::array<char, 256> buffer;
        std::string result;
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
        if (!pipe) {
            return "";
        }
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
        return result;
    }

    static std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\n\r");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\n\r");
        return str.substr(first, (last - first + 1));
    }

    static std::vector<std::string> split(const std::string& str, char delimiter) {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream tokenStream(str);
        while (std::getline(tokenStream, token, delimiter)) {
            tokens.push_back(trim(token));
        }
        return tokens;
    }

public:
    // Firewall Status Management
    static FirewallStatus get_firewall_status() {
        FirewallStatus status;

        // Check if firewall is enabled
        std::string global_state = exec_command(
            "sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --getglobalstate 2>/dev/null || "
            "defaults read /Library/Preferences/com.apple.alf globalstate 2>/dev/null"
        );
        status.enabled = (global_state.find("enabled") != std::string::npos ||
                         global_state.find("1") != std::string::npos ||
                         global_state.find("2") != std::string::npos);

        // Check stealth mode
        std::string stealth = exec_command(
            "sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --getstealthmode 2>/dev/null"
        );
        status.stealth_mode = (stealth.find("enabled") != std::string::npos);

        // Check block all incoming
        std::string block_all = exec_command(
            "sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --getblockall 2>/dev/null"
        );
        status.block_all_incoming = (block_all.find("enabled") != std::string::npos);

        status.status_message = status.enabled ? "Active" : "Inactive";

        return status;
    }

    static bool enable_firewall() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setglobalstate on 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    static bool disable_firewall() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setglobalstate off 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    static bool enable_stealth_mode() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setstealthmode on 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    static bool disable_stealth_mode() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setstealthmode off 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    static bool enable_block_all() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setblockall on 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    static bool disable_block_all() {
        std::string result = exec_command(
            "sudo /usr/libexec/ApplicationFirewall/socketfilterfw --setblockall off 2>&1"
        );
        return result.find("Error") == std::string::npos;
    }

    // Connection Monitoring
    static std::vector<NetworkConnection> get_active_connections() {
        std::vector<NetworkConnection> connections;

        // Get TCP connections
        std::string netstat_output = exec_command(
            "netstat -anv -p tcp 2>/dev/null | grep -E 'ESTABLISHED|LISTEN|SYN_SENT|SYN_RECEIVED'"
        );

        std::istringstream stream(netstat_output);
        std::string line;

        while (std::getline(stream, line)) {
            if (line.empty() || line.find("Proto") != std::string::npos) continue;

            NetworkConnection conn;
            std::istringstream lineStream(line);
            std::string proto, recv_q, send_q, local, remote, state;

            lineStream >> proto >> recv_q >> send_q >> local >> remote >> state;

            if (local.empty() || remote.empty()) continue;

            conn.protocol = "TCP";

            // Parse local address:port
            size_t last_dot = local.rfind('.');
            if (last_dot != std::string::npos) {
                conn.local_address = local.substr(0, last_dot);
                conn.local_port = local.substr(last_dot + 1);
            } else {
                conn.local_address = local;
                conn.local_port = "*";
            }

            // Parse remote address:port
            last_dot = remote.rfind('.');
            if (last_dot != std::string::npos) {
                conn.remote_address = remote.substr(0, last_dot);
                conn.remote_port = remote.substr(last_dot + 1);
            } else {
                conn.remote_address = remote;
                conn.remote_port = "*";
            }

            conn.state = state;
            conn.pid = "";
            conn.process = "";

            // Try to find the process using lsof
            if (conn.local_port != "*" && conn.state != "LISTEN") {
                std::string lsof_cmd = "lsof -iTCP:" + conn.local_port + " -sTCP:" + state +
                                      " -n -P 2>/dev/null | tail -1 | awk '{print $2 \" \" $1}'";
                std::string proc_info = exec_command(lsof_cmd.c_str());
                if (!proc_info.empty()) {
                    auto parts = split(proc_info, ' ');
                    if (parts.size() >= 2) {
                        conn.pid = parts[0];
                        conn.process = parts[1];
                    }
                }
            }

            connections.push_back(conn);
        }

        // Get UDP connections
        std::string udp_output = exec_command(
            "netstat -anv -p udp 2>/dev/null | grep -v 'Proto'"
        );

        std::istringstream udp_stream(udp_output);
        while (std::getline(udp_stream, line)) {
            if (line.empty() || line.find("Proto") != std::string::npos) continue;

            NetworkConnection conn;
            std::istringstream lineStream(line);
            std::string proto, recv_q, send_q, local, remote;

            lineStream >> proto >> recv_q >> send_q >> local >> remote;

            if (local.empty()) continue;

            conn.protocol = "UDP";

            // Parse local address:port
            size_t last_dot = local.rfind('.');
            if (last_dot != std::string::npos) {
                conn.local_address = local.substr(0, last_dot);
                conn.local_port = local.substr(last_dot + 1);
            } else {
                conn.local_address = local;
                conn.local_port = "*";
            }

            conn.remote_address = remote;
            conn.remote_port = "";
            conn.state = "ACTIVE";
            conn.pid = "";
            conn.process = "";

            connections.push_back(conn);
        }

        return connections;
    }

    static std::vector<NetworkConnection> get_listening_ports() {
        std::vector<NetworkConnection> listeners;

        std::string lsof_output = exec_command(
            "sudo -n lsof -iTCP -sTCP:LISTEN -n -P 2>/dev/null || lsof -iTCP -sTCP:LISTEN -n -P 2>/dev/null"
        );

        std::istringstream stream(lsof_output);
        std::string line;
        bool first_line = true;

        while (std::getline(stream, line)) {
            if (first_line) {
                first_line = false;
                continue; // Skip header
            }

            if (line.empty()) continue;

            std::istringstream lineStream(line);
            NetworkConnection conn;
            std::string name, type, device, size_off, node, full_address;

            lineStream >> conn.process >> conn.pid >> type >> device >> size_off >> node >> type >> full_address;

            // Parse address
            size_t colon_pos = full_address.find(':');
            if (colon_pos != std::string::npos) {
                conn.local_address = full_address.substr(0, colon_pos);
                conn.local_port = full_address.substr(colon_pos + 1);
            } else {
                conn.local_address = "*";
                conn.local_port = full_address;
            }

            conn.protocol = "TCP";
            conn.remote_address = "*";
            conn.remote_port = "*";
            conn.state = "LISTEN";

            listeners.push_back(conn);
        }

        return listeners;
    }

    static bool kill_connection(const std::string& pid) {
        if (pid.empty()) return false;
        std::string result = exec_command(("sudo kill -9 " + pid + " 2>&1").c_str());
        return result.find("No such process") == std::string::npos;
    }

    // Application Rules Management
    static std::vector<ApplicationRule> get_application_rules() {
        std::vector<ApplicationRule> rules;

        std::string apps_output = exec_command(
            "sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --listapps 2>/dev/null"
        );

        std::istringstream stream(apps_output);
        std::string line;

        while (std::getline(stream, line)) {
            if (line.empty() || line.find("ALF") != std::string::npos) continue;

            ApplicationRule rule;

            // Parse line format: "1 : /path/to/app ( ALLOW | BLOCK )"
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string rest = line.substr(colon_pos + 1);

                size_t paren_pos = rest.find('(');
                if (paren_pos != std::string::npos) {
                    rule.app_path = trim(rest.substr(0, paren_pos));

                    // Extract app name from path
                    size_t last_slash = rule.app_path.rfind('/');
                    if (last_slash != std::string::npos) {
                        rule.app_name = rule.app_path.substr(last_slash + 1);
                    } else {
                        rule.app_name = rule.app_path;
                    }

                    std::string status = rest.substr(paren_pos);
                    rule.allowed = (status.find("ALLOW") != std::string::npos);

                    rules.push_back(rule);
                }
            }
        }

        return rules;
    }

    static bool add_application(const std::string& app_path) {
        std::string result = exec_command(
            ("sudo /usr/libexec/ApplicationFirewall/socketfilterfw --add \"" + app_path + "\" 2>&1").c_str()
        );
        return result.find("Error") == std::string::npos;
    }

    static bool remove_application(const std::string& app_path) {
        std::string result = exec_command(
            ("sudo /usr/libexec/ApplicationFirewall/socketfilterfw --remove \"" + app_path + "\" 2>&1").c_str()
        );
        return result.find("Error") == std::string::npos;
    }

    static bool allow_application(const std::string& app_path) {
        std::string result = exec_command(
            ("sudo /usr/libexec/ApplicationFirewall/socketfilterfw --unblock \"" + app_path + "\" 2>&1").c_str()
        );
        return result.find("Error") == std::string::npos;
    }

    static bool block_application(const std::string& app_path) {
        std::string result = exec_command(
            ("sudo /usr/libexec/ApplicationFirewall/socketfilterfw --block \"" + app_path + "\" 2>&1").c_str()
        );
        return result.find("Error") == std::string::npos;
    }

    // Statistics
    static std::map<std::string, int> get_connection_statistics() {
        std::map<std::string, int> stats;

        auto connections = get_active_connections();

        stats["total"] = connections.size();
        stats["established"] = 0;
        stats["listening"] = 0;
        stats["tcp"] = 0;
        stats["udp"] = 0;

        for (const auto& conn : connections) {
            if (conn.state == "ESTABLISHED") stats["established"]++;
            if (conn.state == "LISTEN") stats["listening"]++;
            if (conn.protocol == "TCP") stats["tcp"]++;
            if (conn.protocol == "UDP") stats["udp"]++;
        }

        return stats;
    }
};
