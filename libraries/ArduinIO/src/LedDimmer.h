#ifndef LED_DIMMER_H
#define LED_DIMMER_H

#include <Arduino.h>
#include "Device.h"

// LedDimmer: Controls an analog dimmable light using PWM
// Uses Arduino's analogWrite() for PWM control on compatible pins
// Supports smooth fade transitions with configurable fade time
class LedDimmer: public Device {
  public:
    // Constructor: address, PWM pin number, fade time in milliseconds (default 200ms)
    LedDimmer(String address, uint8_t pin, uint16_t fadeTimeMs = 200);
    ~LedDimmer();

    String getType() override;
    String getState() override;
    void processTelegram(StreamClientSession *session, String tlg, String payload) override;
    void check() override;  // Called periodically to update fade transitions

  private:
    uint8_t pin;
    uint8_t currentBrightness;  // Current actual brightness 0-100
    uint8_t targetBrightness;   // Target brightness to fade to 0-100
    uint16_t fadeTimeMs;        // Fade transition time in milliseconds

    // Fade tracking
    unsigned long fadeStartTime;  // millis() when fade started
    uint8_t fadeStartBrightness;  // Brightness at fade start
    bool fading;                  // True if currently fading

    void updatePWM();  // Updates physical PWM output
    void startFade(uint8_t newTarget);  // Starts a new fade transition
};

#endif // LED_DIMMER_H
