# ∆ Security & Firewall Monitor

A comprehensive terminal-based security monitoring and firewall management tool for macOS, built with C++ and FTXUI.

## Features

### 🛡️ Dual Firewall Control
- **Application Firewall**: Manage macOS built-in application-level firewall
- **Packet Filter (pfctl)**: True packet-level firewall control with IP blocking and port rules

### 📊 Real-Time Monitoring
- **Dashboard**: Complete system security overview with real-time metrics
- **Active Connections**: Monitor all TCP/UDP connections with process identification
- **Listening Ports**: Audit all services accepting connections
- **Firewall Rules**: View and manage all active packet filter rules

### 🔥 Advanced Security Features
- **IP Blocking**: Block specific IP addresses or ranges at the packet level
- **Stealth Mode**: Make your Mac invisible to network scans
- **Connection Termination**: Kill suspicious processes and connections
- **Emergency Lockdown**: Block all incoming traffic with one click
- **Security Recommendations**: Automated security suggestions based on system state

## Screenshots

```
┌─────────────────────────────────────────────────────────────┐
│ SECURITY & FIREWALL MONITOR        2025-12-15 10:30:45     │
├─────────────────────────────────────────────────────────────┤
│ Dashboard │ Firewall │ Connections │ Listening │ pfctl ... │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  🔒 System Security Status: ✓ PROTECTED                     │
│                                                              │
│  ✓ Firewall: Enabled         ⚠️  Updates: 3 available      │
│  ✓ Stealth: Active           ✓ Encryption: FileVault On    │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

## Installation

### Prerequisites

- macOS (tested on macOS Sonoma)
- CMake 3.11 or higher
- C++17 compatible compiler (Clang/GCC)
- Git

Install dependencies:
```bash
brew install cmake
```

### Build

```bash
git clone https://github.com/yourusername/security-firewall-monitor.git
cd security-firewall-monitor
make
```

This will automatically fetch FTXUI and build both executables:
- `build/security-tui` - Basic security monitor
- `build/security-firewall` - Full firewall control version

## Usage

### Running the Application

```bash
# Basic security monitor
./build/security-tui

# Full firewall control (requires sudo for most features)
sudo ./build/security-firewall
```

### Keyboard Controls

- **Tab** / **←→** : Switch between tabs
- **↑↓** : Scroll/navigate within tabs
- **Page Up/Down** : Page through content
- **Home/End** : Jump to top/bottom
- **R** : Refresh current view
- **Q** : Quit application

## Tabs Overview

### 1. Dashboard
Complete security overview including:
- Firewall status and configuration
- System updates and patches
- File system security (FileVault, Gatekeeper, SIP)
- Running processes and services
- Security recommendations

### 2. Application Firewall
Control macOS Application Firewall:
- Enable/disable firewall
- Toggle stealth mode (invisible to network scans)
- Block all incoming connections
- View current firewall state

### 3. Connections
Real-time network monitoring:
- View all TCP/UDP connections
- Process identification for each connection
- Connection state indicators
- Kill suspicious connections
- Auto-refresh mode (updates every 3 seconds)
- Statistics: Total, Established, Listening, TCP/UDP counts

### 4. Listening Ports
Security audit of exposed services:
- All ports accepting connections
- Process and PID for each listener
- Identify potentially vulnerable services

### 5. pfctl (Packet Filter Control)
Enterprise-grade packet filtering:
- Enable/disable packet filter
- View packets passed/blocked statistics
- Load secure default ruleset
- Reload/flush rules
- Connection state tracking

### 6. IP Blocking
Block traffic at the packet level:
- Block specific IP addresses
- Support for CIDR ranges
- View all blocked IPs
- Unblock IPs interactively
- Persistent across reboots

### 7. Rules
View active firewall rules:
- All packet filter rules
- Rule direction (in/out)
- Protocol filtering (TCP/UDP/ICMP)
- Action (block/pass)

## Architecture

```
security-tui-firewall.cpp    # Main TUI application
├── security_collector.hpp   # System security data collection
├── firewall_manager.hpp     # macOS Application Firewall control
├── pfctl_manager.hpp        # Packet Filter (pf) management
└── CMakeLists.txt           # Build configuration
```

### Components

**security_collector.hpp**: Gathers system security information
- User accounts and permissions
- Firewall status
- System updates
- File system security (FileVault, SIP, Gatekeeper)
- Process monitoring

**firewall_manager.hpp**: macOS Application Firewall control
- Enable/disable firewall via `socketfilterfw`
- Stealth mode toggle
- Block all incoming connections
- Application-specific rules

**pfctl_manager.hpp**: Packet Filter (pf) management
- Kernel-level packet filtering
- IP address blocking (tables)
- Port-based rules
- Outbound filtering
- Traffic statistics

## Security Notes

### Permissions Required

Most firewall operations require `sudo` access:
- Modifying packet filter rules
- Blocking IP addresses
- Changing firewall settings
- Killing processes

### What This Tool Does vs. Doesn't

**✓ Does:**
- Control real macOS firewalls (Application Firewall + pfctl)
- Block IPs at the packet level
- Monitor actual network connections
- Provide real security metrics

**✗ Doesn't:**
- Implement a firewall from scratch
- Replace built-in security features
- Provide DPI (Deep Packet Inspection)
- Work on non-macOS systems

## Configuration

The application uses macOS built-in commands:
- `/usr/libexec/ApplicationFirewall/socketfilterfw` - Application Firewall
- `pfctl` - Packet Filter control
- `netstat` - Network connections
- `lsof` - Process/port mapping

## Development

### Building from Source

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Project Structure

```
.
├── CMakeLists.txt           # CMake build configuration
├── Makefile                 # Convenience wrapper
├── README.md                # This file
├── security-tui.cpp         # Simple security monitor
├── security-tui-firewall.cpp # Full firewall version
├── security_collector.hpp   # Security data collection
├── firewall_manager.hpp     # Application Firewall API
├── pfctl_manager.hpp        # Packet Filter API
└── security-status.md       # Sample security data
```

### Dependencies

- [FTXUI](https://github.com/ArthurSonzogni/ftxui) v5.0.0 - Modern C++ TUI library (auto-fetched by CMake)

## Troubleshooting

### "Failed to enable firewall (may need sudo)"
Run with `sudo ./build/security-firewall`

### "pf disabled" or pfctl not working
Enable packet filter: `sudo pfctl -e`

### No connections shown
Some commands require elevated privileges. Try running with `sudo`.

### Build fails with CMake error
Ensure CMake 3.11+ is installed: `cmake --version`

## Contributing

Contributions welcome! Please feel free to submit a Pull Request.

## License

MIT License - See LICENSE file for details

## Acknowledgments

- Built with [FTXUI](https://github.com/ArthurSonzogni/ftxui) by Arthur Sonzogni
- Inspired by macOS System Preferences → Security & Privacy

## Disclaimer

This tool provides interfaces to system security features. Use responsibly and ensure you understand the implications of firewall rules before applying them.

---

**∆ Built with security in mind**
