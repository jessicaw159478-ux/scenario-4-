#include <Mouse.h>

const int threshold = 15;
const int releaseLevel = 8;
const int holdTime = 50;

bool mouseEnabled = false;
bool ready = false;
bool holding = false;

unsigned long startTime = 0;
unsigned long relaxTime = 0;
unsigned long clickTime = 0;

bool clicked = false;

void setup() {
  Serial.begin(9600);
  Mouse.begin();

  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {

  // Mouse control from computer
  if (Serial.available() > 0) {

    char command = Serial.read();

    if (command == '1') {
      mouseEnabled = true;
      ready = false;
      holding = false;
      relaxTime = 0;
    }

    if (command == '0') {
      mouseEnabled = false;
      holding = false;
      ready = false;
      relaxTime = 0;
    }
  }

  // Read and smooth EMG signal
  long sum = 0;

  for (int i = 0; i < 50; i++) {
    sum += analogRead(A0);
    delay(1);
  }

  int emg = sum / 50;

  unsigned long now = millis();

  // Detect muscle relaxation
  if (!ready) {

    if (emg <= releaseLevel) {

      if (relaxTime == 0) {
        relaxTime = now;
      }

      if (now - relaxTime >= 200) {
        ready = true;
      }

    } else {
      relaxTime = 0;
    }
  }

  // Detect muscle contraction
  if (ready && emg >= threshold) {

    if (!holding) {
      startTime = now;
      holding = true;
    }

    if (now - startTime >= holdTime) {

      if (mouseEnabled) {
        Mouse.click(MOUSE_LEFT);
      }

      clicked = true;
      clickTime = now;

      ready = false;
      holding = false;
      relaxTime = 0;
    }

  } else {
    holding = false;
  }

  // LED indicator
  if (now - clickTime >= 150) {
    clicked = false;
  }

  digitalWrite(LED_BUILTIN, clicked);

  // Serial Plotter
  if (Serial) {
    Serial.print("EMG:");
    Serial.print(emg);

    Serial.print("\tThreshold:");
    Serial.print(threshold);

    Serial.print("\tClick:");
    Serial.print(clicked ? 80 : 0);

    Serial.print("\tEnabled:");
    Serial.println(mouseEnabled ? 10 : 0);
  }
}
