const int MOTOR = 7;
const unsigned long WALK_TIME = 2000;   // safety limit, in ms

bool walking = false;
unsigned long startedAt = 0;

void stopWalking() {
  digitalWrite(MOTOR, LOW);
  walking = false;
}

void setup() {
  pinMode(MOTOR, OUTPUT);
  stopWalking();
  Serial.begin(9600);
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'w') {
      digitalWrite(MOTOR, HIGH);
      walking = true;
      startedAt = millis();
    }
    if (c == 'x') stopWalking();
  }

  if (walking && millis() - startedAt >= WALK_TIME) stopWalking();
}