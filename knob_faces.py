"""
knob_faces.py  (Windows)

Watches for your keyboard knob (volume up / volume down / mute) and tells the
Arduino/ESP32 to change the face on the OLED.

  Knob clockwise (volume up)     -> happier face
  Knob counter-clockwise (down)  -> sadder face
  Knob press (mute)              -> back to normal face

Install once:   py -m pip install pyserial pynput
Run:            py knob_faces.py

IMPORTANT: close the Arduino IDE Serial Monitor first (only one program can
use the port at a time), and close this script before uploading new code.
"""

import sys
import time

import serial
from serial.tools import list_ports
from pynput import keyboard

# ---------------- settings ----------------
PORT = None             # e.g. "COM3". None = auto-detect / ask
BAUD = 115200           # must match Serial.begin() in the sketch
BLOCK_VOLUME = False    # True = knob ONLY changes the face (PC volume stays put)
DEBUG = False           # True = print the code of every key you press

TICKS_PER_FACE = 4      # knob clicks needed to move ONE face. Bigger = slower.
IDLE_RESET = 1.0        # seconds of no turning before a partial turn is forgotten
# ------------------------------------------

# Windows virtual-key codes
VK_VOLUME_MUTE = 0xAD
VK_VOLUME_DOWN = 0xAE
VK_VOLUME_UP = 0xAF
WM_KEYDOWN = 0x0100
WM_SYSKEYDOWN = 0x0104

# key code -> action. +1 / -1 = knob click, 0 = reset to the normal face.
# If your knob sends other keys, run with DEBUG = True, find the codes, add them here.
ACTIONS = {
    VK_VOLUME_UP: +1,
    VK_VOLUME_DOWN: -1,
    VK_VOLUME_MUTE: 0,
}


def choose_port():
    if PORT:
        return PORT
    ports = list(list_ports.comports())
    if not ports:
        sys.exit(
            "No serial ports found.\n"
            "Plug the board in with a DATA cable (not charge-only) and install "
            "its USB driver (CH340 or CP210x) if needed."
        )
    if len(ports) == 1:
        print(f"Using {ports[0].device} ({ports[0].description})")
        return ports[0].device
    print("Available ports:")
    for i, p in enumerate(ports):
        print(f"  {i}: {p.device} - {p.description}")
    return ports[int(input("Pick a port number: "))].device


def main():
    port = choose_port()
    try:
        board = serial.Serial(port, BAUD, timeout=1)
    except serial.SerialException as e:
        sys.exit(
            f"Could not open {port}: {e}\n"
            "Close the Arduino Serial Monitor or any other program using it."
        )

    time.sleep(2)  # the board resets when the port opens; give it a moment
    print(f"Ready! {TICKS_PER_FACE} knob clicks = 1 face. Ctrl+C to quit.")

    state = {"ticks": 0, "last": 0.0}

    def send(cmd):
        try:
            board.write(cmd)
        except serial.SerialException:
            print("Lost connection to the board.")

    def on_action(action):
        if action == 0:                      # knob press -> normal face
            state["ticks"] = 0
            send(b"0")
            return

        now = time.monotonic()
        if now - state["last"] > IDLE_RESET:  # forget old partial turns
            state["ticks"] = 0
        if state["ticks"] and (state["ticks"] > 0) != (action > 0):
            state["ticks"] = 0                # direction changed
        state["last"] = now

        state["ticks"] += action
        if abs(state["ticks"]) >= TICKS_PER_FACE:
            send(b"+" if state["ticks"] > 0 else b"-")
            state["ticks"] = 0

    def win32_filter(msg, data):
        if msg in (WM_KEYDOWN, WM_SYSKEYDOWN):
            if DEBUG:
                print("key code:", hex(data.vkCode))
            action = ACTIONS.get(data.vkCode)
            if action is not None:
                on_action(action)
                if BLOCK_VOLUME:
                    listener.suppress_event()  # stops Windows from seeing the key
        return True

    listener = keyboard.Listener(win32_event_filter=win32_filter)
    listener.start()
    try:
        listener.join()
    except KeyboardInterrupt:
        pass
    finally:
        board.close()


if __name__ == "__main__":
    main()
