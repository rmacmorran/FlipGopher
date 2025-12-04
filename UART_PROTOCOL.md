# UART Protocol Specification

## Overview

Communication between the Flipper Zero and ESP32 WiFi module uses a binary framed protocol over UART.

**Configuration:**
- Baud Rate: 115200
- Data Bits: 8
- Parity: None
- Stop Bits: 1
- GPIO Pins: TX=13, RX=14 (Flipper side)

## Frame Format

All messages are wrapped in a frame with the following structure:

```
┌─────────┬─────────┬─────────┬─────────┬──────────┬─────────┐
│  START  │  TYPE   │ LENGTH  │ PAYLOAD │ CHECKSUM │   END   │
│  (1B)   │  (1B)   │  (2B)   │  (N B)  │   (1B)   │  (1B)   │
└─────────┴─────────┴─────────┴─────────┴──────────┴─────────┘
```

### Frame Fields

| Field    | Size   | Description                                      |
|----------|--------|--------------------------------------------------|
| START    | 1 byte | Frame start marker: `0xAA`                       |
| TYPE     | 1 byte | Message type identifier                          |
| LENGTH   | 2 bytes| Payload length in bytes (big-endian)             |
| PAYLOAD  | N bytes| Message-specific data                            |
| CHECKSUM | 1 byte | XOR of TYPE + LENGTH bytes + PAYLOAD bytes       |
| END      | 1 byte | Frame end marker: `0x55`                         |

### Checksum Calculation

```c
uint8_t calculate_checksum(uint8_t type, uint16_t length, uint8_t* payload) {
    uint8_t checksum = type;
    checksum ^= (length >> 8) & 0xFF;  // High byte
    checksum ^= length & 0xFF;         // Low byte
    for (uint16_t i = 0; i < length; i++) {
        checksum ^= payload[i];
    }
    return checksum;
}
```

## Message Types

### Commands: Flipper → ESP32

| Type   | Name               | Description                          |
|--------|--------------------|--------------------------------------|
| `0x01` | WIFI_CONNECT       | Connect to WiFi network              |
| `0x02` | WIFI_DISCONNECT    | Disconnect from WiFi                 |
| `0x03` | GOPHER_REQUEST     | Request Gopher resource              |
| `0x04` | CANCEL_REQUEST     | Cancel ongoing Gopher request        |
| `0x05` | GET_WIFI_STATUS    | Query current WiFi connection status |
| `0x06` | PING               | Keepalive / connection check         |

### Responses: ESP32 → Flipper

| Type   | Name               | Description                          |
|--------|--------------------|--------------------------------------|
| `0x10` | WIFI_STATUS        | WiFi connection status report        |
| `0x11` | GOPHER_MENU        | Gopher menu data (parsed items)      |
| `0x12` | GOPHER_TEXT        | Gopher text file data (chunked)      |
| `0x13` | GOPHER_ERROR       | Error during Gopher operation        |
| `0x14` | CONNECTION_STATUS  | TCP connection state update          |
| `0x15` | PONG               | Response to ping                     |

## Message Payloads

### 0x01 - WIFI_CONNECT (Flipper → ESP32)

Connect to a WiFi network.

```
┌───────────────────┬────────────────────┐
│  SSID Length (1B) │  Password Len (1B) │
├───────────────────┼────────────────────┤
│  SSID (var)       │  Password (var)    │
└───────────────────┴────────────────────┘
```

**Fields:**
- SSID Length: 1-32 bytes
- Password Length: 0-64 bytes
- SSID: UTF-8 string
- Password: UTF-8 string (empty for open networks)

**Example:**
```
AA 01 00 0E 0A 08 4D 79 4E 65 74 77 6F 72 6B 70 61 73 73 77 6F 72 64 [CS] 55
   ^  ^~~~^  ^  ^  ^~~SSID (10B)~~~^  ^~~Password (8B)~~^
   |   |     |  |
   |   |     |  Password length (8)
   |   |     SSID length (10)
   |   Length (14 bytes)
   Type (0x01)
```

### 0x02 - WIFI_DISCONNECT (Flipper → ESP32)

Disconnect from WiFi. No payload.

```
AA 02 00 00 02 55
```

### 0x03 - GOPHER_REQUEST (Flipper → ESP32)

Request a Gopher resource.

```
┌──────────────┬──────────────┬──────────────┬──────────────┐
│ Host Len (1B)│  Port (2B)   │ Sel Len (1B) │              │
├──────────────┼──────────────┼──────────────┤              │
│ Hostname (var)               │ Selector (var)              │
└──────────────────────────────┴─────────────────────────────┘
```

**Fields:**
- Host Length: 1-255 bytes
- Port: uint16_t, big-endian (typically 70)
- Selector Length: 0-255 bytes
- Hostname: ASCII string (e.g., "gopher.floodgap.com")
- Selector: ASCII string (e.g., "/1/tech" or "" for root)

