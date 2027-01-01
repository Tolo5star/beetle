#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int NEUTRAL = 0, HAPPY = 1, ANGRY = 2, SLEEPY = 3;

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
unsigned long nextBlink = 3000;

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

void setMood(int m) {
  mood = m;
  showFace(mood);
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  randomSeed(analogRead(A0));
  showFace(mood);
  placeTiles(4, 0, 0);
  placeTiles(4, 1, 2);
  placeTiles(10, 0, 4);
  placeTiles(10, 1, 6);
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'n') setMood(NEUTRAL);
    if (c == 'h') setMood(HAPPY);
    if (c == 'a') setMood(ANGRY);
    if (c == 's') setMood(SLEEPY);
  }

  if (millis() > nextBlink) {
    if (mood == NEUTRAL || mood == ANGRY) {
      showFace(SLEEPY);   // closed eyes
      delay(200);
      showFace(mood);
    }
    nextBlink = millis() + random(1500, 5000);
  }
}