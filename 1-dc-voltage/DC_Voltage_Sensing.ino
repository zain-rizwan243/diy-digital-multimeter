const int voltPin = A0;

/* -------------------------------------------------------------------------
   SCALE FACTOR & RANGE FORMULA (3-Resistor Level Shifter):
   
   1. Combined bias resistance (R2 || R3): 
      R_bottom = (10k * 10k) / (10k + 10k) = 5k ohms
      
   2. Scale Factor: 
      scaleFactor = (R1 + R_bottom) / R_bottom = (R1 + 5) / 5
      -> With R1 = 147k (100k + 47k): (147 + 5) / 5 = 30.4
      -> With R1 = 220k (single):      (220 + 5) / 5 = 45.0
      
   3. Max Voltage Range:
      V_max = +/- (2.5V * scaleFactor)
      -> With 30.4: +/- 76.0V DC
      -> With 45.0: +/- 112.5V DC
   ------------------------------------------------------------------------- */


/* -------------------------------------------------------------------------
   CALIBRATED SCALE FACTOR & OFFSET (Verified at +/-70V):
   - At +70V: Vout = 4.723V
   - At -70V: Vout = 0.115V
   - zeroOffset  = (4.723 + 0.115) / 2 = 2.419V
   - scaleFactor = 140V / (4.723V - 0.115V) = 30.382
   ------------------------------------------------------------------------- */



const float scaleFactor = 30.382; 
const float zeroOffset  = 2.419;  
const float maxLimit    = 76.0;   // Safe upper/lower limit in Volts

void setup() {
  Serial.begin(9600);
  Serial.println("DIY Arduino DMM - Voltage Mode Ready");
}

void loop() {
  // Take 50 readings over 50ms to smooth out electrical noise
  long adcSum = 0;
  for (int i = 0; i < 50; i++) {
    adcSum += analogRead(voltPin);
    delay(1);
  }

  float averageADC = adcSum / 50.0;
  float pinVoltage = (averageADC / 1023.0) * 5.0;
  float measuredVoltage = (pinVoltage - zeroOffset) * scaleFactor;

  // Check if voltage exceeds +/- 76V (or hits the 0V / 5V ADC limits)
  if (measuredVoltage > maxLimit || pinVoltage >= 4.91) {
    Serial.println("WARNING: OVER RANGE (+OL) > +76V!");
  } 
  else if (measuredVoltage < -maxLimit || pinVoltage <= 0.04) {
    Serial.println("WARNING: OVER RANGE (-OL) < -76V!");
  } 
  else {
    // Hide tiny floating noise near zero (within +/- 0.10V)
    if (abs(measuredVoltage) < 0.10) {
      measuredVoltage = 0.00;
    }

    Serial.print("Pin A0: ");
    Serial.print(pinVoltage, 3);
    Serial.print(" V  |  Measured: ");
    Serial.print(measuredVoltage, 2);
    Serial.println(" V");
  }

  delay(500);
}
