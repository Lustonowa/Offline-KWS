# Wemos #2 — Smart Light with PWM (Offline KWS, stage 2)

Second Wemos D1 mini / ESP8266 for the Offline Keyword Spotting course project.
It uses the same WebSocket JSON protocol as the already-working Wemos #1.

## Confirmed wiring

User confirmed: D7 -> current-limiting resistor -> blue LED -> GND.
Pin D7 is GPIO13. This LED is active HIGH; PWM duty 0 is off.

Never connect an LED without a series resistor. Do not connect a 5V logic
signal directly to the ESP8266 GPIO.

## Commands

| Action | Result |
|---|---|
| ON | Switch on at saved brightness (initially 50%) |
| OFF | Switch off, remembering brightness |
| MORE | Increase brightness by 10%, maximum 100% |
| LESS | Decrease brightness by 10%, minimum 10% |
| STOP | Switch off, for future system-wide stop |

MORE and LESS do not turn the LED on automatically. Send ON first.
On this individual Wemos, OFF and STOP have the same physical result.
Later the PSoC will send STOP to all clients simultaneously.

## Configure and upload

1. Extract the archive and open the Wemos2_OfflineKWS_PWM folder in VS Code.
2. Copy include/wifi_config.example.h to include/wifi_config.h.
3. Enter your own local 2.4GHz Wi-Fi SSID and password in the NEW file.
4. Check WS_SERVER_HOST. The initial value (192.168.0.111) is your
   previously reported Windows Ethernet IPv4. Recheck using ipconfig if needed.
5. **Unplug Wemos #1 while uploading to Wemos #2**, or explicitly select
   the COM port for Wemos #2. Upload overwrites existing firmware on a board.
6. In PlatformIO choose Build, then Upload.
7. Open Serial Monitor at 115200 baud. It will show Wi-Fi and WebSocket state.
8. If Wi-Fi is unavailable, type ON, MORE, LESS, OFF, STOP directly into
   Serial Monitor, one command per line with LF line ending.

## Test both Wemos together

1. Stop the previous Wemos #1 Python hub (Ctrl+C) because port 8765 cannot
   be owned by two different programs simultaneously.
2. Open a NEW VS Code terminal from the Wemos2_OfflineKWS_PWM project root.
3. Install Python dependency if not already installed:

       py -m pip install -r requirements.txt

4. Start the shared test hub:

       py tools/ws_hub_multi.py

5. Keep both Wemos devices powered. They automatically reconnect to the
   same PC server (WS_SERVER_HOST / port 8765). No new firmware is needed
   for Wemos #1.
6. Type the following into the Python hub terminal:

       W1 ON
       W1 MORE
       W2 ON
       W2 MORE
       W2 LESS
       ALL STOP

The hub will print state messages from Wemos #1 and #2. In ALL STOP, the
first Wemos stops its animation and the second turns off the blue LED.

The PC (over Ethernet) and both boards (over Wi-Fi) must be in the same
LAN. Internet is not needed after installing packages. If Windows Firewall
asks, allow Python only on Private networks. Do not forward port 8765 to the
Internet: this testing server has no authentication.

## Protocol

Command JSON sent to Wemos #2:

    {"type":"command","target":"wemos2","action":"MORE","id":2}

Status JSON returned by Wemos #2:

    {"type":"status","device":"wemos2","source":"websocket","led_on":true,"brightness":60,"pwm_duty":614,"id":2}

The device also listens to the target "all" for shared commands.

The future PSoC Edge E84 firmware will replace this temporary PC test
hub and provide the Wi-Fi access point, WebSocket server and offline
voice recognition. This project itself does not recognize audio.

## Test status

The independent brightness logic and PC WebSocket hub can be tested on
a development computer. The actual PlatformIO firmware build, USB upload
and physical LED operation must be verified on your Windows PC.

