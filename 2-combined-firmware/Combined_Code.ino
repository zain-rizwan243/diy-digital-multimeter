// =========================================================================
// DIY 4-MODE ARDUINO DIGITAL MULTIMETER (DMM) - NON-BLOCKING MILLIS() VERSION
// Mode 0: DC Voltage (+/- 76V)         -> Pin A0
// Mode 1: Resistance / Cont / Diode    -> Pin A1, Ref Pins D2/D3/D4, Buzzer D5
// Mode 2: Auto AC/DC Current (ACS712)  -> Pin A2
// Mode 3: AC Voltage (0-600V RMS)      -> Pin A3
// Mode Button: Pin D6 (External Pull-Down Resistor -> HIGH when pressed)
// =========================================================================

// --- Pin Definitions ---
const int dcVoltPin = A0;
const int ohmPin    = A1;
const int currPin   = A2;
const int acVoltPin = A3;

const int refPins[3] = {2, 3, 4}; // 1k, 10k, 220k reference resistors
const int buzzerPin  = 5;
const int buttonPin  = 6;

// --- Mode 1: DC Voltage Constants ---
const float dcScaleFactor = 30.382;
const float dcZeroOffset  = 2.419;
const float dcMaxLimit    = 76.0;

// --- Mode 2: Resistance / Diode Constants ---
const float refValues[3] = {1000.0, 10000.0, 220000.0};

// --- Mode 3: AC/DC Current Constants (ACS712-30A) ---
const float currSensitivity  = 0.066; // 66mV/A
const float zeroCurrentV     = 2.500;

// --- Mode 4: AC Voltage Constants ---
const float acVoltCalibration = 3080.0;
const float acZeroVoltV       = 2.500;

// --- State & Timing Variables (millis) ---
int currentMode = 0; // 0 = DC V, 1 = Ohm/Cont/Diode, 2 = Current, 3 = AC V
unsigned long lastUpdateTime = 0;
bool forceImmediateUpdate = true;

// --- Button Debounce Variables ---
int lastButtonReading = LOW;
int stableButtonState = LOW;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void setup() {
  Serial.begin(9600);

  pinMode(buttonPin, INPUT); // Physical external pull-down resistor on D6
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  resetOhmPins();

  Serial.println("=========================================");
  Serial.println("DIY 4-Mode Arduino DMM Ready");
  printModeHeader();
}

void loop() {
  // 1. Continuously check D6 button without any blocking delays
  checkButton();

  // 2. Determine refresh interval for the active mode
  unsigned long updateInterval = 300;
  if (currentMode == 0) updateInterval = 500;      // DC Voltage: 500ms
  else if (currentMode == 1) updateInterval = 200; // Ohm/Cont:   200ms
  else if (currentMode == 2) updateInterval = 300; // Current:    300ms
  else if (currentMode == 3) updateInterval = 300; // AC Voltage: 300ms

  // 3. Run measurement when interval elapses (or immediately on mode switch)
  unsigned long currentMillis = millis();
  if (forceImmediateUpdate || (currentMillis - lastUpdateTime >= updateInterval)) {
    lastUpdateTime = currentMillis;
    forceImmediateUpdate = false;

    switch (currentMode) {
      case 0: runDCVoltageMode(); break;
      case 1: runResistanceMode(); break;
      case 2: runCurrentMode(); break;
      case 3: runACVoltageMode(); break;
    }
  }
}

// =========================================================================
// NON-BLOCKING BUTTON HANDLING
// =========================================================================
void checkButton() {
  int reading = digitalRead(buttonPin);

  if (reading != lastButtonReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;

      // Trigger on rising edge (button pressed -> HIGH)
      if (stableButtonState == HIGH) {
        currentMode = (currentMode + 1) % 4;

        // Safety cleanup when switching modes
        digitalWrite(buzzerPin, LOW);
        resetOhmPins();

        printModeHeader();
        forceImmediateUpdate = true; // Take a reading right away
      }
    }
  }
  lastButtonReading = reading;
}

void printModeHeader() {
  Serial.println("\n-----------------------------------------");
  switch (currentMode) {
    case 0: Serial.println("MODE 1: DC VOLTMETER (+/- 76V)"); break;
    case 1: Serial.println("MODE 2: OHMMETER / CONTINUITY / DIODE"); break;
    case 2: Serial.println("MODE 3: AUTO AC/DC AMMETER"); break;
    case 3: Serial.println("MODE 4: AC VOLTMETER (0-600V RMS)"); break;
  }
  Serial.println("-----------------------------------------");
}

