#include "Servo.h"
#include "SystemHandler.h"

// Static member initialization
bool ServoDevice::eepromInitialized = false;

void ServoDevice::ensureEEPROMInitialized() {
#if defined(ESP32) || defined(ESP8266)
  if (!eepromInitialized) {
    EEPROM.begin(512);  // Initialize EEPROM with 512 bytes for ESP platforms
    eepromInitialized = true;
  }
#endif
}

// Get EEPROM address for this servo (offset by 256 to avoid conflict with Output devices)
uint16_t ServoDevice::getEEPROMAddress() {
  return 256 + pin;
}

// Convert angle to percentage based on min/max range
uint8_t ServoDevice::angleToPercentage(uint16_t angle) {
  if (angle <= minAngle) return 0;
  if (angle >= maxAngle) return 100;
  return ((angle - minAngle) * 100) / (maxAngle - minAngle);
}

// Convert percentage to angle based on min/max range
uint16_t ServoDevice::percentageToAngle(uint8_t percentage) {
  if (percentage <= 0) return minAngle;
  if (percentage >= 100) return maxAngle;
  return minAngle + ((percentage * (maxAngle - minAngle)) / 100);
}

ServoDevice::ServoDevice(String address, uint8_t pin, uint16_t minAngle, uint16_t maxAngle) : Device(address) {
  this->pin = pin;
  this->minAngle = minAngle;
  this->maxAngle = maxAngle;
  this->currentAngle = minAngle + (maxAngle - minAngle) / 2;  // Default to center position

  // Ensure EEPROM is initialized (ESP platforms only)
  ensureEEPROMInitialized();

  // Attach servo to pin with proper PWM configuration
  // For SG90 and most standard servos:
  // - PWM frequency: 50Hz (standard for servos)
  // - Pulse width range: 500-2400 microseconds (for 0-180° range)
#if defined(ESP32)
  // ESP32Servo library requires explicit pulse width range
  servo.setPeriodHertz(50);    // Standard 50Hz for servo
  servo.attach(pin, 500, 2400); // Pulse width in microseconds (min, max)
#else
  // Standard Arduino Servo library uses default values
  servo.attach(pin);
#endif

  // Restore angle from EEPROM
  // We store angle as 2 bytes: high byte at addr, low byte at addr+1
  uint16_t eepromAddr = getEEPROMAddress();
  uint16_t savedAngle = (EEPROM.read(eepromAddr) << 8) | EEPROM.read(eepromAddr + 1);

  // Validate saved angle (must be within configured min/max)
  if (savedAngle >= minAngle && savedAngle <= maxAngle) {
    currentAngle = savedAngle;
  }

  // Set servo to saved/default position
  servo.write(currentAngle);
}

ServoDevice::~ServoDevice() {
  servo.detach();
}

void ServoDevice::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() >= 3) {
    bool isPercentage = (payload.charAt(0) == 'P' || payload.charAt(0) == 'p');
    int value = 0;
    bool validValue = true;

    // Parse the value (skip 'P' if percentage format)
    int startIdx = isPercentage ? 1 : 0;
    int numDigits = isPercentage ? 3 : 3;  // P050 or 090

    for (int i = startIdx; i < startIdx + numDigits && i < payload.length(); i++) {
      char c = payload.charAt(i);
      if (c >= '0' && c <= '9') {
        value = value * 10 + (c - '0');
      } else {
        validValue = false;
        break;
      }
    }

    // Convert percentage to angle if needed
    uint16_t targetAngle;
    if (isPercentage) {
      if (validValue && value >= 0 && value <= 100) {
        targetAngle = percentageToAngle(value);
      } else {
        session->writeTelegram(String("E:INVALID_PERCENTAGE_FOR_SERVO:") + tlg + " (valid range: P000-P100)");
        return;
      }
    } else {
      if (validValue && value >= minAngle && value <= maxAngle) {
        targetAngle = value;
      } else {
        session->writeTelegram(String("E:INVALID_ANGLE_FOR_SERVO:") + tlg + " (valid range: " + String(minAngle) + "-" + String(maxAngle) + ")");
        return;
      }
    }

    // Update current angle
    currentAngle = targetAngle;
    uint16_t eepromAddr = getEEPROMAddress();

    // Save angle to EEPROM (2 bytes: high, low)
#if defined(ESP32) || defined(ESP8266)
    EEPROM.write(eepromAddr, currentAngle >> 8);      // High byte
    EEPROM.write(eepromAddr + 1, currentAngle & 0xFF); // Low byte
    EEPROM.commit();  // ESP platforms need commit
#else
    // Check if value changed before writing
    uint8_t highByte = currentAngle >> 8;
    uint8_t lowByte = currentAngle & 0xFF;
    if (EEPROM.read(eepromAddr) != highByte) {
      EEPROM.write(eepromAddr, highByte);
    }
    if (EEPROM.read(eepromAddr + 1) != lowByte) {
      EEPROM.write(eepromAddr + 1, lowByte);
    }
#endif

    // Set servo to new angle
    servo.write(currentAngle);

    // Report new state to all clients (angle:percentage format)
    SystemHandler::getInstance()->reportEvent(this, getState());
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_SERVO:") + tlg + " (expected angle or Ppercentage)");
  }
}

String ServoDevice::getState() {
  // Return state in format "angle:percentage" (e.g., "090:050")
  String state;

  // Format angle as 3-digit zero-padded
  if (currentAngle < 100) {
    state = "0";
  }
  if (currentAngle < 10) {
    state += "0";
  }
  state += String(currentAngle);

  state += ":";

  // Format percentage as 3-digit zero-padded
  uint8_t percentage = angleToPercentage(currentAngle);
  if (percentage < 100) {
    state += "0";
  }
  if (percentage < 10) {
    state += "0";
  }
  state += String(percentage);

  return state;
}

String ServoDevice::getType() {
  return String("Servo");
}
