const int voltPin = A3;

// Calibrated for 0-600 Vrms with 390k+390k series resistor in Proteus (50% gain)
const float voltCalibration = 3080; 
const float zeroVoltV       = 2.500; // Resting output at 0V AC

void setup() {
  Serial.begin(9600);
  Serial.println("DIY Arduino DMM - AC Voltmeter (0-600V) Ready");
}

void loop() {
  unsigned long startTime = millis();
  double sumSquares = 0;
  int sampleCount   = 0;

  // Sample continuously for 40ms (captures 2 full 50Hz AC cycles)
  while (millis() - startTime < 40) {
    float v = (analogRead(voltPin) / 1023.0) * 5.0;
    float acSignal = v - zeroVoltV; // Remove 2.5V DC offset

    sumSquares += acSignal * acSignal;
    sampleCount++;
  }

  float rmsOut  = sqrt(sumSquares / sampleCount);
  float rmsVolt = rmsOut * voltCalibration;

  // Filter out tiny sensor noise near 0V
  if (rmsVolt < 2.0) {
    Serial.println("AC Voltage: 0.0 V");
  } else {
    Serial.print("AC Voltage: ");
    Serial.print(rmsVolt, 1);
    Serial.println(" V (RMS)");
  }

  delay(300);
}

