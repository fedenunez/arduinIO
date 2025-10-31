/*
  ArduinIO Example for M5Stamp C3 - Lego House

  This example demonstrates using the ArduinIO library with an M5Stamp C3
  microcontroller with custom pin assignments and FastLED status indicator.

  Pin Configuration:
  - LED: pin 2 (SK6812)

  Features:
  - FastLED rainbow status indicator
  - Serial communication at 115200 baud
  - Custom pin configuration for small form factor
*/

#define DEBUG true

#include <Arduino.h>
#include <ArduinIO.h>

// M5Stamp C3 LED configuration
#include <FastLED.h>
#define PIN_LED 2
#define NUM_LEDS 1

CRGB leds[NUM_LEDS];
uint8_t led_ih = 0;
uint8_t led_status = 0;
String led_status_string[] = {"Rainbow", "Red", "Green", "Blue"};

void ledBeat() {
  switch (led_status) {
    case 0:
      leds[0] = CHSV(led_ih, 255, 255);
      break;
    case 1:
      leds[0] = CRGB::Red;
      break;
    case 2:
      leds[0] = CRGB::Green;
      break;
    case 3:
      leds[0] = CRGB::Blue;
      break;
    default:
      break;
  }

  FastLED.show();
  led_ih = (led_ih + 1) % 255;
}

void setup() {
  Serial.begin(115200);
  while (!Serial); // Wait until Serial is ready

  FastLED.addLeds<SK6812, PIN_LED, GRB>(leds, NUM_LEDS);

  LOG(F("setup(): begin: =============================================================="));

  SystemHandler* sh = SystemHandler::getInstance();

  LOG(F("setup(): setup client"));

  // Add Serial stream
  StreamClientSession* scs = new StreamClientSession(&Serial);
  sh->addStream(scs);

  // Add buttons on specific pins
  LOG(F("setup(): assign buttons"));
  sh->addDevice(new Button(getPaddedPin(18), 18)); //sensor
  sh->addDevice(new Button(getPaddedPin(19), 19));
  //sh->addDevice(new Button(getPaddedPin(19), 19));

  // Add outputs on specific pins
  LOG(F("setup(): assign outputs"));
  sh->addDevice(new Output(getPaddedPin(4), 4));
  sh->addDevice(new Output(getPaddedPin(5), 5));
  sh->addDevice(new Output(getPaddedPin(6), 6));
  sh->addDevice(new Output(getPaddedPin(7), 7));
  sh->addDevice(new Output(getPaddedPin(8), 8));
  sh->addDevice(new Output(getPaddedPin(10), 10));
  sh->addDevice(new Output(getPaddedPin(1), 1));
  sh->addDevice(new Output(getPaddedPin(0), 0));

  // Add servo on pin 9
  LOG(F("setup(): assign servos"));
  sh->addDevice(new ServoDevice(getPaddedPin(9), 9, 0, 180));  // Standard servo (0-180°)

  LOG(F("setup(): end"));
}

void loop() {
  SystemHandler::getInstance()->process();
  ledBeat();
}
