#include "Button.h"
#include "SystemHandler.h"
#include "Helpers.h"

// Initialize static members
Button* Button::buttonRegistry[MAX_BUTTONS] = {nullptr};
uint8_t Button::registeredPins[MAX_BUTTONS] = {0};
uint8_t Button::registrySize = 0;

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

  // Register this button instance for the static event handler
  registerButton(pin, this);
}

Button::~Button() {
  // Unregister this button instance
  unregisterButton(pin);
  // Don't free buttonConfig - it's a static system singleton from getSystemButtonConfig()
}

void Button::check() {
  aceButton.check();
}

void Button::handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState) {
  SystemHandler* sh = SystemHandler::getInstance();

  // Get the Button instance from the registry using the pin number
  Button* button = getButtonByPin(b->getId());
  if (!button) {
    return;
  }

  // Map AceButton event types to event codes
  // AceButton constants: kEventPressed=0, kEventReleased=1, kEventClicked=2,
  //                      kEventDoubleClicked=3, kEventLongPressed=4, kEventRepeatPressed=5,
  //                      kEventLongReleased=6, kEventHeartBeat=7
  // We use a static buffer for the default case to ensure the pointer remains valid
  static char eventCodeBuffer[10];
  const char* eventCode;

  switch (eventType) {
    case AceButton::kEventPressed:
      eventCode = "0";
      break;
    case AceButton::kEventReleased:
      eventCode = "1";
      break;
    case AceButton::kEventLongPressed:  // HOLD
      eventCode = "4";
      break;
    default:
      // Convert other event types to string (click, double-click, repeat, etc.)
      itoa(eventType, eventCodeBuffer, 10);
      eventCode = eventCodeBuffer;
      break;
  }

  sh->reportEvent(button, (char*)eventCode);
}

String Button::getType() {
  return String("Button");
}

String Button::getState() {
  // Return "1" if pressed, "0" if released
  return String(aceButton.isPressedRaw() ? 1 : 0);
}

void Button::registerButton(uint8_t pin, Button* button) {
  // Check if already registered
  for (uint8_t i = 0; i < registrySize; i++) {
    if (registeredPins[i] == pin) {
      buttonRegistry[i] = button;
      return;
    }
  }

  // Add new entry if space available
  if (registrySize < MAX_BUTTONS) {
    registeredPins[registrySize] = pin;
    buttonRegistry[registrySize] = button;
    registrySize++;
  }
}

void Button::unregisterButton(uint8_t pin) {
  for (uint8_t i = 0; i < registrySize; i++) {
    if (registeredPins[i] == pin) {
      // Shift remaining entries down
      for (uint8_t j = i; j < registrySize - 1; j++) {
        registeredPins[j] = registeredPins[j + 1];
        buttonRegistry[j] = buttonRegistry[j + 1];
      }
      registrySize--;
      return;
    }
  }
}

Button* Button::getButtonByPin(uint8_t pin) {
  for (uint8_t i = 0; i < registrySize; i++) {
    if (registeredPins[i] == pin) {
      return buttonRegistry[i];
    }
  }
  return nullptr;
}
