# Flipper Zero Gopher Client - Project Summary

**Status**: BLOCKED - Protocol Error Issue  
**Date**: December 4, 2025  
**Decision**: Build on FlipperHTTP foundation

## CURRENT BLOCKERS

1. **App displays "Protocol Error"** - TextBox widget error when displaying Gopher data
2. **Root Cause Unknown** - No accessible logs from Flipper app, unable to diagnose
3. **Data Flow Unclear** - Uncertain if ESP32 is sending data, or if Flipper is receiving it

## FAILED APPROACHES (DO NOT RETRY)

- ❌ **Proxy approach** - Initially tried HTTP-to-Gopher proxy, returned HTML not raw text
- ❌ **File saving obsession** - Kept reverting to FlipperHTTP's file-saving mechanism when simpler approaches exist
- ❌ **Custom callback override** - Attempted to override FlipperHTTP's RX callback, breaks protocol handling

## WHAT ACTUALLY WORKS

- ✅ **ESP32 direct TCP** - Creates separate `WiFiClient`, connects to port 70 successfully (like WebSocket pattern)
- ✅ **ESP32 sends markers** - Sends `[GET/SUCCESS]` and `[GET/END]` that FlipperHTTP understands
- ✅ **ESP32 streams lines** - Reads Gopher response line-by-line and sends over UART

## CURRENT APPROACH (That Needs Debugging)

ESP32 firmware (working):
1. Receives `[GOPHER:host:port:selector]` command
2. Creates `WiFiClient` and connects to Gopher server  
3. Sends selector + CRLF
4. Sends `[GET/SUCCESS]{"Status-Code":200,"Content-Length":0}`
5. Streams each line of response
6. Sends `[GET/END]`

Flipper app (broken):
1. Sets `save_received_data = true` before sending command
2. Waits for `state == IDLE` (should happen when `[GET/END]` received)
3. Loads file from `/ext/apps_data/gopher_browser/gopher_temp.txt`
4. Displays in TextBox → **Shows "Protocol Error" instead**

## REASONABLE NEXT STEPS

1. **Verify data is arriving** - Use qFlipper or serial console to see UART traffic
2. **Check if file exists** - Verify FlipperHTTP actually wrote the file
3. **Examine file contents** - See if it contains valid text or garbage
4. **Test with simpler data** - Try fetching known-good ASCII text first
5. **Alternative display** - Maybe Gopher menu format (tabs, etc) breaks TextBox widget

## What We're Building

A Gopher protocol client (RFC 1436) for the Flipper Zero that uses the ESP32-S2 WiFi Developer Board to connect to Gopher servers and browse "Gopherspace" - the precursor to the World Wide Web.

## Key Features (v1.0)

- Browse Gopher menus and directories
- View text documents with scrolling
- Navigate hierarchical menu structures
- Back button support with history stack
- WiFi connection management via FlipperHTTP
- Support for Gopher item types: 0 (text), 1 (directory), i (info)

## Architecture Decision

### The Question
Should we build everything from scratch or leverage existing tools?

### The Answer
**Use FlipperHTTP as the foundation** - it solves 80-90% of our connectivity needs.

### Why FlipperHTTP?

| Aspect | Building from Scratch | Using FlipperHTTP | Winner |
|--------|----------------------|-------------------|---------|
| Development Time | 54-74 hours | 32-42 hours | ✅ FlipperHTTP |
| WiFi Management | Build from scratch | Already done | ✅ FlipperHTTP |
| UART Protocol | Design & implement | Text-based, proven | ✅ FlipperHTTP |
| TCP Sockets | Implement in ESP-IDF | Already available | ✅ FlipperHTTP |
| Error Handling | Build & debug | Production tested | ✅ FlipperHTTP |
| Community Support | None | Active Discord, docs | ✅ FlipperHTTP |
| User Setup | Custom flashing | May already have it | ✅ FlipperHTTP |
| Risk Level | High (untested) | Low (mature) | ✅ FlipperHTTP |

**Result**: FlipperHTTP wins in every category except one: it adds a third-party dependency. However, it's open source (MIT), actively maintained, and used by many apps.

## What We're Building On

