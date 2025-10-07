# ArduinIO - Intelligent I/O Controller

An Arduino Mega-based intelligent I/O controller that provides remote control of buttons and outputs (relays) through a text-based protocol over Serial or Ethernet. Designed to integrate with BeoLiving Intelligence as a custom hardware driver.

## Features

- **Multi-device Support**: Control up to 42 devices (buttons and outputs)
- **Multiple Communication Channels**: Serial (RS232) and Ethernet (TCP/IP)
- **Event-driven Button Handling**: Click, double-click, long press, and repeat press detection
- **State Persistence**: Outputs remember their last state through power cycles (EEPROM)
- **Text-based Protocol**: Human-readable commands for easy debugging and integration
- **BeoLiving Intelligence Integration**: Lua driver included for seamless integration

## Hardware Requirements

- **Arduino Mega 2560** (required for sufficient I/O pins)
- **ENC28J60 Ethernet Module** (optional, for network connectivity)
- **Buttons**: Connected to pins 18-21, 22-52 (even pins only)
- **Relays/Outputs**: Connected to pins 23-49 (odd pins only)

### Pin Assignment

The controller uses a specific pin numbering scheme:

- **Buttons**: Pins 18, 19, 20, 21, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52
- **Outputs**: Pins 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49

Each device is identified by its 3-digit zero-padded pin number (e.g., pin 23 = address "023").

## Software Dependencies

Install via Arduino Library Manager:

- **AceButton** - Advanced button event handling library
- **UIPEthernet** - Ethernet support for ENC28J60 modules (if Ethernet enabled)

## Installation & Setup

### 1. Configure Build Options

Edit `ArduinoIntelligentIO/ArduinoIntelligentIO.ino` and uncomment/configure as needed:

```cpp
#define DEBUG true              // Enable serial debugging output
#define ETHERNET_ENABLED        // Enable Ethernet support
#define USE_DHCP                // Use DHCP (otherwise static IP 192.168.1.55)
```

### 2. Upload to Arduino

1. Open `ArduinoIntelligentIO/ArduinoIntelligentIO.ino` in Arduino IDE
2. Select **Tools > Board > Arduino Mega 2560**
3. Select the correct serial port
4. Click **Upload**

### 3. Connect Hardware

- Connect buttons with pull-down resistors to the button pins (or use internal pull-ups)
- Connect relay modules to output pins
- (Optional) Connect ENC28J60 Ethernet module to SPI pins

## Protocol Specification

The controller uses a text-based protocol with `\r\n` line terminators.

### Commands (to Arduino)

| Command | Format | Description | Example |
|---------|--------|-------------|---------|
| Device Command | `D:address:value` | Send command to device | `D:023:1` (turn on output 023) |
| Query All | `?:ALL` | Request state of all devices | `?:ALL` |
| Query Device | `?:address` | Request state of specific device | `?:023` |

### Responses (from Arduino)

| Response | Format | Description | Example |
|----------|--------|-------------|---------|
| State | `S:address:state` | Device state response | `S:023:1` (output 023 is ON) |
| Event | `!:address:event` | Event notification | `!:022:0` (button 022 pressed) |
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

# Query all devices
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
   - **TCP**: Network connection to Arduino's IP address

### Resource Types

- **BUTTON**: Physical buttons with PRESS, HOLD, RELEASE events
- **Light** (DIMMER): Outputs mapped as dimmable lights
  - Level 0 = OFF (Arduino state "1")
  - Level 100 = ON (Arduino state "0")

**Note**: The driver uses inverted logic for historical reasons.

## State Persistence

Output states are automatically saved to EEPROM and restored on power-up:

- Outputs remember their last state through power cycles
- EEPROM writes are optimized (only writes when state changes)
- **Warning**: Frequent toggling (e.g., rapid blinking) may wear out EEPROM over time (typical lifespan: 100,000 write cycles)

## Architecture Overview

### Core Components

- **SystemHandler** (Singleton): Central coordinator managing all devices and streams
- **Device** (Abstract): Base class for all I/O devices
  - **Button**: Input device with event detection
  - **Output**: Digital output with state persistence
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

See `CODE_REVIEW.md` for comprehensive code analysis. Critical issues include:

1. **Missing break statement** in switch case (line 288) - causes fall-through behavior
2. **Memory leak** with Ethernet client sessions (line 611)
3. **Buffer overflow risks** in device/stream limit checks
4. **EEPROM wear** with frequent output toggling

**Recommendation**: Review and apply fixes from code review before production deployment.

## Development

### Building from Source

```bash
# Clone repository
git clone <repository-url>
cd arduinIO

# Open in Arduino IDE
arduino ArduinoIntelligentIO/ArduinoIntelligentIO.ino

# Configure, compile, and upload
```

### Adding New Device Types

1. Create new class inheriting from `Device`
2. Implement required virtual methods:
   - `String getType()` - Return device type name
   - `String getState()` - Return current state
   - `void processTelegram(...)` - Handle commands
   - `void check()` - Optional polling method
3. Register device in `setup()` function

Example:
```cpp
class Sensor: public Device {
  public:
    Sensor(String address, uint8_t pin);
    String getType() { return "Sensor"; }
    String getState() { return String(analogRead(pin)); }
    void check() { /* Poll sensor if needed */ }
  private:
    uint8_t pin;
};
```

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

- **v1.0** (2023-11): Initial working implementation with Serial and Ethernet support
- State persistence with EEPROM
- BeoLiving Intelligence driver included
