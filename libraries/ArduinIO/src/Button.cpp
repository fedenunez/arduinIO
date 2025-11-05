#include "Button.h"
#include "SystemHandler.h"
#include "Helpers.h"

Button::Button(String address, uint8_t pin, bool activeLow, bool useInternalPull) : Device(address) {
  this->pin = pin;
  this->activeLow = activeLow;
  this->useInternalPull = useInternalPull;

  // Configure pin mode based on activeLow and useInternalPull settings
  if (activeLow) {
    // Button is normally HIGH, goes LOW when pressed
    if (useInternalPull) {
      // Use internal pull-up resistor
      pinMode(pin, INPUT_PULLUP);
    } else {
      // Use external pull-up resistor
      pinMode(pin, INPUT);
    }
  } else {
    // Button is normally LOW, goes HIGH when pressed
    if (useInternalPull) {
      // Use internal pull-down resistor (ESP32 only)
      #if defined(ESP32)
        pinMode(pin, INPUT_PULLDOWN);
      #else
        pinMode(pin, INPUT);  // Fallback to INPUT if PULLDOWN not available
      #endif
    } else {
      // Use external pull-down resistor
      pinMode(pin, INPUT);
    }
  }

  // Initialize AceButton with correct default state
  // Second parameter is the default (unpressed) state
  uint8_t defaultState = activeLow ? HIGH : LOW;
  aceButton.init(pin, defaultState, pin);

  // Get system button config and set event handler
  buttonConfig = ButtonConfig::getSystemButtonConfig();
  buttonConfig->setEventHandler(this->handleEvent);

  // Configure button features
  buttonConfig->setFeature(ButtonConfig::kFeatureClick);
  buttonConfig->setFeature(ButtonConfig::kFeatureDoubleClick);
  buttonConfig->setFeature(ButtonConfig::kFeatureLongPress);
  buttonConfig->setFeature(ButtonConfig::kFeatureRepeatPress);
  aceButton.setButtonConfig(buttonConfig);
}

Button::~Button() {
  // Don't free buttonConfig - it's a static system singleton from getSystemButtonConfig()
}

void Button::check() {
  aceButton.check();
}

void Button::handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState) {
  char state[10];
  SystemHandler* sh = SystemHandler::getInstance();
  itoa(eventType, state, 10);
  Device *d = sh->getDeviceByAddress(getPaddedPin(b->getId()));
  if (d) {
    sh->reportEvent(d, (char*)state);
  }
}

String Button::getType() {
  return String("Button");
}
