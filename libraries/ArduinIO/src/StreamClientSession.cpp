#include "StreamClientSession.h"
#include "Helpers.h"

StreamClientSession::StreamClientSession(Stream *myStream) {
  this->stream = myStream;
}

String StreamClientSession::readTelegram() {
  char r = 0;
  String telegram = "";
  bool bufferOverflow = false;
  bool completeTelegram = false;

  while(this->stream->available() && !completeTelegram && !bufferOverflow) {
    char c = this->stream->read();
    if (c == '\n' || c == '\r') {
      // we should have more than 2 chars to have a complete telegram, if we do not have enough, we will just
      // ignore the line end commands and continue reading.
      uint8_t bufferSize = (writeId >= readId) ? (writeId - readId) : (BUFFER_LEN - readId + writeId);
      if (bufferSize > 2) {
        completeTelegram = true;
      }
    } else {
      // continue buffering
      this->inputBuffer[writeId] = c;
      writeId = (writeId + 1) % BUFFER_LEN;
      bufferOverflow = (writeId == readId);
    }
  }

  if (bufferOverflow) {
    LOG("Buffer overflow - resetting buffer");
    // Reset buffer to recover from overflow
    writeId = readId = 0;
    // Drain remaining input to clear the stream
    while (this->stream->available()) {
      this->stream->read();
    }
  }

  // new package received
  if (completeTelegram) {
    // copy the telegram
    for (; readId != writeId; readId = (readId + 1) % BUFFER_LEN) {
      telegram += this->inputBuffer[readId];
    }
    LOG("Received a complete telegram:" + telegram);
  }
  return telegram;
}

void StreamClientSession::writeTelegram(String telegram) {
  stream->println(telegram);
}
