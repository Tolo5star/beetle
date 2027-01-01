# Beetle 🪲

Beetle is a small robot beetle you can talk to. It listens, answers out loud in a cute voice, shows its mood with animated eyes, and walks when you call it.

The AI, speech recognition and voice all run on your own computer. Once the models are downloaded, Beetle doesn't need the internet.

```
You said > Come here!
Beetle (happy, walking) > Here I come, as fast as my little legs can go!
```

## What it does

- **Listens:** press Enter, speak, and press Enter again. You can also type.
- **Talks back:** it speaks each reply and scrolls it across its screen.
- **Has moods:** each one has its own eyes, voice and walk.

| Mood | Eyes | Walk |
|---|---|---|
| Neutral | Open, blinking | Steady |
| Happy | Smiling | Skipping |
| Angry | Frowning, blinking | Two stomps, then a charge |
| Sleepy | Closed | One slow step at a time |

## How it works

```
your voice → Whisper → Llama 3.2 → reply, mood, and whether to walk
                                     ├─ Piper speaks the reply
                                     └─ USB → Arduino → eyes, text and legs
```

The computer does the thinking, and the Arduino controls the body. Simple orders such as "come here" and "stop" skip the AI's judgement, so they always work.

The Arduino ends every walk after 2 seconds by itself, even if the computer crashes or the cable comes out.

## What you need

- Arduino UNO R4 Minima
- 16x2 LCD with an I2C backpack
- Small DC motor that drives the legs
- Motor driver, and a separate power supply for the motor
- Computer with a microphone and speakers

### Wiring

![Circuit diagram: the LCD connects to the Arduino's 5V, GND, SDA and SCL pins, and the motor driver to pin 7 and GND](images/circuit.svg)

| From | To |
|---|---|
| LCD SDA and SCL | Arduino SDA and SCL |
| LCD VCC and GND | Arduino 5V and GND |
| Motor driver signal input | Arduino pin 7 |
| Motor supply negative | Arduino GND |

Don't connect the motor straight to an Arduino pin. It needs far more current than a pin can supply.

## Setup

**1. Arduino.** In the Arduino IDE, install the *Arduino UNO R4 Boards* package and the [LiquidCrystal I2C](https://github.com/marcoschwartz/LiquidCrystal_I2C) library. Then upload [`beetle_walk/beetle_walk.ino`](beetle_walk/beetle_walk.ino).

The IDE may warn that the library is made for AVR boards. It works on the UNO R4 anyway. If the screen stays blank, your LCD may use the address `0x3F` instead of `0x27`; change it near the top of the sketch.

**2. AI.** Install [Ollama](https://ollama.com), then download the model:

```bash
ollama pull llama3.2
```

**3. Python.** Beetle was built with Python 3.12. In a virtual environment, run:

```bash
pip install pyserial ollama faster-whisper sounddevice piper-tts
```

**4. Run it.** Close the Arduino Serial Monitor first, because only one program can use the board at a time.

```bash
python beetle_ai.py
```

The first start takes longer while it downloads the speech models.

> **Using WSL?** WSL can't see the Arduino by default. Run `beetle_ai.py` with Windows Python instead. Ollama can stay in WSL.

## Using it

| To | Do this |
|---|---|
| Talk | Press Enter, speak, press Enter |
| Make it walk | "Come here", "walk", "go for a run" |
| Stop the legs | Type or say "stop" |
| Leave | Type "quit" |

Beetle can't see where it's going, so keep it away from table edges and stairs.

## Make it your own

| Change | Where |
|---|---|
| Personality | `SYSTEM` in [`beetle_ai.py`](beetle_ai.py) |
| Pitch and speed of its voice | `MOOD_VOICE` in [`speak.py`](speak.py) |
| Walking patterns | `GAITS` in [`beetle_walk.ino`](beetle_walk/beetle_walk.ino) |
| Eyes | `faces` in [`beetle_walk.ino`](beetle_walk/beetle_walk.ino) |

## Troubleshooting

- **"Can't open COM3":** close the Serial Monitor and any other Beetle window.
- **Legs don't move:** open the Serial Monitor and send `w`. If the Arduino's built-in LED lights up but the legs stay still, check the wiring and the motor's power.
- **It doesn't hear you:** check that your system lets desktop apps use the microphone.

## Other files

`beetle_face`, `beetle_motor`, `blink` and `sorry` are earlier or smaller sketches, useful for testing one part at a time. `mood.py` sets Beetle's mood by hand, without the AI.

## Built with

[Ollama](https://ollama.com) and Llama 3.2, [faster-whisper](https://github.com/SYSTRAN/faster-whisper), [Piper](https://github.com/OHF-Voice/piper1-gpl), and Claude Code.
