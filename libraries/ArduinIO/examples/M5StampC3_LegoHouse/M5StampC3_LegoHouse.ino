/*
  ArduinIO Example for M5Stamp C3 - Lego House

  This example demonstrates using the ArduinIO library with an M5Stamp C3
  microcontroller with custom pin assignments and FastLED status indicator.

  Pin Configuration:
  - Buttons: pins 0, 1 (GPIO 0, 1 with pull resistors)
  - Outputs: pins 4-8, 18-19
  - Servo: pin 10 (0-180°)
  - LED Dimmer: pin 3 (PWM for analog LED dimming)
  - Status LED: pin 2 (SK6812 addressable LED)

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
  // Using external pull-up resistors (10kΩ between pin and VCC)
  LOG(F("setup(): assign buttons"));
  sh->addDevice(new Button(getPaddedNumber(20), 0, false, true)); // Active-high, internal pull-down
  sh->addDevice(new Button(getPaddedNumber(21), 1, false, false)); // Active-low, external pull-up

  // Add outputs on specific pins
  LOG(F("setup(): assign outputs"));
  sh->addDevice(new Output(getPaddedNumber(1), 9)); //rele1
  sh->addDevice(new Output(getPaddedNumber(2), 8)); //rele2
  sh->addDevice(new Output(getPaddedNumber(3), 7)); //rele3
  sh->addDevice(new Output(getPaddedNumber(4), 6)); //rele4
  sh->addDevice(new Output(getPaddedNumber(5), 5)); //rele5
  sh->addDevice(new Output(getPaddedNumber(6), 4)); //rele6
  sh->addDevice(new Output(getPaddedNumber(7), 18)); //rele7
  sh->addDevice(new Output(getPaddedNumber(8), 19)); //rele8
  //sh->addDevice(new Output(getPaddedNumber(8), 8));
  //sh->addDevice(new Output(getPaddedNumber(10), 10));
  //sh->addDevice(new Output(getPaddedNumber(1), 1));
  //sh->addDevice(new Output(getPaddedNumber(0), 0));

  // Add continuous rotation servo on pin 10
  // IMPORTANT: Continuous rotation servos control SPEED and DIRECTION, not position!
  // - Value 0: Full speed reverse (counter-clockwise)
  // - Value 90: Stop (may need calibration, could be 88-92)
  // - Value 180: Full speed forward (clockwise)
  // Power requirements:
  // - Use external 5V power supply (servo draws up to 500mA)
  // - Connect: Servo VCC -> External 5V, Servo GND -> Common GND, Servo Signal -> GPIO10
  LOG(F("setup(): assign servos"));
  sh->addDevice(new ContinuousServo(getPaddedNumber(10), 10, 90));  // Continuous rotation servo

  // If you have a POSITIONAL servo (standard SG90), use ServoDevice instead:
  // sh->addDevice(new ServoDevice(getPaddedNumber(10), 10, 0, 180));  // Standard servo (0-180°)

  // Add LED dimmer on GPIO3 (PWM-capable pin)
  // Hardware: Connect LED with 100Ω resistor in series to GPIO3
  // Circuit: GPIO3 ---[100Ω]---[LED anode(+)]---[LED cathode(-)]--- GND
  // For higher power LEDs, use a MOSFET driver circuit
  LOG(F("setup(): assign LED dimmers"));
  sh->addDevice(new LedDimmer(getPaddedNumber(50), 3));  // LED dimmer address 050, GPIO pin 3

  LOG(F("setup(): end"));
}

void loop() {
  SystemHandler::getInstance()->process();
  ledBeat();
}
