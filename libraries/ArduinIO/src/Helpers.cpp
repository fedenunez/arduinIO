#include "Helpers.h"

String getPaddedNumber(uint8_t number) {
  String res;
  if (number < 100) {
    res = "0";
  }
  if (number < 10) {
    res += "0";
  }
  char numAscii[3];
  res += String(itoa(number, numAscii, 10));
  return res;
}
