#ifndef SERVO_H
#define SERVO_H

#include <Arduino.h>

// Platform-specific Servo library includes
#if defined(ESP32)
  #include <ESP32Servo.h>
#elif defined(ESP8266)
  #include <Servo.h>
#else
  #include <Servo.h>
#endif

#include <EEPROM.h>
#include "Device.h"
#include "ArduinIOConfig.h"

class ServoDevice: public Device {
  public:
    ServoDevice(String address, uint8_t pin, uint16_t minAngle = 0, uint16_t maxAngle = 180);
    ~ServoDevice();

    void processTelegram(StreamClientSession *session, String tlg, String payload) override;
    String getType() override;
    String getState() override;

  private:
    uint8_t pin;
    Servo servo;
    uint16_t currentAngle;
    uint16_t minAngle;  // Minimum angle for this servo (e.g., 0, 45)
    uint16_t maxAngle;  // Maximum angle for this servo (e.g., 180, 270)

    static bool eepromInitialized;
    static void ensureEEPROMInitialized();
    uint16_t getEEPROMAddress();

    // Helper functions for percentage/angle conversion
    uint8_t angleToPercentage(uint16_t angle);
    uint16_t percentageToAngle(uint8_t percentage);
};

#endif // SERVO_H
