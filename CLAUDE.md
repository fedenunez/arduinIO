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
│   ├── Helpers.h/.cpp            # Utility functions (getPaddedNumber, LOG)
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
  - Configurable active-low/active-high mode with internal or external pull resistors
  - Active-low (default): button normally HIGH, goes LOW when pressed
    - With internal pull-up: `INPUT_PULLUP` (default)
    - With external pull-up: `INPUT`
  - Active-high: button normally LOW, goes HIGH when pressed
    - With internal pull-down: `INPUT_PULLDOWN` (ESP32 only)
    - With external pull-down: `INPUT`
- `Output`: Digital output (relay) with EEPROM state persistence to survive reboots
- `ServoDevice`: Servo motor control with configurable angle range and EEPROM state persistence
- `LedDimmer`: PWM-based LED dimmer with smooth fade transitions
  - Configurable fade time (default 200ms)
  - Interruptible transitions - new commands interrupt ongoing fades
  - Linear interpolation for smooth brightness changes
- Location: `libraries/ArduinIO/src/Device.h/.cpp`, `Button.h/.cpp`, `Output.h/.cpp`, `Servo.h/.cpp`, `LedDimmer.h/.cpp`

**StreamClientSession**: Protocol handler wrapping any Stream (Serial, EthernetClient). Implements circular buffer for telegram parsing and formatting.
- Location: `libraries/ArduinIO/src/StreamClientSession.h/.cpp`

### Protocol Specification

Text-based telegram format with `\r\n` line endings:

**Commands to Arduino:**
- `D:address:value` - Send command to device
  - Output: `D:023:1` turns on output 023
  - Servo: `D:009:090` sets servo 009 to 90 degrees (3-digit angle)
  - Servo: `D:009:P050` sets servo 009 to 50% of its configured range
- `?:ALL` - Query all device states
- `?:LIST` - Query all device resources (for discovery/resource loading)
- `?:address` - Query specific device state

**Responses from Arduino:**
- `S:address:state` - State response
  - Output: `S:023:1` means output 023 is ON
  - Servo: `S:009:090:050` means servo 009 is at 90° (50% of its range)
- `R:address:type` - Resource info for discovery (e.g., `R:023:Output`, `R:022:Button`, `R:009:Servo`)
- `!:address:event` - Event notification
  - Button: `!:022:0` means button 022 pressed
  - Servo: `!:009:090:050` means servo 009 moved to 90° (50% of range)
- `E:error_message` - Error message

### Pin Assignment Strategy

The code uses a **specific pin numbering scheme on Arduino Mega**:
- Buttons: pins 18-21 (sequential) + 22-52 (even pins only)
- Outputs: pins 23-49 (odd pins only)
- Servos: PWM-capable pins (e.g., 9-13 on Mega)

Addresses are 3-digit zero-padded pin numbers (e.g., pin 23 → address "023").

### Servo Configuration

Servos are configurable at construction time with minimum and maximum angle parameters:
```cpp
sh->addDevice(new ServoDevice(getPaddedNumber(9), 9, 0, 180));    // Standard servo (0-180°)
sh->addDevice(new ServoDevice(getPaddedNumber(10), 10, 0, 270));  // Extended range (0-270°)
sh->addDevice(new ServoDevice(getPaddedNumber(11), 11, 45, 135)); // Restricted range (45-135°)
```

Commands accept either:
- 3-digit angle values (e.g., `D:009:090` for 90°) validated against configured min/max
- Percentage format (e.g., `D:009:P050` for 50%) which is converted to angle within the min/max range

State responses include both angle and percentage: `S:009:090:050` (90° = 50% of range).

**Percentage-to-angle conversion:**
```
angle = minAngle + (percentage * (maxAngle - minAngle)) / 100
percentage = ((angle - minAngle) * 100) / (maxAngle - minAngle)
```

### State Persistence

**Outputs**: Store their last state in EEPROM using the pin number as EEPROM address. Value `201` indicates ON state, `0` indicates OFF. On reboot, outputs restore their previous state from EEPROM.

**Servos**: Store their last angle in EEPROM at address `256 + pin` (2 bytes: high and low). On reboot, servos restore their previous position. Default position is center (maxAngle/2).

## BeoLiving Intelligence Driver

