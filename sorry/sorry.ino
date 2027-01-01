// Temporary sketch: floats a message across the 16x2 LCD, forever.
// To bring Beetle's face back, upload beetle_face/beetle_face.ino.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const char MESSAGE[] = "I am really sorry";
const int LENGTH = sizeof(MESSAGE) - 1;
const int WIDTH = 16;
const int STEP_MS = 300;  // lower = faster

int row = 0;

void setup() {
  lcd.init();
  lcd.backlight();
}

void loop() {
  // Enter from the right edge, leave past the left edge.
  for (int start = WIDTH; start >= -LENGTH; start--) {
    lcd.setCursor(0, row);
    for (int col = 0; col < WIDTH; col++) {
      int i = col - start;
      lcd.write(i >= 0 && i < LENGTH ? MESSAGE[i] : ' ');
    }
    delay(STEP_MS);
  }
  row = 1 - row;  // float along the other line next time
}
