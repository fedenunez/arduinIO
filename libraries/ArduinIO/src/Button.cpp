#include "Button.h"
#include "SystemHandler.h"
#include "Helpers.h"

Button::Button(String address, uint8_t pin) : Device(address) {
  this->pin = pin;

  // Button uses the built-in pull up register.
  pinMode(pin, INPUT_PULLUP);

  // initialize the corresponding AceButton
  aceButton.init(pin, HIGH, pin);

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
