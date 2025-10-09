#ifndef OUTPUT_H
#define OUTPUT_H

#include <Arduino.h>
#include <EEPROM.h>
#include "Device.h"
#include "ArduinIOConfig.h"

class Output: public Device {
  public:
    Output(String address, uint8_t pin);

    void processTelegram(StreamClientSession *session, String tlg, String payload) override;
    String getType() override;
    String getState() override;

  private:
    uint8_t pin;
    static bool eepromInitialized;
    static void ensureEEPROMInitialized();
};

#endif // OUTPUT_H
