#ifndef SYSTEM_HANDLER_H
#define SYSTEM_HANDLER_H

#include <Arduino.h>
#include "ArduinIOConfig.h"
#include "Device.h"
#include "StreamClientSession.h"

class SystemHandler {
  public:
    void addDevice(Device* d);
    void removeDevice(Device* d);
    void addStream(StreamClientSession* session);
    void removeStream(StreamClientSession* session);

    void reportEvent(Device *d, String eventPayload);
    void process();
    Device* getDeviceByAddress(String address);

    static SystemHandler* getInstance();

  private:
    SystemHandler() {}

    bool parseDeviceTelegram(String tlg, String * address, String *payload);
    void writeOnAllSessions(String telegram);
    void processTelegram(StreamClientSession *stream, String telegram);

    Device* devicesList[MAX_NOF_DEVICES];
    uint8_t nof_devices = 0;
    StreamClientSession* streamsList[MAX_NOF_STREAMS];
    uint8_t nof_streams = 0;

    static SystemHandler* instance;
};

#endif // SYSTEM_HANDLER_H
