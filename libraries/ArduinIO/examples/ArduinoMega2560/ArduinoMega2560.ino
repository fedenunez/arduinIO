/*
  ArduinIO Example for Arduino Mega 2560

  This example demonstrates using the ArduinIO library with an Arduino Mega 2560.
  It supports both Serial and Ethernet (optional) communication.

  Pin Configuration:
  - Buttons: pins 18-21 (sequential) + 22-52 (even pins only)
  - Outputs: pins 23-49 (odd pins only)
  - Servos: (optional) pins 9-13 (PWM-capable pins)

  Configuration:
  - Uncomment #define DEBUG to enable logging
  - Uncomment #define ETHERNET_ENABLED to enable Ethernet support
  - Uncomment #define USE_DHCP to use DHCP (otherwise uses static IP 192.168.1.55)
*/

//#define DEBUG true
//#define ETHERNET_ENABLED
//#define USE_DHCP

#include <ArduinIO.h>

#ifdef ETHERNET_ENABLED
#include <UIPEthernet.h>

uint8_t mac[6] = {0xBB, 0x01, 0x02, 0x03, 0x04, 0x05};
IPAddress myIP(192, 168, 1, 55);

// telnet defaults to port 23
EthernetServer server = EthernetServer(23);
#endif

void setup() {
  Serial.begin(9600);
  while (!Serial); // Wait until Serial is ready

  LOG(F("setup(): begin: =============================================================="));

  SystemHandler* sh = SystemHandler::getInstance();

  LOG(F("setup(): setup client"));

  // Add Serial stream
  StreamClientSession* scs = new StreamClientSession(&Serial);
  sh->addStream(scs);

  LOG(F("setup(): assign buttons"));
  // Buttons on pins 18-21 (sequential)
  // Default: active-low buttons (normally HIGH with INPUT_PULLUP, go LOW when pressed)
  for (uint8_t i = 18; i <= 21; i++) {
    sh->addDevice(new Button(getPaddedNumber(i), i));
  }

  // Buttons on pins 22-52 (even pins only)
  // Button configuration options:
  // sh->addDevice(new Button(getPaddedNumber(22), 22));                // Default: active-low, internal pull-up
  // sh->addDevice(new Button(getPaddedNumber(22), 22, true, false));   // Active-low, external pull-up
  // sh->addDevice(new Button(getPaddedNumber(22), 22, false, true));   // Active-high, internal pull-down (ESP32 only)
  // sh->addDevice(new Button(getPaddedNumber(22), 22, false, false));  // Active-high, external pull-down
  for (uint8_t i = 22; i <= 52; i += 2) {
    sh->addDevice(new Button(getPaddedNumber(i), i));
  }

  LOG(F("setup(): assign outputs"));
  // Outputs on pins 23-49 (odd pins only)
  for (uint8_t i = 23; i <= 49; i += 2) {
    sh->addDevice(new Output(getPaddedNumber(i), i));
  }

  // Optional: Add servos (requires PWM-capable pins)
  // Uncomment to enable servo support
  // LOG(F("setup(): assign servos"));
  // sh->addDevice(new ServoDevice(getPaddedNumber(9), 9, 0, 180));    // Standard servo (0-180°)
  // sh->addDevice(new ServoDevice(getPaddedNumber(10), 10, 0, 180));  // Standard servo (0-180°)
  // sh->addDevice(new ServoDevice(getPaddedNumber(11), 11, 0, 270));  // Extended range servo (0-270°)
  // sh->addDevice(new ServoDevice(getPaddedNumber(12), 12, 45, 135)); // Restricted range (45-135°)

#ifdef ETHERNET_ENABLED
  LOG("Initializing ethernet");

#ifdef USE_DHCP
  // Try DHCP with retries
  uint8_t dhcpRetries = 0;
  while (Ethernet.begin(mac) == 0 && dhcpRetries < 10) {
    Serial.println("Failed to configure Ethernet using DHCP, retrying...");
    dhcpRetries++;
  }
  if (dhcpRetries >= 10) {
    Serial.println("DHCP failed after 10 attempts, falling back to static IP");
    Ethernet.begin(mac, myIP);
  }
#else
  Ethernet.begin(mac, myIP);
#endif

  LOG("Ethernet IP: " + Ethernet.localIP());

  // start listening for clients
  server.begin();
#endif

  LOG(F("setup(): end"));
}

void loop() {
#ifdef ETHERNET_ENABLED
  EthernetClient client = server.available();

  // when the client sends the first byte, say hello:
  if (client) {
    LOG("Ethernet client available!");
    StreamClientSession* scs = new StreamClientSession(&client);

    SystemHandler::getInstance()->addStream(scs);
    while (client.connected()) {
      SystemHandler::getInstance()->process();
    }
    SystemHandler::getInstance()->removeStream(scs);
    delete scs;  // Free memory to prevent leak

    // close the connection:
    client.stop();
  } else {
    SystemHandler::getInstance()->process();
  }
#else
  SystemHandler::getInstance()->process();
#endif
}
