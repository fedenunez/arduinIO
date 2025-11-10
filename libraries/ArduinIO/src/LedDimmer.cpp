#include "LedDimmer.h"
#include "SystemHandler.h"

LedDimmer::LedDimmer(String address, uint8_t pin, uint16_t fadeTimeMs) : Device(address) {
  this->pin = pin;
  this->fadeTimeMs = fadeTimeMs;
  this->currentBrightness = 0;  // Start with LED off
  this->targetBrightness = 0;
  this->fading = false;
  this->fadeStartTime = 0;
  this->fadeStartBrightness = 0;

  // Configure pin as output for PWM
  pinMode(pin, OUTPUT);
  analogWrite(pin, 0);  // Start at 0
}

LedDimmer::~LedDimmer() {
  // Turn off LED
  analogWrite(pin, 0);
}

void LedDimmer::updatePWM() {
  // Convert percentage (0-100) to PWM value (0-255)
  uint8_t pwmValue = map(currentBrightness, 0, 100, 0, 255);
  analogWrite(pin, pwmValue);
}

void LedDimmer::startFade(uint8_t newTarget) {
  fadeStartBrightness = currentBrightness;
  targetBrightness = newTarget;
  fadeStartTime = millis();
  fading = true;
}

void LedDimmer::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() > 0) {
    // Parse brightness value (0-100)
    int value = payload.toInt();

    if (value >= 0 && value <= 100) {
      // Start fade to new target (interrupts any ongoing fade)
      startFade((uint8_t)value);

      // Report target state immediately (actual brightness will fade to this value)
      SystemHandler::getInstance()->reportEvent(this, String(targetBrightness));
    } else {
      session->writeTelegram(String("E:INVALID_BRIGHTNESS_FOR_LEDDIMMER:") + tlg + " (valid range: 0-100)");
    }
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_LEDDIMMER:") + tlg);
  }
}

void LedDimmer::check() {
  if (!fading) {
    return;  // Nothing to do
  }

  unsigned long elapsed = millis() - fadeStartTime;

  if (elapsed >= fadeTimeMs) {
    // Fade complete - snap to target
    currentBrightness = targetBrightness;
    fading = false;
    updatePWM();
  } else {
    // Calculate interpolated brightness using linear interpolation
    // brightness = start + (target - start) * (elapsed / fadeTime)
    long brightnessRange = (long)targetBrightness - (long)fadeStartBrightness;
    long interpolatedBrightness = (long)fadeStartBrightness + (brightnessRange * (long)elapsed) / (long)fadeTimeMs;

    currentBrightness = (uint8_t)constrain(interpolatedBrightness, 0, 100);
    updatePWM();
  }
}

String LedDimmer::getState() {
  return String(targetBrightness);
}

String LedDimmer::getType() {
  return String("LedDimmer");
}

