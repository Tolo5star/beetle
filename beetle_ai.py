import json
import re
import time

import serial
from ollama import ResponseError, chat
from serial.tools import list_ports

MODEL = "llama3.2"
MOODS = {"neutral": "n", "happy": "h", "angry": "a", "sleepy": "s"}
WALK, STOP, TEXT = b"w", b"x", b"t"
# Messages made only of these words stop the legs straight away, without the AI.
STOP_WORDS = {"stop", "x", "halt", "freeze"}
STOP_EXTRAS = {"beetle", "please", "now", "walking", "moving"}
# Clear orders to walk always work; the AI decides about everything else.
WALK_ORDER = re.compile(
    r"(hey |ok |okay )?(beetle )?(please )?((can|could|will) you )?(please )?"
    r"(come( over)? here|come to me|come closer|come on over"
    r"|(go for a )?(walk|run)|move( your legs)?|start walking)"
    r"( for me| to me)?( now)?( please)?( beetle)?"
)
MAX_TEXT = 120  # longest reply the Arduino sketch can hold
MEMORY = 10  # how many past messages Beetle remembers (5 exchanges)
KEEP_ALIVE = "30m"  # keep the model loaded between messages, so replies stay fast

SYSTEM = """You are Beetle, a small, playful robot beetle built by Tanmay.
Reply in one short sentence of plain English, with no emoji.
Pick the mood that fits how you feel about what was said:
happy for kindness, jokes or good news; angry for insults or teasing;
sleepy for rest, night or boredom; neutral for anything else.
You have legs. Set walk to true only when the person asks you to move, such as
"come here", "walk" or "go for a run". Otherwise set walk to false.
Answer as JSON: "walk" is whether your legs should move now, "mood" is your mood,
"reply" is what you say out loud to the person.
The reply must be a full, playful sentence that responds to what they said. Never just name your mood.
Example: {"walk": false, "mood": "angry", "reply": "Hey, my shell is shinier than your shoes!"}
Example: {"walk": true, "mood": "happy", "reply": "Here I come, as fast as my little legs can go!"}
Remember what the person told you earlier, such as their name."""



def plain_words(text):
    """Lower case, without punctuation: "Stop, Beetle!" becomes ["stop", "beetle"]."""
    return re.sub(r"[^a-z0-9 ]", " ", text.lower().replace("'", "")).split()


def is_walk_order(text):
    return WALK_ORDER.fullmatch(" ".join(plain_words(text))) is not None


def is_stop_order(text):
    words = set(plain_words(text))
    return bool(words & STOP_WORDS) and words <= STOP_WORDS | STOP_EXTRAS


def answer_shape(must_walk):
    """Ollama forces the model's output to match this shape.

    "walk" comes first, so the reply is written to fit that decision.
    """
    return {
        "type": "object",
        "properties": {
            "walk": {"enum": [True]} if must_walk else {"type": "boolean"},
            "mood": {"type": "string", "enum": list(MOODS)},
            "reply": {"type": "string"},
        },
        "required": ["walk", "mood", "reply"],
    }


def find_port():
    for port in list_ports.comports():
        if port.vid == 0x2341:  # Arduino's USB vendor ID
            return port.device
    raise SystemExit("Arduino not found. Is it plugged in?")


def open_board():
    port = find_port()
    try:
        return serial.Serial(port, 9600, timeout=1, write_timeout=2)
    except serial.SerialException as error:
        raise SystemExit(
            f"Can't open {port}. Close the Arduino IDE Serial Monitor and retry.\n{error}"
        )


def load_model():
    """Load the model before chatting, so the first reply isn't slow."""
    try:
        chat(model=MODEL, messages=[], keep_alive=KEEP_ALIVE)
    except ConnectionError:
        raise SystemExit("Can't reach Ollama. Is it running?")
    except ResponseError as error:
        raise SystemExit(f"Ollama error: {error.error}\nTry: ollama pull {MODEL}")


