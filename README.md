# ArduinIO - Intelligent I/O Controller

A reusable Arduino library for building intelligent I/O controllers that provide remote control of buttons and outputs (relays) through a text-based protocol over Serial or Ethernet. Designed to integrate with BeoLiving Intelligence as a custom hardware driver, but works with any system supporting the protocol.

## Features

- **Multi-device Support**: Control up to 42 devices (buttons, outputs, servos, and LED dimmers)
- **Multiple Communication Channels**: Serial (RS232) and Ethernet (TCP/IP)
- **Event-driven Button Handling**: Click, double-click, long press, and repeat press detection
- **Servo Motor Control**: Configurable angle range (180°, 270°, etc.) with smooth positioning
- **LED Dimming**: PWM-based analog LED dimming (0-100% brightness)
- **State Persistence**: Outputs and servos remember their last state through power cycles (EEPROM)
- **Text-based Protocol**: Human-readable commands for easy debugging and integration
- **BeoLiving Intelligence Integration**: Lua driver included for seamless integration

## Repository Structure

```
arduinIO/
├── libraries/
│   └── ArduinIO/              # Reusable Arduino library
│       ├── src/               # Library source code
│       ├── examples/          # Example sketches
│       │   ├── ArduinoMega2560/
│       │   └── M5StampC3_LegoHouse/
│       └── library.properties
├── ArduinoIntelligentIO/      # DEPRECATED - Original Mega sketch
├── ArduinoIntelligentIO_lego_house/  # DEPRECATED - Original M5 sketch
└── BeoLivingIntelligenceDriver/      # Lua driver for BLI

```

**Note**: The original `.ino` sketches in the root directories are deprecated. Use the library and examples instead.

## Hardware Requirements

The library works with any Arduino board with sufficient I/O pins. Two example configurations are provided:

### Arduino Mega 2560 Example
- **Buttons**: Pins 18-21, 22-52 (even pins only)
- **Relays/Outputs**: Pins 23-49 (odd pins only)
- **Servos**: PWM-capable pins 9-13 (optional)
- **ENC28J60 Ethernet Module** (optional)

### M5Stamp C3 Example
- **Buttons**: Pins 3, 10, 18, 19
- **Outputs**: Pins 1, 2, 4-9
- **Built-in LED**: Pin 2 (SK6812)

Each device is identified by its 3-digit zero-padded pin number (e.g., pin 23 = address "023").

### GPIO Current Specifications

**ESP32 GPIO pins**:
- Maximum safe current per pin: **40 mA**
- Maximum combined current (all GPIOs): **200-400 mA**
- For LEDs requiring >40mA, use MOSFET driver circuit

**Arduino Mega 2560 GPIO pins**:
- Maximum current per pin: **40 mA** (per Atmel datasheet)
- Maximum combined current: **200 mA**

## Software Dependencies

Install via Arduino Library Manager:

- **AceButton** - Advanced button event handling library
- **UIPEthernet** - Ethernet support for ENC28J60 modules (if Ethernet enabled)
- **ESP32Servo** - Servo support for ESP32 platforms (if using servos on ESP32)

## Installation & Setup

### 1. Install Library

**Option A: Manual Installation**
```bash
cd ~/Documents/Arduino/libraries/
cp -r /path/to/arduinIO/libraries/ArduinIO ./
```

**Option B: Use from Repository**
```bash
# Create symlink to Arduino libraries folder
ln -s /path/to/arduinIO/libraries/ArduinIO ~/Documents/Arduino/libraries/
```

### 2. Install Dependencies

Install via Arduino Library Manager:
- **AceButton** - Advanced button event handling
- **UIPEthernet** - Ethernet support (if using Ethernet)
- **ESP32Servo** - Servo support (if using servos on ESP32)
- **FastLED** - LED support (if using M5StampC3 example)

### 3. Open Example Sketch

**For Arduino Mega 2560:**
1. Open `libraries/ArduinIO/examples/ArduinoMega2560/ArduinoMega2560.ino`
2. Configure options at top of file:
   ```cpp
   #define DEBUG true           // Enable debug logging
   #define ETHERNET_ENABLED     // Enable Ethernet support
   #define USE_DHCP             // Use DHCP instead of static IP
   ```

**For M5Stamp C3:**
1. Open `libraries/ArduinIO/examples/M5StampC3_LegoHouse/M5StampC3_LegoHouse.ino`
2. Customize pin assignments if needed

### 4. Upload to Arduino

1. Select **Tools > Board** (Arduino Mega 2560 or ESP32 variant)
2. Select the correct serial port
3. Click **Upload**

### 5. Connect Hardware

