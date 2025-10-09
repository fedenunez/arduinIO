#ifndef DEVICE_H
#define DEVICE_H

#include <Arduino.h>
#include "StreamClientSession.h"

class Device {
  public:
    Device(String address);
    virtual ~Device();

    virtual String getAddress();
    virtual String getState();
    virtual String getType() = 0;
    virtual void processTelegram(StreamClientSession * session, String tlg, String payload);
    virtual void check();

  private:
    String address;
};

#endif // DEVICE_H
