#ifndef STREAM_CLIENT_SESSION_H
#define STREAM_CLIENT_SESSION_H

#include <Arduino.h>
#include "ArduinIOConfig.h"

class StreamClientSession {
  public:
    StreamClientSession(Stream *stream);
    String readTelegram();
    void writeTelegram(String tlg);

  private:
    Stream *stream = NULL;
    uint8_t writeId = 0;
    uint8_t readId  = 0;
    char inputBuffer[BUFFER_LEN] = {0};
};

#endif // STREAM_CLIENT_SESSION_H
