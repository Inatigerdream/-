#pragma once

#include <string>
#include <vector>
#include <array>
#include <memory>
#include <sstream>
#include <fstream>
#include <map>

struct PfRule {
    std::string action;      // "block" or "pass"
    std::string direction;   // "in" or "out"
    std::string protocol;    // "tcp", "udp", "icmp", "any"
    std::string source;      // Source IP/network
    std::string destination; // Destination IP/network
    std::string port;        // Port number or range
    std::string description; // Human-readable description
    int line_number;         // Line number in rules file
};

struct PfStats {
    long long packets_passed;
    long long packets_blocked;
    long long bytes_passed;
    long long bytes_blocked;
    int states_current;
    int states_max;
};

class PfctlManager {
private:
    static const std::string CUSTOM_RULES_FILE;
    static const std::string PF_CONF;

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
            if (!trim(token).empty()) {
                tokens.push_back(trim(token));
            }
        }
        return tokens;
    }

public:
    // pfctl Status
    static bool is_enabled() {
        std::string result = exec_command("sudo -n pfctl -s info 2>/dev/null | grep -i 'status' | head -1");
        return result.find("Enabled") != std::string::npos;
    }

    static bool enable() {
        std::string result = exec_command("sudo pfctl -e 2>&1");
        return result.find("already enabled") != std::string::npos ||
               result.find("enabled") != std::string::npos ||
               result.empty();
    }

    static bool disable() {
        std::string result = exec_command("sudo pfctl -d 2>&1");
        return result.find("pf disabled") != std::string::npos || result.empty();
    }

    // Statistics
    static PfStats get_statistics() {
        PfStats stats = {0};

        std::string info = exec_command("sudo -n pfctl -s info 2>/dev/null");

        // Parse statistics from pfctl info output
        std::istringstream stream(info);
        std::string line;

        while (std::getline(stream, line)) {
            if (line.find("Packets passed") != std::string::npos) {
                auto parts = split(line, ':');
                if (parts.size() > 1) {
                    try {
                        stats.packets_passed = std::stoll(trim(parts[1]));
                    } catch (...) {}
                }
            } else if (line.find("Packets blocked") != std::string::npos) {
                auto parts = split(line, ':');
                if (parts.size() > 1) {
                    try {
                        stats.packets_blocked = std::stoll(trim(parts[1]));
                    } catch (...) {}
                }
            } else if (line.find("current entries") != std::string::npos) {
                auto parts = split(line, ':');
                if (parts.size() > 1) {
                    try {
                        stats.states_current = std::stoi(trim(parts[1]));
                    } catch (...) {}
                }
            }
        }

        return stats;
    }

    // Rule Management
    static std::vector<PfRule> get_rules() {
        std::vector<PfRule> rules;

        std::string output = exec_command("sudo -n pfctl -s rules 2>/dev/null");

        std::istringstream stream(output);
        std::string line;
        int line_num = 0;

        while (std::getline(stream, line)) {
            line_num++;
            if (line.empty() || line[0] == '#') continue;

            PfRule rule;
            rule.line_number = line_num;
            rule.description = line;

            // Parse rule components
            if (line.find("block") != std::string::npos) {
                rule.action = "block";
            } else if (line.find("pass") != std::string::npos) {
                rule.action = "pass";
            } else {
                rule.action = "unknown";
            }

            if (line.find(" in ") != std::string::npos) {
                rule.direction = "in";
            } else if (line.find(" out ") != std::string::npos) {
                rule.direction = "out";
            } else {
                rule.direction = "any";
            }

            if (line.find("proto tcp") != std::string::npos) {
                rule.protocol = "tcp";
            } else if (line.find("proto udp") != std::string::npos) {
                rule.protocol = "udp";
            } else if (line.find("proto icmp") != std::string::npos) {
                rule.protocol = "icmp";
            } else {
                rule.protocol = "any";
            }

            rules.push_back(rule);
        }

        return rules;
    }

    static bool reload_rules() {
        std::string result = exec_command("sudo pfctl -f /etc/pf.conf 2>&1");
        return result.find("error") == std::string::npos &&
               result.find("Error") == std::string::npos;
    }

    static bool flush_all_rules() {
        std::string result = exec_command("sudo pfctl -F all 2>&1");
        return result.find("rules cleared") != std::string::npos || result.empty();
    }

    // IP Blocking
    static bool block_ip(const std::string& ip, const std::string& description = "") {
        // Create a table for blocked IPs if it doesn't exist
        std::string check_table = exec_command("sudo -n pfctl -t blocked_ips -T show 2>/dev/null");

        // Add IP to blocked table
        std::string cmd = "sudo pfctl -t blocked_ips -T add " + ip + " 2>&1";
        std::string result = exec_command(cmd.c_str());

        // Add rule to block traffic from this table (if not already present)
        std::string add_rule = "echo 'block drop quick from <blocked_ips> to any' | sudo pfctl -a custom_blocks -f - 2>&1";
        exec_command(add_rule.c_str());

        return result.find("error") == std::string::npos &&
               result.find("Error") == std::string::npos;
    }

    static bool unblock_ip(const std::string& ip) {
        std::string cmd = "sudo pfctl -t blocked_ips -T delete " + ip + " 2>&1";
        std::string result = exec_command(cmd.c_str());
        return result.find("error") == std::string::npos;
    }

    static std::vector<std::string> get_blocked_ips() {
        std::vector<std::string> ips;
        std::string output = exec_command("sudo -n pfctl -t blocked_ips -T show 2>/dev/null");

        std::istringstream stream(output);
        std::string line;
        while (std::getline(stream, line)) {
            line = trim(line);
            if (!line.empty() && line[0] != '#') {
                ips.push_back(line);
            }
        }

        return ips;
    }

    // Port Rules
    static bool block_port(int port, const std::string& protocol = "tcp", const std::string& direction = "in") {
        std::string rule = "block drop " + direction + " proto " + protocol +
                          " from any to any port " + std::to_string(port);

        std::string cmd = "echo '" + rule + "' | sudo pfctl -a custom_blocks -f - 2>&1";
        std::string result = exec_command(cmd.c_str());

        return result.find("error") == std::string::npos;
    }

    static bool allow_port(int port, const std::string& protocol = "tcp", const std::string& direction = "in") {
        std::string rule = "pass " + direction + " proto " + protocol +
                          " from any to any port " + std::to_string(port);

        std::string cmd = "echo '" + rule + "' | sudo pfctl -a custom_blocks -f - 2>&1";
        std::string result = exec_command(cmd.c_str());

        return result.find("error") == std::string::npos;
    }

    // Outbound Filtering
    static bool block_outbound_to_ip(const std::string& ip) {
        std::string cmd = "sudo pfctl -t blocked_outbound -T add " + ip + " 2>&1";
        std::string result = exec_command(cmd.c_str());

        // Add rule to block outbound traffic to this table
        std::string add_rule = "echo 'block drop out quick to <blocked_outbound>' | sudo pfctl -a custom_blocks -f - 2>&1";
        exec_command(add_rule.c_str());

        return result.find("error") == std::string::npos;
    }

    static bool block_outbound_port(int port, const std::string& protocol = "tcp") {
        std::string rule = "block drop out proto " + protocol +
                          " from any to any port " + std::to_string(port);

        std::string cmd = "echo '" + rule + "' | sudo pfctl -a custom_blocks -f - 2>&1";
        std::string result = exec_command(cmd.c_str());

        return result.find("error") == std::string::npos;
    }

    // Traffic Logging
    static std::string get_recent_blocks(int count = 20) {
        // Note: This requires pflog to be configured
        std::string cmd = "sudo -n tcpdump -n -e -ttt -r /var/log/pflog 2>/dev/null | tail -" +
                         std::to_string(count);
        return exec_command(cmd.c_str());
    }

    // Quick Actions
    static bool block_all_incoming() {
        std::string rule = "block drop in all";
        std::string cmd = "echo '" + rule + "' | sudo pfctl -a emergency -f - 2>&1";
        std::string result = exec_command(cmd.c_str());
        return result.find("error") == std::string::npos;
    }

    static bool allow_all_incoming() {
        std::string cmd = "sudo pfctl -a emergency -F rules 2>&1";
        std::string result = exec_command(cmd.c_str());
        return result.find("error") == std::string::npos;
    }

    // Show current anchors (rule groups)
    static std::vector<std::string> get_anchors() {
        std::vector<std::string> anchors;
        std::string output = exec_command("sudo -n pfctl -s Anchors 2>/dev/null");

        std::istringstream stream(output);
        std::string line;
        while (std::getline(stream, line)) {
            line = trim(line);
            if (!line.empty()) {
                anchors.push_back(line);
            }
        }

        return anchors;
    }

    // State table management
    static bool kill_states_for_ip(const std::string& ip) {
        std::string cmd = "sudo pfctl -k " + ip + " 2>&1";
        std::string result = exec_command(cmd.c_str());
        return result.find("killed") != std::string::npos || result.empty();
    }

    // Create a default secure ruleset
    static bool create_secure_ruleset() {
        std::string rules = R"(
# Default secure pfctl rules
# Created by Security TUI

# Skip filtering on loopback
set skip on lo0

# Default policy: block everything
block all

# Allow established connections
pass quick proto tcp from any to any flags S/SA keep state
pass quick proto udp from any to any keep state

# Allow outbound traffic (can be restricted later)
pass out quick on en0 keep state

# Allow inbound SSH (modify port as needed)
pass in quick proto tcp from any to any port 22 keep state

# Allow ICMP (ping)
pass inet proto icmp all

# Custom block anchors (for dynamic rules)
anchor "custom_blocks"
anchor "emergency"
)";

        // Write to temp file
        std::ofstream temp_file("/tmp/pf_secure.conf");
        if (!temp_file.is_open()) return false;
        temp_file << rules;
        temp_file.close();

        // Load the rules
        std::string result = exec_command("sudo pfctl -f /tmp/pf_secure.conf 2>&1");
        return result.find("error") == std::string::npos;
    }
};

const std::string PfctlManager::CUSTOM_RULES_FILE = "/etc/pf.anchors/custom.rules";
const std::string PfctlManager::PF_CONF = "/etc/pf.conf";
