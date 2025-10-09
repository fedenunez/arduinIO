# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ArduinIO is a reusable Arduino library for building intelligent I/O controllers that provide remote control of buttons and outputs (relays) through a text-based protocol over Serial or Ethernet. It's designed to work with BeoLiving Intelligence as a custom driver, but can be used with any compatible system.

The project is now organized as a proper Arduino library with modular source files and example sketches.

## Repository Structure

```
libraries/ArduinIO/               # Main library
├── src/
│   ├── ArduinIO.h                # Main include file
│   ├── ArduinIOConfig.h          # Configuration constants
│   ├── Helpers.h/.cpp            # Utility functions (getPaddedPin, LOG)
│   ├── Device.h/.cpp             # Abstract base class
│   ├── Button.h/.cpp             # Button device implementation
│   ├── Output.h/.cpp             # Output device implementation
│   ├── SystemHandler.h/.cpp      # Singleton coordinator
│   └── StreamClientSession.h/.cpp # Protocol handler
├── examples/
│   ├── ArduinoMega2560/          # Example for Mega with Ethernet
│   └── M5StampC3_LegoHouse/      # Example for M5Stamp with LED
├── library.properties            # Arduino library metadata
└── keywords.txt                  # Syntax highlighting

ArduinoIntelligentIO/             # DEPRECATED - Original monolithic sketch
ArduinoIntelligentIO_lego_house/  # DEPRECATED - Original M5 sketch
BeoLivingIntelligenceDriver/      # Lua driver for BLI integration
```

## Architecture

### Core Components

**SystemHandler (singleton)**: Central coordinator managing all devices and communication streams. Handles telegram routing, device registration, and event broadcasting to all connected clients.
- Location: `libraries/ArduinIO/src/SystemHandler.h/.cpp`
- Singleton pattern with `getInstance()`

**Device (abstract base)**: Base class for all I/O devices. Subclasses:
- `Button`: Input device using AceButton library with event detection (click, double-click, long press, repeat)
- `Output`: Digital output (relay) with EEPROM state persistence to survive reboots
- Location: `libraries/ArduinIO/src/Device.h/.cpp`, `Button.h/.cpp`, `Output.h/.cpp`

**StreamClientSession**: Protocol handler wrapping any Stream (Serial, EthernetClient). Implements circular buffer for telegram parsing and formatting.
- Location: `libraries/ArduinIO/src/StreamClientSession.h/.cpp`

### Protocol Specification

Text-based telegram format with `\r\n` line endings:

**Commands to Arduino:**
- `D:address:value` - Send command to device (e.g., `D:023:1` turns on output 023)
- `?:ALL` - Query all device states
- `?:LIST` - Query all device resources (for discovery/resource loading)
- `?:address` - Query specific device state

**Responses from Arduino:**
- `S:address:state` - State response (e.g., `S:023:1` means output 023 is ON)
- `R:address:type` - Resource info for discovery (e.g., `R:023:Output`, `R:022:Button`)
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
- Supports both RS232 (9600 baud) and TCP (port 23, Ethernet) channels
- Maps Arduino devices to BeoLiving resource types (BUTTON, Light/DIMMER)
- Translates between BeoLiving commands and Arduino telegrams
- Inverted logic: Arduino state "0" → BeoLiving LEVEL=100 (ON)
- **Resource discovery**: Implements `requestResources()` function that sends `?:LIST` command to automatically discover all devices

## Build and Development

### Installing the Library

**Option 1: Symlink (recommended for development)**
```bash
ln -s /path/to/arduinIO/libraries/ArduinIO ~/Documents/Arduino/libraries/
```

**Option 2: Copy**
```bash
cp -r /path/to/arduinIO/libraries/ArduinIO ~/Documents/Arduino/libraries/
```

### Using the Library

In your sketch:
```cpp
#include <ArduinIO.h>

void setup() {
  SystemHandler* sh = SystemHandler::getInstance();
  sh->addStream(new StreamClientSession(&Serial));
  sh->addDevice(new Button(getPaddedPin(2), 2));
  sh->addDevice(new Output(getPaddedPin(3), 3));
}

void loop() {
  SystemHandler::getInstance()->process();
}
```

### Example Sketches

**Arduino Mega 2560**
- Location: `libraries/ArduinIO/examples/ArduinoMega2560/`
- Features: Serial + optional Ethernet
- Pin config: Buttons 18-21, 22-52 (even); Outputs 23-49 (odd)
- Compile options: `DEBUG`, `ETHERNET_ENABLED`, `USE_DHCP`

**M5Stamp C3**
- Location: `libraries/ArduinIO/examples/M5StampC3_LegoHouse/`
- Features: Serial + FastLED status indicator
- Pin config: Custom buttons/outputs + LED on pin 2

### Dependencies

- **AceButton library**: For button event handling (install via Arduino Library Manager)
- **UIPEthernet library**: For Ethernet support (if enabled)
- **EEPROM library**: Built-in Arduino library

### Testing

Connect via Serial (9600 baud) or Telnet (port 23 if Ethernet enabled):
```
?:LIST             # Discover all devices (returns R:address:type for each)
?:ALL              # Query all device states
D:023:1            # Turn on output 023
D:023:0            # Turn off output 023
?:023              # Query output 023 state
```

Press physical buttons to see event notifications: `!:022:0` (pressed), `!:022:1` (released), `!:022:4` (held)

## Important Implementation Notes

- **Static event handler binding**: `Button::handleEvent` is static and uses SystemHandler to look up Device by pin number. This is required because AceButton needs static function pointers. The pin ID is stored in the AceButton and used for lookup.

- **Circular buffer implementation**: `StreamClientSession` uses writeId/readId indices for telegram buffering (BUFFER_LEN=255). The buffer automatically handles overflow by resetting and draining the stream.

- **Ethernet connection lifecycle**: Each Ethernet client gets its own StreamClientSession, added/removed dynamically as clients connect/disconnect. Memory is properly freed when clients disconnect.

- **EEPROM state persistence**: Outputs use `EEPROM.update()` instead of `EEPROM.write()` to minimize wear. Value `EEPROM_STATE_ON (201)` indicates ON, `0` indicates OFF. The pin number is used as the EEPROM address.

- **Modular file structure**: Each class has its own `.h` and `.cpp` file. The main `ArduinIO.h` includes all components. Configuration constants are in `ArduinIOConfig.h`.

## Working with the Library Code

When modifying the library:

1. **Library files**: Edit files in `libraries/ArduinIO/src/`
2. **Test immediately**: Use an example sketch to verify changes
3. **Configuration**: Modify `ArduinIOConfig.h` for limits and constants
4. **Add device types**: Create new classes inheriting from `Device`
5. **Dependencies**: Update `library.properties` if adding new dependencies

### Common Modification Patterns

**Increase device limit:**
Edit `libraries/ArduinIO/src/ArduinIOConfig.h`:
```cpp
#define MAX_NOF_DEVICES  64  // Changed from 42
```

**Add new device type:**
Create `MyDevice.h` and `MyDevice.cpp` in sketch or library, inherit from `Device`, implement required methods.

**Customize protocol:**
Modify `SystemHandler::processTelegram()` in `SystemHandler.cpp` to add new command types.
