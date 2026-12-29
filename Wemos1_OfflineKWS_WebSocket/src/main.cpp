#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

#include "led_controller.h"
#include "hardware_config.h"

#if !__has_include("wifi_config.h")
  #error "Copy include/wifi_config.example.h to include/wifi_config.h and enter local network settings."
#else
  #include "wifi_config.h"
#endif

constexpr uint8_t LED1_PIN = D4;  // GPIO2, built-in LED (active LOW).
constexpr uint8_t LED2_PIN = D5;  // GPIO14, external LED through resistor.
constexpr uint8_t LED3_PIN = D6;  // GPIO12, external LED through resistor.
constexpr uint8_t BUTTON_PIN = D7;  // GPIO13.
constexpr uint32_t DEBOUNCE_MS = 50;

WebSocketsClient socketClient;
LedController leds;
bool lastRawPressed = false;
bool stablePressed = false;
uint32_t lastBounceMs = 0;
bool lastWifiConnected = false;
int8_t lastDrawnLed = -2;

void renderLeds() {
  const int8_t active = leds.activeLed();
  if (lastDrawnLed == active) return;
  lastDrawnLed = active;

  digitalWrite(LED1_PIN, (active == 0) == LED1_ACTIVE_LOW ? LOW : HIGH);
  digitalWrite(LED2_PIN, active == 1 ? HIGH : LOW);
  digitalWrite(LED3_PIN, active == 2 ? HIGH : LOW);
}

void sendStatus(const char* source, uint32_t requestId = 0) {
  JsonDocument doc;
  doc["type"] = "status";
  doc["device"] = "wemos1";
  doc["source"] = source;
  doc["running"] = leds.running();
  doc["speed_ms"] = leds.speedMs();
  doc["active_led"] = leds.activeLed();
  if (requestId != 0) doc["id"] = requestId;

  String payload;
  serializeJson(doc, payload);
  Serial.println(payload);
  if (WiFi.status() == WL_CONNECTED) socketClient.sendTXT(payload);
}

void onWebSocketEvent(WStype_t eventType, uint8_t* payload, size_t length) {
  switch (eventType) {
    case WStype_CONNECTED:
      Serial.println("[WS] Connected to local hub");
      sendStatus("boot");
      break;
    case WStype_DISCONNECTED:
      Serial.println("[WS] Disconnected; automatic retry enabled");
      break;
    case WStype_TEXT: {
      if (length > 256) {
        Serial.println("[WS] Ignored oversized message");
        return;
      }
      JsonDocument doc;
      DeserializationError err = deserializeJson(doc, payload, length);
      if (err) {
        Serial.println("[WS] Invalid JSON");
        return;
      }
      const char* type = doc["type"] | "";
      const char* target = doc["target"] | "";
      const char* action = doc["action"] | "";
      const uint32_t requestId = doc["id"] | 0u;
      if (strcmp(type, "command") != 0 ||
          (strcmp(target, "wemos1") != 0 && strcmp(target, "all") != 0)) return;

      const LedCommand cmd = parseLedCommand(action);
      if (!leds.apply(cmd, millis())) {
        Serial.println("[WS] Unknown action; ignored");
        return;
      }
      renderLeds();
      sendStatus("websocket", requestId);
      break;
    }
    default:
      break;
  }
}

void updateButton() {
  const bool rawPressed = BUTTON_TO_GND_USE_PULLUP
      ? (digitalRead(BUTTON_PIN) == LOW)
      : (digitalRead(BUTTON_PIN) == HIGH);
  const uint32_t now = millis();
  if (rawPressed != lastRawPressed) lastBounceMs = now;
  if (static_cast<uint32_t>(now - lastBounceMs) >= DEBOUNCE_MS &&
      rawPressed != stablePressed) {
    stablePressed = rawPressed;
    if (stablePressed) {
      leds.cycleSpeed(now);
      Serial.println("[BUTTON] Speed changed");
      sendStatus("button");
    }
  }
  lastRawPressed = rawPressed;
}

void updateSerialDebug() {
  // Test physical LEDs without network: enter ON/OFF/MORE/LESS/STOP in Serial Monitor.
  if (!Serial.available()) return;
  String action = Serial.readStringUntil('\n');
  action.trim();
  action.toUpperCase();
  const LedCommand cmd = parseLedCommand(action.c_str());
  if (cmd == LedCommand::INVALID) {
    Serial.println("Commands: ON OFF MORE LESS STOP");
    return;
  }
  leds.apply(cmd, millis());
  renderLeds();
  sendStatus("serial");
}

void setup() {
  // Set the initial output levels before enabling outputs (avoid LED glitches).
  digitalWrite(LED1_PIN, LED1_ACTIVE_LOW ? HIGH : LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);
  pinMode(BUTTON_PIN, BUTTON_TO_GND_USE_PULLUP ? INPUT_PULLUP : INPUT);
  renderLeds();

  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(200);
  Serial.println("\nOffline KWS | Wemos #1 | WebSocket client");
  Serial.println("Serial test commands: ON OFF MORE LESS STOP");

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);
  Serial.print("WS server: ws://");
  Serial.print(WS_SERVER_HOST);
  Serial.print(":");
  Serial.println(WS_SERVER_PORT);

  socketClient.begin(WS_SERVER_HOST, WS_SERVER_PORT, WS_SERVER_PATH);
  socketClient.onEvent(onWebSocketEvent);
  socketClient.setReconnectInterval(5000);
}

void loop() {
  const bool wifiConnected = WiFi.status() == WL_CONNECTED;
  if (wifiConnected && !lastWifiConnected) {
    Serial.print("[WiFi] Connected, Wemos IP: ");
    Serial.println(WiFi.localIP());
  } else if (!wifiConnected && lastWifiConnected) {
    Serial.println("[WiFi] Connection lost; LED control still works locally");
  }
  lastWifiConnected = wifiConnected;

  if (wifiConnected) socketClient.loop();
  updateButton();
  updateSerialDebug();
  leds.update(millis());
  renderLeds();
}

