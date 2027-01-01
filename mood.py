import time
import serial
from serial.tools import list_ports

MOODS = {"neutral": "n", "happy": "h", "angry": "a", "sleepy": "s"}


def find_port():
    for port in list_ports.comports():
        if port.vid == 0x2341:  # Arduino's USB vendor ID
            return port.device
    raise SystemExit("Arduino not found. Is it plugged in?")


def set_mood(board, mood):
    board.write(MOODS[mood].encode())


with serial.Serial(find_port(), 9600, timeout=1) as board:
    time.sleep(2)  # give the connection a moment
    print(f"Connected on {board.port}. Moods: {', '.join(MOODS)}, or quit")

    while True:
        mood = input("Mood > ").strip().lower()
        if mood == "quit":
            break
        if mood in MOODS:
            set_mood(board, mood)
        else:
            print("I don't know that mood yet.")
