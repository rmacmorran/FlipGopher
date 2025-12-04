# Flipper Zero Gopher Browser - Progress Notes

**Date**: 2025-12-04  
**Status**: ESP32 Firmware Issue - Not Responding to FlipWiFi

## What We've Built

### 1. ESP32 Firmware (FlipperHTTP + Gopher)
**Location**: `C:\Users\rmacmorran\Documents\git\FlipperHTTP\flipper-http\`  
**Branch**: `feature/gopher-protocol`

**Files Added**:
- `gopher_client.hpp` - Gopher protocol client class definition
- `gopher_client.cpp` - Gopher protocol implementation (RFC 1436)

**Files Modified**:
- `FlipperHTTP.hpp` - Added `#include "gopher_client.hpp"` (line 64)
- `FlipperHTTP.cpp` - Added `[GOPHER]` command handler (lines 643, 1502-1669)

**Gopher Command Format**:
```
Simple: [GOPHER:host:port:selector]
JSON:   [GOPHER]{"host":"gopher.floodgap.com","port":70,"selector":"/"}
```

**Response Messages**:
- `[GOPHER/CONNECTING]` - Connecting to server
- `[GOPHER/CONNECTED]` - Connected successfully
- `[GOPHER/RECEIVING]` - Receiving data
- `[GOPHER/END]` - Transfer complete
- `[ERROR] ...` - Various error states

**Features**:
- RFC 1436 compliant Gopher protocol
- Default port 70
- 10-second timeout
- 512-byte line buffer
- Gopher terminator detection (".")
- Menu line parsing support

**Compilation**: Successful in Arduino IDE
**Flashing**: Successful to ESP32-S2 WiFi Dev Board
**Binary Size**: ~1.23MB firmware

### 2. Flipper Zero Application (FAP)
**Location**: `C:\Users\rmacmorran\Documents\git\flipperzerogopher\flipper_gopher_app\`  
**Also in**: `C:\Users\rmacmorran\Documents\flipperzero-firmware\applications_user\gopher_browser\`

**Files**:
- `application.fam` - App manifest
- `gopher_app.c` - Main app (302 lines)
- `flipper_http.h` / `flipper_http.c` - FlipperHTTP library

**FAP File**: `C:\Users\rmacmorran\Documents\git\flipperzerogopher\gopher_browser.fap`

**Features**:
- 15 pre-loaded Gopher bookmarks (Floodgap, Gopherpedia, etc.)
- Submenu navigation
- TextBox content viewer
- WiFi board connection test on startup (PING/PONG)
- Back button navigation

**Status**: Built successfully, NOT YET TESTED (waiting for firmware fix)

## Current Problem

### Issue
ESP32 firmware with Gopher support **does not respond** to FlipWiFi app on Flipper Zero.

### What Works
- ✅ Original FlipperHTTP firmware (no Gopher) - works perfectly
- ✅ Compilation of Gopher firmware - no errors
- ✅ Flashing Gopher firmware - verified successfully
- ✅ WiFi Dev Board connects physically to Flipper

### What Doesn't Work
- ❌ FlipWiFi shows: "Board not connected or FlipperHTTP firmware not installed"
- ❌ No response to `[PING]` command
- ❌ UART communication appears broken

### Hypotheses
1. **Runtime crash** - Firmware boots but crashes immediately
2. **Memory issue** - Gopher code causes stack/heap overflow
3. **Initialization bug** - Something in our added code breaks UART/WiFi setup
4. **Include issue** - Wrong WiFi library included for ESP32-S2

### Testing Status
**Current**: ESP32 hangs inside `WiFi.hostByName()` or `client.connect()` call
**Diagnosis**: WiFiClient TCP connection blocks indefinitely on ESP32-S2

## Next Steps

### If Current Flash Fails
1. **Pull latest FlipperHTTP** from upstream main branch
2. **Clean re-apply Gopher changes**:
   - Copy `gopher_client.hpp` and `gopher_client.cpp`
   - Modify `FlipperHTTP.hpp` to include gopher header
   - Modify `FlipperHTTP.cpp` to add `[GOPHER]` handler
   - Add `[GOPHER]` to `[LIST]` command output

### If Re-apply Fails
**Add debug logging** to identify crash point:
```cpp
// Add to setup()
Serial.println("[DEBUG] FlipperHTTP setup starting");
Serial.println("[DEBUG] Gopher client initialized");

// Add to loop() start
Serial.println("[DEBUG] Loop iteration");

// Add to GOPHER handler
Serial.println("[DEBUG] GOPHER command received");
```

## File Locations

### Source Code
- **ESP32 Firmware**: `C:\Users\rmacmorran\Documents\git\FlipperHTTP\flipper-http\flipper-http.ino`
- **Flipper App Source**: `C:\Users\rmacmorran\Documents\git\flipperzerogopher\flipper_gopher_app\`

### Built Artifacts
- **ESP32 Binary**: `C:\Users\rmacmorran\Documents\git\FlipperHTTP\flipper-http\build\esp32.esp32.esp32s2\flipper-http.ino.bin`
- **Flipper FAP**: `C:\Users\rmacmorran\Documents\git\flipperzerogopher\gopher_browser.fap`

### Git Info
- **Repo**: `https://github.com/rmacmorran/FlipperHTTP` (fork)
- **Branch**: `feature/gopher-protocol`
- **Last Commit**: `df7cd49` - "Add Gopher protocol support..."
- **Upstream**: `https://github.com/jblanked/FlipperHTTP`

## Hardware
- **Flipper Zero**: Connected on COM25
- **WiFi Dev Board**: ESP32-S2 Developer Board
- **Connection**: UART @ 115200 baud (TX Pin 14, RX Pin 13, 3V3, GND)

## Architecture Notes

### How FlipperHTTP Apps Work
- **FlipWiFi**: Central WiFi settings manager (saves networks, connects)
- **Individual Apps**: Use FlipperHTTP library to communicate with ESP32
- **ESP32 Firmware**: Handles WiFi, HTTP, WebSockets, and now Gopher
- **UART Protocol**: Commands like `[PING]`, `[WIFI/CONNECT]`, `[GET]`, `[GOPHER]`

### Gopher Integration
- Gopher is **another protocol** alongside HTTP/WebSockets
- Uses same UART command pattern as other FlipperHTTP features
- WiFi connection managed by FlipWiFi (shared across all apps)
- Gopher app is **standalone** (not integrated into existing app)

## Commit for Resume
```bash
cd C:\Users\rmacmorran\Documents\git\FlipperHTTP
git log --oneline -1
# df7cd49 Add Gopher protocol support (RFC 1436)...

git status
# On branch feature/gopher-protocol
```

## Time Invested
- Planning & Research: ~2 hours
- ESP32 Implementation: ~2 hours  
- Flipper App Development: ~1.5 hours
- Debugging current issue: ~1 hour
- **Total**: ~6.5 hours