// =========================================================================
// MODE 1: DC VOLTAGE
// =========================================================================
void runDCVoltageMode() {
  long adcSum = 0;
  for (int i = 0; i < 50; i++) {
    adcSum += analogRead(dcVoltPin);
    delay(1);
  }

  float averageADC = adcSum / 50.0;
  float pinVoltage = (averageADC / 1023.0) * 5.0;
  float measuredVoltage = (pinVoltage - dcZeroOffset) * dcScaleFactor;

  if (measuredVoltage > dcMaxLimit || pinVoltage >= 4.91) {
    Serial.println("WARNING: OVER RANGE (+OL) > +76V!");
  } 
  else if (measuredVoltage < -dcMaxLimit || pinVoltage <= 0.04) {
    Serial.println("WARNING: OVER RANGE (-OL) < -76V!");
  } 
  else {
    if (abs(measuredVoltage) < 0.10) {
      measuredVoltage = 0.00;
    }

    Serial.print("Pin A0: ");
    Serial.print(pinVoltage, 3);
    Serial.print(" V  |  Measured: ");
    Serial.print(measuredVoltage, 2);
    Serial.println(" V");
  }
}

// =========================================================================
// MODE 2: RESISTANCE / CONTINUITY / AUTO-DIODE
// =========================================================================
void resetOhmPins() {
  for (int i = 0; i < 3; i++) {
    pinMode(refPins[i], INPUT);
  }
}

float readOhmRange(int index) {
  for (int i = 0; i < 3; i++) {
    if (i == index) {
      pinMode(refPins[i], OUTPUT);
      digitalWrite(refPins[i], HIGH);
    } else {
      pinMode(refPins[i], INPUT);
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

void runResistanceMode() {
  int bestRange = 1; // Start with 10k range
  float adc = readOhmRange(bestRange);

  if (adc < 150) {
    bestRange = 0;   // Switch to 1k range
    adc = readOhmRange(bestRange);
  } 
  else if (adc > 900) {
    bestRange = 2;   // Switch to 220k range
    adc = readOhmRange(bestRange);
  }

  resetOhmPins();

  if (bestRange == 2 && adc >= 1018) {
    digitalWrite(buzzerPin, LOW);
    Serial.println("Resistance: OL (Open Circuit > 5M / Reversed Diode)");
    return;
  }

  if (adc >= 1022.0) adc = 1022.0;
  float V_out = (adc / 1023.0) * 5.0;
  float R_unknown = refValues[bestRange] * (V_out / (5.0 - V_out));

  // Auto-Diode Check on 1k range
  if (bestRange == 0 && V_out >= 0.15 && V_out <= 0.85) {
    float adc10k = readOhmRange(1);
    resetOhmPins();

    if (adc10k >= 1022.0) adc10k = 1022.0;
    float v10k = (adc10k / 1023.0) * 5.0;
    float r10k = refValues[1] * (v10k / (5.0 - v10k));

    if (r10k > R_unknown * 3.0) {
      digitalWrite(buzzerPin, LOW);
      Serial.print("[DIODE] Forward Drop: ");
      Serial.print(V_out, 3);
      Serial.println(" V");
      return;
    }
  }

  // Continuity Check (< 30 Ohms)
  if (R_unknown < 30.0) {
    digitalWrite(buzzerPin, HIGH);
    Serial.print("BEEP! CONTINUITY (");
    Serial.print(R_unknown, 1);
    Serial.println(" Ohms)");
  } 
  else {
    digitalWrite(buzzerPin, LOW);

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

// =========================================================================
// MODE 3: AUTO AC/DC CURRENT
// =========================================================================
void runCurrentMode() {
  unsigned long startTime = millis();
  double sumSquares = 0;
  double sumSigned  = 0;
  int sampleCount   = 0;

  while (millis() - startTime < 40) {
    float v = (analogRead(currPin) / 1023.0) * 5.0;
    float amps = (v - zeroCurrentV) / currSensitivity;

    sumSigned  += amps;
    sumSquares += amps * amps;
    sampleCount++;
  }

  float dcAmps  = sumSigned / sampleCount;
  float rmsAmps = sqrt(sumSquares / sampleCount);

  if (rmsAmps < 0.15) {
    Serial.println("Current: 0.00 A (Idle)");
  } 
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
}

// =========================================================================
// MODE 4: AC VOLTAGE
// =========================================================================
void runACVoltageMode() {
  unsigned long startTime = millis();
  double sumSquares = 0;
  int sampleCount   = 0;

  while (millis() - startTime < 40) {
    float v = (analogRead(acVoltPin) / 1023.0) * 5.0;
    float acSignal = v - acZeroVoltV;

    sumSquares += acSignal * acSignal;
    sampleCount++;
  }

  float rmsOut  = sqrt(sumSquares / sampleCount);
  float rmsVolt = rmsOut * acVoltCalibration;

  if (rmsVolt < 2.0) {
    Serial.println("AC Voltage: 0.0 V");
  } else {
    Serial.print("AC Voltage: ");
    Serial.print(rmsVolt, 1);
    Serial.println(" V (RMS)");
  }
}

