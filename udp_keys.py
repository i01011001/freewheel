#!/usr/bin/env python3
"""Send UDP messages when specific keys are pressed.

Default mapping (edit as needed):
  h -> left
  j -> right
  k -> up
  l -> down   # note: user asked for j twice; adjust if needed
  Esc -> stop (and exit)
"""

import argparse
import socket
import sys

try:
    from evdev import InputDevice, categorize, ecodes, list_devices
except ImportError:  # pragma: no cover
    print("Missing dependency: evdev. Install with: pip install evdev", file=sys.stderr)
    sys.exit(1)


def parse_args():
    p = argparse.ArgumentParser(description="Send UDP messages on key presses.")
    p.add_argument("--ip", required=True, help="Target IP address")
    p.add_argument("--port", type=int, required=True, help="Target UDP port")
    p.add_argument("--device", help="Input device path (e.g. /dev/input/event3)")
    p.add_argument("--list", action="store_true", help="List input devices and exit")
    return p.parse_args()


def main():
    args = parse_args()

    mapping = {
        "h": "left",
        "j": "back",
        "k": "front",
        "l": "right",
    }

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    target = (args.ip, args.port)

    def send(msg: str):
        sock.sendto(msg.encode("utf-8"), target)
        print(f"sent: {msg}")

    def list_keyboards():
        candidates = []
        for path in list_devices():
            dev = InputDevice(path)
            caps = dev.capabilities()
            if ecodes.EV_KEY not in caps:
                continue
            keys = set(caps[ecodes.EV_KEY])
            # Heuristic: real keyboards usually have letter keys + space + enter.
            if ecodes.KEY_A in keys and ecodes.KEY_Z in keys and ecodes.KEY_SPACE in keys:
                candidates.append(dev)
        return candidates

    if args.list:
        for path in list_devices():
            dev = InputDevice(path)
            print(f"{dev.path}\t{dev.name}")
        return

    dev = None
    if args.device:
        dev = InputDevice(args.device)
    else:
        keyboards = list_keyboards()
        if keyboards:
            dev = keyboards[0]

    if dev is None:
        print("No keyboard device found. Try --list and pass --device.", file=sys.stderr)
        sys.exit(1)

    print(f"listening on: {dev.path} ({dev.name})")

    for event in dev.read_loop():
        if event.type != ecodes.EV_KEY:
            continue
        key_event = categorize(event)
        if key_event.keystate != key_event.key_down:
            continue
        keycode = key_event.keycode
        if isinstance(keycode, list):
            keycode = keycode[0]
        if keycode == "KEY_ESC":
            send("stop")
            break
        if keycode and keycode.startswith("KEY_"):
            ch = keycode[4:].lower()
            msg = mapping.get(ch)
            if msg:
                send(msg)


if __name__ == "__main__":
    main()