- **Buttons** (configurable via constructor parameters):
  - Default (active-low, internal pull-up): Connect button between pin and GND
  - Active-low with external pull-up: Connect button between pin and GND, add external pull-up resistor (10kΩ) between pin and VCC
  - Active-high with internal pull-down (ESP32 only): Connect button between pin and VCC
  - Active-high with external pull-down: Connect button between pin and VCC, add external pull-down resistor (10kΩ) between pin and GND
- **Relays**: Connect relay modules to output pins
- **LED Dimmers**:
  - **Small LEDs (<40mA)**: Connect LED with current-limiting resistor (typically 100Ω) to PWM-capable pin
    - Circuit: `GPIO Pin ---[100Ω]---[LED+]---[LED-]--- GND`
  - **High-power LEDs or strips**: Use N-channel MOSFET (e.g., IRLZ44N, 2N7000) between GPIO and LED
    - Circuit: GPIO controls MOSFET gate, LED connects between external power and MOSFET drain
- **(Optional)**: Connect ENC28J60 Ethernet module to SPI pins (Mega example only)

## Protocol Specification

The controller uses a text-based protocol with `\r\n` line terminators.

### Commands (to Arduino)

| Command | Format | Description | Example |
|---------|--------|-------------|---------|
| Device Command | `D:address:value` | Send command to device | `D:023:1` (turn on output 023)<br>`D:009:090` (set servo 009 to 90°)<br>`D:009:P050` (set servo to 50%)<br>`D:050:75` (set LED dimmer to 75%) |
| Query All States | `?:ALL` | Request state of all devices | `?:ALL` |
| Query Resources | `?:LIST` | Request list of all devices (for discovery) | `?:LIST` |
| Query Device | `?:address` | Request state of specific device | `?:023` |

### Responses (from Arduino)

| Response | Format | Description | Example |
|----------|--------|-------------|---------|
| State | `S:address:state` | Device state response | `S:023:1` (output 023 is ON)<br>`S:009:090:050` (servo 009 at 90°/50%)<br>`S:050:75` (LED dimmer 050 at 75%) |
| Resource | `R:address:type` | Resource info (device discovery) | `R:023:Output`<br>`R:009:Servo`<br>`R:050:LedDimmer` |
| Event | `!:address:event` | Event notification | `!:022:0` (button 022 pressed)<br>`!:009:090:050` (servo 009 moved to 90°/50%)<br>`!:050:75` (LED dimmer changed to 75%) |
| Error | `E:error_message` | Error message | `E:DEVICE_NOT_FOUND:D:099:1` |

### Button Event Codes

| Code | Event | Description |
|------|-------|-------------|
| 0 | Pressed | Button pressed down |
| 1 | Released | Button released |
| 2 | Clicked | Single click detected |
| 3 | Double-clicked | Double click detected |
| 4 | Long Press | Button held down |
| 5 | Repeat Press | Repeated press while held |

## Usage Examples

### Serial Connection (9600 baud)

```bash
# Connect via serial terminal
screen /dev/ttyACM0 9600

# Discover all devices (resource list)
?:LIST
# Returns: R:022:Button, R:023:Output, etc.

# Query all device states
?:ALL

# Turn on output 023 (relay)
D:023:1

# Turn off output 023
D:023:0

# Query specific device state
?:023
```

### Ethernet Connection (Telnet)

```bash
# Connect via telnet (default port 23)
telnet 192.168.1.55

# Same commands as serial
?:ALL
D:023:1
```

## BeoLiving Intelligence Integration

The included Lua driver (`BeoLivingIntelligenceDriver/bliArduinioDriver.lua`) provides seamless integration with BeoLiving Intelligence.

### Installation

1. Copy `bliArduinioDriver.lua` to your BeoLiving Intelligence
2. Install the driver through the web interface
3. Configure the connection:
   - **RS232**: Direct serial connection at 9600 baud
   - **TCP**: Network connection to Arduino's IP address (default: 192.168.1.55:23)
4. Use "Load System" button to automatically discover all connected devices

### Resource Discovery

The driver supports automatic resource discovery:
- Click the "Load System" button in BeoLiving Intelligence interface
- Driver sends `?:LIST` command to Arduino
- All buttons, outputs, servos, and LED dimmers are automatically added to the system
- No manual configuration required!

### Resource Types

- **BUTTON**: Physical buttons with PRESS, HOLD, RELEASE events
- **Light** (DIMMER): Outputs mapped as dimmable lights
  - Level 0 = OFF (Arduino state "1")
  - Level 100 = ON (Arduino state "0")
  - **Note**: Inverted logic for historical reasons
