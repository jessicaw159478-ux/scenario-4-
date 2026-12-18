#include <Mouse.h>

const int leftThreshold = 30, leftRelease = 20;
const int rightThreshold = 19, rightRelease = 15;
const int speedX = 6;
const unsigned long windowMs = 5;
const unsigned long releaseMs = 35;
const unsigned long reverseMs = 10; 
const unsigned long repeatMs = 10; 

bool enabled = false, ready = false;
int dir = 0;
unsigned long frame = 0, lastMove = 0, lastPlot = 0;
unsigned long lowTime = 0, reverseTime = 0, restTime = 0;
long sumL = 0, sumR = 0;
int n = 0;

void resetMotion() {
  dir = 0;
  ready = false;
  lowTime = reverseTime = restTime = 0;
  sumL = sumR = n = 0;
  frame = millis();
}

void setup() {
  Serial.begin(9600);
  Mouse.begin();
}

void loop() {
  if (!Serial.dtr() && !Serial.rts()) {
    enabled = false;
    resetMotion();
    return;
  }
  while (Serial.available()) {
    char key = Serial.read();
    if (key == '1' || key == '0') {
      enabled = (key == '1');
      resetMotion();
    }
  }

  sumL += analogRead(A1);
  sumR += analogRead(A3);
  n++;
  unsigned long now = millis();
  unsigned long dt = now - frame;
  if (dt < windowMs) return;
  if (dt > 50) {
    resetMotion();
    return;
  }
  frame = now;
  int L = sumL / n;
  int R = sumR / n;
  sumL = sumR = n = 0;

  bool left = L >= leftThreshold;
  bool right = R >= rightThreshold;
  bool both = left && right;
  int want = left ? -1 : (right ? 1 : 0);
  int oldDir = dir;

  if (enabled && !ready) {
    if (L <= leftRelease && R <= rightRelease) restTime += dt;
    else restTime = 0;
    if (restTime >= 20) ready = true;
  } else if (enabled) {
    if (both) {
      dir = 0;
      lowTime = reverseTime = 0;
    } else if (dir == 0) {
      dir = want;
      lowTime = reverseTime = 0;
    } else if (want == -dir) {
      reverseTime += dt;
      lowTime = 0;
      if (reverseTime >= reverseMs) {
        dir = want;
        reverseTime = 0;
      }
    } else {
      reverseTime = 0;
      bool low = (dir == -1) ? (L <= leftRelease) : (R <= rightRelease);
      if (low) lowTime += dt;
      else lowTime = 0;
      if (lowTime >= releaseMs) dir = 0;
    }
  }

  int moving = (reverseTime == 0) ? dir : 0;
  if (enabled && ready && moving != 0 &&
      (dir != oldDir || now - lastMove >= repeatMs)) {
    Mouse.move(moving * speedX, 0, 0);
    lastMove = now;
  }

  if (now - lastPlot >= 25 && Serial.availableForWrite() >= 58) {
    lastPlot = now;
    Serial.print("A1:"); Serial.print(L);
    Serial.print("\tA3:"); Serial.print(R);
    Serial.print("\tDir:"); Serial.print(moving * 10);
    Serial.print("\tBoth:"); Serial.print(both ? 20 : 0);
    Serial.print("\tReady:"); Serial.print(ready ? 5 : 0);
    Serial.print("\tEnabled:"); Serial.println(enabled ? 10 : 0);
  }
}
