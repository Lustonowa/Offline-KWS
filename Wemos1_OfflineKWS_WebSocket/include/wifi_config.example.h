#pragma once

// Copy this file as wifi_config.h (same folder) and enter YOUR values.
// Do not commit wifi_config.h or publish your Wi-Fi password.
constexpr char WIFI_SSID[] = "YOUR_2_4_GHZ_WIFI_NAME";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// IPv4 address of your Windows PC, NOT 127.0.0.1 and NOT the PSoC address yet.
// Find it with 'ipconfig' on Windows under your active Wi-Fi/Ethernet adapter.
constexpr char WS_SERVER_HOST[] = "192.168.1.100";
constexpr uint16_t WS_SERVER_PORT = 8765;
constexpr char WS_SERVER_PATH[] = "/";

