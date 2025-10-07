# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ArduinIO is an Arduino-based intelligent I/O controller that provides remote control of buttons and outputs (relays) through a text-based protocol over Serial or Ethernet. It's designed to work with BeoLiving Intelligence as a custom driver.

## Architecture

### Core Components

**SystemHandler (singleton)**: Central coordinator managing all devices and communication streams. Handles telegram routing, device registration, and event broadcasting to all connected clients.

**Device (abstract base)**: Base class for all I/O devices. Subclasses:
- `Button`: Input device using AceButton library with event detection (click, double-click, long press, repeat)
- `Output`: Digital output (relay) with EEPROM state persistence to survive reboots

**StreamClientSession**: Protocol handler wrapping any Stream (Serial, EthernetClient). Implements circular buffer for telegram parsing and formatting.

### Protocol Specification

Text-based telegram format with `\r\n` line endings:

**Commands to Arduino:**
- `D:address:value` - Send command to device (e.g., `D:023:1` turns on output 023)
- `?:ALL` - Query all device states
- `?:address` - Query specific device state

**Responses from Arduino:**
- `S:address:state` - State response (e.g., `S:023:1` means output 023 is ON)
- `!:address:event` - Event notification (e.g., `!:022:0` means button 022 pressed)
- `E:error_message` - Error message

### Pin Assignment Strategy

The code uses a **specific pin numbering scheme on Arduino Mega**:
- Buttons: pins 18-21 (sequential) + 22-52 (even pins only)
- Outputs: pins 23-49 (odd pins only)

Addresses are 3-digit zero-padded pin numbers (e.g., pin 23 → address "023").

### State Persistence

Outputs store their last state in EEPROM using the pin number as EEPROM address. Value `201` indicates ON state, `0` indicates OFF. On reboot, outputs restore their previous state from EEPROM.

## BeoLiving Intelligence Driver

The `BeoLivingIntelligenceDriver/bliArduinioDriver.lua` file is a Lua driver that connects BeoLiving Intelligence to the Arduino. It:
- Supports both RS232 and TCP (Ethernet) channels
- Maps Arduino devices to BeoLiving resource types (BUTTON, Light/DIMMER)
- Translates between BeoLiving commands and Arduino telegrams
- Inverted logic: Arduino state "0" → BeoLiving LEVEL=100 (ON)

## Build and Development

### Upload to Arduino

Use Arduino IDE:
1. Open `ArduinoIntelligentIO/ArduinoIntelligentIO.ino`
2. Select board: Arduino Mega 2560
3. Configure compile-time options at top of file:
   - `#define DEBUG true` - Enable serial logging
   - `#define ETHERNET_ENABLED` - Enable Ethernet support
   - `#define USE_DHCP` - Use DHCP (otherwise uses static IP 192.168.1.55)
4. Upload to board

### Dependencies

- **AceButton library**: For button event handling (install via Arduino Library Manager)
- **UIPEthernet library**: For Ethernet support (if enabled)
- **EEPROM library**: Built-in Arduino library

### Testing

Connect via Serial (9600 baud) or Telnet (port 23 if Ethernet enabled):
```
?:ALL              # Query all devices
D:023:1            # Turn on output 023
D:023:0            # Turn off output 023
?:023              # Query output 023 state
```

Press physical buttons to see event notifications: `!:022:0` (pressed), `!:022:1` (released), `!:022:4` (held)

## Important Implementation Notes

- **No static event handler binding**: Button::handleEvent is static and uses SystemHandler to look up Device by pin number. This is a workaround because AceButton requires static function pointers.
- **Circular buffer implementation**: StreamClientSession uses writeId/readId indices for telegram buffering (BUFFER_LEN=255).
- **Ethernet connection lifecycle**: Each Ethernet client gets its own StreamClientSession, added/removed dynamically as clients connect/disconnect.
- **Missing break statement**: In SystemHandler::processTelegram:268, case 'D' falls through to case '?' (line 289) - this is a bug that should be fixed by adding `break;` after line 288.
