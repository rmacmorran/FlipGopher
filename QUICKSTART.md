# Quick Start Guide - Gopher Client Development

## Project Status: Planning Complete ✓

We've decided to build on **FlipperHTTP** instead of creating everything from scratch. This saves ~40% development time and gives us a proven foundation.

## Next Steps to Begin Development

### Step 1: Set Up Development Environment

#### For ESP32 Firmware Development

**Option A: Arduino IDE** (Recommended for FlipperHTTP)
```bash
# Install Arduino IDE 2.x
# Add ESP32 board support
# Install required libraries
```

**Option B: ESP-IDF** (More advanced)
```bash
# Install ESP-IDF v5.0+
# Set up toolchain
```

#### For Flipper Application Development

```bash
# Clone Flipper Zero firmware
git clone --recursive https://github.com/flipperdevices/flipperzero-firmware.git

# Install build tools (follow Flipper docs)
# On Windows: install VS Code with recommended extensions
```

### Step 2: Clone FlipperHTTP Repository

```bash
cd C:\Users\rmacmorran\Documents\git
git clone https://github.com/jblanked/FlipperHTTP.git
cd FlipperHTTP

# Explore the WiFi Developer Board firmware
cd "WiFi Developer Board (ESP32S2)"
# Main file: FlipperHTTP.ino
```

### Step 3: Study FlipperHTTP Architecture

Key files to understand:
- `FlipperHTTP.ino` - Main firmware, UART command parser
- Look for how HTTP GET/POST requests are handled
- Find TCP socket creation code (underlying HTTP)
- Study UART send/receive functions
- Understand command format: `[COMMAND:params]`

### Step 4: Create Gopher Extension (ESP32)

Create new files in the WiFi Developer Board folder:

**gopher_client.h**
```cpp
#ifndef GOPHER_CLIENT_H
#define GOPHER_CLIENT_H

#include <WiFi.h>

// Gopher protocol handler
class GopherClient {
public:
    bool connect(const char* host, uint16_t port);
    bool sendRequest(const char* selector);
    int receive(char* buffer, int maxLen);
    void close();
    bool isMenuResponse();
    
private:
    WiFiClient client;
};

// Parse Gopher menu line: type<text>\t<selector>\t<host>\t<port>
bool parseGopherLine(const char* line, char* type, 
                     char* text, char* selector, 
                     char* host, uint16_t* port);

#endif
```

**gopher_client.cpp**
```cpp
#include "gopher_client.h"

bool GopherClient::connect(const char* host, uint16_t port) {
    return client.connect(host, port);
}

bool GopherClient::sendRequest(const char* selector) {
    if (!client.connected()) return false;
    
    client.print(selector);
    client.print("\r\n");
    return true;
}

int GopherClient::receive(char* buffer, int maxLen) {
    return client.readBytesUntil('\n', buffer, maxLen);
}

void GopherClient::close() {
    client.stop();
}

bool parseGopherLine(const char* line, char* type, 
                     char* text, char* selector, 
                     char* host, uint16_t* port) {
    // TODO: Parse tab-delimited Gopher menu line
    // Format: <type><text>\t<selector>\t<host>\t<port>
    return true;
}
```

### Step 5: Add Gopher Command to FlipperHTTP.ino

Find the UART command parser section and add:

```cpp
// In the main command parsing loop
if (command.startsWith("[GOPHER:")) {
    handleGopherCommand(command);
}

// New function to handle Gopher requests
void handleGopherCommand(String command) {
    // Parse: [GOPHER:gopher.floodgap.com:70:/]
    int firstColon = command.indexOf(':', 8);
    int secondColon = command.indexOf(':', firstColon + 1);
    int thirdColon = command.indexOf(':', secondColon + 1);
    int bracket = command.indexOf(']', thirdColon);
    
    String host = command.substring(firstColon + 1, secondColon);
    int port = command.substring(secondColon + 1, thirdColon).toInt();
    String selector = command.substring(thirdColon + 1, bracket);
    
    // Use GopherClient
    GopherClient gopher;
    if (gopher.connect(host.c_str(), port)) {
        gopher.sendRequest(selector.c_str());
        
        // Stream response back over UART
        char buffer[512];
        while (gopher.receive(buffer, sizeof(buffer)) > 0) {
            Serial.write(buffer);  // Send to Flipper
        }
        
        gopher.close();
    } else {
        Serial.println("[ERROR:Connection failed]");
    }
}
```

