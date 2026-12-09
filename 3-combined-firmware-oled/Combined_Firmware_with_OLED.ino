#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =========================================================================
// DIY 4-MODE ARDUINO NANO DIGITAL MULTIMETER (DMM) WITH 128x64 OLED
// Mode 0: DC Voltage (+/- 76V)         -> Pin A0
// Mode 1: Resistance / Cont / Diode    -> Pin A1, Ref Pins D2/D3/D4, Buzzer D5
// Mode 2: Auto AC/DC Current (ACS712)  -> Pin A2
// Mode 3: AC Voltage (0-600V RMS)      -> Pin A3
// Mode Button: Pin D6 (External Pull-Down Resistor -> HIGH when pressed)
// OLED Display: SDA -> A4, SCL -> A5 (I2C Address 0x3C)
// =========================================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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

// --- 16x16 Omega (Ω) Symbol stored in Flash (PROGMEM) ---
static const uint8_t PROGMEM omega_16x16[] = {
  0x03, 0xC0,  //       ####      
  0x0F, 0xF0,  //     ########    
  0x1C, 0x38,  //    ###    ###   
  0x38, 0x1C,  //   ###      ###  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x18, 0x18,  //    ###    ###   
  0x1C, 0x38,  //    ###    ###   
  0x0E, 0x70,  //     ###  ###    
  0x0E, 0x70,  //     ###  ###    
  0x1F, 0xF8,  //    ##########   
  0x3B, 0xDC,  //   ### ### ###   
  0x73, 0xCE,  //  ###  ###  ###  
  0xE1, 0x87   // ###   ###   ### 
};

void setup() {
  Serial.begin(9600);

  pinMode(buttonPin, INPUT); // External pull-down resistor on D6
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  resetOhmPins();

  // Initialize OLED Display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(18, 24);
  display.print(F("DIY DMM"));
  display.display();
  delay(800);

  Serial.println(F("========================================="));
  Serial.println(F("DIY 4-Mode Arduino DMM Ready"));
  printModeHeader();
}

void loop() {
  // 1. Continuously check D6 button without blocking delays
  checkButton();

  // 2. Determine refresh interval for the active mode
  unsigned long updateInterval = 300;
  if (currentMode == 0) updateInterval = 500;      // DC Voltage: 500ms
  else if (currentMode == 1) updateInterval = 200; // Ohm/Cont:   200ms
  else if (currentMode == 2) updateInterval = 300; // Current:    300ms
  else if (currentMode == 3) updateInterval = 300; // AC Voltage: 300ms

  // 3. Run measurement & update OLED when interval elapses
  unsigned long currentMillis = millis();
  if (forceImmediateUpdate || (currentMillis - lastUpdateTime >= updateInterval)) {
    lastUpdateTime = currentMillis;
    forceImmediateUpdate = false;

    display.clearDisplay();
    drawUIHeader();

    switch (currentMode) {
      case 0: runDCVoltageMode(); break;
      case 1: runResistanceMode(); break;
      case 2: runCurrentMode(); break;
      case 3: runACVoltageMode(); break;
    }

    display.display();
  }
}

// =========================================================================
// OLED HEADER UI
// =========================================================================
void drawUIHeader() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(F("DIY DMM v1.0"));
  display.drawFastHLine(0, 11, 128, SSD1306_WHITE);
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
        forceImmediateUpdate = true; // Update screen & reading right away
      }
    }
  }
  lastButtonReading = reading;
}