- **LedDimmer** (DIMMER): PWM LED dimmers mapped as dimmable lights
  - Level 0-100% controlled directly (0 = off, 100 = full brightness)
  - Real-time brightness control with smooth dimming
  - Natural dimming behavior (no inverted logic)
- **shade** (SHADE): Servos mapped as motorized shades
  - Level 0-100% controlled via percentage protocol (P000-P100)
  - Arduino converts percentage to angle based on configured min/max range
  - State includes both angle and percentage for full visibility
  - Smooth position control with EEPROM memory

## State Persistence

Device states are automatically saved to EEPROM and restored on power-up:

- **Outputs** remember their last ON/OFF state through power cycles
- **Servos** remember their last angle position (stored as 2 bytes at EEPROM address 256 + pin)
- EEPROM writes are optimized (only writes when state changes)
- **Warning**: Frequent changes (e.g., rapid toggling or servo sweeping) may wear out EEPROM over time (typical lifespan: 100,000 write cycles)

## Architecture Overview

### Core Components

- **SystemHandler** (Singleton): Central coordinator managing all devices and streams
- **Device** (Abstract): Base class for all I/O devices
  - **Button**: Input device with event detection
  - **Output**: Digital output with state persistence
  - **ServoDevice**: Servo motor control with configurable angle range and state persistence
  - **LedDimmer**: PWM-based LED dimmer (0-100% brightness control)
- **StreamClientSession**: Protocol handler for any Stream (Serial, Ethernet)

### Design Patterns

- Singleton pattern for SystemHandler
- Polymorphism for extensible device types
- Circular buffer for efficient telegram parsing
- Event-driven architecture for real-time responsiveness

## Troubleshooting

### Arduino Not Responding

1. Check serial baud rate (9600)
2. Ensure `DEBUG` mode is disabled for production use (reduces noise)
3. Verify correct board selection (Mega 2560)

### Ethernet Connection Issues

1. Verify `ETHERNET_ENABLED` is defined
2. Check IP address configuration
3. Ensure ENC28J60 module is properly connected to SPI pins
4. Test with `ping` before attempting telnet connection

### Buttons Not Working

1. Check button is connected to correct pin (even numbers 22-52)
2. Verify pull-up/pull-down resistor configuration

### Servo Motor Issues

**Servo spins continuously instead of moving to angles:**

This is the most common issue with SG90 servos on ESP32. Causes:

1. **Power supply problem** (most common):
   - SG90 draws up to 500mA under load
   - ESP32 GPIO can only provide ~40mA
   - **Solution**: Use external 5V power supply
     ```
     External 5V PSU (+) -> Servo VCC (red wire)
     Common GND          -> Servo GND (brown wire) + ESP32 GND
     ESP32 GPIO10        -> Servo Signal (orange wire)
     ```

2. **Wrong servo type**:
   - You may have a **continuous rotation servo** (modified SG90)
   - These servos control speed/direction, not angle
   - **Solution**: Get a standard SG90 servo (not continuous rotation)

3. **PWM configuration** (fixed in v1.1):
   - ESP32 requires explicit pulse width configuration
   - Library now uses: 50Hz frequency, 500-2400µs pulse width
   - **Solution**: Update to latest library version

4. **Insufficient current**:
   - Servo jitters or resets ESP32
   - **Solution**: Add 100-470µF capacitor across servo power pins

**Testing servo:**
```bash
D:010:090  # Should move to 90° (center)
D:010:000  # Should move to 0° (minimum)
D:010:180  # Should move to 180° (maximum)
```
3. Test with `?:ALL` to see if button appears
4. Press button and watch for `!:address:event` messages

### Outputs Not Switching

1. Verify relay module has correct power supply
2. Check output pin (odd numbers 23-49)
3. Test with `D:address:1` and `D:address:0` commands
4. Query state with `?:address`

### Device Limit Reached

Error: `E:Refusing to add more devices`

- Maximum 42 devices supported (configurable via `MAX_NOF_DEVICES`)
- Reduce number of devices or increase limit in code

## Known Issues & Limitations

1. **EEPROM wear** with frequent output toggling - avoid rapid state changes
2. **Device limit**: Maximum 42 devices (configurable via `MAX_NOF_DEVICES` in ArduinIOConfig.h)
3. **Stream limit**: Maximum 2 simultaneous connections (configurable via `MAX_NOF_STREAMS`)

**Fixed in v1.0 library release:**
- Missing break statement in SystemHandler::processTelegram (was at line 288 in original)
- EEPROM.write replaced with EEPROM.update to reduce wear
- Improved memory management for Ethernet sessions

