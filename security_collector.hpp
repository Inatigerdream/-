#pragma once

#include <string>
#include <vector>
#include <array>
#include <memory>
#include <sstream>
#include <ctime>
#include <iomanip>

class SecurityCollector {
private:
    static std::string exec_command(const char* cmd) {
        std::array<char, 128> buffer;
        std::string result;
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
        if (!pipe) {
            return "Error executing command";
        }
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
        return result;
    }

    static int count_lines(const std::string& str) {
        return std::count(str.begin(), str.end(), '\n');
    }

    static std::string get_timestamp() {
        auto now = std::time(nullptr);
        auto tm = *std::localtime(&now);
        std::ostringstream oss;
        oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    static std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\n\r");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\n\r");
        return str.substr(first, (last - first + 1));
    }

public:
    static std::vector<std::string> collect_security_data() {
        std::vector<std::string> lines;

        lines.push_back("# System Security Status");
        lines.push_back("");
        lines.push_back("## Overview");
        lines.push_back("**Last Updated:** " + get_timestamp());

        // Overall status determination
        bool firewall_active = check_firewall_status();
        bool updates_needed = check_updates_needed();
        std::string overall_status = (firewall_active && !updates_needed) ? "✓ SECURE" : "⚠️  MONITORING";
        lines.push_back("**Overall Status:** " + overall_status);
        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");

        // Authentication & Access Control
        collect_auth_info(lines);

        // Firewall & Network
        collect_network_info(lines);

        // System Updates
        collect_update_info(lines);

        // Running Processes
        collect_process_info(lines);

        // Disk Information
        collect_disk_info(lines);

        // System Information
        collect_system_info(lines);

        return lines;
    }

