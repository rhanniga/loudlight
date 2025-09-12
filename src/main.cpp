#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>


const int PIN_MIC_IN_ANALOG = 34;
const int PIN_MIC_IN_DIGITAL = 39;
const int PIN_SWITCH = 22;

const int SWITCH_DEBOUNCE_TIME_MS = 300; // (in milliseconds)
const int SWITCH_LONGPRESS_TIME_MS = 1500; // (in milliseconds)

const int MIC_SAMPLE_WINDOW_MS = 200; // (in milliseconds)
const int MIC_NUM_SAMPLES_THRESHOLD = 1000; // number of samples to consider "loud"


const char* BULB_COMMAND_OFF = "{\"method\":\"setPilot\",\"params\":{\"dimming\":0,\"r\":0,\"g\":0,\"b\":0,\"w\":0,\"state\":false}}";

const char* BULB_COMMANDS_PRESET[] = {
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":100,\"temp\":2700,\"state\":true}}", // warm white
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":100,\"r\":62,\"g\":0,\"b\":255,\"w\":70,\"state\":true}}", // chill-ish
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":100,\"r\":50,\"g\":100,\"b\":255,\"w\":0,\"state\":true}}", // super chill
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":50,\"r\":0,\"g\":50,\"b\":255,\"w\":0,\"state\":true}}", // even more chill
};

const char* BULB_COMMANDS_FLASHING[] = {
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":100,\"r\":255,\"g\":0,\"b\":0,\"w\":0,\"state\":true}}", // bright red
  "{\"method\":\"setPilot\",\"params\":{\"dimming\":10,\"r\":255,\"g\":0,\"b\":0,\"w\":0,\"state\":true}}", // dim red
};



static void sendUDPPacket(const char* message);
static void flashLightBlocking();

static void updateState();
static void handleSwitchPress();
static void handleMicInput();


static struct {
  bool switchState;
  int micAnalogValue;
  int micDigitalValue;
} g_currentInputState;

static bool g_lastSwitchState = HIGH; // pull-up resistor (high is default)
static unsigned long g_switchPressStartTime = 0;
static unsigned long g_lastSwitchPressTime = 0;
static bool g_switchHeldShort = false;
static bool g_switchHeldLong = false;

static unsigned long g_micSampleCounter = 0;
static unsigned long g_lastMicCheckTime = 0;

static int g_currentPresetIndex = 0;

static bool g_isOn = false;


WiFiUDP udp;

void setup() {
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  udp.begin(BULB_PORT);

  pinMode(PIN_MIC_IN_ANALOG, INPUT);
  pinMode(PIN_MIC_IN_DIGITAL, INPUT);
  pinMode(PIN_SWITCH, INPUT_PULLUP); 

  // turn the bulb on (to the first preset)
  sendUDPPacket(BULB_COMMANDS_PRESET[g_currentPresetIndex]);
  g_isOn = true;

}

void loop() {
  updateState();
  handleSwitchPress();
  handleMicInput();
}

static void updateState() {
  g_currentInputState.switchState = digitalRead(PIN_SWITCH);
  g_currentInputState.micAnalogValue = analogRead(PIN_MIC_IN_ANALOG);
  g_currentInputState.micDigitalValue = digitalRead(PIN_MIC_IN_DIGITAL);
}


static void handleSwitchPress() {
  if (g_currentInputState.switchState == LOW && (g_currentInputState.switchState != g_lastSwitchState)) {
    g_switchPressStartTime = millis();
    g_switchHeldShort = false;
    g_switchHeldLong = false;
  } else if (g_currentInputState.switchState == LOW && g_lastSwitchState == LOW) {
    long pressDuration = millis() - g_switchPressStartTime;
    long debounceDuration = millis() - g_lastSwitchPressTime;
    if (pressDuration >= SWITCH_LONGPRESS_TIME_MS && !g_switchHeldLong) {
      g_switchHeldLong = true;
      sendUDPPacket(BULB_COMMAND_OFF);
      g_isOn = false;
    }
    else if (debounceDuration >= SWITCH_DEBOUNCE_TIME_MS && !g_switchHeldShort && !g_switchHeldLong) {
      g_currentPresetIndex = (g_currentPresetIndex + 1) % (sizeof(BULB_COMMANDS_PRESET) / sizeof(BULB_COMMANDS_PRESET[0]));
      sendUDPPacket(BULB_COMMANDS_PRESET[g_currentPresetIndex]);

      g_lastSwitchPressTime = millis();
      g_switchHeldShort = true;
      g_isOn = true;
    }
  }

  g_lastSwitchState = g_currentInputState.switchState;
}

static void handleMicInput() {

  if (!g_isOn) {
    return;
  }

  if (g_currentInputState.micDigitalValue == LOW) {
    g_micSampleCounter++;
    g_lastMicCheckTime = millis();
  } else if (millis() - g_lastMicCheckTime > MIC_SAMPLE_WINDOW_MS) {
    g_micSampleCounter = 0;
  }
    
  if (g_micSampleCounter >= MIC_NUM_SAMPLES_THRESHOLD) {
      flashLightBlocking();
  }
}

static void sendUDPPacket(const char* message) {
  udp.beginPacket(BULB_ADDRESS, BULB_PORT);
  udp.print(message);
  udp.endPacket();
}

static void flashLightBlocking() {

  for (int i = 0; i < 4; i++) {
    sendUDPPacket(BULB_COMMANDS_FLASHING[0]);
    delay(500);
    sendUDPPacket(BULB_COMMANDS_FLASHING[1]);
    delay(500);
  }

  sendUDPPacket(BULB_COMMANDS_PRESET[g_currentPresetIndex]);
}
