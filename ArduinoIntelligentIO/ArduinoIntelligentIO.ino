/*
 */

//#define DEBUG true
//#define ETHERNET_ENABLED
//#define USE_DHCP


#ifdef DEBUG
#define LOG(msg) \
  do { if (DEBUG) { Serial.println("L:" + String(__func__) +":"+ String(__LINE__) + ": "+ msg); Serial.flush();} } while (0)
#else
#define LOG(msg) {};
#endif

 
#include <AceButton.h>
#include <EEPROM.h>

using namespace ace_button;



#ifdef ETHERNET_ENABLED
#include <UIPEthernet.h>

uint8_t mac[6] = {0xBB,0x01,0x02,0x03,0x04,0x05};
IPAddress myIP(192,168,1,55);


// telnet defaults to port 23
EthernetServer server = EthernetServer(23);

#endif 
//================================================================================
// HELPERS
//================================================================================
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



//================================================================================
// Device
//================================================================================

class StreamClientSession {
  public:
    StreamClientSession(Stream *stream);  // This is the constructor
    String readTelegram();
    void writeTelegram(String tlg);
  private:
    void processTelegram( char* tlg );
    Stream *stream = NULL;
    uint8_t writeId = 0;
    uint8_t readId  = 0;
#define BUFFER_LEN  255
    char inputBuffer[BUFFER_LEN] = {0};
};

class Device {
  public:
    Device(String address);  // Needs to be implemented by each subclass
    virtual String getAddress();
    virtual String getState();
    virtual String getType() = 0;
    //virtual void reportStateToSession(StreamClientSession *session) = 0;         // format and send device state to the given client
    virtual void processTelegram(StreamClientSession * session, String tlg, String payload);
    virtual void check(); // if something should be polled, doit now.
    virtual ~Device();           // Destructor
  private:
    //  static String getPaddedPin();
    String address;
};




//================================================================================
// SystemHandler
//================================================================================
class SystemHandler {
  public:
    void addDevice(Device* d);
    void removeDevice(Device* d);
    void addStream(StreamClientSession* session);
    void removeStream(StreamClientSession* session);

    void reportEvent(Device *d, String eventPayload); //called by devices to report an event that should be send to the clients.
    void process(); //< Called in the loop, this will read all the streams and go over all devices
    Device* getDeviceByAddress(String address);


    static SystemHandler* getInstance();
  private:
    SystemHandler() {}                    // Constructor? (the {} brackets) are needed here.

    // Internal helper functions:
    bool parseDeviceTelegram( String tlg, String * address, String *payload );

    void writeOnAllSessions( String telegram );
    void processTelegram(StreamClientSession *stream, String telegram);
    void processClientRequest(String msg);
#define MAX_NOF_DEVICES  42
#define MAX_NOF_STREAMS  2
    Device* devicesList[MAX_NOF_DEVICES];
    uint8_t nof_devices = 0;
    StreamClientSession* streamsList[MAX_NOF_STREAMS];
    uint8_t nof_streams = 0;
    static SystemHandler* instance;
};

static SystemHandler* SystemHandler::instance = 0;

static SystemHandler* SystemHandler::getInstance() {
  if (instance == 0)
  {
    instance = new SystemHandler();
  }
  return instance;
}

void SystemHandler::addDevice(Device* d) {
  if (nof_devices >= MAX_NOF_DEVICES) {
    writeOnAllSessions("E:Refusing to add more devices, maximum number of devices reached! Increase MAX_NOF_DEVICES!");
  } else {
    LOG("Adding device at idx: " + String(nof_devices) + " address: " + d->getAddress() + " type:" + d->getType());
    devicesList[nof_devices++] = d;
  }
}

void SystemHandler::removeDevice(Device *d) {
  bool elementFound = false;
  for (int i=0; i<nof_devices; i++) {
    Device* currentDevice = devicesList[i];
    if (currentDevice == d) {
      elementFound = true;
    }
    if (elementFound) {
      // If the elementWasFound, we should shift all the list, 
      // moving the following element on top of the current until we reach the end
      if (i + 1 < nof_devices) {
        devicesList[i] = devicesList[i+1]; 
      }
    }
  }
  if (elementFound) {
    // if it was found, it was removed and now we have one less element:
    nof_devices-=1;
  }
}

