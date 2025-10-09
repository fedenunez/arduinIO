#include "SystemHandler.h"
#include "Helpers.h"

SystemHandler* SystemHandler::instance = 0;

SystemHandler* SystemHandler::getInstance() {
  if (instance == 0) {
    instance = new SystemHandler();
  }
  return instance;
}

void SystemHandler::addDevice(Device* d) {
  if (nof_devices >= MAX_NOF_DEVICES) {
    writeOnAllSessions("E:Refusing to add more devices, maximum number of devices reached! Increase MAX_NOF_DEVICES!");
  } else {
    LOG("Adding device at idx: " + String(nof_devices) + " address: " + d->getAddress() + " type:" + d->getType());
    devicesList[nof_devices++] = d;
  }
}

void SystemHandler::removeDevice(Device *d) {
  bool elementFound = false;
  for (int i = 0; i < nof_devices; i++) {
    Device* currentDevice = devicesList[i];
    if (currentDevice == d) {
      elementFound = true;
    }
    if (elementFound) {
      // If the elementWasFound, we should shift all the list,
      // moving the following element on top of the current until we reach the end
      if (i + 1 < nof_devices) {
        devicesList[i] = devicesList[i+1];
      }
    }
  }
  if (elementFound) {
    // if it was found, it was removed and now we have one less element:
    nof_devices -= 1;
  }
}

void SystemHandler::addStream(StreamClientSession *s) {
  if (nof_streams >= MAX_NOF_STREAMS) {
    writeOnAllSessions("E:Refusing to add more streams, maximum reached! Increase MAX_NOF_STREAMS!");
  } else {
    streamsList[nof_streams++] = s;
  }
}

void SystemHandler::removeStream(StreamClientSession *s) {
  bool elementFound = false;
  for (int i = 0; i < nof_streams; i++) {
    StreamClientSession* currentStream = streamsList[i];
    if (currentStream == s) {
      elementFound = true;
    }
    if (elementFound) {
      // If the elementWasFound, we should shift all the list,
      // moving the following element on top of the current until we reach the end
      if (i + 1 < nof_streams) {
        streamsList[i] = streamsList[i+1];
      }
    }
  }
  if (elementFound) {
    // if it was found, it was removed and now we have one less element:
    nof_streams -= 1;
  }
}

void SystemHandler::writeOnAllSessions(String telegram) {
  for (int i = 0; i < nof_streams; i++) {
    StreamClientSession* currentStream = streamsList[i];
    currentStream->writeTelegram(telegram);
  }
}

void SystemHandler::reportEvent(Device * d, String eventPayload) {
  writeOnAllSessions(String("!:") + d->getAddress() + ":" + eventPayload);
}

void SystemHandler::process() {
  // read all the streams
  for (int i = 0; i < nof_streams; i++) {
    StreamClientSession* currentStream = streamsList[i];
    String tlg = currentStream->readTelegram();
    if (tlg.length() > 0) {
      Serial.println("L:R");
      processTelegram(currentStream, tlg);
    }
  }

  // check all devices
  for (int i = 0; i < nof_devices; i++) {
    Device* currentDevice = devicesList[i];
    currentDevice->check();
  }
}

Device* SystemHandler::getDeviceByAddress(String address) {
  LOG("getDeviceByAddress: " + address);
  for (int i = 0; i < nof_devices; i++) {
    Device* currentDevice = devicesList[i];
    if (currentDevice->getAddress() == address) {
      LOG(address + " FOUND of type" + currentDevice->getType());
      return currentDevice;
    }
  }
  LOG(address + " NOT FOUND");
  return NULL;
}

bool SystemHandler::parseDeviceTelegram(String tlg, String *address, String *payload) {
  uint8_t i = ADDRESS_OFFSET;
  bool addressParsed = false;
  bool invalidAddress = false;
  (*address) = "";

  while (i < (ADDRESS_OFFSET + TELEGRAM_ADDRESS_MAX_LENGTH) && !addressParsed && !invalidAddress) {
    if (tlg.charAt(i) != ':' && i < tlg.length()) {
      (*address) += tlg.charAt(i);
      i++;
    } else {
      if (i > ADDRESS_OFFSET) {
        addressParsed = true;
        if (i + 1 < tlg.length()) {
          // write all the remain telegram as telegram payload
          *payload = tlg.substring(i + 1);
        }
      } else {
        invalidAddress = true;
      }
    }
  }
  return addressParsed;
}

void SystemHandler::processTelegram(StreamClientSession * session, String tlg) {
  LOG("processing tlg: " + tlg);
  String address;
  String payload;

  if (tlg.length() < 3) {
    session->writeTelegram(String("E:INVALID_TELEGRAM:") + tlg);
    return;
  }

  switch(tlg.charAt(0)) {
    case('D'):
      // A command for a device
      if (parseDeviceTelegram(tlg, &address, &payload)) {
        Device * d = getDeviceByAddress(address);
        if (d) {
          d->processTelegram(session, tlg, payload);
        } else {
          session->writeTelegram(String("E:DEVICE_NOT_FOUND:") + tlg);
        }
      } else {
        session->writeTelegram(String("E:INVALID_ADDRESS:") + tlg);
      }
      break;

    case('?'):
      // status query it could be for a device or for the whole system:
      // ?:ALL => All device states
      // ?:LIST => All device resources (for discovery)
      // ?:address => Specific device state
      if (parseDeviceTelegram(tlg, &address, &payload)) {
        LOG("Parsed telegram: address:" + address + "; p:" + payload);
        if (address == "ALL") {
          LOG("Send status for all the devices");
          for (int i = 0; i < nof_devices; i++) {
            Device* currentDevice = devicesList[i];
            String state = currentDevice->getState();
            if (state.length() > 0) {
              session->writeTelegram(String("S:") + currentDevice->getAddress() + ":" + state);
            }
          }
        } else if (address == "LIST") {
          LOG("Send resource list for all devices");
          for (int i = 0; i < nof_devices; i++) {
            Device* currentDevice = devicesList[i];
            session->writeTelegram(String("R:") + currentDevice->getAddress() + ":" + currentDevice->getType());
          }
        } else {
          Device * d = getDeviceByAddress(address);
          if (d) {
            String status = d->getState();
            if (status.length() > 0) {
              session->writeTelegram(String("S:") + address + ":" + status);
            } else {
              session->writeTelegram(String("S:") + address + ":NO_STATUS");
            }
          } else {
            session->writeTelegram(String("E:DEVICE_NOT_FOUND:") + tlg);
          }
        }
      }
      break;

    default:
      session->writeTelegram(String("E:INVALID_TELEGRAM:") + tlg);
  }
}
