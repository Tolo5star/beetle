// Beetle v1: eyes, scrolling replies and walking.
//
// Commands over USB serial:
//   n h a s    mood: neutral, happy, angry, sleepy
//   w          walk in the style of the current mood (stops after WALK_TIME)
//   x          stop walking now
//   ?          report the motor pin, for troubleshooting
//   tHello\n   scroll "Hello" across the screen, then show the eyes again
//
// The built-in LED (marked L) is on whenever the motor signal is on.
// Nothing here uses delay(), so the safety stop is never kept waiting.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int MOTOR = 7;
const unsigned long WALK_TIME = 2000;     // safety limit, in ms
const unsigned long SMILE_TIME = 1500;    // show the mood this long before the reply
const unsigned long SCROLL_STEP = 220;    // lower = faster
const unsigned long BLINK_TIME = 200;
const unsigned long TEXT_TIMEOUT = 500;   // give up on a reply that never finishes
const int WIDTH = 16;
const int MAX_TEXT = 120;

const int NEUTRAL = 0, HAPPY = 1, ANGRY = 2, SLEEPY = 3;

// How each mood walks, in ms: motor on, off, on, off... repeated until WALK_TIME.
// Pauses under about 100 ms are hard to see, because the legs keep coasting.
const int GAIT_STEPS = 6;
const unsigned int GAITS[4][GAIT_STEPS] = {
  {2000},                      // neutral: steady
  {180, 120, 180, 320},        // happy: skipping, hop-hop ... hop-hop
  {350, 250, 350, 250, 800},   // angry: stomp, stomp, CHARGE
  {250, 600}                   // sleepy: one slow step at a time
};

// Left eye only: top-left, top-right, bottom-left, bottom-right
const byte faces[4][4][8] = {
  { // neutral
    {B00111,B01100,B11000,B10000,B10000,B10001,B10011,B10011},
    {B11100,B00110,B00011,B00001,B00001,B10001,B11001,B11001},
    {B10011,B10011,B10001,B10000,B10000,B11000,B01100,B00111},
    {B11001,B11001,B10001,B00001,B00001,B00011,B00110,B11100}
  },
  { // happy
    {0,0,0,0,B00011,B00111,B01100,B11000},
    {0,0,0,0,B11000,B11100,B00110,B00011},
    {B10000,0,0,0,0,0,0,0},
    {B00001,0,0,0,0,0,0,0}
  },
  { // angry
    {B11000,B11110,B10111,B10001,B10000,B10001,B10011,B10011},
    {B00000,B00000,B10000,B11100,B01111,B10011,B11001,B11001},
    {B10011,B10011,B10001,B10000,B10000,B11000,B01100,B00111},
    {B11001,B11001,B10001,B00001,B00001,B00011,B00110,B11100}
  },
  { // sleepy
    {0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0},
    {0,0,B11111,B11111,0,0,0,0},
    {0,0,B11111,B11111,0,0,0,0}
  }
};

int mood = NEUTRAL;

// Walking
bool walking = false;
unsigned long walkStarted = 0;
int gait = NEUTRAL;     // the mood when the walk started

// Blinking
bool eyesClosed = false;
unsigned long blinkTimer = 0;
unsigned long blinkWait = 3000;

// Reply text
char text[MAX_TEXT + 1];
int textLength = 0;
bool readingText = false;
unsigned long lastByte = 0;

enum Screen { EYES, EYES_THEN_TEXT, TEXT };
Screen screen = EYES;
unsigned long screenTimer = 0;
int textStart = 0;    // column where the text begins; goes negative as it scrolls

// ---------- Walking ----------

void setMotor(bool on) {
  digitalWrite(MOTOR, on ? HIGH : LOW);
  digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
}

void stopWalking() {
  walking = false;
  setMotor(false);
}

void startWalking() {
  gait = mood;
  walking = true;
  walkStarted = millis();
  setMotor(true);
}

// Is the motor meant to be on at this point in the walk?
bool gaitIsOn(int g, unsigned long elapsed) {
  unsigned long total = 0;
  for (int i = 0; i < GAIT_STEPS; i++) total += GAITS[g][i];
  elapsed %= total;
  for (int i = 0; i < GAIT_STEPS; i++) {
    if (elapsed < GAITS[g][i]) return i % 2 == 0;
    elapsed -= GAITS[g][i];
  }
  return false;
}

