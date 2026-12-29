# Wemos #1 — Offline KWS Smart Home (WebSocket)

This is the FIRST hardware module of the PSoC Edge E84 Offline Keyword Spotting coursework.
It adapts the logic from [Lab_1_var3.ino](https://github.com/Lustonowa/MK/blob/main/Lab_1_var3.ino).

**Important:** this firmware runs on a **Wemos D1 mini / ESP8266**. It does NOT
recognize speech, flash PSoC, or control the other boards yet. For now,
`tools/ws_hub.py` replaces the future WebSocket server on PSoC; it allows
simulating the five results that PSoC will eventually send after inference.

## Hardware — match the original lab

| Signal | Wemos | ESP8266 GPIO | Notes |
| --- | --- | --- | --- |
| LED #1 | D4 | 2 | Built-in, **active LOW** by default |
| LED #2 | D5 | 14 | External LED + resistor to GND, active HIGH |
| LED #3 | D6 | 12 | External LED + resistor to GND, active HIGH |
| Button | D7 | 13 | Current default assumes original **external pull-down** and press HIGH |

No voltage above **3.3 V** may be connected directly to an ESP8266 GPIO.
For external LED #2/#3 use current limiting resistors (e.g., 220–330 Ω).

The original lab used `pinMode(D7, INPUT)`. Therefore, for a button wired
between 3.3 V and D7, use an external pull-down resistor (e.g., 10 kΩ from
D7 to GND). If your switch connects D7 to GND, change
`BUTTON_TO_GND_USE_PULLUP` in `include/hardware_config.h` to `true`.

If LED #1 is external and wired to GND rather than the on-board LED, change
`LED1_ACTIVE_LOW` to `false` in the same file.

## Step 1: open in VS Code + PlatformIO

1. Extract the archive and select **File → Open Folder → Wemos1_OfflineKWS_WebSocket**.
2. Check that PlatformIO detects `board = d1_mini`.
3. Duplicate `include/wifi_config.example.h` as **`include/wifi_config.h`**.
4. In that new file, set your **2.4 GHz** Wi-Fi SSID/password and your
   Windows PC's **LAN IPv4**, which you can find via `ipconfig` in PowerShell.
   Example: `192.168.1.100`. Do **not** use `127.0.0.1` as Wemos would connect
   to itself. Never paste your real password into chats, commits or screenshots.
5. Open a terminal in VS Code and run:

   ```powershell
   py -m pip install -r requirements.txt
   py tools/ws_hub.py
   ```

   If `py` is not available, try `python`. Keep this terminal running.
   Your computer and Wemos must be connected to the same LOCAL Wi-Fi network.
   The Wi-Fi router does not need an Internet connection once dependencies
   are installed.
6. Connect Wemos by USB and click **PlatformIO → Upload**. Do not select
   the PSoC COM port; Windows may assign a new COM port to Wemos.
7. Open Wemos **Serial Monitor at 115200** baud. A line like
   `[WiFi] Connected, Wemos IP: ...` should appear, followed by
   `[WS] Connected to local hub`. The PC terminal shows `[WS] Connected`.
8. In the **PC hub terminal**, type `ON` and press Enter. The first LED
   should light; the three LEDs should cycle. Try `MORE`, `LESS`, `OFF`, `STOP`.
9. You can also test the LED logic **without Wi-Fi** by typing command names
   into Wemos' Serial Monitor with newline `LF`; the physical D7 button cycles
   speed even without network connectivity.

> On Windows, allow the Python server through the firewall on **Private**
> networks if prompted. Do not open port 8765 to the public Internet. This
> prototype has no authentication and is intended only for a trusted LAN.

## Behavior

| Command | Action on Wemos #1 |
| --- | --- |
| ON | Start LED 1 → LED 2 → LED 3 sequence immediately |
| OFF | Stop animation and switch off all LEDs |
| MORE | Shorter interval, max speed 100 ms |
| LESS | Longer interval, min speed 1000 ms |
| STOP | Stop and turn off all LEDs (later PSoC broadcasts to all devices) |
| D7 button | Cycle 1000 → 500 → 200 → 100 → 1000 ms |

The voice-recognition engine is NOT in this project. Future PSoC inference will
translate English phrases to uppercase action identifiers, then send them over
the **same** local WebSocket protocol.

## WebSocket message contract

Command (future PSoC → Wemos #1, currently PC test hub → Wemos #1):

```json
{"type":"command","target":"wemos1","action":"MORE","id":1}
```

Confirmation/state (Wemos #1 → hub):

```json
{"type":"status","device":"wemos1","source":"websocket","running":true,"speed_ms":500,"active_led":0,"id":1}
```

The `target` can be `wemos1` or `all`; unrelated targets are ignored.
The `id` is a request correlation number, when provided. `active_led` is
`-1` when the animation is off, and 0/1/2 while it is running.

## Tests

The LED sequencing logic is separated from hardware and can be checked on
any computer with GCC/G++ (optional):

```bash
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_led_controller.cpp -o test_led_controller
./test_led_controller
```

**Not yet tested on physical Wemos or compiled in PlatformIO here.**
Run the first actual firmware build/upload on your Windows computer and send
the error log or first monitor output if anything fails.

