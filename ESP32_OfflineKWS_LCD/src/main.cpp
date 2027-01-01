#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

#include "wifi_config.h"

#define SDA_PIN 21
#define SCL_PIN 22

LiquidCrystal_I2C lcd(0x27, 16, 2);
WebSocketsClient webSocket;

bool webSocketStarted = false;
unsigned long lastWiFiAttempt = 0;

void displayLine(uint8_t row, const String& text) {
    lcd.setCursor(0, row);
    lcd.print("                ");
    lcd.setCursor(0, row);
    lcd.print(text.substring(0, 16));
}

void sendRegistration() {
    JsonDocument doc;

    doc["type"] = "status";
    doc["device"] = "esp32";

    String message;
    serializeJson(doc, message);

    webSocket.sendTXT(message);

    Serial.println("ESP32 registered");
}

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {

        case WStype_CONNECTED:
            Serial.println("WebSocket connected");

            displayLine(0, "WebSocket OK");
            displayLine(1, "ESP32 connected");

            sendRegistration();
            break;

        case WStype_DISCONNECTED:
            Serial.println("WebSocket disconnected");

            displayLine(0, "WebSocket");
            displayLine(1, "Disconnected");
            break;

        case WStype_TEXT: {
            JsonDocument doc;

            DeserializationError error =
                deserializeJson(doc, payload, length);

            if (error) {
                Serial.println("JSON parsing error");
                break;
            }

            const char* messageType = doc["type"] | "";

            if (strcmp(messageType, "command") == 0) {
                const char* target = doc["target"] | "all";
                const char* action = doc["action"] | "UNKNOWN";

                displayLine(0, String("Target: ") + target);
                displayLine(1, String("Action: ") + action);

                Serial.print("Target: ");
                Serial.println(target);

                Serial.print("Action: ");
                Serial.println(action);
            }

            break;
        }

        default:
            break;
    }
}

void setup() {
    Serial.begin(115200);

    Wire.begin(SDA_PIN, SCL_PIN);

    lcd.init();
    lcd.backlight();

    displayLine(0, "Offline-KWS");
    displayLine(1, "Connecting WiFi");

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.println("Connecting to WiFi...");
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {

        if (!webSocketStarted) {
            Serial.println("WiFi connected");
            Serial.print("ESP32 IP: ");
            Serial.println(WiFi.localIP());

            displayLine(0, "WiFi connected");
            displayLine(1, WiFi.localIP().toString());

            webSocket.begin(
                WS_SERVER_HOST,
                WS_SERVER_PORT,
                WS_SERVER_PATH
            );

            webSocket.onEvent(webSocketEvent);
            webSocket.setReconnectInterval(5000);

            webSocketStarted = true;
        }

        webSocket.loop();

    } else {
        if (millis() - lastWiFiAttempt >= 10000) {
            lastWiFiAttempt = millis();

            Serial.println("Reconnecting WiFi...");
            WiFi.reconnect();
        }
    }
}