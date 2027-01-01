"""Beetle's voice, made entirely on this computer."""
import numpy as np
import sounddevice as sd
from huggingface_hub import hf_hub_download
from piper import PiperVoice, SynthesisConfig

# The voice is downloaded once, the first time Beetle speaks.
REPO = "rhasspy/piper-voices"
MODEL = "en/en_US/hfc_female/medium/en_US-hfc_female-medium.onnx"

# How each mood sounds: (pitch, speed), where 1.0 is the original human voice.
# A higher pitch sounds smaller and cuter.
MOOD_VOICE = {
    "neutral": (1.32, 0.82),
    "happy": (1.42, 0.9),
    "angry": (1.22, 0.95),
    "sleepy": (1.25, 0.65),
}


class Speaker:
    def __init__(self):
        self.voice = PiperVoice.load(
            hf_hub_download(REPO, MODEL), hf_hub_download(REPO, MODEL + ".json")
        )

    def make(self, text, mood):
        """Return the spoken text as sound, and the rate to play it at."""
        pitch, speed = MOOD_VOICE[mood]
        # Playing sound faster raises its pitch, so speak slower to make up for it.
        config = SynthesisConfig(length_scale=pitch / speed)
        parts = list(self.voice.synthesize(text, syn_config=config))
        sound = np.concatenate([part.audio_float_array for part in parts])
        return sound, int(parts[0].sample_rate * pitch)

    def say(self, text, mood):
        sound, rate = self.make(text, mood)
        sd.play(sound, rate)  # returns at once, so Beetle can walk while talking

    def hush(self):
        sd.stop()
