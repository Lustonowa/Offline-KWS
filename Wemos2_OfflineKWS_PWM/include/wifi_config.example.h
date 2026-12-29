#pragma once

#include <stdint.h>

// Copy to wifi_config.h and enter your own Wi-Fi settings there.
// Never publish your actual network password.
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";

// This is the Windows PC IPv4 previously reported by the user.
// It is NOT the final PSoC IP, and may change after reconnecting.
constexpr char WS_SERVER_HOST[] = "192.168.0.111";
constexpr uint16_t WS_SERVER_PORT = 8765;
constexpr char WS_SERVER_PATH[] = "/";