**Example (root directory):**
```
Hostname: "gopher.floodgap.com" (21 bytes)
Port: 70 (0x0046)
Selector: "" (0 bytes)

AA 03 00 18 15 00 46 00 67 6F 70 68 65 72 2E 66 6C 6F 6F 64 67 61 70 2E 63 6F 6D [CS] 55
```

### 0x04 - CANCEL_REQUEST (Flipper → ESP32)

Cancel the current Gopher request. No payload.

```
AA 04 00 00 04 55
```

### 0x05 - GET_WIFI_STATUS (Flipper → ESP32)

Query WiFi status. No payload.

```
AA 05 00 00 05 55
```

### 0x06 - PING (Flipper → ESP32)

Keepalive ping. No payload.

```
AA 06 00 00 06 55
```

### 0x10 - WIFI_STATUS (ESP32 → Flipper)

Report WiFi connection status.

```
┌───────────────┬───────────────┬───────────────┬──────────────┐
│  Status (1B)  │  IP Addr (4B) │  SSID Len (1B)│  SSID (var)  │
└───────────────┴───────────────┴───────────────┴──────────────┘
```

**Status Values:**
- `0x00`: Disconnected
- `0x01`: Connecting
- `0x02`: Connected
- `0x03`: Connection failed
- `0x04`: Disconnecting

**Fields:**
- Status: Connection state enum
- IP Address: 4 bytes (IPv4, network byte order)
- SSID Length: 0-32 bytes
- SSID: Network name (only when connected)

### 0x11 - GOPHER_MENU (ESP32 → Flipper)

Send parsed Gopher menu items.

```
┌─────────────────┬───────────────────────────────────────────┐
│  Item Count (1B)│  Items (count × ITEM_SIZE)                │
└─────────────────┴───────────────────────────────────────────┘

ITEM_SIZE = 275 bytes per item:
┌─────────────┬──────────────┬──────────────┬──────────────┬──────────────┐
│  Type (1B)  │  Text (80B)  │ Selector (128B) │ Host (64B)  │  Port (2B)   │
└─────────────┴──────────────┴──────────────┴──────────────┴──────────────┘
```

**Item Types:**
- `0x30` ('0'): Text file
- `0x31` ('1'): Directory/menu
- `0x33` ('3'): Error
- `0x37` ('7'): Search server
- `0x39` ('9'): Binary file
- `0x67` ('g'): GIF image
- `0x49` ('I'): Image
- `0x69` ('i'): Information line (non-selectable)

**Fields:**
- Item Count: Number of items (max 100)
- Type: Gopher item type character (ASCII)
- Text: Display text (null-terminated, max 79 chars + null)
- Selector: Path/selector string (null-terminated, max 127 chars + null)
- Host: Server hostname (null-terminated, max 63 chars + null)
- Port: Server port (uint16_t, big-endian)

**Note:** Strings are null-terminated within their fixed fields. Unused space should be zeroed.

### 0x12 - GOPHER_TEXT (ESP32 → Flipper)

Send text file content in chunks.

```
┌─────────────────┬──────────────┬────────────────────────────┐
│  Chunk Num (2B) │  More (1B)   │  Text Data (var, ≤512B)    │
└─────────────────┴──────────────┴────────────────────────────┘
```

**Fields:**
- Chunk Number: Sequence number (uint16_t, 0-indexed, big-endian)
- More Flag: `0x01` if more chunks follow, `0x00` for last chunk
- Text Data: UTF-8 text content (max 512 bytes per chunk)

**Example:**
```
Chunk 0, more data follows:
AA 12 02 05 00 00 01 48 65 6C 6C 6F 21 [CS] 55
            ^~~~^  ^  ^~~Text Data~~^
             |     |
             |     More flag (1)
             Chunk number (0)
```

### 0x13 - GOPHER_ERROR (ESP32 → Flipper)

Report an error during Gopher operation.

```
┌─────────────────┬──────────────────────────────────┐
│  Error Code (1B)│  Error Message (var, ≤255B)      │
└─────────────────┴──────────────────────────────────┘
```

**Error Codes:**
- `0x01`: Connection failed
- `0x02`: Connection timeout
- `0x03`: Parse error (malformed menu)
- `0x04`: Invalid selector
- `0x05`: Server error (type 3 item)
- `0x06`: DNS resolution failed
- `0x07`: WiFi not connected
- `0x08`: Memory allocation failed
- `0xFF`: Unknown error

**Fields:**
- Error Code: Error type enum
- Error Message: Human-readable description (null-terminated)

### 0x14 - CONNECTION_STATUS (ESP32 → Flipper)

Update TCP connection state.

```
┌─────────────────┐
│  Status (1B)    │
└─────────────────┘
```

**Status Values:**
- `0x00`: Idle (no connection)
- `0x01`: Connecting to server
- `0x02`: Connected, sending request
- `0x03`: Connected, receiving data
- `0x04`: Connection closed
- `0x05`: Connection error

### 0x15 - PONG (ESP32 → Flipper)

Response to ping. No payload.

```
AA 15 00 00 15 55
```

## State Machine