void updateWalk() {
  if (!walking) return;
  unsigned long elapsed = millis() - walkStarted;
  if (elapsed >= WALK_TIME) stopWalking();   // safety limit, whatever the mood
  else setMotor(gaitIsOn(gait, elapsed));
}

// ---------- Eyes ----------

void loadTile(int slot, const byte *tile, bool flip) {
  byte t[8];
  for (int r = 0; r < 8; r++) {
    t[r] = 0;
    for (int c = 0; c < 5; c++) {
      if (bitRead(tile[r], c)) bitSet(t[r], flip ? 4 - c : c);
    }
  }
  lcd.createChar(slot, t);
}

void showFace(int f) {
  for (int i = 0; i < 4; i++) loadTile(i, faces[f][i], false);
  loadTile(4, faces[f][1], true);   // right eye = mirrored left eye
  loadTile(5, faces[f][0], true);
  loadTile(6, faces[f][3], true);
  loadTile(7, faces[f][2], true);
}

void placeTiles(int col, int row, int first) {
  lcd.setCursor(col, row);
  lcd.write(byte(first));
  lcd.write(byte(first + 1));
}

void showEyes() {
  lcd.clear();
  showFace(mood);
  placeTiles(4, 0, 0);
  placeTiles(4, 1, 2);
  placeTiles(10, 0, 4);
  placeTiles(10, 1, 6);
  eyesClosed = false;
  blinkTimer = millis();
  screen = EYES;
}

void setMood(int m) {
  mood = m;
  showEyes();
}

void updateBlink() {
  if (mood != NEUTRAL && mood != ANGRY) return;
  unsigned long waited = millis() - blinkTimer;
  if (!eyesClosed && waited >= blinkWait) {
    showFace(SLEEPY);   // closed eyes
    eyesClosed = true;
    blinkTimer = millis();
  } else if (eyesClosed && waited >= BLINK_TIME) {
    showFace(mood);
    eyesClosed = false;
    blinkTimer = millis();
    blinkWait = random(1500, 5000);
  }
}

// ---------- Scrolling reply ----------

void drawText() {
  lcd.setCursor(0, 0);
  for (int col = 0; col < WIDTH; col++) {
    int i = col - textStart;
    lcd.write(i >= 0 && i < textLength ? text[i] : ' ');
  }
}

void finishText() {
  readingText = false;
  if (textLength == 0) return;
  if (screen == TEXT) showEyes();
  screen = EYES_THEN_TEXT;
  screenTimer = millis();
}

void updateScreen() {
  if (screen != TEXT) updateBlink();

  if (screen == EYES_THEN_TEXT && millis() - screenTimer >= SMILE_TIME) {
    lcd.clear();
    screen = TEXT;
    textStart = WIDTH;
    screenTimer = millis();
  } else if (screen == TEXT && millis() - screenTimer >= SCROLL_STEP) {
    screenTimer = millis();
    textStart--;
    if (textStart < -textLength) showEyes();
    else drawText();
  }
}

// ---------- Commands ----------

void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    lastByte = millis();

    if (readingText) {
      if (c == '\n') finishText();
      else if (textLength < MAX_TEXT) text[textLength++] = c;
      continue;
    }

    switch (c) {
      case 'n': setMood(NEUTRAL); break;
      case 'h': setMood(HAPPY); break;
      case 'a': setMood(ANGRY); break;
      case 's': setMood(SLEEPY); break;
      case 'w': startWalking(); break;
      case 'x': stopWalking(); break;
      case '?':
        Serial.print("walking=");
        Serial.print(walking);
        Serial.print(" pin7=");
        Serial.println(digitalRead(MOTOR));
        break;
      case 't':
        if (screen == TEXT) showEyes();
        screen = EYES;
        textLength = 0;
        readingText = true;
        break;
    }
  }
  if (readingText && millis() - lastByte >= TEXT_TIMEOUT) finishText();
}

void setup() {
  pinMode(MOTOR, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  stopWalking();        // first, so the legs stay still while the screen starts
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  randomSeed(analogRead(A0));
  showEyes();
}

void loop() {
  updateWalk();
  readSerial();
  updateScreen();
}