The `BeoLivingIntelligenceDriver/bliArduinioDriver.lua` file is a Lua driver that connects BeoLiving Intelligence to the Arduino. It:
- Supports both RS232 (9600 baud) and TCP (port 23, Ethernet) channels
- Maps Arduino devices to BeoLiving resource types with **multiple mapping options**:
  - `Button` → `BUTTON`, `GPIO`, or `ALARM_SENSOR` (user selectable)
  - `Output` → `Light` (DIMMER) or `GPIO` (user selectable)
  - `Servo` → `shade` (SHADE using percentage protocol)
  - `LedDimmer` → `LedDimmer` (DIMMER)
- Translates between BeoLiving commands and Arduino telegrams
- **Resource discovery**: Implements `requestResources()` function that sends `?:LIST` command and creates **multiple resource candidates** per device (all possible types) so users can choose which mapping to use

### BLI Driver Development - Critical Standards

**⚠️ NEVER HALLUCINATE - These rules are MANDATORY:**

1. **Standard Resource Types (SRT) are Strict Contracts**
   - Every SRT is defined in `/home/fede/repos/arduinIO/doc/Resources.org`
   - Mandatory fields marked with `(M)` MUST be implemented
   - Custom commands/events/states MUST start with underscore (`_CUSTOM`)
   - Standard commands/events MUST NOT have underscore prefix

2. **Command Definition Requirements**
   - Every command MUST have `code` field matching the command name:
     ```lua
     SET= {
       code= "SET",  -- MANDATORY
       context_help= "...",
       arguments= { ... }
     }
     ```

3. **Argument Type Strictness**
   - `STATE` for GPIO/BUTTON/ALARM_SENSOR = `enumArgument({0,1,2,...}, default)` NOT `numericArgument`
   - `VALUE` for GPIO SET = `boolArgument("VALUE", false)`
   - `LEVEL` for DIMMER = `numericArgument("LEVEL", 0, 0, 100)`

4. **Verification Process - DO NOT SKIP**
   - Read `doc/Resources.org` for the SRT specification
   - Check reference drivers: `doc/03-lutron-radiora.lua`, `doc/ikatu-Honeywell-Vista128BPT.lua`
   - Compare mandatory fields marked with `(M)`
   - Copy proven patterns exactly
   - Use `@agent-error-detective` to validate against spec

5. **The Golden Rule**
   - **If you can't find it in Resources.org + reference drivers, it doesn't exist. Period.**
   - Don't assume commands based on "logic" - verify first
   - Reference drivers override documentation if there's a conflict

6. **Resource Type Mapping**
   ```lua
   resource_types= {
     ["Light"]= {  -- Key name used in discovery
       standardResourceType= "DIMMER",  -- Maps to BLI standard type
       address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
       commands= {
         SET= { code= "SET", arguments= {...} }  -- Must have 'code' field
       },
       events= {},  -- Empty if no custom events (STATE_UPDATE is implicit)
       states= { numericArgument("LEVEL", 0, 0, 100) }
     }
   }
   ```

7. **Common Patterns from Reference Drivers**
   - Empty events: `events= {}` (STATE_UPDATE is implicit)
   - Custom sync: `["_SYNC"] = {}` (always with underscore)
   - No commands: `commands= {}` for read-only resources like ALARM_SENSOR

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

  // Button configuration examples:
  // Default: active-low with internal pull-up (INPUT_PULLUP)
  sh->addDevice(new Button(getPaddedNumber(2), 2));

  // Active-low with external pull-up resistor (INPUT)
  sh->addDevice(new Button(getPaddedNumber(3), 3, true, false));

  // Active-high with internal pull-down (INPUT_PULLDOWN on ESP32)
  sh->addDevice(new Button(getPaddedNumber(4), 4, false, true));

  // Active-high with external pull-down resistor (INPUT)
  sh->addDevice(new Button(getPaddedNumber(5), 5, false, false));

  sh->addDevice(new Output(getPaddedNumber(6), 6));

  // LedDimmer configuration examples:
  // Default fade time (200ms)
  sh->addDevice(new LedDimmer(getPaddedNumber(9), 9));

  // Custom fade time (500ms for slower transitions)
  sh->addDevice(new LedDimmer(getPaddedNumber(10), 10, 500));

  // Instant transition (0ms - no fade)
  sh->addDevice(new LedDimmer(getPaddedNumber(11), 11, 0));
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

- **LedDimmer fade transitions**: Implements smooth, interruptible brightness changes using linear interpolation in the `check()` method. When a new brightness command is received, it immediately interrupts any ongoing fade and starts a new transition from the current brightness to the new target. The fade uses `millis()` for timing and updates PWM output continuously until the target is reached. This provides smooth visual transitions without blocking code execution.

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