### Step 6: Test ESP32 Firmware

```bash
# Flash to WiFi Developer Board
# Open serial monitor at 115200 baud
# Send test command: [GOPHER:gopher.floodgap.com:70:/]
# Should see Gopher menu response
```

### Step 7: Create Minimal Flipper App

```bash
cd C:\Users\rmacmorran\Documents\git\flipperzerogopher\flipper_gopher_app

# Copy FlipperHTTP library
cp -r FlipperHTTP/Flipper\ Zero/src/flipper_http ./

# Create application.fam
# Create minimal main file
```

**application.fam**
```python
App(
    appid="gopher_client",
    name="Gopher Client",
    apptype=FlipperAppType.EXTERNAL,
    entry_point="gopher_app",
    requires=["gui"],
    stack_size=4 * 1024,
    fap_category="GPIO",
    fap_icon="gopher_icon.png",
)
```

**gopher_app.c** (minimal test)
```c
#include <furi.h>
#include <gui/gui.h>
#include "flipper_http/flipper_http.h"

int32_t gopher_app(void* p) {
    UNUSED(p);
    
    // Initialize FlipperHTTP
    FlipperHTTP* fhttp = flipper_http_alloc();
    if (!fhttp) {
        FURI_LOG_E("Gopher", "Failed to allocate FlipperHTTP");
        return -1;
    }
    
    // Test ping
    if (flipper_http_ping(fhttp)) {
        FURI_LOG_I("Gopher", "ESP32 connected!");
        
        // TODO: Send Gopher command
        // TODO: Parse response
    }
    
    flipper_http_free(fhttp);
    return 0;
}
```

### Step 8: Build and Test

```bash
# Copy app to Flipper firmware
cp -r flipper_gopher_app /path/to/flipperzero-firmware/applications_user/

# Build
cd /path/to/flipperzero-firmware
./fbt fap_gopher_client

# Install on Flipper and test
```

## Development Workflow

1. **Iterate on ESP32 firmware** - Add features, test with serial monitor
2. **Build Flipper UI scenes** - One scene at a time
3. **Test integration** - ESP32 + Flipper together
4. **Polish and optimize** - Error handling, edge cases

## Testing Checklist

- [ ] ESP32 responds to `[PING]`
- [ ] ESP32 connects to WiFi
- [ ] ESP32 handles `[GOPHER:host:port:selector]`
- [ ] ESP32 returns Gopher menu data
- [ ] Flipper app can send Gopher command
- [ ] Flipper app can receive and display response
- [ ] Navigation between menus works
- [ ] Text files display correctly
- [ ] Back button returns to previous menu

## Resources

### FlipperHTTP
- GitHub: https://github.com/jblanked/FlipperHTTP
- API Docs: https://www.jblanked.com/api/FlipperHTTP/
- Discord: https://discord.gg/5aN9qwkEc6
- Example Apps: FlipSocial, FlipWeather, Web Crawler

### Flipper Zero
- Developer Docs: https://developer.flipper.net/
- App Examples: applications/examples in firmware
- Discord: https://discord.flipperzero.one

### Gopher Protocol
- RFC 1436: https://www.rfc-editor.org/rfc/rfc1436
- Test Servers: 
  - gopher://gopher.floodgap.com
  - gopher://bitreich.org

## Troubleshooting

### ESP32 not responding
- Check UART wiring (TX=13, RX=14, GND=11)
- Verify baud rate (115200)
- Check FlipperHTTP is flashed correctly
- Try FlipperHTTP's built-in `[PING]` command

### WiFi connection issues
- Use FlipWiFi app to save credentials
- Check WiFi network is 2.4GHz (ESP32-S2 doesn't support 5GHz)
- Verify signal strength

### Build errors
- Ensure FlipperHTTP library is in correct location
- Check Flipper firmware is up to date
- Verify all dependencies are installed

## Tips

- Start simple - get basic Gopher request working first
- Use serial monitor extensively for ESP32 debugging
- Test each component independently before integration
- Look at FlipperHTTP example apps for patterns
- Join Discord communities for help

## Next Major Milestones

1. ✅ Planning complete
2. ⬜ ESP32 Gopher extension working
3. ⬜ Basic Flipper app communicates with ESP32
4. ⬜ Menu navigation implemented
5. ⬜ Text viewer implemented
6. ⬜ Full integration tested
7. ⬜ Release v1.0

Let's build this! 🎉
