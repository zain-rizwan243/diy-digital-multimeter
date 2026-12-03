const int ohmPin    = A1;
const int buzzerPin = 5;    // Connect 5V Active Buzzer (+) to D5, (-) to GND

// Three reference resistor pins and their exact values in Ohms
const int refPins[3]     = {2, 3, 4};
const float refValues[3] = {1000.0, 10000.0, 220000.0}; // 1k, 10k, 220k

void setup() {
  Serial.begin(9600);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  // Start with all reference pins disconnected (INPUT = High-Z)
  for (int i = 0; i < 3; i++) {
    pinMode(refPins[i], INPUT);
  }
  Serial.println("DIY Auto-Ranging Ohmmeter + Continuity + Auto-Diode Ready");
}

float readRange(int index) {
  for (int i = 0; i < 3; i++) {
    if (i == index) {
      pinMode(refPins[i], OUTPUT);
      digitalWrite(refPins[i], HIGH); // Connect to 5V
    } else {
      pinMode(refPins[i], INPUT);     // Disconnect completely
    }
  }
  delay(5);

  long sum = 0;
  for (int i = 0; i < 30; i++) {
    sum += analogRead(ohmPin);
    delay(1);
  }
  return sum / 30.0;
}

void loop() {
  int bestRange = 1; // Start with 10k range
  float adc = readRange(bestRange);

  if (adc < 150) {
    bestRange = 0;   // Switch to 1k range
    adc = readRange(bestRange);
  } 
  else if (adc > 900) {
    bestRange = 2;   // Switch to 220k range
    adc = readRange(bestRange);
  }

  // Turn off drive pins between readings
  for (int i = 0; i < 3; i++) pinMode(refPins[i], INPUT);

  // Check Open Circuit (even on 220k range)
  if (bestRange == 2 && adc >= 1018) {
    digitalWrite(buzzerPin, LOW); // Buzzer OFF
    Serial.println("Resistance: OL (Open Circuit > 5M / Reversed Diode)");
  } 
  else {
    if (adc >= 1022.0) adc = 1022.0; // Prevent divide-by-zero
    float V_out = (adc / 1023.0) * 5.0;
    float R_unknown = refValues[bestRange] * (V_out / (5.0 - V_out));

    // AUTO-DIODE CHECK: On 1k range, if voltage drop is in diode window (0.15V - 0.85V)
    if (bestRange == 0 && V_out >= 0.15 && V_out <= 0.85) {
      float adc10k = readRange(1); // Briefly test at lower current (10k range)
      for (int i = 0; i < 3; i++) pinMode(refPins[i], INPUT); // Disconnect drive pins

      if (adc10k >= 1022.0) adc10k = 1022.0;
      float v10k = (adc10k / 1023.0) * 5.0;
      float r10k = refValues[1] * (v10k / (5.0 - v10k));

      // If apparent resistance jumps > 3x at lower current, it's a diode!
      if (r10k > R_unknown * 3.0) {
        digitalWrite(buzzerPin, LOW);
        Serial.print("[DIODE] Forward Drop: ");
        Serial.print(V_out, 3);
        Serial.println(" V");
        delay(200);
        return; // Skip resistor/continuity output
      }
    }

    // CONTINUITY CHECK: Beep if resistance is below 30 Ohms
    if (R_unknown < 30.0) {
      digitalWrite(buzzerPin, HIGH); // Buzzer ON!
      Serial.print("BEEP! CONTINUITY (");
      Serial.print(R_unknown, 1);
      Serial.println(" Ohms)");
    } 
    else {
      digitalWrite(buzzerPin, LOW);  // Buzzer OFF

      Serial.print("[Range: ");
      Serial.print(refValues[bestRange] / 1000.0, 0);
      Serial.print("k]  Resistance: ");

      if (R_unknown >= 1000000.0) {
        Serial.print(R_unknown / 1000000.0, 2);
        Serial.println(" MOhms");
      } else if (R_unknown >= 1000.0) {
        Serial.print(R_unknown / 1000.0, 2);
        Serial.println(" kOhms");
      } else {
        Serial.print(R_unknown, 1);
        Serial.println(" Ohms");
      }
    }
  }

  delay(200); // Faster refresh rate so continuity beep feels instant!
}

