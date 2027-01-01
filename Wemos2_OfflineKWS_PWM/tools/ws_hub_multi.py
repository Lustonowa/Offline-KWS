"""Local WebSocket test hub for BOTH Wemos boards (until PSoC takes over).

Start from Wemos #2 project root:
    py -m pip install -r requirements.txt
    py tools/ws_hub_multi.py

Commands: W1 ON, W1 MORE, W2 ON, W2 MORE, W2 LESS, ALL STOP, EXIT.
"""

import asyncio
import json

from websockets.asyncio.server import serve


HOST = "0.0.0.0"  # visible to devices on the same trusted local LAN
PORT = 8765
CLIENTS = {}  # websocket -> device identifier from status packets
VALID_ACTIONS = {"ON", "OFF", "MORE", "LESS", "STOP"}
TARGET_ALIASES = {
    "W1": "wemos1",
    "WEMOS1": "wemos1",
    "W2": "wemos2",
    "WEMOS2": "wemos2",
    "ESP32": "esp32",
    "ALL": "all",
}


async def on_client(ws):
    CLIENTS[ws] = None
    print(f"\n[WS] New connection from {ws.remote_address}", flush=True)
    try:
        async for raw in ws:
            try:
                message = json.loads(raw)
            except (json.JSONDecodeError, TypeError):
                print("[WS] Invalid JSON received", flush=True)
                continue
            if not isinstance(message, dict):
                continue

            if message.get("type") == "status":
                device = message.get("device")
                if device in ("wemos1", "wemos2", "esp32"):
                    CLIENTS[ws] = device
                if device == "wemos1":
                    print(
                        f"[W1] running={message.get('running')} "
                        f"speed={message.get('speed_ms')} ms "
                        f"LED={message.get('active_led')} "
                        f"source={message.get('source')}",
                        flush=True,
                    )
                elif device == "wemos2":
                    print(
                        f"[W2] on={message.get('led_on')} "
                        f"brightness={message.get('brightness')}% "
                        f"duty={message.get('pwm_duty')} "
                        f"source={message.get('source')}",
                        flush=True,
                    )
                elif device == "esp32":
                    print("[ESP32] connected", flush=True)
                else:
                    print(f"[WS] Unknown status: {message}", flush=True)
            else:
                print(f"[WS] Received: {message}", flush=True)
    finally:
        CLIENTS.pop(ws, None)
        print("[WS] Device disconnected", flush=True)


async def send_command(target, action, request_id):
    payload = json.dumps(
        {"type": "command", "target": target, "action": action, "id": request_id}
    )
    recipients = [
        ws
        for ws, known_device in tuple(CLIENTS.items())
        if target == "all" or known_device in (None, target)
    ]
    if not recipients:
        print(f"[WS] Device {target} is not connected", flush=True)
        return
    for ws in recipients:
        try:
            await ws.send(payload)
        except Exception as error:
            print(f"[WS] Send failed: {error}", flush=True)
    print(f"[SEND] {target}: {action} (id={request_id})", flush=True)


async def main():
    async with serve(on_client, HOST, PORT, max_size=2048):
        print(f"WebSocket multi-device hub running on port {PORT}")
        print("Local test tool ONLY, without voice recognition or authentication.")
        print("Commands: W1 ON | W1 MORE | W2 ON | W2 LESS | ALL STOP | EXIT")
        request_id = 1
        while True:
            try:
                line = (await asyncio.to_thread(input, "command> ")).strip().upper()
            except (EOFError, KeyboardInterrupt):
                break
            if line in ("EXIT", "QUIT"):
                break
            parts = line.split()
            if len(parts) != 2:
                print("Format: W1 ON / W2 MORE / ALL STOP", flush=True)
                continue
            target = TARGET_ALIASES.get(parts[0])
            action = parts[1]
            if target is None or action not in VALID_ACTIONS:
                print("Unknown target/action; use W1, W2, ALL and ON/OFF/MORE/LESS/STOP.")
                continue
            await send_command(target, action, request_id)
            request_id += 1


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nStopped")

