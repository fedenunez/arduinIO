#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include <AceButton.h>
#include "Device.h"

using namespace ace_button;

class Button: public Device {
  public:
    // activeLow: true = button is normally HIGH, goes LOW when pressed (default)
    //            false = button is normally LOW, goes HIGH when pressed
    // useInternalPull: true = use internal pull-up/pull-down resistor (default)
    //                  false = use external pull resistor (pinMode = INPUT)
    Button(String address, uint8_t pin, bool activeLow = true, bool useInternalPull = true);
    ~Button();

    String getType() override;
    void check() override;

  private:
    static void handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState);

    uint8_t pin;
    bool activeLow;
    bool useInternalPull;
    AceButton aceButton;
    ButtonConfig* buttonConfig;
};

#endif // BUTTON_H