void SystemHandler::addStream(StreamClientSession *s) {
  if (nof_streams >= MAX_NOF_STREAMS) {
    writeOnAllSessions("E:Refusing to add more streams, maximum reached! Increase MAX_NOF_STREAMS!");
  } else {
    streamsList[nof_streams++] = s;
  }
}

void SystemHandler::removeStream(StreamClientSession *s) {
  bool elementFound = false;
  for (int i=0; i<nof_streams; i++) {
    StreamClientSession* currentStream = streamsList[i];
    if (currentStream == s) {
      elementFound = true;
    }
    if (elementFound) {
      // If the elementWasFound, we should shift all the list, 
      // moving the following element on top of the current until we reach the end
      if (i + 1 < nof_streams) {
        streamsList[i] = streamsList[i+1]; 
      }
    }
  }
  if (elementFound) {
    // if it was found, it was removed and now we have one less element:
    nof_streams-=1;
  }
}

void SystemHandler::writeOnAllSessions( String telegram ){
  for (int i=0; i<nof_streams; i++) {
    StreamClientSession* currentStream = streamsList[i];
    currentStream->writeTelegram(telegram);
  }
}

void SystemHandler::reportEvent( Device * d, String eventPayload) {
  writeOnAllSessions(String("!:") + d->getAddress() + ":" + eventPayload);
}

void SystemHandler::process() {
  // read all the streams

  for (int i=0; i<nof_streams; i++) {
    // LOG("Processing streams: " + i +1 + " OF " + nof_streams);

    StreamClientSession* currentStream = streamsList[i];
    String tlg = currentStream->readTelegram();
    if (tlg.length() > 0) {
      Serial.println("L:R");
      processTelegram(currentStream, tlg);
    }
  }

  // LOG("Processing devices: " + nof_devices);
  // check all devices
  for (int i=0; i<nof_devices; i++) {   
    Device* currentDevice = devicesList[i];
    currentDevice->check();
  }

}
// helper functions
Device* SystemHandler::getDeviceByAddress(String address) {
  LOG("getDeviceByAddress: " + address);
  for (int i=0; i<nof_devices; i++) {   

    Device* currentDevice = devicesList[i];
    //    LOG("currentDevice: " + (long int) currentDevice + " idx: " + nof_devices + " address: " + currentDevice->getAddress());

    if (currentDevice->getAddress() == address) {
      LOG(address + " FOUND of type" + currentDevice->getType() );
      return currentDevice;
    } 
  }
  LOG( address + " NOT FOUND");

  return NULL;
}

#define TELEGRAM_ADDRESS_MAX_LENGTH 80
#define ADDRESS_OFFSET 2
bool SystemHandler::parseDeviceTelegram( String tlg, String *address, String *payload ){
  uint8_t i = ADDRESS_OFFSET;
  bool addressParsed = false;
  bool invalidAddress = false;
  (*address) = "";
  while (i < (ADDRESS_OFFSET + TELEGRAM_ADDRESS_MAX_LENGTH) && !addressParsed && !invalidAddress) {
    if (tlg.charAt(i) != ':' && i < tlg.length()) {
      (*address)+=tlg.charAt(i);
      i++;
    } else {
      if (i > ADDRESS_OFFSET) {
        addressParsed = true;
        if (i+1 < tlg.length()) {
          // write all the remain telegram as telegram payload
          *payload =   tlg.substring (i+1);     // "think"
        }
      } else {
        invalidAddress = true;
      }
    }
  }
  return addressParsed;
}
void SystemHandler::processTelegram(StreamClientSession * session, String tlg ) {
  LOG("processing tlg: " + tlg);
  String address;
  String payload;
  if (tlg.length() < 3) {
    session->writeTelegram(String("E:INVALID_TELEGRAM:") + tlg);
    return;
  }

  switch( tlg.charAt(0) ) {
    case('D'):
      // A command for a device
      if (parseDeviceTelegram(tlg, &address, &payload)) {
        Device * d = getDeviceByAddress(address);
        if (d) {
          d->processTelegram(session, tlg, payload);
        } else {
          session->writeTelegram(String("E:DEVICE_NOT_FOUND:") + tlg);
        }
      } else {
        session->writeTelegram(String("E:INVALID_ADDRESS:") + tlg);
      }
      break;

    case('?'):
      // status query it could be for a device or for the whole system:
      // ?:ALL => All devices;

      if ( parseDeviceTelegram(tlg, &address, &payload) ) {
        LOG("Parsed telegram: address:" + address + "; p:"+ payload);
        if (address == "ALL") {
          LOG(" TODO: send status for all the devices:");
          for (int i=0; i<nof_devices; i++) {   
            Device* currentDevice = devicesList[i];
            String state = currentDevice->getState();
            if (state.length() > 0) {
              session->writeTelegram(String("S:") + currentDevice->getAddress() + ":" + state);
            }
          
          }
        } else {
          Device * d = getDeviceByAddress(address);
          if (d) {
            String status = d->getState();
            if (status.length() > 0) {
              session->writeTelegram(String("S:") + address + ":" + status);
            } else {
              session->writeTelegram(String("S:") + address + ":NO_STATUS");
            }
          } else {
            session->writeTelegram(String("E:DEVICE_NOT_FOUND:") + tlg);
          }

        }
      }
      break;
    default:
      session->writeTelegram(String("E:INVALID_TELEGRAM:") + tlg);
  }
}


