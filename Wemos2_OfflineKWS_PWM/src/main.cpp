#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

#include "brightness_logic.h"

#if !__has_include("wifi_config.h")
  #error "Copy include/wifi_config.example.h to include/wifi_config.h and fill in the Wi-Fi details."
#else
  #include "wifi_config.h"
#endif

constexpr uint8_t LED_PIN = D6; // GPIO12, active HIGH external blue LED.
constexpr uint32_t WS_RECONNECT_MS = 5000;

WebSocketsClient webSocket;
BrightnessController light;
bool wasWiFiConnected = false;
uint16_t lastDuty = 0xFFFF;

void updateLed() {
  const uint16_t duty = light.duty1023();
  if (duty == lastDuty) return;
  lastDuty = duty;
  // D7 -> current limiting resistor -> LED -> GND.
  analogWrite(LED_PIN, duty);
}

void sendStatus(const char* source, uint32_t requestId = 0) {
  JsonDocument doc;
  doc["type"] = "status";
  doc["device"] = "wemos2";
  doc["source"] = source;
  doc["led_on"] = light.isOn();
  doc["brightness"] = light.brightnessPercent();
  doc["pwm_duty"] = light.duty1023();
  if (requestId != 0) doc["id"] = requestId;

  String message;
  serializeJson(doc, message);
  Serial.println(message);
  if (WiFi.status() == WL_CONNECTED) webSocket.sendTXT(message);
}

void onWebSocketEvent(WStype_t event, uint8_t* payload, size_t length) {
  switch (event) {
    case WStype_CONNECTED:
      Serial.println("[WS] Connected to local hub");
      sendStatus("connect");
      break;
    case WStype_DISCONNECTED:
      Serial.println("[WS] Disconnected; retrying automatically");
      break;
    case WStype_TEXT: {
      if (length > 256) {
        Serial.println("[WS] Message too long; ignored");
        return;
      }
      JsonDocument doc;
      DeserializationError err = deserializeJson(doc, payload, length);
      if (err) {
        Serial.println("[WS] Invalid JSON; ignored");
        return;
      }
      const char* type = doc["type"] | "";
      const char* target = doc["target"] | "";
      const char* action = doc["action"] | "";
      const uint32_t requestId = doc["id"] | 0u;
      if (strcmp(type, "command") != 0 ||
          (strcmp(target, "wemos2") != 0 && strcmp(target, "all") != 0))
        return;

      if (!light.apply(parseLightCommand(action))) {
        Serial.println("[WS] Unknown command; ignored");
        return;
      }
      updateLed();
      sendStatus("websocket", requestId);
      break;
    }
    default:
      break;
  }
}

void readSerialDebug() {
  if (!Serial.available()) return;
  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toUpperCase();

  if (!light.apply(parseLightCommand(command.c_str()))) {
    Serial.println("Commands: ON OFF MORE LESS STOP");
    return;
  }
  updateLed();
  sendStatus("serial");
}

void setup() {
  digitalWrite(LED_PIN, LOW);
  pinMode(LED_PIN, OUTPUT);
  analogWriteRange(1023); // Arduino ESP8266 core 3.x default is 0..255.
  analogWriteFreq(1000);
  updateLed();

  Serial.begin(115200);
  Serial.setTimeout(50);
  delay(200);
  Serial.println();
  Serial.println("Offline KWS | Wemos #2 | D7 PWM | WebSocket client");
  Serial.println("Serial test: ON OFF MORE LESS STOP");
  sendStatus("boot");

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting Wi-Fi: ");
  Serial.println(WIFI_SSID);
  Serial.print("WS server: ws://");
  Serial.print(WS_SERVER_HOST);
  Serial.print(":");
  Serial.println(WS_SERVER_PORT);

  webSocket.begin(WS_SERVER_HOST, WS_SERVER_PORT, WS_SERVER_PATH);
  webSocket.onEvent(onWebSocketEvent);
  webSocket.setReconnectInterval(WS_RECONNECT_MS);
}

void loop() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasWiFiConnected) {
    Serial.print("[WiFi] Connected, Wemos #2 IP: ");
    Serial.println(WiFi.localIP());
  } else if (!connected && wasWiFiConnected) {
    Serial.println("[WiFi] Lost connection; LED can still be controlled by Serial");
  }
  wasWiFiConnected = connected;

  if (connected) webSocket.loop();
  readSerialDebug();
  updateLed();
}

