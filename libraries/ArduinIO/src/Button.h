#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include <AceButton.h>
#include "Device.h"

using namespace ace_button;

class Button: public Device {
  public:
    Button(String address, uint8_t pin);
    ~Button();

    String getType() override;
    void check() override;

  private:
    static void handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState);

    uint8_t pin;
    AceButton aceButton;
    ButtonConfig* buttonConfig;
};

#endif // BUTTON_H
