/*
 * He thong giam sat ro ri nuoc
 * Tran Tan Tai
 * 
 * Chuc nang chinh:
 * - Phat hien ro ri truc tiep tai 4 zone
 * - Phat hien ro ri an qua phan tich luu luong
 * - Dieu khien van tu dong
 * - Truyen du lieu qua MQTT
 * - Dieu khien tu xa qua web
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>

// ---
// PIN DEFINITIONS
// ---
const int ZONE_PINS[4] = {32, 33, 25, 26};  // Water sensors (DIP switch simulation)
const int FLOW_PIN     = 34;                 // Flow meter (Potentiometer simulation)
const int RELAY_PIN    = 16;                 // Main valve relay
const int BUZZER_PIN   = 17;                 // Alarm buzzer
const int LED_NORMAL   = 2;                  // Green LED - System OK
const int LED_DIRECT   = 4;                  // Red LED - Direct leak
const int LED_HIDDEN   = 5;                  // Yellow LED - Hidden leak

// ---
// CONFIGURABLE THRESHOLDS (can be changed via MQTT)
// ---
struct Config {
  int hiddenThreshold     = 900;      // ADC threshold (~22%) for hidden leak
  int hiddenConfirmMs     = 15000;    // Time to confirm hidden leak (ms)
  int directConfirmMs     = 3000;     // Time to confirm direct leak (ms)
  int buzzerInterval      = 250;      // Buzzer beep interval (ms)
  int publishInterval     = 1000;     // MQTT publish interval (ms)
  bool buzzerEnabled      = true;     // Enable/disable buzzer
  bool autoShutoff        = true;     // Auto shutoff valve on leak
  int flowSmoothingSamples = 5;       // Number of samples for flow smoothing
} config;

// ---
// WIFI & MQTT CONFIGURATION
// ---
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

const char* MQTT_HOST = "broker.emqx.io";
const int   MQTT_PORT = 1883;

// MQTT Topics
const char* TOPIC_DATA     = "wokwi-waterleak-tantai/data";      // Sensor data
const char* TOPIC_STATUS   = "wokwi-waterleak-tantai/status";    // System status
const char* TOPIC_COMMAND  = "wokwi-waterleak-tantai/command";   // Commands from web
const char* TOPIC_CONFIG   = "wokwi-waterleak-tantai/config";    // Configuration
const char* TOPIC_EVENT    = "wokwi-waterleak-tantai/event";     // Events/alerts

// Legacy topics for backward compatibility
const char* MQTT_TOPIC_PUB = "wokwi-waterleak-tantai/pub";
const char* MQTT_TOPIC_SUB = "wokwi-waterleak-tantai/sub";

WiFiClient espClient;
PubSubClient mqtt(espClient);
Preferences preferences;

// ---
// SYSTEM STATE
// ---
struct SystemState {
  // Zone states
  bool zoneWet[4]       = {false, false, false, false};
  bool zonePrevWet[4]   = {false, false, false, false};
  
  // Leak detection
  bool directLeak       = false;
  bool hiddenLeak       = false;
  bool alarmActive      = false;
  
  // Valve state
  bool valveShut        = false;
  bool manualOverride   = false;
  
  // Timers
  unsigned long directSince  = 0;
  unsigned long hiddenSince  = 0;
  unsigned long lastBeepMs   = 0;
  unsigned long lastPublish  = 0;
  unsigned long lastStatusPublish = 0;
  unsigned long lastWifiCheck = 0;
  
  // Flow smoothing
  int flowReadings[10];
  int flowIndex         = 0;
  int flowSmoothed      = 0;
  
  // Statistics
  unsigned long bootTime      = 0;
  unsigned long totalLeakEvents = 0;
  unsigned long lastLeakTime    = 0;
  int wifiReconnects          = 0;
  int mqttReconnects          = 0;
  
  // Buzzer state
  bool beepState        = false;
  bool buzzerMuted      = false;
} state;

// ---
// FUNCTION DECLARATIONS
// ---
void connectWiFi();
void connectMQTT();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void handleCommand(JsonDocument& doc);
void handleConfig(JsonDocument& doc);
void readZones();
void readFlow();
void detectLeaks();
void actuateOutputs();
void updateLEDs();
void updateBuzzer();
void updateValve();
void publishData();
void publishStatus();
void publishEvent(const char* eventType, const char* message);
void logStatus();
String getUptimeString();
int smoothFlow(int newValue);

// ---
// SETUP
// ---
void setup() {
  Serial.begin(115200);
  delay(100);
  
  Serial.println();
  Serial.println();
  Serial.println("He thong giam sat ro ri nuoc - Dang khoi dong...");
  
  // Initialize pins
  for (int i = 0; i < 4; i++) {
    pinMode(ZONE_PINS[i], INPUT_PULLUP);
  }
  
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_NORMAL, OUTPUT);
  pinMode(LED_DIRECT, OUTPUT);
  pinMode(LED_HIDDEN, OUTPUT);
  
  // Initial states
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_NORMAL, HIGH);  // Green ON = system starting
  digitalWrite(LED_DIRECT, LOW);
  digitalWrite(LED_HIDDEN, LOW);
  
  // Initialize flow smoothing array
  for (int i = 0; i < 10; i++) {
    state.flowReadings[i] = 0;
  }
  
  // Load saved config
  preferences.begin("waterleak", true);
  config.hiddenThreshold = preferences.getInt("hiddenThr", 900);
  config.hiddenConfirmMs = preferences.getInt("hiddenMs", 15000);
  config.directConfirmMs = preferences.getInt("directMs", 3000);
  config.buzzerEnabled = preferences.getBool("buzzerEn", true);
  config.autoShutoff = preferences.getBool("autoShut", true);
  state.totalLeakEvents = preferences.getULong("leakCount", 0);
  preferences.end();
  
  Serial.println("[CONFIG] Loaded saved configuration");
  
  // Connect to network
  connectWiFi();
  connectMQTT();
  
  // Record boot time
  state.bootTime = millis();
  
  // Startup complete
  Serial.println();
  Serial.println("He thong da san sang - Dang giam sat...");
  Serial.println();
  
  // Publish startup event
  publishEvent("startup", "System initialized successfully");
  publishStatus();
  
  // Blink LEDs to indicate ready
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_NORMAL, LOW);
    digitalWrite(LED_DIRECT, HIGH);
    digitalWrite(LED_HIDDEN, HIGH);
    delay(100);
    digitalWrite(LED_NORMAL, HIGH);
    digitalWrite(LED_DIRECT, LOW);
    digitalWrite(LED_HIDDEN, LOW);
    delay(100);
  }
}

// ---
// MAIN LOOP
// ---
void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - state.lastWifiCheck > 5000) {
      state.lastWifiCheck = millis();
      Serial.println("[WIFI] Connection lost, reconnecting...");
      connectWiFi();
    }
  }
  
  // Check MQTT connection
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();
  
  // Read sensors
  readZones();
  readFlow();
  
  // Detect leaks
  detectLeaks();
  
  // Control outputs
  actuateOutputs();
  
  // Publish data periodically
  if (millis() - state.lastPublish >= config.publishInterval) {
    publishData();
    state.lastPublish = millis();
  }
  
  // Publish status every 30 seconds
  if (millis() - state.lastStatusPublish >= 30000) {
    publishStatus();
    state.lastStatusPublish = millis();
  }
  
  // Log to serial
  logStatus();
  
  delay(50);  // 20Hz loop rate
}

// ---
// WIFI CONNECTION
// ---
void connectWiFi() {
  Serial.print("[WIFI] Connecting to ");
  Serial.print(WIFI_SSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(250);
    Serial.print(".");
    attempts++;
    
    // Blink LED while connecting
    digitalWrite(LED_NORMAL, !digitalRead(LED_NORMAL));
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    state.wifiReconnects++;
    Serial.println();
    Serial.println("[WIFI] ✓ Connected!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    digitalWrite(LED_NORMAL, HIGH);
  } else {
    Serial.println();
    Serial.println("[WIFI] ✗ Connection failed!");
    digitalWrite(LED_NORMAL, LOW);
  }
}

// ---
// MQTT CONNECTION
// ---
void connectMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);
  
  Serial.print("[MQTT] Connecting to broker");
  
  int attempts = 0;
  while (!mqtt.connected() && attempts < 10) {
    String clientId = "esp32-waterleak-" + String(random(0xffff), HEX);
    
    if (mqtt.connect(clientId.c_str())) {
      state.mqttReconnects++;
      Serial.println(" ✓ Connected!");
      
      // Subscribe to all control topics
      mqtt.subscribe(TOPIC_COMMAND);
      mqtt.subscribe(TOPIC_CONFIG);
      mqtt.subscribe(MQTT_TOPIC_SUB);  // Legacy
      
      Serial.println("[MQTT] Subscribed to command topics");
    } else {
      Serial.print(".");
      delay(500);
      attempts++;
    }
  }
  
  if (!mqtt.connected()) {
    Serial.println(" ✗ Failed!");
  }
}

// ---
// MQTT CALLBACK
// ---
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("[MQTT] Message on topic: ");
  Serial.println(topic);
  
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload, length);
  
  if (err) {
    Serial.print("[MQTT] JSON parse error: ");
    Serial.println(err.c_str());
    return;
  }
  
  String topicStr = String(topic);
  
  if (topicStr == TOPIC_COMMAND || topicStr == MQTT_TOPIC_SUB) {
    handleCommand(doc);
  } else if (topicStr == TOPIC_CONFIG) {
    handleConfig(doc);
  }
}

// ---
// COMMAND HANDLER
// ---
void handleCommand(JsonDocument& doc) {
  // Acknowledge alarm (mute buzzer)
  if (doc.containsKey("ack") && doc["ack"] == true) {
    state.buzzerMuted = true;
    state.beepState = false;
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("[CMD] Alarm acknowledged - buzzer muted");
    publishEvent("command", "Alarm acknowledged");
  }
  
  // Manual valve control
  if (doc.containsKey("valve")) {
    const char* valveCmd = doc["valve"];
    if (strcmp(valveCmd, "open") == 0) {
      state.manualOverride = true;
      state.valveShut = false;
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("[CMD] Manual valve OPEN");
      publishEvent("command", "Valve manually opened");
    } else if (strcmp(valveCmd, "close") == 0) {
      state.manualOverride = true;
      state.valveShut = true;
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("[CMD] Manual valve CLOSE");
      publishEvent("command", "Valve manually closed");
    } else if (strcmp(valveCmd, "auto") == 0) {
      state.manualOverride = false;
      Serial.println("[CMD] Valve mode: AUTO");
      publishEvent("command", "Valve set to auto mode");
    }
  }
  
  // Reset alarm
  if (doc.containsKey("reset") && doc["reset"] == true) {
    state.directLeak = false;
    state.hiddenLeak = false;
    state.alarmActive = false;
    state.buzzerMuted = false;
    state.manualOverride = false;
    state.directSince = 0;
    state.hiddenSince = 0;
    Serial.println("[CMD] System RESET");
    publishEvent("command", "System reset");
  }
  
  // Test mode
  if (doc.containsKey("test")) {
    const char* testCmd = doc["test"];
    if (strcmp(testCmd, "buzzer") == 0) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(500);
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("[CMD] Buzzer test");
    } else if (strcmp(testCmd, "leds") == 0) {
      for (int i = 0; i < 3; i++) {
        digitalWrite(LED_NORMAL, HIGH); delay(200);
        digitalWrite(LED_NORMAL, LOW);
        digitalWrite(LED_DIRECT, HIGH); delay(200);
        digitalWrite(LED_DIRECT, LOW);
        digitalWrite(LED_HIDDEN, HIGH); delay(200);
        digitalWrite(LED_HIDDEN, LOW);
      }
      Serial.println("[CMD] LED test");
    } else if (strcmp(testCmd, "valve") == 0) {
      digitalWrite(RELAY_PIN, HIGH);
      delay(1000);
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("[CMD] Valve test");
    }
    publishEvent("command", "Test executed");
  }
}

// ---
// CONFIG HANDLER
// ---
void handleConfig(JsonDocument& doc) {
  bool changed = false;
  
  if (doc.containsKey("hiddenThreshold")) {
    config.hiddenThreshold = doc["hiddenThreshold"];
    changed = true;
  }
  if (doc.containsKey("hiddenConfirmMs")) {
    config.hiddenConfirmMs = doc["hiddenConfirmMs"];
    changed = true;
  }
  if (doc.containsKey("directConfirmMs")) {
    config.directConfirmMs = doc["directConfirmMs"];
    changed = true;
  }
  if (doc.containsKey("buzzerEnabled")) {
    config.buzzerEnabled = doc["buzzerEnabled"];
    changed = true;
  }
  if (doc.containsKey("autoShutoff")) {
    config.autoShutoff = doc["autoShutoff"];
    changed = true;
  }
  if (doc.containsKey("publishInterval")) {
    config.publishInterval = doc["publishInterval"];
    changed = true;
  }
  
  if (changed) {
    // Save to NVS
    preferences.begin("waterleak", false);
    preferences.putInt("hiddenThr", config.hiddenThreshold);
    preferences.putInt("hiddenMs", config.hiddenConfirmMs);
    preferences.putInt("directMs", config.directConfirmMs);
    preferences.putBool("buzzerEn", config.buzzerEnabled);
    preferences.putBool("autoShut", config.autoShutoff);
    preferences.end();
    
    Serial.println("[CONFIG] Configuration updated and saved");
    publishEvent("config", "Configuration updated");
    publishStatus();
  }
}

// ---
// SENSOR READING
// ---
void readZones() {
  for (int i = 0; i < 4; i++) {
    state.zonePrevWet[i] = state.zoneWet[i];
    state.zoneWet[i] = (digitalRead(ZONE_PINS[i]) == LOW);
    
    // Detect zone state changes
    if (state.zoneWet[i] != state.zonePrevWet[i]) {
      char msg[64];
      snprintf(msg, sizeof(msg), "Zone %d: %s", i + 1, state.zoneWet[i] ? "WET" : "DRY");
      publishEvent("zone_change", msg);
    }
  }
}

void readFlow() {
  int rawValue = analogRead(FLOW_PIN);
  state.flowSmoothed = smoothFlow(rawValue);
}

int smoothFlow(int newValue) {
  state.flowReadings[state.flowIndex] = newValue;
  state.flowIndex = (state.flowIndex + 1) % config.flowSmoothingSamples;
  
  long sum = 0;
  for (int i = 0; i < config.flowSmoothingSamples; i++) {
    sum += state.flowReadings[i];
  }
  return sum / config.flowSmoothingSamples;
}

// ---
// LEAK DETECTION
// ---
void detectLeaks() {
  bool prevDirectLeak = state.directLeak;
  bool prevHiddenLeak = state.hiddenLeak;
  
  // Direct leak detection
  bool anyWet = false;
  for (int i = 0; i < 4; i++) {
    if (state.zoneWet[i]) anyWet = true;
  }
  
  if (anyWet) {
    if (state.directSince == 0) state.directSince = millis();
    if (millis() - state.directSince >= config.directConfirmMs) {
      state.directLeak = true;
    }
  } else {
    state.directSince = 0;
    state.directLeak = false;
  }
  
  // Hidden leak detection
  bool allDry = !anyWet;
  
  if (allDry && state.flowSmoothed > config.hiddenThreshold) {
    if (state.hiddenSince == 0) state.hiddenSince = millis();
    if (millis() - state.hiddenSince >= config.hiddenConfirmMs) {
      state.hiddenLeak = true;
    }
  } else {
    state.hiddenSince = 0;
    if (!state.directLeak) {
      state.hiddenLeak = false;
    }
  }
  
  // Update alarm state
  state.alarmActive = state.directLeak || state.hiddenLeak;
  
  // Log new leak events
  if (state.directLeak && !prevDirectLeak) {
    state.totalLeakEvents++;
    state.lastLeakTime = millis();
    preferences.begin("waterleak", false);
    preferences.putULong("leakCount", state.totalLeakEvents);
    preferences.end();
    publishEvent("leak_detected", "Direct leak confirmed!");
    Serial.println("[ALERT] ⚠️ DIRECT LEAK DETECTED!");
  }
  
  if (state.hiddenLeak && !prevHiddenLeak) {
    state.totalLeakEvents++;
    state.lastLeakTime = millis();
    preferences.begin("waterleak", false);
    preferences.putULong("leakCount", state.totalLeakEvents);
    preferences.end();
    publishEvent("leak_detected", "Hidden leak confirmed!");
    Serial.println("[ALERT] ⚠️ HIDDEN LEAK DETECTED!");
  }
  
  // Log leak cleared
  if (!state.directLeak && prevDirectLeak) {
    publishEvent("leak_cleared", "Direct leak cleared");
    Serial.println("[INFO] Direct leak cleared");
  }
  
  if (!state.hiddenLeak && prevHiddenLeak) {
    publishEvent("leak_cleared", "Hidden leak cleared");
    Serial.println("[INFO] Hidden leak cleared");
  }
}

// ---
// OUTPUT CONTROL
// ---
void actuateOutputs() {
  updateLEDs();
  updateBuzzer();
  updateValve();
}

void updateLEDs() {
  digitalWrite(LED_NORMAL, !state.alarmActive);
  digitalWrite(LED_DIRECT, state.directLeak);
  digitalWrite(LED_HIDDEN, state.hiddenLeak);
}

void updateBuzzer() {
  if (state.alarmActive && config.buzzerEnabled && !state.buzzerMuted) {
    if (millis() - state.lastBeepMs > config.buzzerInterval) {
      state.beepState = !state.beepState;
      digitalWrite(BUZZER_PIN, state.beepState);
      state.lastBeepMs = millis();
    }
  } else {
    state.beepState = false;
    digitalWrite(BUZZER_PIN, LOW);
  }
  
  // Auto unmute after alarm clears
  if (!state.alarmActive) {
    state.buzzerMuted = false;
  }
}

void updateValve() {
  if (state.manualOverride) {
    return;  // Manual control active
  }
  
  if (config.autoShutoff) {
    bool shouldShut = false;
    
    if (state.directLeak && state.directSince > 0 && 
        millis() - state.directSince >= config.directConfirmMs) {
      shouldShut = true;
    }
    
    if (state.hiddenLeak) {
      shouldShut = true;
    }
    
    state.valveShut = shouldShut;
    digitalWrite(RELAY_PIN, shouldShut ? HIGH : LOW);
  }
}

// ---
// MQTT PUBLISHING
// ---
void publishData() {
  if (!mqtt.connected()) return;
  
  int flowPct = (int)(state.flowSmoothed / 4095.0 * 100.0);
  
  StaticJsonDocument<384> doc;
  
  // Zone data
  JsonArray zones = doc.createNestedArray("zones");
  for (int i = 0; i < 4; i++) {
    zones.add(state.zoneWet[i] ? 1 : 0);
  }
  
  // Leak status
  doc["directLeak"] = state.directLeak;
  doc["hiddenLeak"] = state.hiddenLeak;
  doc["alarmActive"] = state.alarmActive;
  
  // Flow data
  doc["flowPct"] = flowPct;
  doc["flowRaw"] = state.flowSmoothed;
  
  // Valve status
  doc["relayShut"] = state.valveShut;
  doc["manualMode"] = state.manualOverride;
  
  // System info
  doc["buzzerMuted"] = state.buzzerMuted;
  doc["uptime"] = (millis() - state.bootTime) / 1000;
  doc["rssi"] = WiFi.RSSI();
  
  // Timing info for hidden leak progress
  if (state.hiddenSince > 0 && !state.hiddenLeak) {
    doc["hiddenProgress"] = (int)((millis() - state.hiddenSince) * 100 / config.hiddenConfirmMs);
  } else {
    doc["hiddenProgress"] = state.hiddenLeak ? 100 : 0;
  }
  
  char buffer[384];
  size_t len = serializeJson(doc, buffer);
  
  mqtt.publish(TOPIC_DATA, buffer, len);
  mqtt.publish(MQTT_TOPIC_PUB, buffer, len);  // Legacy topic
}

void publishStatus() {
  if (!mqtt.connected()) return;
  
  StaticJsonDocument<256> doc;
  
  doc["version"] = "2.0";
  doc["uptime"] = getUptimeString();
  doc["uptimeSec"] = (millis() - state.bootTime) / 1000;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["rssi"] = WiFi.RSSI();
  doc["ip"] = WiFi.localIP().toString();
  doc["wifiReconnects"] = state.wifiReconnects;
  doc["mqttReconnects"] = state.mqttReconnects;
  doc["totalLeakEvents"] = state.totalLeakEvents;
  
  // Current config
  JsonObject cfg = doc.createNestedObject("config");
  cfg["hiddenThreshold"] = config.hiddenThreshold;
  cfg["hiddenConfirmMs"] = config.hiddenConfirmMs;
  cfg["directConfirmMs"] = config.directConfirmMs;
  cfg["buzzerEnabled"] = config.buzzerEnabled;
  cfg["autoShutoff"] = config.autoShutoff;
  
  char buffer[256];
  size_t len = serializeJson(doc, buffer);
  
  mqtt.publish(TOPIC_STATUS, buffer, len);
}

void publishEvent(const char* eventType, const char* message) {
  if (!mqtt.connected()) return;
  
  StaticJsonDocument<192> doc;
  doc["type"] = eventType;
  doc["message"] = message;
  doc["timestamp"] = (millis() - state.bootTime) / 1000;
  
  char buffer[192];
  size_t len = serializeJson(doc, buffer);
  
  mqtt.publish(TOPIC_EVENT, buffer, len);
}

// ---
// UTILITY FUNCTIONS
// ---
String getUptimeString() {
  unsigned long sec = (millis() - state.bootTime) / 1000;
  unsigned long min = sec / 60;
  unsigned long hr = min / 60;
  unsigned long day = hr / 24;
  
  char buf[32];
  if (day > 0) {
    snprintf(buf, sizeof(buf), "%lud %02lu:%02lu:%02lu", day, hr % 24, min % 60, sec % 60);
  } else {
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", hr, min % 60, sec % 60);
  }
  return String(buf);
}

void logStatus() {
  static unsigned long lastLog = 0;
  if (millis() - lastLog < 2000) return;  // Log every 2 seconds
  lastLog = millis();
  
  int flowPct = (int)(state.flowSmoothed / 4095.0 * 100.0);
  
  Serial.print("[DATA] Zones: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(state.zoneWet[i] ? "█" : "░");
  }
  Serial.print(" | Flow: ");
  Serial.print(flowPct);
  Serial.print("% | Direct: ");
  Serial.print(state.directLeak ? "YES" : "no");
  Serial.print(" | Hidden: ");
  Serial.print(state.hiddenLeak ? "YES" : "no");
  Serial.print(" | Valve: ");
  Serial.print(state.valveShut ? "SHUT" : "OPEN");
  Serial.print(" | RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
}