### FlipperHTTP Provides:
- ✅ ESP32 firmware for WiFi Developer Board
- ✅ UART protocol (115200 baud, text-based commands)
- ✅ WiFi connection management
- ✅ Credentials storage and retrieval
- ✅ HTTP/HTTPS client (we'll use the underlying TCP)
- ✅ C library for Flipper (`flipper_http.h`)
- ✅ JavaScript/MicroPython support (bonus)
- ✅ Production testing from multiple apps
- ✅ Active maintenance and community

### What We Add:
- Gopher protocol handler on ESP32
- Gopher menu parser
- Flipper UI scenes (menu browser, text viewer)
- Navigation state management
- History stack for back button

## Technical Approach

### ESP32 Extension
Add to FlipperHTTP firmware:
```
New UART Command: [GOPHER:host:port:selector]
→ TCP connect to host:port
→ Send selector + CRLF
→ Receive until ".\r\n" or connection closes
→ Parse menu format (if type 1)
→ Return structured data over UART
```

### Flipper Application
Use FlipperHTTP library:
```
Initialize FlipperHTTP context
→ Send Gopher commands
→ Receive responses
→ Parse and display in UI
→ Handle navigation
```

## Time Savings

| Phase | Original Plan | With FlipperHTTP | Saved |
|-------|--------------|------------------|-------|
| ESP32 Foundation | 12-16h | 2-4h | 10-12h |
| Gopher Protocol | 10-14h | 6-8h | 4-6h |
| Flipper App Setup | 8-12h | 4-6h | 4-6h |
| UI Scenes | 16-20h | 16-20h | 0h |
| Testing | 8-12h | 6-8h | 2-4h |
| **TOTAL** | **54-74h** | **32-42h** | **20-28h** |

**40% time reduction!**

## Project Structure

```
flipperzerogopher/
├── README.md                      # Project overview
├── PROJECT_SUMMARY.md             # This file
├── FLIPPERHTTP_COMPARISON.md      # Detailed analysis
├── UART_PROTOCOL.md               # Original protocol spec (reference)
├── QUICKSTART.md                  # Development guide
├── esp32_gopher_extension/        # Gopher code for ESP32
│   ├── gopher_client.h
│   └── gopher_client.cpp
└── flipper_gopher_app/            # Flipper Zero app
    ├── application.fam
    ├── gopher_app.c/.h
    ├── flipper_http/              # FlipperHTTP library
    └── scenes/
        ├── gopher_scene_start.c
        ├── gopher_scene_menu.c
        ├── gopher_scene_text.c
        └── gopher_scene_error.c
```

## Development Phases (Revised)

### Phase 1: ESP32 Gopher Extension (4-6 hours)
- Clone FlipperHTTP repository
- Study existing TCP/HTTP code
- Implement Gopher TCP handler
- Add UART command: `[GOPHER:...]`
- Parse Gopher menu format
- Test with serial monitor

### Phase 2: Flipper Application (20-26 hours)
- Set up app structure with FlipperHTTP lib
- Implement scene manager
- Build UI scenes (start, menu, text, error)
- Add navigation and history
- Integrate with FlipperHTTP UART

### Phase 3: Integration & Polish (8-10 hours)
- End-to-end testing with real Gopher servers
- Error handling and edge cases
- UI/UX improvements
- Performance optimization
- Documentation

## Success Criteria

- ✅ Connect to WiFi via FlipperHTTP
- ✅ Fetch Gopher menus from servers
- ✅ Parse and display menu items
- ✅ Navigate into subdirectories
- ✅ View text files with scrolling
- ✅ Back button returns to previous menu
- ✅ Handle errors gracefully
- ✅ Stable operation for 30+ minutes

## Known Limitations (v1.0)

- No search support (type 7 items)
- No binary file downloads (type 9)
- No images (type g, I)
- No Gopher+ extensions
- Text-only content
- Single WiFi network (managed by FlipperHTTP)

## Future Enhancements (v2.0+)

- Bookmarks saved to SD card
- Search server support (type 7)
- Image viewer (GIF, JPEG)
- Binary file downloads
- Gopher+ attributes
- History persistence across restarts
- Custom server list
- Telnet gateway support

## Resources

### Documentation
- [FlipperHTTP GitHub](https://github.com/jblanked/FlipperHTTP)
- [FlipperHTTP API Docs](https://www.jblanked.com/api/FlipperHTTP/)
- [Flipper Developer Docs](https://developer.flipper.net/)
- [RFC 1436 - Gopher Protocol](https://www.rfc-editor.org/rfc/rfc1436)

### Community
- FlipperHTTP Discord: https://discord.gg/5aN9qwkEc6
- Flipper Zero Discord: https://discord.flipperzero.one

### Test Servers
- gopher://gopher.floodgap.com (Floodgap Systems)
- gopher://bitreich.org (Bitreich community)
- gopher://gopher.quux.org (Quux archive)
- gopher://gopherpedia.com (Wikipedia mirror)

## Risk Assessment

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| FlipperHTTP abandoned | Low | Medium | Open source, can fork |
| ESP32 memory limits | Low | Low | Gopher is lightweight |
| UART bandwidth issues | Very Low | Low | Text is small |
| Gopher servers offline | Medium | Low | Multiple test servers |
| WiFi compatibility | Low | Medium | ESP32-S2 well supported |
| User adoption | Medium | Low | Niche but enthusiastic community |

## Next Immediate Steps

1. Clone FlipperHTTP repository
2. Study WiFi Developer Board firmware
3. Identify TCP socket code to reuse
4. Implement basic Gopher handler
5. Test with serial monitor
6. Move to Flipper app development

## License

MIT License - Compatible with FlipperHTTP (MIT) and Flipper firmware

## Credits

- FlipperHTTP by jblanked - Foundation layer
- Flipper Devices - Hardware and firmware platform
- University of Minnesota - Original Gopher protocol creators
- Gopher community - Keeping the protocol alive

---

**Project Goal**: Bring the joy of classic internet exploration to the Flipper Zero, celebrating both retro computing and modern maker culture.

**Status**: Ready to begin development! 🚀