void printModeHeader() {
  Serial.println(F("\n-----------------------------------------"));
  switch (currentMode) {
    case 0: Serial.println(F("MODE 1: DC VOLTMETER (+/- 76V)")); break;
    case 1: Serial.println(F("MODE 2: OHMMETER / CONTINUITY / DIODE")); break;
    case 2: Serial.println(F("MODE 3: AUTO AC/DC AMMETER")); break;
    case 3: Serial.println(F("MODE 4: AC VOLTMETER (0-600V RMS)")); break;
  }
  Serial.println(F("-----------------------------------------"));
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

  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print(F("MODE: DC VOLTAGE"));

  display.setCursor(0, 56);
  display.print(F("Range: +/- 0-76V"));

  if (measuredVoltage > dcMaxLimit || pinVoltage >= 4.91) {
    Serial.println(F("WARNING: OVER RANGE (+OL) > +76V!"));
    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(F("+OL"));
  } 
  else if (measuredVoltage < -dcMaxLimit || pinVoltage <= 0.04) {
    Serial.println(F("WARNING: OVER RANGE (-OL) < -76V!"));
    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(F("-OL"));
  } 
  else {
    if (abs(measuredVoltage) < 0.10) {
      measuredVoltage = 0.00;
    }

    Serial.print(F("Pin A0: "));
    Serial.print(pinVoltage, 3);
    Serial.print(F(" V  |  Measured: "));
    Serial.print(measuredVoltage, 2);
    Serial.println(F(" V"));

    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(measuredVoltage, 2);

    display.setTextSize(2);
    display.setCursor(112, 35);
    display.print(F("V"));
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
  int bestRange = 1;
  float adc = readOhmRange(bestRange);

  if (adc < 150) {
    bestRange = 0;
    adc = readOhmRange(bestRange);
  } 
  else if (adc > 900) {
    bestRange = 2;
    adc = readOhmRange(bestRange);
  }

  resetOhmPins();

  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print(F("MODE: AUTO RESIST"));

  // Locked unit coordinates:
  // Number area: x = 0..89 (max 5 chars at TextSize 3 = 90px)
  // Prefix ('k'/'M'): x = 92..103 (TextSize 2 = 12px)
  // Omega bitmap: x = 106..121 (16x16px)

  if (bestRange == 2 && adc >= 1018) {
    digitalWrite(buzzerPin, LOW);
    Serial.println(F("Resistance: OL (Open Circuit > 5M / Reversed Diode)"));

    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(F("OL"));
    display.drawBitmap(106, 32, omega_16x16, 16, 16, SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("Open Circuit"));
    return;
  }

  if (adc >= 1022.0) adc = 1022.0;
  float V_out = (adc / 1023.0) * 5.0;
  float R_unknown = refValues[bestRange] * (V_out / (5.0 - V_out));

  if (bestRange == 0 && V_out >= 0.15 && V_out <= 0.85) {
    float adc10k = readOhmRange(1);
    resetOhmPins();

    if (adc10k >= 1022.0) adc10k = 1022.0;
    float v10k = (adc10k / 1023.0) * 5.0;
    float r10k = refValues[1] * (v10k / (5.0 - v10k));

    if (r10k > R_unknown * 3.0) {
      digitalWrite(buzzerPin, LOW);
      Serial.print(F("[DIODE] Forward Drop: "));
      Serial.print(V_out, 3);
      Serial.println(F(" V"));

      display.setTextSize(3);
      display.setCursor(0, 28);
      display.print(V_out, 3);

      display.setTextSize(2);
      display.setCursor(95, 35);
      display.print(F("V"));

      display.setTextSize(1);
      display.setCursor(0, 56);
      display.print(F("DIODE Forward Drop"));
      return;
    }
  }

  if (R_unknown < 30.0) {
    digitalWrite(buzzerPin, HIGH);
    Serial.print(F("BEEP! CONTINUITY ("));
    Serial.print(R_unknown, 1);
    Serial.println(F(" Ohms)"));

    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(R_unknown, 1);
    display.drawBitmap(106, 32, omega_16x16, 16, 16, SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("CONTINUITY (BEEP!)"));
  } 
  else {
    digitalWrite(buzzerPin, LOW);

    Serial.print(F("[Range: "));
    Serial.print(refValues[bestRange] / 1000.0, 0);
    Serial.print(F("k]  Resistance: "));

    display.setTextSize(3);
    display.setCursor(0, 28);

    if (R_unknown >= 1000000.0) {
      float mOhms = R_unknown / 1000000.0;
      Serial.print(mOhms, 2);
      Serial.println(F(" MOhms"));

      if (mOhms >= 10.0) display.print(mOhms, 1); // Max 4 chars (e.g. "12.5")
      else display.print(mOhms, 2);               // Max 4 chars (e.g. "4.70")

      display.setTextSize(2);
      display.setCursor(92, 35);
      display.print(F("M"));
      display.drawBitmap(106, 32, omega_16x16, 16, 16, SSD1306_WHITE);
    } 
    else if (R_unknown >= 1000.0) {
      float kOhms = R_unknown / 1000.0;
      Serial.print(kOhms, 2);
      Serial.println(F(" kOhms"));

      if (kOhms >= 100.0) display.print(kOhms, 1); // Max 5 chars (e.g. "220.5")
      else display.print(kOhms, 2);                // Max 5 chars (e.g. "50.18" or "4.70")

      display.setTextSize(2);
      display.setCursor(92, 35);
      display.print(F("k"));
      display.drawBitmap(106, 32, omega_16x16, 16, 16, SSD1306_WHITE);
    } 
    else {
      Serial.print(R_unknown, 1);
      Serial.println(F(" Ohms"));

      display.print(R_unknown, 1); // Max 5 chars (e.g. "999.9")
      display.drawBitmap(106, 32, omega_16x16, 16, 16, SSD1306_WHITE);
    }

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("Ref Range: "));
    display.print(refValues[bestRange] / 1000.0, 0);
    display.print(F("k Ohm"));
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

  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print(F("MODE: CURRENT (A)"));

  display.setTextSize(2);
  display.setCursor(95, 35);
  display.print(F("A"));

  if (rmsAmps < 0.15) {
    Serial.println(F("Current: 0.00 A (Idle)"));

    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(F("0.00"));

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("Idle"));
    //display.setCursor(92, 56);
    //display.print(F("AC+DC"));
  } 
  else if (abs(dcAmps) < (rmsAmps * 0.25)) {
    Serial.print(F("AC Current: "));
    Serial.print(rmsAmps, 2);
    Serial.println(F(" A (RMS)"));

    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(rmsAmps, 2);

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("Type: AC RMS"));
    //display.setCursor(92, 56);
    //display.print(F("AC+DC"));
  } 
  else {
    Serial.print(F("DC Current: "));
    Serial.print(dcAmps, 2);
    Serial.println(F(" A"));

    if (dcAmps <= -10.0) {
      display.setTextSize(2);
      display.setCursor(0, 32);
    } else {
      display.setTextSize(3);
      display.setCursor(0, 28);
    }
    display.print(dcAmps, 2);

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print(F("Type: DC"));
    //display.setCursor(92, 56);
    //display.print(F("AC+DC"));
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
    rmsVolt = 0.0;
    Serial.println(F("AC Voltage: 0.0 V"));
  } else {
    Serial.print(F("AC Voltage: "));
    Serial.print(rmsVolt, 1);
    Serial.println(F(" V (RMS)"));
  }

  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print(F("MODE: AC VOLTAGE"));

  display.setTextSize(3);
  display.setCursor(0, 28);
  display.print(rmsVolt, 1);

  display.setTextSize(1);
  display.setCursor(92, 33);
  display.print(F("V"));
  display.setCursor(92, 43);
  display.print(F("RMS"));

  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print(F("Max Range: 600V"));
}

