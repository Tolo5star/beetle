"""Turns speech into text, entirely on this computer."""
import numpy as np
import sounddevice as sd
from faster_whisper import WhisperModel

MODEL = "base.en"  # "small.en" is more accurate but slower
RATE = 16000       # samples per second, what Whisper expects
MAX_SECONDS = 15   # anything you say after this is ignored


class Listener:
    def __init__(self):
        # Runs on the processor, leaving the graphics card free for Beetle's AI.
        self.model = WhisperModel(MODEL, device="cpu", compute_type="int8")

    def record(self):
        """Record until Enter is pressed. Nothing is saved to disk."""
        chunks = []

        def keep(data, frames, time, status):
            if len(chunks) * frames < MAX_SECONDS * RATE:
                chunks.append(data[:, 0].copy())

        with sd.InputStream(RATE, blocksize=1600, channels=1, dtype="float32", callback=keep):
            input("  Listening... press Enter when you're done ")
        return np.concatenate(chunks) if chunks else np.zeros(0, dtype="float32")

    def transcribe(self, audio):
        """Return the words heard, or an empty string if there were none."""
        if len(audio) == 0:
            return ""
        parts, _ = self.model.transcribe(
            audio, language="en", beam_size=5, vad_filter=True, hotwords="Beetle"
        )
        return " ".join(part.text.strip() for part in parts)

    def listen(self):
        return self.transcribe(self.record())
