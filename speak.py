"""Beetle's voice, using the speech built into Windows."""
from xml.sax.saxutils import escape

import win32com.client

# How each mood sounds: (pitch, speed), both from -10 to 10.
MOOD_VOICE = {
    "neutral": (6, 1),
    "happy": (9, 2),
    "angry": (1, 3),
    "sleepy": (3, -3),
}

# Options for Windows' Speak()
ASYNC = 1      # return at once, so Beetle can walk while talking
INTERRUPT = 2  # drop whatever is still being said
IS_XML = 8


class Speaker:
    def __init__(self):
        self.voice = win32com.client.Dispatch("SAPI.SpVoice")
        english = self.voice.GetVoices("Language=409")
        for i in range(english.Count):
            if "Zira" in english.Item(i).GetDescription():
                self.voice.Voice = english.Item(i)

    def say(self, text, mood):
        pitch, speed = MOOD_VOICE[mood]
        self.voice.Speak(
            f'<pitch absmiddle="{pitch}"><rate absspeed="{speed}">{escape(text)}</rate></pitch>',
            ASYNC | INTERRUPT | IS_XML,
        )

    def hush(self):
        self.voice.Speak("", ASYNC | INTERRUPT)