private:
    static bool check_firewall_status() {
        std::string result = exec_command("sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --getglobalstate 2>/dev/null || defaults read /Library/Preferences/com.apple.alf globalstate 2>/dev/null");
        return result.find("enabled") != std::string::npos || result.find("1") != std::string::npos || result.find("2") != std::string::npos;
    }

    static bool check_updates_needed() {
        std::string result = exec_command("softwareupdate -l 2>/dev/null | grep -i 'recommended\\|restart' | wc -l");
        int count = 0;
        try {
            count = std::stoi(trim(result));
        } catch (...) {
            count = 0;
        }
        return count > 0;
    }

    static void collect_auth_info(std::vector<std::string>& lines) {
        lines.push_back("## Authentication & Access Control");
        lines.push_back("");
        lines.push_back("### User Accounts");

        // Count users
        std::string users = exec_command("dscl . list /Users | grep -v '^_' | wc -l");
        lines.push_back("- **Active Users:** " + trim(users));

        // Check if running as root
        std::string uid = exec_command("id -u");
        bool is_root = (trim(uid) == "0");
        lines.push_back("- **Current User:** " + exec_command("whoami").substr(0, exec_command("whoami").length()-1));
        lines.push_back("- **Running as Root:** " + std::string(is_root ? "✓ Yes" : "✗ No"));

        // Check SSH status
        std::string ssh_status = exec_command("sudo -n systemsetup -getremotelogin 2>/dev/null || echo 'Unknown'");
        bool ssh_enabled = ssh_status.find("On") != std::string::npos;
        lines.push_back("- **Remote Login (SSH):** " + std::string(ssh_enabled ? "⚠️  Enabled" : "✓ Disabled"));

        // Check for admin users
        std::string admin_users = exec_command("dscl . -read /Groups/admin GroupMembership 2>/dev/null | grep GroupMembership | wc -w");
        lines.push_back("- **Admin Users:** " + trim(admin_users));

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
    }

    static void collect_network_info(std::vector<std::string>& lines) {
        lines.push_back("## Firewall & Network Security");
        lines.push_back("");
        lines.push_back("### Firewall Status");

        bool firewall_active = check_firewall_status();
        lines.push_back("- **Status:** " + std::string(firewall_active ? "✓ Active" : "⚠️  Inactive"));

        // Check stealth mode
        std::string stealth = exec_command("sudo -n /usr/libexec/ApplicationFirewall/socketfilterfw --getstealthmode 2>/dev/null || echo 'Unknown'");
        bool stealth_enabled = stealth.find("enabled") != std::string::npos;
        lines.push_back("- **Stealth Mode:** " + std::string(stealth_enabled ? "✓ Enabled" : "⚠️  Disabled"));

        lines.push_back("");
        lines.push_back("### Network Services");

        // List listening ports
        std::string listening_ports = exec_command("netstat -an | grep LISTEN | wc -l");
        lines.push_back("- **Listening Ports:** " + trim(listening_ports));

        // Active connections
        std::string connections = exec_command("netstat -an | grep ESTABLISHED | wc -l");
        lines.push_back("- **Active Connections:** " + trim(connections));

        // Check for VPN
        std::string vpn_check = exec_command("scutil --nc list | grep Connected | wc -l");
        int vpn_count = 0;
        try {
            vpn_count = std::stoi(trim(vpn_check));
        } catch (...) {}
        lines.push_back("- **VPN Connected:** " + std::string(vpn_count > 0 ? "✓ Yes" : "✗ No"));

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
    }

    static void collect_update_info(std::vector<std::string>& lines) {
        lines.push_back("## System Updates & Patches");
        lines.push_back("");
        lines.push_back("### Package Status");

        std::string updates = exec_command("softwareupdate -l 2>&1 | grep -c 'recommended' || echo '0'");
        int update_count = 0;
        try {
            update_count = std::stoi(trim(updates));
        } catch (...) {}

        lines.push_back("- **Updates Available:** " + std::to_string(update_count));
        lines.push_back("- **Status:** " + std::string(update_count == 0 ? "✓ Up to date" : "⚠️  Updates available"));

        // Auto-update status
        std::string auto_update = exec_command("defaults read /Library/Preferences/com.apple.SoftwareUpdate AutomaticCheckEnabled 2>/dev/null || echo '0'");
        bool auto_enabled = trim(auto_update) == "1";
        lines.push_back("- **Auto-Check Updates:** " + std::string(auto_enabled ? "✓ Enabled" : "⚠️  Disabled"));

        lines.push_back("");
        lines.push_back("### OS Information");

        std::string os_version = exec_command("sw_vers -productVersion");
        lines.push_back("- **macOS Version:** " + trim(os_version));

        std::string build = exec_command("sw_vers -buildVersion");
        lines.push_back("- **Build:** " + trim(build));

        std::string kernel = exec_command("uname -r");
        lines.push_back("- **Kernel:** " + trim(kernel));

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
    }

    static void collect_process_info(std::vector<std::string>& lines) {
        lines.push_back("## Running Processes & Services");
        lines.push_back("");
        lines.push_back("### Process Security");

        std::string total_procs = exec_command("ps aux | wc -l");
        lines.push_back("- **Total Processes:** " + trim(total_procs));

        std::string root_procs = exec_command("ps aux | grep ^root | wc -l");
        lines.push_back("- **Root Processes:** " + trim(root_procs));

        std::string user_procs = exec_command("ps aux | grep ^$(whoami) | wc -l");
        lines.push_back("- **User Processes:** " + trim(user_procs));

        // CPU usage
        std::string cpu_usage = exec_command("ps aux | awk '{sum+=$3} END {print int(sum)}'");
        lines.push_back("- **Total CPU Usage:** " + trim(cpu_usage) + "%");

        // Memory usage
        std::string mem_usage = exec_command("ps aux | awk '{sum+=$4} END {print int(sum)}'");
        lines.push_back("- **Total Memory Usage:** " + trim(mem_usage) + "%");

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
    }

    static void collect_disk_info(std::vector<std::string>& lines) {
        lines.push_back("## File System & Storage");
        lines.push_back("");
        lines.push_back("### Disk Usage");

        std::string disk_info = exec_command("df -h / | tail -1 | awk '{print $5}'");
        lines.push_back("- **Root Volume Used:** " + trim(disk_info));

        std::string available = exec_command("df -h / | tail -1 | awk '{print $4}'");
        lines.push_back("- **Available Space:** " + trim(available));

        lines.push_back("");
        lines.push_back("### File System Security");

        // Check FileVault status
        std::string filevault = exec_command("fdesetup status 2>/dev/null || echo 'Unknown'");
        bool fv_enabled = filevault.find("On") != std::string::npos;
        lines.push_back("- **FileVault (Encryption):** " + std::string(fv_enabled ? "✓ Enabled" : "⚠️  Disabled"));

        // Check Gatekeeper
        std::string gatekeeper = exec_command("spctl --status 2>/dev/null || echo 'Unknown'");
        bool gk_enabled = gatekeeper.find("enabled") != std::string::npos;
        lines.push_back("- **Gatekeeper:** " + std::string(gk_enabled ? "✓ Enabled" : "⚠️  Disabled"));

        // Check SIP (System Integrity Protection)
        std::string sip = exec_command("csrutil status 2>/dev/null || echo 'Unknown'");
        bool sip_enabled = sip.find("enabled") != std::string::npos;
        lines.push_back("- **System Integrity Protection:** " + std::string(sip_enabled ? "✓ Enabled" : "⚠️  Disabled"));

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
    }

    static void collect_system_info(std::vector<std::string>& lines) {
        lines.push_back("## System Information");
        lines.push_back("");

        std::string hostname = exec_command("hostname");
        lines.push_back("- **Hostname:** " + trim(hostname));

        std::string uptime = exec_command("uptime | awk '{print $3,$4}' | sed 's/,//'");
        lines.push_back("- **Uptime:** " + trim(uptime));

        std::string load = exec_command("uptime | awk -F'load averages:' '{print $2}'");
        lines.push_back("- **Load Average:** " + trim(load));

        std::string arch = exec_command("uname -m");
        lines.push_back("- **Architecture:** " + trim(arch));

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");

        // Recommendations
        lines.push_back("## Recommendations");
        lines.push_back("");

        bool needs_attention = false;

        if (!check_firewall_status()) {
            lines.push_back("### High Priority");
            lines.push_back("- ⚠️  Enable system firewall");
            needs_attention = true;
        }

        if (check_updates_needed()) {
            if (!needs_attention) lines.push_back("### High Priority");
            lines.push_back("- ⚠️  Install available system updates");
            needs_attention = true;
        }

        std::string filevault = exec_command("fdesetup status 2>/dev/null || echo 'Off'");
        if (filevault.find("On") == std::string::npos) {
            if (!needs_attention) lines.push_back("### Medium Priority");
            lines.push_back("- ⚠️  Enable FileVault disk encryption");
        }

        if (!needs_attention) {
            lines.push_back("✓ No critical security issues detected");
        }

        lines.push_back("");
        lines.push_back("---");
        lines.push_back("");
        lines.push_back("*Real-time data collected at " + get_timestamp() + "*");
    }
};
