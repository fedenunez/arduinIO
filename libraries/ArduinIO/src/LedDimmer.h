#ifndef LED_DIMMER_H
#define LED_DIMMER_H

#include <Arduino.h>
#include "Device.h"

// LedDimmer: Controls an analog dimmable light using PWM
// Uses Arduino's analogWrite() for PWM control on compatible pins
class LedDimmer: public Device {
  public:
    // Constructor: address, PWM pin number
    LedDimmer(String address, uint8_t pin);
    ~LedDimmer();

    String getType() override;
    String getState() override;
    void processTelegram(StreamClientSession *session, String tlg, String payload) override;

  private:
    uint8_t pin;
    uint8_t brightness;  // 0-100 percentage
};

#endif // LED_DIMMER_H
