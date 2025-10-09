#include "Output.h"
#include "SystemHandler.h"

// Static member initialization
bool Output::eepromInitialized = false;

void Output::ensureEEPROMInitialized() {
#if defined(ESP32) || defined(ESP8266)
  if (!eepromInitialized) {
    EEPROM.begin(512);  // Initialize EEPROM with 512 bytes for ESP platforms
    eepromInitialized = true;
  }
#endif
}

Output::Output(String address, uint8_t pin) : Device(address) {
  pinMode(pin, OUTPUT);
  this->pin = pin;

  // Ensure EEPROM is initialized (ESP platforms only)
  ensureEEPROMInitialized();

  // Restore state from EEPROM
  if (EEPROM.read((int)pin) == EEPROM_STATE_ON) {
    digitalWrite(pin, 1);
  } else {
    digitalWrite(pin, 0);
  }
}

void Output::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() > 0) {
    // Direct conversion without atoi to avoid buffer overflow
    uint8_t cmd = payload.charAt(0) - '0';
    if (cmd <= 1) {  // Validate input is 0 or 1
      uint8_t newValue = (cmd ? EEPROM_STATE_ON : 0);

      // save state - use update if available, otherwise write
      // update() only writes if value changed, reducing EEPROM wear
#if defined(ESP32) || defined(ESP8266)
      EEPROM.write(pin, newValue);
      EEPROM.commit();  // ESP platforms need commit
#else
      // Check if value changed before writing (manual update for platforms without it)
      if (EEPROM.read(pin) != newValue) {
        EEPROM.write(pin, newValue);
      }
#endif

      // set the state
      digitalWrite(pin, cmd);
      // tell the handler that we changed to the new state
      SystemHandler::getInstance()->reportEvent(this, String(cmd));
    } else {
      session->writeTelegram(String("E:INVALID_CMD_FOR_OUTPUT:") + tlg);
    }
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_OUTPUT:") + tlg);
  }
}

String Output::getState() {
  String status = String(digitalRead(pin));
  return status;
}

String Output::getType() {
  return String("Output");
}
