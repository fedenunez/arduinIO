/*
  ArduinIO - Arduino Intelligent I/O Library

  A library for creating remote-controlled I/O systems with buttons and outputs
  over Serial or Ethernet using a text-based telegram protocol.

  Main components:
  - Device: Abstract base class for all I/O devices
  - Button: Input device with event detection (click, double-click, long press, repeat)
  - Output: Digital output (relay) with EEPROM state persistence
  - SystemHandler: Singleton coordinator managing devices and streams
  - StreamClientSession: Protocol handler for any Arduino Stream

  Protocol:
  Commands to Arduino:
    D:address:value - Send command to device (e.g., D:023:1)
    ?:ALL - Query all device states
    ?:LIST - Query all device resources (for discovery)
    ?:address - Query specific device state

  Responses from Arduino:
    S:address:state - State response (e.g., S:023:1)
    R:address:type - Resource info (e.g., R:023:Output)
    !:address:event - Event notification (e.g., !:022:0)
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
#include "SystemHandler.h"

#endif // ARDUINIO_H
