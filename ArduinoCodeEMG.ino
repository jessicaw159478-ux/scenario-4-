#include <Mouse.h>
const int numChannels = 2;
const int numMovements = 2;
const int emgPins[numChannels] = {A1, A3};
const char*movementNames []{

  "move right",
  "move left",
 
};
float restMean[numChannels];
float movementMean[numMovements][numChannels];
 // set up a two dimensional array for number of movements and number of channels
float threshold[numMovements][numChannels];
const bool liveMouse = true;
bool nowPattern[numMovements][numChannels];
bool activationPattern[numMovements][numChannels];


const int moveSpeed = 10;

void setup() {
  //Calibration at the beginning, can adapt different users that might have different EMG signals
  Serial.begin(115200);
  if (liveMouse) Mouse.begin();
//make sure the serial port is activated, so output can be used for potential debug
  while(!Serial){};
// time for user's reaction
  delay(10000);
// collect the EMG signal of relaxation
  Serial.println("Please relax your muscles.");
  delay(7000);
  Serial.println("Now, recording resting EMG");
  unsigned long startTimeA = millis();
  unsigned long sum[numChannels]={0};
  unsigned long count = 0;
// calculate the mean of relaxation EMG
  while(millis() - startTimeA < 5000) {
    for(int i=0; i<numChannels; i++){
      sum[i] += analogRead(emgPins[i]);
    }
    count++;
  }
  for(int i=0; i<numChannels; i++){
    restMean[i] = (float)sum[i]/count;
  }

  Serial.println("resting mode calibration finished.");

  delay(2000);
// collect the EMG signals for different movements
  for (int movement = 0; movement < numMovements; movement++){
    Serial.print("Prepare to perform: ");
    Serial.println(movementNames[movement]);

    delay(10000);

    Serial.println("START! Contract your muscles.");
    delay(1000);

    Serial.println("Keep holding. Recording EMG...");

    unsigned long sumMovement[numChannels] = {0};
    unsigned long countM = 0;
    unsigned long start = millis();
// calculate their mean 
    while(millis() - start < 4000){
      for(int a=0; a<numChannels; a++){
        sumMovement[a] += analogRead(emgPins[a]);
    }
      countM++;
    }
      for(int a=0; a<numChannels; a++){
        movementMean[movement][a] = (float)sumMovement[a]/countM;
  }
    Serial.println("Relax your muscles.");
    delay(2000);
  }

  for (int b = 0; b<numMovements; b++){
    for (int c = 0; c < numChannels; c++){
      threshold[b][c] = (restMean[c] +movementMean[b][c]) / 2.0 ;
      activationPattern[b][c] = (movementMean[b][c]>restMean[c]);
    }
  }
for (int i = 0; i < numMovements; i++) {
  for (int j = 0; j < numChannels; j++) {
// data used to debug and checking
    Serial.print("Movement: ");
    Serial.print(i);

    Serial.print(" Channel: ");
    Serial.print(j);

    Serial.print(" Rest: ");
    Serial.print(restMean[j]);

    Serial.print(" Active: ");
    Serial.print(movementMean[i][j]);

    Serial.print(" Threshold: ");
    Serial.print(threshold[i][j]);

    Serial.print(" Pattern: ");
    Serial.println(activationPattern[i][j]);
  }
}
}



void loop() {
  // movement detection and mouse manipulation
  static float windowHistory[3][numChannels];
  static int windowIndex = 0;
  float currentMean[numChannels];

  unsigned long sumNow[numChannels]={0};
  unsigned long countNow=0;
  unsigned long startTimeNow = millis();
  while(millis() - startTimeNow < 50) {
    for(int d=0; d<numChannels; d++){
      sumNow[d] += analogRead(emgPins[d]);
    }
    countNow++;
  }
  for(int d=0; d<numChannels; d++){
    currentMean[d] = (float)sumNow[d]/countNow;
    windowHistory[windowIndex][d] = currentMean[d];
  }

  Serial.print("A1:");
  Serial.print(currentMean[0]);

  Serial.print("\tA3:");
  Serial.print(currentMean[1]);

  Serial.print("\tRight_A1:");
  Serial.print(threshold[0][0]);

  Serial.print("\tRight_A3:");
  Serial.print(threshold[0][1]);

  Serial.print("\tLeft_A1:");
  Serial.print(threshold[1][0]);

  Serial.print("\tLeft_A3:");
  Serial.println(threshold[1][1]);
  windowIndex++;

  if (windowIndex == 3) {
    // Threshold comparison and matching 4 movements one by one
    float featureMean[numChannels];
    float minDifference = 1e9;
    int detectedMovement = -1;

    for (int i = 0; i < numMovements; i++) {
      // checking 5 muscles one by one
      bool activate = true;
      bool hasActiveChannel = false;

      float totalDifference = 0;
      float restDifference = 0;
      for (int j = 0; j < numChannels; j++) {
        int activationCount = 0;
        float windowSum = 0;
        //checking windows one by one
        for (int w=0; w<3; w++){
          windowSum += windowHistory[w][j];
          if (windowHistory[w][j] >= threshold[i][j]){
              activationCount++;
          }
        }
      
      featureMean[j] = windowSum / 3.0;
      float difference = abs(featureMean[j] - movementMean[i][j]);
      totalDifference += difference;
      restDifference += abs(featureMean[j] - restMean[j]);

      nowPattern[i][j] = (activationCount == 3);
      if(activationPattern[i][j]){
         hasActiveChannel = true;
         if(!nowPattern[i][j]){
          activate = false;
          }
      }
    // Movement evaluation and recognition
     }
    if (activate && hasActiveChannel && totalDifference < minDifference&&totalDifference < restDifference) {
       minDifference = totalDifference;
      detectedMovement = i;
     }
    }
    //mouse control
 switch (detectedMovement) {

  case 0:
    if (liveMouse) Mouse.move(moveSpeed, 0, 0);
    Serial.println("Move right");
    break;

  case 1:
    if (liveMouse) Mouse.move(-moveSpeed, 0, 0);
    Serial.println("Move left");
    break;

  case -1:
    break;
 }
// reset the window index
    windowIndex = 0;
  }
}
    