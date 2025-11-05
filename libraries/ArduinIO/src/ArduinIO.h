/*
  ArduinIO - Arduino Intelligent I/O Library

  A library for creating remote-controlled I/O systems with buttons and outputs
  over Serial or Ethernet using a text-based telegram protocol.

  Main components:
  - Device: Abstract base class for all I/O devices
  - Button: Input device with event detection (click, double-click, long press, repeat)
  - Output: Digital output (relay) with EEPROM state persistence
  - ServoDevice: Servo motor control with configurable angle range (0-180/270/etc)
  - ContinuousServo: Continuous rotation servo control (speed and direction)
  - LedDimmer: PWM-based LED dimmer control (0-100%)
  - SystemHandler: Singleton coordinator managing devices and streams
  - StreamClientSession: Protocol handler for any Arduino Stream

  Protocol:
  Commands to Arduino:
    D:address:value - Send command to device
      Output: D:023:1 (turn on output 023)
      Servo: D:009:090 (set servo 009 to 90°) or D:009:P050 (set to 50%)
      ContinuousServo: D:010:090 (stop), D:010:000 (full reverse), D:010:180 (full forward)
      LedDimmer: D:050:75 (set LED dimmer 050 to 75% brightness)
    ?:ALL - Query all device states
    ?:LIST - Query all device resources (for discovery)
    ?:address - Query specific device state

  Responses from Arduino:
    S:address:state - State response
      Output: S:023:1 (output 023 is ON)
      Servo: S:009:090:050 (servo 009 at 90° = 50% of its range)
      LedDimmer: S:050:75 (LED dimmer 050 at 75% brightness)
    R:address:type - Resource info (e.g., R:023:Output, R:009:Servo, R:050:LedDimmer)
    !:address:event - Event notification
      Button: !:022:0 (button 022 pressed)
      Servo: !:009:090:050 (servo 009 moved to 90°/50%)
      LedDimmer: !:050:75 (LED dimmer 050 changed to 75%)
    E:error_message - Error message
*/

#ifndef ARDUINIO_H
#define ARDUINIO_H

#include <Arduino.h>
#include <AceButton.h>
#include <EEPROM.h>

// Library components
#include "ArduinIOConfig.h"
#include "Helpers.h"
#include "StreamClientSession.h"
#include "Device.h"
#include "Button.h"
#include "Output.h"
#include "Servo.h"
#include "ContinuousServo.h"
#include "LedDimmer.h"
#include "SystemHandler.h"

#endif // ARDUINIO_H
