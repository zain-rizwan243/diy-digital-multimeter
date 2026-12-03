const int currPin = A2;

// Sensitivity for ACS712-30A is 66mV per Amp (0.066 V/A)
const float sensitivity  = 0.066; 
const float zeroCurrentV = 2.500; // Resting output at 0A

void setup() {
  Serial.begin(9600);
  Serial.println("DIY Arduino DMM - Auto AC/DC Ammeter Ready");
}

void loop() {
  unsigned long startTime = millis();
  double sumSquares = 0;
  double sumSigned  = 0;
  int sampleCount   = 0;

  // Sample continuously for 40ms (captures 2 full 50Hz AC cycles!)
  while (millis() - startTime < 40) {
    float v = (analogRead(currPin) / 1023.0) * 5.0;
    float amps = (v - zeroCurrentV) / sensitivity;

    sumSigned  += amps;         // Signed average (cancels out to ~0 on AC)
    sumSquares += amps * amps;  // True RMS heating value (always positive)
    sampleCount++;
  }

  float dcAmps  = sumSigned / sampleCount;
  float rmsAmps = sqrt(sumSquares / sampleCount);

  // Filter out tiny sensor noise near 0A (< 0.15A on the 30A module)
  if (rmsAmps < 0.15) {
    Serial.println("Current: 0.00 A (Idle)");
  } 
  // AUTO-DETECT AC vs DC:
  // On pure AC, dcAmps cancels to ~0 while rmsAmps stays high!
  else if (abs(dcAmps) < (rmsAmps * 0.25)) {
    Serial.print("AC Current: ");
    Serial.print(rmsAmps, 2);
    Serial.println(" A (RMS)");
  } 
  else {
    Serial.print("DC Current: ");
    Serial.print(dcAmps, 2);
    Serial.println(" A");
  }

  delay(300);
}

