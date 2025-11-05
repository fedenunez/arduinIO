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
    String getState() override;
    void check() override;

  private:
    static void handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState);
    static Button* getButtonByPin(uint8_t pin);
    static void registerButton(uint8_t pin, Button* button);
    static void unregisterButton(uint8_t pin);

    uint8_t pin;
    bool activeLow;
    bool useInternalPull;
    AceButton aceButton;
    ButtonConfig* buttonConfig;

    // Static registry to map pin numbers to Button instances
    static const uint8_t MAX_BUTTONS = 64;
    static Button* buttonRegistry[MAX_BUTTONS];
    static uint8_t registeredPins[MAX_BUTTONS];
    static uint8_t registrySize;
};

#endif // BUTTON_H
