#include <Mouse.h>

// Demo 1 - Single Channel EMG Mouse Click

// EMG settings
const int threshold = 12;       // Minimum signal for clicking
const int releaseLevel = 8;     // Signal level when muscle is relaxed
const int holdTime = 20;        // Required contraction time in ms

// Mouse and muscle states
bool mouseEnabled = false;      // Enable or disable mouse control
bool ready = false;             // Ready for the next click
bool holding = false;           // Muscle contraction detected

// Timers
unsigned long startTime = 0;    // Start of contraction
unsigned long relaxTime = 0;    // Start of relaxation
unsigned long clickTime = 0;    // Time of the last click

bool clicked = false;           // Click indicator

void setup() {
  Serial.begin(9600);           // Start serial communication
  Mouse.begin();                // Start mouse control

  pinMode(LED_BUILTIN, OUTPUT); // Set up the built-in LED
}

void loop() {

  // Send 1 to enable mouse control and 0 to disable it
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

  // Read 50 samples from A0 to reduce signal fluctuations
  long sum = 0;

  for (int i = 0; i < 50; i++) {
    sum += analogRead(A0);
    delay(1);
  }

  // Calculate the average EMG signal
  int emg = sum / 50;

  unsigned long now = millis();

  // Check if the muscle is relaxed
  if (!ready) {

    if (emg <= releaseLevel) {

      // Start the relaxation timer
      if (relaxTime == 0) {
        relaxTime = now;
      }

      // Require 200 ms of relaxation before the next click
      if (now - relaxTime >= 200) {
        ready = true;
      }

    } else {
      relaxTime = 0;            // Reset if muscle is still active
    }
  }

  // Check if the EMG signal reaches the threshold
  if (ready && emg >= threshold) {

    // Start the contraction timer
    if (!holding) {
      startTime = now;
      holding = true;
    }

    // Check if the contraction lasts long enough
    if (now - startTime >= holdTime) {

      // Perform a left mouse click
      if (mouseEnabled) {
        Mouse.click(MOUSE_LEFT);
      }

      // Record the click for visual feedback
      clicked = true;
      clickTime = now;

      // Prevent repeated clicks until the muscle relaxes
      ready = false;
      holding = false;
      relaxTime = 0;
    }

  } else {
    holding = false;           // Reset contraction detection
  }

  // Keep the LED on for 150 ms after detection
  if (now - clickTime >= 150) {
    clicked = false;
  }

  digitalWrite(LED_BUILTIN, clicked);

  // Display signals in the Serial Plotter
  if (Serial) {
    Serial.print("EMG:");
    Serial.print(emg);          // Average EMG signal

    Serial.print("\tThreshold:");
    Serial.print(threshold);    // Click threshold

    Serial.print("\tClick:");
    Serial.print(clicked ? 80 : 0); // Click detection

    Serial.print("\tEnabled:");
    Serial.println(mouseEnabled ? 10 : 0); // Mouse status
  }
}
