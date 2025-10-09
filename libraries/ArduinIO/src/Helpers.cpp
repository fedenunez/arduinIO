#include "Helpers.h"

String getPaddedPin(uint8_t pin) {
  String res;
  if (pin < 100) {
    res = "0";
  }
  if (pin < 10) {
    res += "0";
  }
  char pinAscii[3];
  res += String(itoa(pin, pinAscii, 10));
  return res;
}