def load_listener():
    """Get the microphone ready. Without it, Beetle still works by typing."""
    try:
        from listen import Listener

        return Listener()
    except Exception as error:
        print(f"Voice is off, so please type instead. ({error})")
        return None


def load_speaker():
    """Get Beetle's voice ready. Without it, replies are only shown."""
    try:
        from speak import Speaker

        return Speaker()
    except Exception as error:
        print(f"Beetle can't speak, so just read its replies. ({error})")
        return None


def say(speaker, reply, mood):
    try:
        speaker.say(reply, mood)
    except Exception as error:
        print(f"Beetle lost its voice: {error}")


def hear(listener):
    try:
        text = listener.listen()
    except (KeyboardInterrupt, EOFError):
        raise
    except Exception as error:
        print(f"The microphone isn't working: {error}")
        return ""
    print(f"You said > {text}" if text else "I didn't hear anything. Try again.")
    return text


def think(history):
    must_walk = is_walk_order(history[-1]["content"])
    response = chat(
        model=MODEL,
        messages=[{"role": "system", "content": SYSTEM}] + history,
        format=answer_shape(must_walk),
        options={"temperature": 0.4, "num_predict": 200},
        keep_alive=KEEP_ALIVE,
    )
    answer = json.loads(response.message.content)
    mood = answer["mood"] if answer["mood"] in MOODS else "neutral"
    return plain_reply(answer["reply"]), mood, must_walk or answer["walk"] is True


def plain_reply(reply):
    """Keep only characters the screen can show and the voice can say."""
    reply = reply.translate(str.maketrans("\u2018\u2019\u201c\u201d\u2013\u2014", "''\"\"--", "*_"))
    return " ".join(reply.encode("ascii", "ignore").decode().split())


def act(board, reply, mood, walk):
    """Show the mood, start the legs, then send the reply for the screen."""
    board.write(MOODS[mood].encode())
    if walk:
        board.write(WALK)  # the Arduino stops the legs itself after 2 seconds
    board.write(TEXT + reply.encode()[:MAX_TEXT] + b"\n")


def talk(board, listener, speaker):
    history = []
    print('Beetle is awake! Say or type "stop" to stop the legs, or "quit" to leave.')
    if listener:
        print("Press Enter to talk, or just type.")

    while True:
        text = input("You > ").strip()
        if speaker:
            speaker.hush()  # so the microphone doesn't hear Beetle
        if not text and listener:
            text = hear(listener)
        if plain_words(text) == ["quit"]:
            break
        if is_stop_order(text):
            board.write(STOP)
            print("Legs stopped.")
            continue
        if not text:
            continue

        message = {"role": "user", "content": text}
        try:
            reply, mood, walk = think(history + [message])
        except (json.JSONDecodeError, KeyError):
            print("Beetle got confused. Try again.")
            continue
        except (ConnectionError, ResponseError) as error:
            print(f"Beetle can't think right now: {error}")
            continue

        # Remember the exchange only once it worked, and drop old messages.
        answer = json.dumps({"walk": walk, "mood": mood, "reply": reply})
        history += [message, {"role": "assistant", "content": answer}]
        history = history[-MEMORY:]

        print(f"Beetle ({mood}{', walking' if walk else ''}) > {reply}")
        act(board, reply, mood, walk)
        if speaker:
            say(speaker, reply, mood)


def main():
    with open_board() as board:
        print("Waking Beetle up...")
        load_model()
        listener = load_listener()
        speaker = load_speaker()
        time.sleep(2)  # give the connection a moment
        try:
            talk(board, listener, speaker)
            board.write(STOP)
        except (KeyboardInterrupt, EOFError):
            board.write(STOP)  # never leave the legs running
            raise


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        print("\nBye!")
    except serial.SerialException:
        raise SystemExit("Lost the Arduino. Check the cable and restart me.")
