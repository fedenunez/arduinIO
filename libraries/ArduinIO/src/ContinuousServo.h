#ifndef CONTINUOUS_SERVO_H
#define CONTINUOUS_SERVO_H

#include <Arduino.h>

// Platform-specific Servo library includes
#if defined(ESP32)
  #include <ESP32Servo.h>
#elif defined(ESP8266)
  #include <Servo.h>
#else
  #include <Servo.h>
#endif

#include "Device.h"

// ContinuousServo: Controls a continuous rotation servo motor
// Unlike positional servos, these control speed and direction:
// - Value 0: Full speed reverse (counter-clockwise)
// - Value 90: Stop
// - Value 180: Full speed forward (clockwise)
class ContinuousServo: public Device {
  public:
    ContinuousServo(String address, uint8_t pin, uint8_t stopValue = 90);
    ~ContinuousServo();

    void processTelegram(StreamClientSession *session, String tlg, String payload) override;
    String getType() override;
    String getState() override;

  private:
    uint8_t pin;
    Servo servo;
    uint8_t currentSpeed;  // 0-180: 0=full reverse, 90=stop, 180=full forward
    uint8_t stopValue;     // Calibrated stop value (usually 90, but can vary by servo)
};

#endif // CONTINUOUS_SERVO_H
