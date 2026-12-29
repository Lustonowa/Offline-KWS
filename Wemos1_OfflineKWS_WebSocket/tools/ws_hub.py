"""Temporary offline WebSocket hub for testing Wemos #1 before PSoC firmware.

Run on a computer connected to the SAME local Wi-Fi as Wemos:
    python -m pip install -r requirements.txt
    python tools/ws_hub.py

Type ON, OFF, MORE, LESS, STOP to send a command from the computer.
"""

import asyncio
import json

from websockets.asyncio.server import serve


CLIENTS = set()
PORT = 8765
HOST = "0.0.0.0"  # reachable by devices on the local network


async def on_client(websocket):
    CLIENTS.add(websocket)
    print(f"\n[WS] Connected: {websocket.remote_address}", flush=True)
    try:
        async for raw in websocket:
            try:
                msg = json.loads(raw)
            except (json.JSONDecodeError, TypeError):
                print(f"[WS] Non-JSON payload: {str(raw)[:100]}", flush=True)
                continue
            if not isinstance(msg, dict):
                print("[WS] Ignoring non-object JSON message", flush=True)
                continue
            if msg.get("type") == "status":
                print(
                    f"[Wemos] running={msg.get('running')} "
                    f"speed={msg.get('speed_ms')} ms "
                    f"active_led={msg.get('active_led')} "
                    f"source={msg.get('source')}",
                    flush=True,
                )
            else:
                print(f"[WS] Received: {msg}", flush=True)
    finally:
        CLIENTS.discard(websocket)
        print("[WS] Client disconnected", flush=True)


async def send_command(action, request_id):
    msg = json.dumps(
        {"type": "command", "target": "wemos1", "action": action, "id": request_id}
    )
    if not CLIENTS:
        print("[WS] No devices connected. Check Wi-Fi, PC IP, and firewall.", flush=True)
        return
    for client in tuple(CLIENTS):
        try:
            await client.send(msg)
        except Exception as error:
            print(f"[WS] Send failed: {error}", flush=True)


async def main():
    async with serve(on_client, HOST, PORT, max_size=2048):
        print(f"Temporary WebSocket hub listening on port {PORT}.")
        print("This program works locally; it is NOT voice recognition.")
        print("Enter: ON | OFF | MORE | LESS | STOP | EXIT")
        next_id = 1
        while True:
            try:
                command = (await asyncio.to_thread(input, "command> ")).strip().upper()
            except (KeyboardInterrupt, EOFError):
                break
            if command in ("EXIT", "QUIT"):
                break
            if command not in ("ON", "OFF", "MORE", "LESS", "STOP"):
                print("Allowed commands: ON OFF MORE LESS STOP EXIT")
                continue
            await send_command(command, next_id)
            next_id += 1


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nStopped")

