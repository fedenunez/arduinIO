#include "LedDimmer.h"
#include "SystemHandler.h"

LedDimmer::LedDimmer(String address, uint8_t pin) : Device(address) {
  this->pin = pin;
  this->brightness = 0;  // Start with LED off

  // Configure pin as output for PWM
  pinMode(pin, OUTPUT);
  analogWrite(pin, 0);  // Start at 0
}

LedDimmer::~LedDimmer() {
  // Turn off LED
  analogWrite(pin, 0);
}

void LedDimmer::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() > 0) {
    // Parse brightness value (0-100)
    int value = payload.toInt();

    if (value >= 0 && value <= 100) {
      brightness = (uint8_t)value;

      // Convert percentage (0-100) to PWM value (0-255)
      uint8_t pwmValue = map(brightness, 0, 100, 0, 255);
      analogWrite(pin, pwmValue);

      // Report new state
      SystemHandler::getInstance()->reportEvent(this, String(brightness));
    } else {
      session->writeTelegram(String("E:INVALID_BRIGHTNESS_FOR_LEDDIMMER:") + tlg + " (valid range: 0-100)");
    }
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_LEDDIMMER:") + tlg);
  }
}

String LedDimmer::getState() {
  return String(brightness);
}

String LedDimmer::getType() {
  return String("LedDimmer");
}