## Development

### Using the Library in Your Project

```cpp
#include <ArduinIO.h>

void setup() {
  Serial.begin(9600);

  SystemHandler* sh = SystemHandler::getInstance();

  // Add Serial communication
  StreamClientSession* scs = new StreamClientSession(&Serial);
  sh->addStream(scs);

  // Add devices with custom pin configuration

  // Button examples:
  sh->addDevice(new Button(getPaddedNumber(2), 2));                 // Default: active-low, internal pull-up
  sh->addDevice(new Button(getPaddedNumber(3), 3, true, false));    // Active-low, external pull-up
  sh->addDevice(new Button(getPaddedNumber(4), 4, false, true));    // Active-high, internal pull-down (ESP32)
  sh->addDevice(new Button(getPaddedNumber(5), 5, false, false));   // Active-high, external pull-down

  sh->addDevice(new Output(getPaddedNumber(6), 6));                 // Digital output (relay)
  sh->addDevice(new ServoDevice(getPaddedNumber(9), 9, 0, 180));    // Servo with 0-180° range
  sh->addDevice(new LedDimmer(getPaddedNumber(50), 3));             // LED dimmer on GPIO3
}

void loop() {
  SystemHandler::getInstance()->process();
}
```

### Adding New Device Types

1. Create new class inheriting from `Device` in your sketch or library
2. Implement required virtual methods:
   - `String getType()` - Return device type name
   - `String getState()` - Return current state
   - `void processTelegram(...)` - Handle commands
   - `void check()` - Optional polling method
3. Register device with `SystemHandler::getInstance()->addDevice()`

Example sensor device:
```cpp
#include <ArduinIO.h>

class Sensor: public Device {
  public:
    Sensor(String address, uint8_t pin) : Device(address) {
      this->pin = pin;
      pinMode(pin, INPUT);
    }

    String getType() override { return "Sensor"; }
    String getState() override { return String(analogRead(pin)); }
    void check() override { /* Poll sensor if needed */ }

  private:
    uint8_t pin;
};

void setup() {
  Serial.begin(9600);
  SystemHandler* sh = SystemHandler::getInstance();

  sh->addStream(new StreamClientSession(&Serial));
  sh->addDevice(new Sensor(getPaddedNumber(A0), A0));
}
```

### Library Architecture

The library is organized into modular components:

- **ArduinIO.h** - Main include file
- **ArduinIOConfig.h** - Configuration constants
- **Device.h/.cpp** - Abstract base class for devices
- **Button.h/.cpp** - Button device implementation
- **Output.h/.cpp** - Output device implementation
- **Servo.h/.cpp** - Servo device implementation
- **LedDimmer.h/.cpp** - LED dimmer implementation
- **SystemHandler.h/.cpp** - Central coordinator singleton
- **StreamClientSession.h/.cpp** - Protocol handler
- **Helpers.h/.cpp** - Utility functions

### Testing

Connect via serial terminal and test each component:

```bash
# Test all devices query
?:ALL

# Test each button by pressing and observing events
# Expected: !:022:0 (press), !:022:1 (release)

# Test each output
D:023:1    # Turn on
D:023:0    # Turn off
?:023      # Verify state

# Test LED dimmer
D:050:0    # Off (0% brightness)
D:050:25   # 25% brightness
D:050:50   # 50% brightness
D:050:100  # Full brightness (100%)
?:050      # Verify current brightness

# Test servo
D:009:000  # Move to 0°
D:009:090  # Move to 90°
D:009:P050 # Move to 50% of configured range
?:009      # Verify position

# Test persistence
D:025:1    # Turn on output 025
# Power cycle Arduino
?:025      # Should still be ON after reboot
```

## License

[Specify license here]

## Contributing

Contributions welcome! Please:

1. Review `CLAUDE.md` for codebase guidelines
2. Follow Arduino coding standards
3. Test on actual hardware before submitting
4. Address code review findings (see code review document)

## Support

For issues or questions:
- Check troubleshooting section
- Review protocol specification
- Examine debug output with `DEBUG` mode enabled
- Check CLAUDE.md for architecture details

## Version History

- **v1.0.0** (2025-10): Refactored into reusable Arduino library
  - Modular architecture with separate header/implementation files
  - Two example sketches: Arduino Mega 2560 and M5Stamp C3
  - Fixed missing break statement bug in SystemHandler
  - Improved EEPROM handling with update() instead of write()
  - Standard Arduino library structure with library.properties

- **v0.1** (2023-11): Initial monolithic implementation
  - Serial and Ethernet support
  - State persistence with EEPROM
  - BeoLiving Intelligence driver included