//================================================================================
// Device
//================================================================================


Device::Device(String address) {
  this->address=address;
}
Device::~Device(){
}

String Device::getAddress() {
  return address;
}

void Device::check() {
  // nothing to check here, to be implemented by son clases if needed.
}


void Device::processTelegram(StreamClientSession *session, String tlg, String payload) {
  session->writeTelegram("E:DEVICE_DOESNOT_ACCEPT_REQUESTS:IGNORING:" + tlg);
}

String Device::getState() {
  return "";
};

//================================================================================
// Button
//================================================================================
class Button: public Device {
  public:
    Button( String address, uint8_t pin);
    ~Button();
    String getType();
    void check();


  private:
    static void handleEvent( AceButton *b, uint8_t eventType, uint8_t buttonState );
    uint8_t pin;
    AceButton aceButton;
    ButtonConfig* buttonConfig;
};

Button::Button(String address, uint8_t pin) : Device(address)   {
  // init buton
  // Button uses the built-in pull up register.
  pinMode(pin, INPUT_PULLUP);
  // initialize the corresponding AceButton
  aceButton.init(pin, HIGH, pin);
  //buttonsHandler.addButton(this);
  buttonConfig = ButtonConfig::getSystemButtonConfig();
  //TODO FIXME: How we will handle button events! : 
  buttonConfig->setEventHandler(this->handleEvent);

  // typedef void (*EventHandler)(AceButton* button, uint8_t eventType,uint8_t buttonState);
  /*
     buttonConfig->setEventHandler(
     [this]( AceButton *b, uint8_t eventType, uint8_t buttonState ) -> void {   SystemHandler::getInstance()->reportEvent(this, String(eventType)); } 
     );

   */

  buttonConfig->setFeature(ButtonConfig::kFeatureClick);
  buttonConfig->setFeature(ButtonConfig::kFeatureDoubleClick);
  buttonConfig->setFeature(ButtonConfig::kFeatureLongPress);
  buttonConfig->setFeature(ButtonConfig::kFeatureRepeatPress);
  aceButton.setButtonConfig(buttonConfig);
}

Button::~Button() {
  // Don't free buttonConfig - it's a static system singleton from getSystemButtonConfig()
}

void Button::check() {
  aceButton.check();
}

static void Button::handleEvent(AceButton *b, uint8_t eventType, uint8_t buttonState ) {
  char state[10];
  SystemHandler* sh = SystemHandler::getInstance();
  itoa(eventType,state,10);
  Device *d = sh->getDeviceByAddress(getPaddedPin(b->getId()));
  if (d) {
    sh->reportEvent(d, (char*)state);
  }
}
String Button::getType() {
  return String("Button");
}

//================================================================================
// Output
//================================================================================
class Output: public Device {
  public:
    Output(String address, uint8_t pin);
    void processTelegram(StreamClientSession *session, String tlg, String payload);

