#include <Mouse.h>

// Arduino Leonardo / Micro, 9600 baud. P = preview, 1 = live, 0 = stop.
// A1 / A3: tested movement parameters, shared by both axes.
const int leftThreshold = 33, leftRelease = 20;
const int rightThreshold = 19, rightRelease = 15;
const int speedX = 5;
const unsigned long windowMs = 5, releaseMs = 35, reverseMs = 10, repeatMs = 10;

// A0: deltoid click. A4: biceps axis switch (calibrate A4 first).
const int clickThreshold = 10, clickRelease = 6;
const int modeThreshold = 25, modeRelease = 15;
const unsigned long clickMs = 5, modeMs = 100, relaxMs = 200;

bool live = false, preview = false, vertical = false;
bool ready = false, locked = true, pulse = false;
int dir = 0, action = 0; // 0 idle, 1 click, 2 switch
unsigned long frame, lastMove, lastPlot, actionStart, clickTime;
unsigned long lowTime, reverseTime, restTime, quietTime;
long sumL, sumR, sumC, sumB;
int n, pos, filled;
int shoulder[10], biceps[10], totalC, totalB;

void stopMoving() {
  dir = 0;
  ready = false;
  lowTime = reverseTime = restTime = 0;
}

void resetInput() {
  stopMoving();
  locked = true;
  pulse = false;
  action = quietTime = 0;
  sumL = sumR = sumC = sumB = n = 0;
  pos = filled = totalC = totalB = 0;
  for (int i = 0; i < 10; i++) shoulder[i] = biceps[i] = 0;
  frame = millis();
}

void setup() {
  Serial.begin(9600);
  Mouse.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  resetInput();
}

void loop() {
  if (!Serial.dtr() && !Serial.rts()) {
    if (live || preview) resetInput();
    live = preview = vertical = false;
    digitalWrite(LED_BUILTIN, LOW);
    return;
  }

  while (Serial.available()) {
    char key = Serial.read();
    if (key == '0' || key == '1' || key == 'P' || key == 'p') {
      live = (key == '1');
      preview = (key == 'P' || key == 'p');
      vertical = false;
      resetInput();
    }
  }

  sumL += analogRead(A1);
  sumR += analogRead(A3);
  sumC += analogRead(A0);
  sumB += analogRead(A4);
  n++;
  unsigned long now = millis();
  unsigned long dt = now - frame;
  if (dt < windowMs) return;
  if (dt > 50) {
    resetInput();
    return;
  }
  frame = now;

  // 5 ms movement windows, rolling ~50 ms average for the two gestures.
  int L = sumL / n, R = sumR / n;
  totalC -= shoulder[pos];
  totalB -= biceps[pos];
  shoulder[pos] = sumC / n;
  biceps[pos] = sumB / n;
  totalC += shoulder[pos];
  totalB += biceps[pos];
  pos = (pos + 1) % 10;
  if (filled < 10) filled++;
  int C = totalC / filled, B = totalB / filled;
  sumL = sumR = sumC = sumB = n = 0;

  if (pulse && now - clickTime >= 150) pulse = false;
  bool active = live || preview;
  bool clickOn = C >= clickThreshold;
  bool modeOn = B >= modeThreshold;
  int moving = 0;

  if (active && locked) {
    // Arm once after enabling, then once per completed gesture.
    if (C <= clickRelease && B <= modeRelease) quietTime += dt;
    else quietTime = 0;
    if (quietTime >= relaxMs) locked = false;
  } else if (active && (modeOn || clickOn || action != 0)) {
    stopMoving();
    // Biceps has priority. A mode change cancels any pending click.
    int request = modeOn ? 2 : (clickOn ? 1 : 0);
    if (request != action) {
      if (action == 2 && request == 1) {
        locked = true;
        quietTime = 0;
        action = 0;
      } else {
        action = request;
        actionStart = now;
      }
    }
    if (action != 0 && now - actionStart >= (action == 2 ? modeMs : clickMs)) {
      if (action == 2) {
        vertical = !vertical;
      } else {
        if (live) Mouse.click(MOUSE_LEFT);
        pulse = true;
        clickTime = now;
      }
      action = 0;
      locked = true;
      quietTime = 0;
    }
  } else if (active) {
    // Original Demo 2 direction logic.
    bool left = L >= leftThreshold;
    bool right = R >= rightThreshold;
    int want = left ? -1 : (right ? 1 : 0);
    int oldDir = dir;
    if (!ready) {
      if (L <= leftRelease && R <= rightRelease) restTime += dt;
      else restTime = 0;
      if (restTime >= 20) ready = true;
    } else if (left && right) {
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
      bool low = dir == -1 ? L <= leftRelease : R <= rightRelease;
      if (low) lowTime += dt;
      else lowTime = 0;
      if (lowTime >= releaseMs) dir = 0;
    }
    moving = reverseTime == 0 ? dir : 0;
    if (live && ready && moving != 0 &&
        (dir != oldDir || now - lastMove >= repeatMs)) {
      int step = moving * speedX;
      if (vertical) Mouse.move(0, step, 0);
      else Mouse.move(step, 0, 0);
      lastMove = now;
    }
  }

  digitalWrite(LED_BUILTIN, vertical ? HIGH : LOW);
  if (now - lastPlot >= 25 && Serial.availableForWrite() >= 60) {
    lastPlot = now;
    Serial.print("A1:"); Serial.print(L);
    Serial.print("\tA3:"); Serial.print(R);
    Serial.print("\tA0:"); Serial.print(C);
    Serial.print("\tA4:"); Serial.print(B);
    Serial.print("\tY:"); Serial.print(vertical ? 20 : 0);
    Serial.print("\tDir:"); Serial.print(moving * 10);
    Serial.print("\tClick:"); Serial.print(pulse ? 30 : 0);
    Serial.print("\tReady:"); Serial.print(ready ? 5 : 0);
    Serial.print("\tLive:"); Serial.println(live ? 10 : 0);
  }
}