### ESP32 States

```
┌──────────────┐
│ WIFI_INIT    │◄───────────────────┐
└──────┬───────┘                    │
       │                             │
       │ WIFI_CONNECT               │ WIFI_DISCONNECT
       ▼                             │
┌──────────────┐                    │
│ WIFI_READY   │────────────────────┘
└──────┬───────┘
       │
       │ GOPHER_REQUEST
       ▼
┌──────────────┐
│ TCP_CONNECT  │
└──────┬───────┘
       │
       │ Connected
       ▼
┌──────────────┐
│ SEND_REQUEST │
└──────┬───────┘
       │
       │ Request sent
       ▼
┌──────────────┐
│ RECV_DATA    │───┐
└──────┬───────┘   │
       │           │ More data
       │           └────────┐
       │ Complete           │
       ▼                    ▼
┌──────────────┐      ┌─────────────┐
│ PARSE_MENU   │      │ STREAM_TEXT │
└──────┬───────┘      └──────┬──────┘
       │                     │
       │ Send GOPHER_MENU    │ Send GOPHER_TEXT chunks
       ▼                     ▼
┌──────────────┐      ┌─────────────┐
│ WIFI_READY   │◄─────│ WIFI_READY  │
└──────────────┘      └─────────────┘
```

### Flipper States

```
┌──────────────┐
│ START        │
└──────┬───────┘
       │
       │ User action: Connect WiFi
       ▼
┌──────────────┐
│ WIFI_SETUP   │───── Send WIFI_CONNECT
└──────┬───────┘      Await WIFI_STATUS (connected)
       │
       │ WiFi connected
       ▼
┌──────────────┐
│ MENU_BROWSER │◄───────┬───────┐
└──────┬───────┘        │       │
       │                │       │
       │ Select item    │ Back  │
       ▼                │       │
┌──────────────┐        │       │
│ LOADING      │        │       │
└──────┬───────┘        │       │
       │                │       │
       │ Send GOPHER_REQUEST    │
       │ Await response         │
       ▼                │       │
┌──────────────┐        │       │
│ Type 1?      │────Yes─┘       │
└──────┬───────┘                │
       │ No (Type 0)            │
       ▼                        │
┌──────────────┐                │
│ TEXT_VIEWER  │────────────────┘
└──────────────┘      Back button
```

## Error Handling

### Timeouts

- **UART Response Timeout**: 5 seconds
  - If no response from ESP32 within 5s, show error
  
- **TCP Connection Timeout**: 10 seconds
  - ESP32 gives up if server doesn't respond
  
- **Data Receive Timeout**: 30 seconds
  - ESP32 closes connection if no data received for 30s

### Retry Logic

- WiFi connection: Retry 3 times with 5-second intervals
- TCP connection: Single attempt per user request (user can retry manually)
- UART transmission: No automatic retry (rely on checksum to detect corruption)

### Error Recovery

1. **Checksum Mismatch**: Discard frame, log warning, wait for next frame
2. **Invalid Frame**: Reset frame parser state machine
3. **Connection Lost**: ESP32 sends CONNECTION_STATUS (error), Flipper returns to menu
4. **WiFi Disconnect**: ESP32 sends WIFI_STATUS (disconnected), Flipper returns to start

## Performance Considerations

### Bandwidth

- UART: 115200 baud = ~11.5 KB/s theoretical, ~10 KB/s effective
- Typical menu: 10-20 items × 275 bytes = 2.75-5.5 KB (~0.3-0.5s transmission)
- Text chunk: 512 bytes + overhead (~50ms transmission)
- Large text file (10 KB): ~20 chunks, ~1 second total UART time

### Buffering

- ESP32 RX buffer: 1024 bytes
- ESP32 TX buffer: 2048 bytes (for menu/text buffering)
- Flipper RX buffer: 1024 bytes
- Flipper TX buffer: 256 bytes (commands are small)

### Flow Control

No hardware flow control. Protocol uses implicit flow control:
- Flipper waits for response before sending next request
- ESP32 sends CONNECTION_STATUS updates during long operations
- Text streaming uses chunk sequence numbers

## Implementation Notes

### ESP32 Side

- Use FreeRTOS queues for RX/TX buffering
- UART RX handled in interrupt, queued for main task
- UART TX uses blocking writes (fast enough at 115200)
- Gopher data buffered in heap, sent in chunks

### Flipper Side

- Use FuriStreamBuffer for UART RX
- Message parsing in dedicated worker thread
- Scene handlers receive parsed messages via callbacks
- Text data accumulated in FuriString or similar

## Testing

### Unit Tests

- Frame encoding/decoding
- Checksum calculation
- Message serialization/deserialization
- Menu item parsing

### Integration Tests

- WiFi connect → status → disconnect sequence
- Gopher request → menu response → navigation
- Gopher request → text response → chunked delivery
- Error injection and recovery

### Hardware Tests

- Extended operation (1+ hour)
- Rapid menu navigation
- Large text files (>100KB)
- Connection interruption and recovery
