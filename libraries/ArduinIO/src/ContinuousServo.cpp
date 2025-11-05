#include "ContinuousServo.h"
#include "SystemHandler.h"

ContinuousServo::ContinuousServo(String address, uint8_t pin, uint8_t stopValue) : Device(address) {
  this->pin = pin;
  this->stopValue = stopValue;
  this->currentSpeed = stopValue;  // Start stopped

  // Attach servo to pin with proper PWM configuration
#if defined(ESP32)
  // ESP32Servo library requires explicit pulse width range
  servo.setPeriodHertz(50);    // Standard 50Hz for servo
  servo.attach(pin, 500, 2400); // Pulse width in microseconds (min, max)
#else
  // Standard Arduino Servo library uses default values
  servo.attach(pin);
#endif

  // Set servo to stop position
  servo.write(stopValue);
}

ContinuousServo::~ContinuousServo() {
  // Stop servo before detaching
  servo.write(stopValue);
  delay(100);
  servo.detach();
}

void ContinuousServo::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() >= 3) {
    int value = 0;
    bool validValue = true;

    // Parse 3-digit value (000-180)
    for (int i = 0; i < 3 && i < payload.length(); i++) {
      char c = payload.charAt(i);
      if (c >= '0' && c <= '9') {
        value = value * 10 + (c - '0');
      } else {
        validValue = false;
        break;
      }
    }

    if (validValue && value >= 0 && value <= 180) {
      currentSpeed = (uint8_t)value;
      servo.write(currentSpeed);

      // Report new state
      SystemHandler::getInstance()->reportEvent(this, getState());
    } else {
      session->writeTelegram(String("E:INVALID_SPEED_FOR_CONTINUOUS_SERVO:") + tlg + " (valid range: 000-180)");
    }
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_CONTINUOUS_SERVO:") + tlg);
  }
}

String ContinuousServo::getState() {
  // Return state in 3-digit zero-padded format
  String state;
  if (currentSpeed < 100) {
    state = "0";
  }
  if (currentSpeed < 10) {
    state += "0";
  }
  state += String(currentSpeed);
  return state;
}

String ContinuousServo::getType() {
  return String("ContinuousServo");
}
