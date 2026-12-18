#include <Mouse.h>

// Demo 2 - Two-Channel EMG Horizontal Mouse Control

// Individual EMG thresholds for left and right movement
const int leftThreshold = 30, leftRelease = 20;
const int rightThreshold = 19, rightRelease = 15;

const int speedX = 6;                 // Horizontal movement speed

// Timing settings
const unsigned long windowMs = 5;     // Signal averaging window
const unsigned long releaseMs = 35;   // Time required to stop moving
const unsigned long reverseMs = 10;   // Time to confirm a direction change
const unsigned long repeatMs = 10;    // Interval between mouse movements

// Mouse control states
bool enabled = false, ready = false;
int dir = 0;                          // -1 = left, 1 = right, 0 = stop

// Timers
unsigned long frame = 0, lastMove = 0, lastPlot = 0;
unsigned long lowTime = 0, reverseTime = 0, restTime = 0;

// Variables for averaging EMG signals
long sumL = 0, sumR = 0;
int n = 0;

// Reset movement and timers
void resetMotion() {
  dir = 0;
  ready = false;
  lowTime = reverseTime = restTime = 0;
  sumL = sumR = n = 0;
  frame = millis();
}

void setup() {
  Serial.begin(9600);                 // Start serial communication
  Mouse.begin();                      // Start mouse control
}

void loop() {

  // Disable mouse control when serial communication is disconnected
  if (!Serial.dtr() && !Serial.rts()) {
    enabled = false;
    resetMotion();
    return;
  }

  // Send 1 to start and 0 to stop
  while (Serial.available()) {
    char key = Serial.read();

    if (key == '1' || key == '0') {
      enabled = (key == '1');
      resetMotion();
    }
  }

  // Read EMG signals from both forearm muscles
  sumL += analogRead(A1);
  sumR += analogRead(A3);
  n++;

  unsigned long now = millis();
  unsigned long dt = now - frame;

  // Collect samples for 5 ms
  if (dt < windowMs) return;

  // Reset if sampling is interrupted
  if (dt > 50) {
    resetMotion();
    return;
  }

  // Calculate the average signal for each channel
  frame = now;
  int L = sumL / n;
  int R = sumR / n;
  sumL = sumR = n = 0;

  // Check whether each muscle is activated
  bool left = L >= leftThreshold;
  bool right = R >= rightThreshold;
  bool both = left && right;

  // Determine the requested direction
  int want = left ? -1 : (right ? 1 : 0);
  int oldDir = dir;

  // Require both muscles to relax before starting
  if (enabled && !ready) {
    if (L <= leftRelease && R <= rightRelease) restTime += dt;
    else restTime = 0;

    if (restTime >= 20) ready = true;

  } else if (enabled) {

    // Stop if both muscles are activated
    if (both) {
      dir = 0;
      lowTime = reverseTime = 0;

    // Start moving in the requested direction
    } else if (dir == 0) {
      dir = want;
      lowTime = reverseTime = 0;

    // Confirm a change in direction
    } else if (want == -dir) {
      reverseTime += dt;
      lowTime = 0;

      if (reverseTime >= reverseMs) {
        dir = want;
        reverseTime = 0;
      }

    } else {
      reverseTime = 0;

      // Check if the active muscle has relaxed
      bool low = (dir == -1) ? (L <= leftRelease) : (R <= rightRelease);

      if (low) lowTime += dt;
      else lowTime = 0;

      // Ignore short signal drops to keep movement smooth
      if (lowTime >= releaseMs) dir = 0;
    }
  }

  // Pause movement while confirming a direction change
  int moving = (reverseTime == 0) ? dir : 0;

  // Move the mouse horizontally
  if (enabled && ready && moving != 0 &&
      (dir != oldDir || now - lastMove >= repeatMs)) {
    Mouse.move(moving * speedX, 0, 0);
    lastMove = now;
  }

  // Display EMG signals and mouse status in Serial Plotter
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
