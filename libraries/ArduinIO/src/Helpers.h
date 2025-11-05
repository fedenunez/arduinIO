#ifndef ARDUINIO_HELPERS_H
#define ARDUINIO_HELPERS_H

#include <Arduino.h>

// Debug logging macro - can be overridden by user sketch
#ifndef LOG
  #ifdef DEBUG
    #define LOG(msg) \
      do { if (DEBUG) { Serial.println("L:" + String(__func__) +":"+ String(__LINE__) + ": "+ msg); Serial.flush();} } while (0)
  #else
    #define LOG(msg) {}
  #endif
#endif

// Helper function to convert number to zero-padded 3-digit string
String getPaddedNumber(uint8_t number);

#endif // ARDUINIO_HELPERS_H
