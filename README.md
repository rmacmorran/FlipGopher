# Flipper Zero Gopher Client

A Gopher protocol (RFC 1436) client for the Flipper Zero using the ESP32-S2 WiFi Developer Board.

## Overview

This project implements a classic Gopher protocol client that runs on the Flipper Zero handheld device. It uses the WiFi Developer Board (ESP32-S2) to establish TCP connections to Gopher servers, allowing you to browse Gopherspace - the precursor to the World Wide Web.

### Features

- Browse Gopher menus and directories
- View text documents
- Navigate hierarchical menu structures
- Back button navigation with history
- WiFi connection management
- Simple, retro text-based interface

### What is Gopher?

Gopher is a protocol for distributing, searching, and retrieving documents over the Internet, created in 1991 at the University of Minnesota. It presents information as hierarchical menus and was popular before the Web became dominant. A small but enthusiastic community still maintains Gopher servers today.

## Architecture

The system consists of two main components built on the **FlipperHTTP** foundation:

### ESP32 WiFi Module Firmware (FlipperHTTP Extension)
- Based on FlipperHTTP firmware (https://github.com/jblanked/FlipperHTTP)
- Extends FlipperHTTP with Gopher protocol support
- Manages WiFi connectivity (via FlipperHTTP)
- Handles TCP socket connections to Gopher servers (port 70)
- Parses Gopher protocol responses
- Communicates with Flipper via UART using FlipperHTTP text protocol

### Flipper Zero Application
- Uses FlipperHTTP C library for ESP32 communication
- Provides user interface and navigation
- Manages application state and history
- Renders menus and text on the 128x64 display
- Handles button input

Communication uses the FlipperHTTP text-based protocol over GPIO pins 13/14 at 115200 baud.

## Hardware Requirements

- Flipper Zero device
- ESP32-S2 WiFi Developer Board (official Flipper WiFi module) **with FlipperHTTP firmware**
- Access to a WiFi network

**Note:** If you already have FlipperHTTP installed on your WiFi board, you just need to update to the Gopher-enabled version.

## Project Structure

```
flipperzerogopher/
├── esp32_gopher_client/      # ESP32 firmware (ESP-IDF)
│   └── main/
├── flipper_gopher_app/        # Flipper Zero application
│   └── scenes/
├── docs/                      # Documentation
└── README.md                  # This file
```

## Getting Started

### Prerequisites

1. **Flash FlipperHTTP Base Firmware** (if not already installed)
   - Download from: https://github.com/jblanked/FlipperHTTP
   - Follow FlipperHTTP installation guide for WiFi Developer Board
   - Configure WiFi credentials using FlipWiFi or similar app

2. **Flash Gopher Extension Firmware** (our custom version)
   - Use pre-built binary OR build from source

### Building ESP32 Firmware (Optional)

Requirements:
- Arduino IDE OR ESP-IDF v5.0+
- FlipperHTTP source code

```bash
# Clone FlipperHTTP (if building from source)
git clone https://github.com/jblanked/FlipperHTTP

# Copy our Gopher extension files
cp esp32_gopher_extension/* FlipperHTTP/WiFi\ Developer\ Board\ \(ESP32S2\)/

# Build and flash using Arduino IDE or ESP-IDF
```

### Building Flipper Application

Requirements:
- Flipper Zero firmware source code
- ARM GCC toolchain

```bash
# Copy flipper_gopher_app to your Flipper firmware directory
cp -r flipper_gopher_app /path/to/flipperzero-firmware/applications_user/

# Build using Flipper build system
cd /path/to/flipperzero-firmware
./fbt fap_gopher_app
```

## Usage

1. Install the WiFi Developer Board on your Flipper Zero
2. Flash the ESP32 firmware to the WiFi board
3. Install the Flipper application
4. Launch "Gopher Client" from the Apps menu
5. Connect to WiFi (credentials configured in ESP32 firmware)
6. Browse Gopherspace!

### Navigation

- **Up/Down**: Scroll through menus or text
- **OK**: Select menu item / Enter
- **Back**: Return to previous menu or exit

## Gopher Protocol Support

### Supported Item Types (v1.0)
- Type 0: Text files
- Type 1: Directory menus
- Type i: Information lines

### Not Yet Supported
- Type 7: Search servers
- Type 9: Binary files
- Type g/I: Images
- Gopher+ extensions

## Development Status

See `FLIPPERHTTP_COMPARISON.md` for detailed analysis of the FlipperHTTP-based approach.

**Current Phase**: Phase 1 - Planning Complete
**Next Step**: Clone FlipperHTTP and implement Gopher extension

### Why FlipperHTTP?

We're building on FlipperHTTP because it provides:
- ✅ Proven WiFi management and UART protocol
- ✅ 40% reduction in development time (32-42 hours vs 54-74 hours)
- ✅ Production-tested foundation used by multiple apps
- ✅ Active community and maintenance

See `FLIPPERHTTP_COMPARISON.md` for full analysis.

## Known Gopher Servers

Test the client with these public Gopher servers:

- gopher://gopher.floodgap.com (Floodgap Systems)
- gopher://bitreich.org (Bitreich community)
- gopher://gopher.quux.org (Quux.org archive)
- gopher://gopherpedia.com (Wikipedia mirror)

## Contributing

This is a personal project, but suggestions and improvements are welcome!

## References

- [RFC 1436 - The Internet Gopher Protocol](https://www.rfc-editor.org/rfc/rfc1436)
- [Flipper Zero Developer Documentation](https://developer.flipper.net/)
- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/)

## License

MIT License - see LICENSE file for details

## Acknowledgments

- University of Minnesota Gopher Team (original protocol creators)
- Flipper Devices team for the excellent platform
- The Gopher community for keeping the protocol alive
