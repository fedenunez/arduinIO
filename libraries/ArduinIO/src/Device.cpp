#include "Device.h"

Device::Device(String address) {
  this->address = address;
}

Device::~Device() {
}

String Device::getAddress() {
  return address;
}

void Device::check() {
  // nothing to check here, to be implemented by subclasses if needed.
}

void Device::processTelegram(StreamClientSession *session, String tlg, String payload) {
  session->writeTelegram("E:DEVICE_DOESNOT_ACCEPT_REQUESTS:IGNORING:" + tlg);
}

String Device::getState() {
  return "";
}