    String getType();
    String getState();
  private:
    uint8_t pin;
    // A constant number that will be used to save OUTPUT ON state in eeprom
    const uint8_t EEPROM_STATE_ON = 201; 
};

Output::Output(String address, uint8_t pin):Device(address) {
  pinMode(pin, OUTPUT);
  this->pin = pin;
  if (EEPROM.read((int)pin) == EEPROM_STATE_ON) {
    digitalWrite(pin,1);
  } else {
    digitalWrite(pin,0);
  }
}

void Output::processTelegram(StreamClientSession *session, String tlg, String payload) {
  if (payload.length() > 0) {
    // Direct conversion without atoi to avoid buffer overflow
    uint8_t cmd = payload.charAt(0) - '0';
    if (cmd <= 1) {  // Validate input is 0 or 1
      // save state
      EEPROM.update(pin, (cmd ? EEPROM_STATE_ON : 0));
      // set the state
      digitalWrite(pin, cmd);
      // tell the handler that we changed to the new state
      SystemHandler::getInstance()->reportEvent(this, String(cmd));
    } else {
      session->writeTelegram(String("E:INVALID_CMD_FOR_OUTPUT:") + tlg);
    }
  } else {
    session->writeTelegram(String("E:INVALID_CMD_FOR_OUTPUT:") + tlg);
  }
}

String Output::getState() {
  String status = String(digitalRead(pin));
  return status;
}
String Output::getType() {
  return String("Output");
}



//================================================================================
// StreamClientSession
//================================================================================
StreamClientSession::StreamClientSession(Stream *myStream)  {
  this->stream=myStream;
}


String StreamClientSession::readTelegram() {
  char r = 0;
  String telegram = "";
  bool bufferOverflow = false;
  bool completeTelegram = false;


  while(this->stream->available() && !completeTelegram && !bufferOverflow ) {
    char c = this->stream->read();
    if (c == '\n' || c == '\r') {
      // we should have more than 2 chars to have a complete telegram, if we do not have enough, we will just
      // ignore the line end commands and continue reading.
      uint8_t bufferSize = (writeId >= readId) ? (writeId - readId) : (BUFFER_LEN - readId + writeId);
      if (bufferSize > 2) {
        completeTelegram = true;
      }
    } else {
      //continue buffering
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
    LOG("Received a complete telegram:"+telegram);
  }
  return telegram;
}

void StreamClientSession::writeTelegram(String telegram) {
  stream->println(telegram);
}



//================================================================================
// Standard Arduino Setup
//================================================================================
void setup() {



  //delay(1000); // some microcontrollers reboot twice
  //Serial.begin(115200);
  Serial.begin(9600);
  //Serial.begin(38400);


  while (! Serial); // Wait until Serial is ready - Leonardo/Micro
  LOG(F("setup(): begin: =============================================================="));

  SystemHandler* sh = SystemHandler::getInstance();

  LOG(F("setup():  setup client"));


  StreamClientSession* scs = new StreamClientSession(&Serial);
  sh->addStream(scs);

  // pins 50, 51, and 52 on the Mega. On both boards, pin 10 is used as SS. On the Mega, 
  // the hardware SS pin, 53, is not us
  
  LOG(F("setup(): asign buttons")); 
    for (uint8_t i = 18; i <= 21; i=i+1) {
    sh->addDevice( new Button(getPaddedPin(i), i) );
  }
  
  // uint8_t BUTTONS_PINS[NUM_BUTTONS] = {22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52 };
  for (uint8_t i = 22; i <= 52; i=i+2) {
    sh->addDevice( new Button(getPaddedPin(i), i) );
  }


  LOG(F("setup(): asign relay"));
  //uint8_t RELAYS_PINS[NUM_RELAYS] = {23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49 };
  for (uint8_t i = 23; i <= 49; i=i+2) {
    sh->addDevice( new Output(getPaddedPin(i), i) );
  }


#ifdef ETHERNET_ENABLED

  LOG("Initializing ethernet");
  // initialize the ethernet device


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

 // LOG("Ethernet client available:" + Ethernet.localIP());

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
